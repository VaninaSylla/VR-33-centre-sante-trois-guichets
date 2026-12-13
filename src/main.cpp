// BASE : exemple MonProjetVR du kit R3D 1.1.0 (AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen).
// MODIFICATIONS (Paolo, jalon 2 ; rédigées avec l'aide de Claude, déclaré dans CREDITS.md) :
//   1. cinq objets (guichets et bancs) LUS DEPUIS UN FICHIER TEXTE (src/interaction/objets.txt) ;
//   2. mode de déplacement : TÉLÉPORTATION de station en station (le départ, puis chaque guichet,
//      dans l'ordre du fichier) ;
//   3. SAISIR, DÉPLACER et POSER un objet avec le regard.
//
// Touches :  T = téléportation vers la station suivante ;  ESPACE = saisir l'objet visé / le poser.
// L'objet visé est celui qui est le plus près du centre de l'image (il s'éclaire en blanc) ;
// l'objet tenu est rouge et suit le regard au sol.
//
// Arguments (facultatifs) : --images N   s'arrête seul après N images ;
//                           --objets CHEMIN   lit un autre fichier d'objets.
// Variables : NK_XR_BACKEND=openxr pour un vrai casque ; NK_XR_SIM_POSE="lacet,tangage,x,y,z" fige la
// tête du simulateur ; NK_XR_SIM_IPD=<m> règle l'écart des yeux ; NK_GFX_BACKEND et NK_GPU.
// =============================================================================

#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"

#include "NKXR/NKXR.h"

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "MonProjetVR"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

        // Les touches : si le compilateur refuse un nom, c'est ici (et seulement ici) qu'on le change.
        const NkKey kToucheTeleport = NkKey::NK_T;
        const NkKey kToucheSaisir = NkKey::NK_SPACE;

        // La moitié de fenêtre d'un œil, en pixels.
        struct Panneau {
                float32 x, y, l, h;
        };

        // Le plan proche : un point plus près de l'œil que 5 cm n'est pas projeté.
        constexpr float32 kProche = 0.05f;

        // ---------------------------------------------------------------------
        // Les objets de la pièce.
        // ---------------------------------------------------------------------
        constexpr int32 kObjetsMax = 16;

        struct Objet {
                char nom[32];
                bool guichet;     // vrai pour un guichet, faux pour un banc
                NkVec3f centre;   // x, y (hauteur du bas : 0 = posé au sol), z, en mètres
                NkVec3f taille;   // largeur, hauteur, profondeur, en mètres
        };

        void CopierTexte(char *dest, int32 max, const char *src) {
                int32 i = 0;
                while (src[i] != '\0' && i < max - 1) { dest[i] = src[i]; ++i; }
                dest[i] = '\0';
        }

        // Les objets d'essai, utilisés seulement si le fichier est introuvable. PROVISOIRES.
        void DefinirObjet(Objet &o, const char *nom, bool guichet, float32 x, float32 y, float32 z,
                                          float32 l, float32 h, float32 p) {
                CopierTexte(o.nom, 32, nom);
                o.guichet = guichet;
                o.centre = { x, y, z };
                o.taille = { l, h, p };
        }

        int32 ObjetsParDefaut(Objet *objets) {
                DefinirObjet(objets[0], "guichet accueil", true, -3.f, 0.f, -6.f, 1.5f, 1.1f, 0.6f);
                DefinirObjet(objets[1], "guichet caisse", true, 0.f, 0.f, -6.f, 1.5f, 1.1f, 0.6f);
                DefinirObjet(objets[2], "guichet consultation", true, 3.f, 0.f, -6.f, 1.5f, 1.1f, 0.6f);
                DefinirObjet(objets[3], "banc gauche", false, -2.f, 0.f, -2.f, 1.8f, 0.45f, 0.4f);
                DefinirObjet(objets[4], "banc droit", false, 2.f, 0.f, -2.f, 1.8f, 0.45f, 0.4f);
                return 5;
        }

        // ---- Lecture du fichier texte (sans bibliothèque standard) ----------------------------
        bool EstEspace(char c) { return c == ' ' || c == '\t' || c == '\r'; }

        // Lit un nombre décimal (le point ou la virgule sert de séparateur) et avance le curseur.
        bool LireNombre(const char *&s, float32 &out) {
                while (EstEspace(*s)) ++s;
                bool negatif = false;
                if (*s == '-') { negatif = true; ++s; }
                else if (*s == '+') ++s;
                bool chiffre = false;
                float32 v = 0.f;
                while (*s >= '0' && *s <= '9') { v = v * 10.f + (float32)(*s - '0'); ++s; chiffre = true; }
                if (*s == '.' || *s == ',') {
                        ++s;
                        float32 echelle = 0.1f;
                        while (*s >= '0' && *s <= '9') {
                                v += (float32)(*s - '0') * echelle;
                                echelle *= 0.1f;
                                ++s;
                                chiffre = true;
                        }
                }
                while (EstEspace(*s)) ++s;
                if (!chiffre) return false;
                out = negatif ? -v : v;
                return true;
        }

        // Une ligne : nom;type;x;y;z;largeur;hauteur;profondeur   (type = guichet ou banc).
        bool LireLigne(const char *&s, Objet &o) {
                int32 n = 0;
                while (*s != ';' && *s != '\n' && *s != '\0') { if (n < 31) o.nom[n++] = *s; ++s; }
                o.nom[n] = '\0';
                if (*s != ';') return false;
                ++s;
                char type[16];
                int32 t = 0;
                while (*s != ';' && *s != '\n' && *s != '\0') { if (t < 15) type[t++] = *s; ++s; }
                type[t] = '\0';
                if (*s != ';') return false;
                ++s;
                o.guichet = (type[0] == 'g');
                float32 v[6];
                for (int32 i = 0; i < 6; ++i) {
                        if (!LireNombre(s, v[i])) return false;
                        if (i < 5) {
                                if (*s != ';') return false;
                                ++s;
                        }
                }
                o.centre = { v[0], v[1], v[2] };
                o.taille = { v[3], v[4], v[5] };
                return true;
        }

        int32 LireFichier(const char *contenu, Objet *objets, int32 max) {
                int32 nb = 0;
                const char *s = contenu;
                while (*s != '\0' && nb < max) {
                        while (EstEspace(*s) || *s == '\n') ++s;
                        if (*s == '\0') break;
                        if (*s == '#') {
                                while (*s != '\n' && *s != '\0') ++s;
                                continue;
                        }
                        Objet o;
                        o.guichet = false;
                        o.nom[0] = '\0';
                        o.centre = { 0.f, 0.f, 0.f };
                        o.taille = { 1.f, 1.f, 1.f };
                        if (LireLigne(s, o))
                                objets[nb++] = o;
                        else
                                logger.Infof("[MonProjetVR] ligne d'objet ignoree (format incorrect)\n");
                        while (*s != '\n' && *s != '\0') ++s;
                }
                return nb;
        }

        // Cherche le fichier d'objets à plusieurs endroits (selon d'où le programme est lancé).
        int32 ChargerObjets(const NkEntryState &state, Objet *objets, int32 max) {
                const char *candidats[10];
                int32 nc = 0;
                for (usize i = 0; i + 1 < state.args.Size() && nc < 2; ++i) {
                        if (state.args[i] == "--objets") candidats[nc++] = state.args[i + 1].CStr();
                }
                candidats[nc++] = "src/interaction/objets.txt";
                candidats[nc++] = "objets.txt";
                candidats[nc++] = "../src/interaction/objets.txt";
                candidats[nc++] = "../../src/interaction/objets.txt";
                candidats[nc++] = "../../../src/interaction/objets.txt";
                candidats[nc++] = "../../../../src/interaction/objets.txt";
                candidats[nc++] = "../../../../../src/interaction/objets.txt";

                for (int32 c = 0; c < nc; ++c) {
                        if (!NkFile::Exists(candidats[c])) continue;
                        NkFile fichier(candidats[c]);
                        NkString contenu = fichier.ReadAll();
                        const int32 nb = LireFichier(contenu.CStr(), objets, max);
                        if (nb > 0) {
                                logger.Infof("[MonProjetVR] %d objets lus depuis le fichier : %s\n", (int)nb, candidats[c]);
                                return nb;
                        }
                }
                logger.Infof("[MonProjetVR] fichier d'objets introuvable : objets d'essai utilises\n");
                return ObjetsParDefaut(objets);
        }

        // ---------------------------------------------------------------------
        // Géométrie et dessin (base : exemple du kit, avec le décalage de téléportation).
        // ---------------------------------------------------------------------

        // Un point du monde dans le repère de l'œil. Convention OpenXR : l'œil regarde vers -Z, Y vers le haut.
        // `deca` est le décalage de téléportation : la personne a été déplacée de `deca` dans la pièce.
        NkVec3f VersOeil(const nkxr::NkXrView &vue, const NkVec3f &deca, const NkVec3f &monde) {
                const NkVec3f oeil = { vue.position.x + deca.x, vue.position.y + deca.y, vue.position.z + deca.z };
                return vue.orientation.Conjugate() * (monde - oeil);
        }

        // Projette un point du repère de l'œil (devant lui : z <= -kProche) dans le panneau de cet œil.
        NkVec2f Projeter(const nkxr::NkXrView &vue, const Panneau &p, const NkVec3f &local) {
                const float32 tx = local.x / -local.z;
                const float32 ty = local.y / -local.z;
                const float32 gauche = math::NkTan(vue.fov.angleLeft), droite = math::NkTan(vue.fov.angleRight);
                const float32 haut = math::NkTan(vue.fov.angleUp), bas = math::NkTan(vue.fov.angleDown);
                const float32 u = (tx - gauche) / (droite - gauche);
                const float32 v = (haut - ty) / (haut - bas);
                return { p.x + u * p.l, p.y + v * p.h };
        }

        // Garde la partie d'un segment d'écran qui tombe dans le panneau (Liang-Barsky).
        bool CouperAuPanneau(const Panneau &p, NkVec2f &a, NkVec2f &b) {
                const float32 dx = b.x - a.x, dy = b.y - a.y;
                const float32 pk[4] = { -dx, dx, -dy, dy };
                const float32 qk[4] = { a.x - p.x, p.x + p.l - a.x, a.y - p.y, p.y + p.h - a.y };
                float32 t0 = 0.f, t1 = 1.f;
                for (int32 i = 0; i < 4; ++i) {
                        if (pk[i] == 0.f) {
                                if (qk[i] < 0.f) return false;
                                continue;
                        }
                        const float32 t = qk[i] / pk[i];
                        if (pk[i] < 0.f) { if (t > t1) return false; if (t > t0) t0 = t; }
                        else { if (t < t0) return false; if (t < t1) t1 = t; }
                }
                const NkVec2f debut = { a.x + dx * t0, a.y + dy * t0 };
                b = { a.x + dx * t1, a.y + dy * t1 };
                a = debut;
                return true;
        }

        // Un segment du monde : la partie derrière le plan proche est coupée, puis le segment est tracé.
        void Segment(NkRender2D *r2d, const nkxr::NkXrView &vue, const NkVec3f &deca, const Panneau &p,
                                 const NkVec3f &a, const NkVec3f &b, const NkVec4f &couleur) {
                NkVec3f la = VersOeil(vue, deca, a), lb = VersOeil(vue, deca, b);
                const bool aDevant = la.z <= -kProche, bDevant = lb.z <= -kProche;
                if (!aDevant && !bDevant) return;
                if (!aDevant || !bDevant) {
                        const float32 t = (-kProche - la.z) / (lb.z - la.z);
                        const NkVec3f coupe = { la.x + (lb.x - la.x) * t, la.y + (lb.y - la.y) * t, -kProche };
                        if (!aDevant) la = coupe; else lb = coupe;
                }
                NkVec2f ea = Projeter(vue, p, la), eb = Projeter(vue, p, lb);
                if (CouperAuPanneau(p, ea, eb)) r2d->DrawLine(ea, eb, couleur, 2.f);
        }

        // Une boîte (un guichet, un banc) : ses douze arêtes.
        void DessinerBoite(NkRender2D *r2d, const nkxr::NkXrView &vue, const NkVec3f &deca, const Panneau &p,
                                           const Objet &o, const NkVec4f &couleur) {
                const float32 x0 = o.centre.x - o.taille.x * 0.5f, x1 = o.centre.x + o.taille.x * 0.5f;
                const float32 y0 = o.centre.y, y1 = o.centre.y + o.taille.y;
                const float32 z0 = o.centre.z - o.taille.z * 0.5f, z1 = o.centre.z + o.taille.z * 0.5f;
                const NkVec3f c[8] = { { x0, y0, z0 }, { x1, y0, z0 }, { x1, y1, z0 }, { x0, y1, z0 },
                                                           { x0, y0, z1 }, { x1, y0, z1 }, { x1, y1, z1 }, { x0, y1, z1 } };
                const int32 aretes[12][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 4, 5 }, { 5, 6 },
                                                                          { 6, 7 }, { 7, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
                for (int32 a = 0; a < 12; ++a) Segment(r2d, vue, deca, p, c[aretes[a][0]], c[aretes[a][1]], couleur);
        }

        // Ce que voit un œil : la grille au sol, les objets, et une petite croix au centre pour viser.
        void DessinerOeil(NkRender2D *r2d, const nkxr::NkXrView &vue, const NkVec3f &deca, const Panneau &p,
                                          const Objet *objets, int32 nb, int32 cible, int32 tenu) {
                r2d->FillRect({ p.x, p.y, p.l, p.h }, { 0.06f, 0.07f, 0.10f, 1.f });
                const NkVec4f grille = { 0.30f, 0.32f, 0.38f, 1.f };
                for (int32 i = -6; i <= 6; ++i) {
                        const float32 k = (float32)i;
                        Segment(r2d, vue, deca, p, { k, 0.f, -12.f }, { k, 0.f, 2.f }, grille);
                }
                for (int32 j = -12; j <= 2; ++j) {
                        const float32 k = (float32)j;
                        Segment(r2d, vue, deca, p, { -6.f, 0.f, k }, { 6.f, 0.f, k }, grille);
                }
                for (int32 i = 0; i < nb; ++i) {
                        NkVec4f couleur = objets[i].guichet ? NkVec4f{ 0.95f, 0.60f, 0.20f, 1.f }
                                                                                                : NkVec4f{ 0.80f, 0.70f, 0.40f, 1.f };
                        if (i == cible) couleur = { 1.f, 1.f, 1.f, 1.f };
                        if (i == tenu) couleur = { 1.f, 0.30f, 0.30f, 1.f };
                        DessinerBoite(r2d, vue, deca, p, objets[i], couleur);
                }
                const float32 cx = p.x + p.l * 0.5f, cy = p.y + p.h * 0.5f;
                const NkVec4f blanc = { 1.f, 1.f, 1.f, 1.f };
                r2d->DrawLine({ cx - 8.f, cy }, { cx + 8.f, cy }, blanc, 1.f);
                r2d->DrawLine({ cx, cy - 8.f }, { cx, cy + 8.f }, blanc, 1.f);
                r2d->DrawRect({ p.x, p.y, p.l, p.h }, { 0.5f, 0.5f, 0.55f, 1.f }, 1.f);
        }

        // L'objet visé : celui dont le centre est le plus proche de l'axe du regard (dans un cône d'environ
        // 35 degrés), entre 0,3 m et 8 m. Rend -1 si aucun. `distance` reçoit sa distance le long du regard.
        int32 ObjetVise(const nkxr::NkXrView &vue, const NkVec3f &deca, const Objet *objets, int32 nb,
                                        float32 &distance) {
                int32 meilleur = -1;
                float32 meilleurScore = 0.5f;
                for (int32 i = 0; i < nb; ++i) {
                        const NkVec3f c = { objets[i].centre.x, objets[i].centre.y + objets[i].taille.y * 0.5f,
                                                                objets[i].centre.z };
                        const NkVec3f l = VersOeil(vue, deca, c);
                        if (l.z > -0.3f || l.z < -8.f) continue;
                        const float32 score = (l.x * l.x + l.y * l.y) / (l.z * l.z);
                        if (score < meilleurScore) {
                                meilleurScore = score;
                                meilleur = i;
                                distance = -l.z;
                        }
                }
                return meilleur;
        }

        uint64 LireImages(const NkEntryState &state) {
                for (usize i = 0; i + 1 < state.args.Size(); ++i) {
                        uint64 n = 0;
                        if (state.args[i] == "--images" && state.args[i + 1].ToUInt64(n)) return n;
                }
                return 0;
        }

} // namespace

int nkmain(const NkEntryState &state) {
        const uint64 imagesMax = LireImages(state);

        NkWindowConfig cfg;
        cfg.title = "MonProjetVR (NKXR + NKRenderer)";
        cfg.width = 960;
        cfg.height = 480;
        cfg.centered = true;
        cfg.vsync = true;
        NkWindow fenetre(cfg);
        if (!fenetre.IsValid()) {
                logger.Errorf("[MonProjetVR] la fenetre n'a pas pu s'ouvrir\n");
                return 1;
        }

        // La session XR : le simulateur par défaut ; NK_XR_BACKEND=openxr pour un casque.
        nkxr::NkXrSessionDesc xd;
        xd.window = &fenetre;
        nkxr::NkXrApplyEnvOverrides(xd);
        nkxr::NkXrSession *session = nkxr::NkXrSession::Create(xd);
        if (session == nullptr) {
                logger.Errorf("[MonProjetVR] la session XR a ete refusee\n");
                return 2;
        }

        NkDeviceInitInfo devInit{};
        devInit.surface = fenetre.GetSurfaceDesc();
        devInit.width = fenetre.GetSize().x;
        devInit.height = fenetre.GetSize().y;
        NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
        if (device == nullptr) {
                logger.Errorf("[MonProjetVR] aucune API graphique disponible\n");
                nkxr::NkXrSession::Destroy(session);
                return 3;
        }
        NkRenderer *rEcran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
        if (rEcran == nullptr || !rEcran->Initialize()) {
                logger.Errorf("[MonProjetVR] le renderer n'a pas pu s'initialiser\n");
                nkxr::NkXrSession::Destroy(session);
                NkDeviceFactory::Destroy(device);
                return 4;
        }
        logger.Infof("[MonProjetVR] API graphique : %s ; systeme XR : %s\n", NkGraphicsApiName(devInit.api),
                                 session->GetSystemInfo().systemName);

        // Les objets, lus depuis le fichier texte.
        Objet objets[kObjetsMax];
        const int32 nbObjets = ChargerObjets(state, objets, kObjetsMax);

        // Les stations de téléportation : le départ, puis devant chaque guichet (dans l'ordre du fichier).
        NkVec3f stations[kObjetsMax + 1];
        int32 nbStations = 0;
        stations[nbStations++] = { 0.f, 0.f, 0.f };
        for (int32 i = 0; i < nbObjets; ++i) {
                if (objets[i].guichet) stations[nbStations++] = { objets[i].centre.x, 0.f, objets[i].centre.z + 2.f };
        }
        int32 station = 0;
        NkVec3f decalage = stations[0];   // la personne a été déplacée de `decalage` par la téléportation

        int32 tenu = -1;                  // l'objet tenu en main (-1 : aucun)
        float32 distanceTenue = 2.f;
        uint64 derniereTouche = 0;        // anti-rebond : on ignore une touche répétée pendant 12 images
        bool vuesPretes = false;

        const float32 demi = (float32)devInit.width * 0.5f;
        const Panneau panneaux[nkxr::NK_XR_EYE_COUNT] = { { 0.f, 0.f, demi, (float32)devInit.height },
                                                                                                          { demi, 0.f, demi, (float32)devInit.height } };
        nkxr::NkXrView vues[nkxr::NK_XR_EYE_COUNT];
        uint64 image = 0, vuesLocalisees = 0;
        bool tourne = true;
        while (tourne && fenetre.IsOpen()) {
                NkEvent *ev = nullptr;
                while (NkEvents().PollEvent(ev)) {
                        if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;

                        NkKeyPressEvent *touche = ev->As<NkKeyPressEvent>();
                        if (touche != nullptr && image >= derniereTouche + 12) {
                                if (touche->GetKey() == kToucheTeleport) {
                                        station = (station + 1) % nbStations;
                                        decalage = stations[station];
                                        derniereTouche = image;
                                        logger.Infof("[MonProjetVR] teleportation : station %d sur %d\n", (int)(station + 1),
                                                                 (int)nbStations);
                                } else if (touche->GetKey() == kToucheSaisir && vuesPretes) {
                                        derniereTouche = image;
                                        if (tenu >= 0) {
                                                logger.Infof("[MonProjetVR] pose : %s\n", objets[tenu].nom);
                                                tenu = -1;
                                        } else {
                                                float32 d = 2.f;
                                                const int32 vise = ObjetVise(vues[0], decalage, objets, nbObjets, d);
                                                if (vise >= 0) {
                                                        tenu = vise;
                                                        distanceTenue = d < 1.5f ? 1.5f : d;
                                                        logger.Infof("[MonProjetVR] saisi : %s\n", objets[tenu].nom);
                                                }
                                        }
                                }
                        }
                }
                nkxr::NkXrEvent xe;
                while (session->PollEvent(xe)) {
                        if (xe.type == nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED &&
                                xe.state == nkxr::NkXrSessionState::NK_XR_STATE_READY)
                                session->Begin();
                }
                if (!tourne) break;

                bool vuesOk = false;
                nkxr::NkXrFrameState fs;
                const bool xrImage = session->WaitFrame(fs);
                if (xrImage) {
                        session->BeginFrame();
                        const nkxr::NkXrSpace scene(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
                        vuesOk = session->LocateViews(scene, fs.predictedDisplayTime, vues);
                        if (vuesOk) {
                                ++vuesLocalisees;
                                vuesPretes = true;
                        }
                }

                // L'objet tenu suit le regard, posé au sol, à la distance où on l'a saisi.
                if (vuesOk && tenu >= 0) {
                        const NkVec3f avant = vues[0].orientation * NkVec3f{ 0.f, 0.f, -1.f };
                        const float32 tx = (vues[0].position.x + vues[1].position.x) * 0.5f + decalage.x;
                        const float32 tz = (vues[0].position.z + vues[1].position.z) * 0.5f + decalage.z;
                        objets[tenu].centre.x = tx + avant.x * distanceTenue;
                        objets[tenu].centre.z = tz + avant.z * distanceTenue;
                        objets[tenu].centre.y = 0.f;
                }

                int32 cible = -1;
                if (vuesOk && tenu < 0) {
                        float32 d = 0.f;
                        cible = ObjetVise(vues[0], decalage, objets, nbObjets, d);
                }

                if (rEcran->BeginFrame()) {
                        if (auto *r2d = rEcran->GetRender2D()) {
                                for (uint32 oeil = 0; oeil < nkxr::NK_XR_EYE_COUNT; ++oeil) {
                                        if (vuesOk)
                                                DessinerOeil(r2d, vues[oeil], decalage, panneaux[oeil], objets, nbObjets, cible, tenu);
                                        else
                                                r2d->FillRect({ panneaux[oeil].x, panneaux[oeil].y, panneaux[oeil].l, panneaux[oeil].h },
                                                                          { 0.2f, 0.05f, 0.05f, 1.f });
                                }
                        }
                        rEcran->Present(); // Present AVANT EndFrame : Present soumet l'image
                        rEcran->EndFrame();
                }

                if (xrImage) {
                        nkxr::NkXrFrameEndInfo fe;
                        fe.displayTime = fs.predictedDisplayTime;
                        session->EndFrame(fe);
                }

                ++image;
                if (imagesMax != 0 && image >= imagesMax) tourne = false;
        }

        logger.Infof("[MonProjetVR] %llu images, vues localisees : %llu\n", (unsigned long long)image,
                                 (unsigned long long)vuesLocalisees);
        nkxr::NkXrSession::Destroy(session);
        NkRenderer::Destroy(rEcran);
        NkDeviceFactory::Destroy(device);
        return vuesLocalisees > 0 ? 0 : 5;
}
