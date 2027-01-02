// BASE : exemple MonProjetVR du kit R3D 1.1.0 (AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen).
// MODIFICATIONS (Paolo ; rédigées, déclaré dans CREDITS.md) :
//   jalon 2 : cinq objets lus depuis un fichier texte, téléportation entre les guichets, saisie / pose.
//   jalon 3 : - TEMPS D'IMAGE mesuré (total, attente WaitFrame, préparation du dessin) avec NkChrono ;
//             - ÉCART ENTRE LES YEUX réglable au clavier, avec la disparité mesurée en pixels ;
//             - TICKET numéroté tenu en main ; PARCOURS par étapes dont l'ordre est LU dans guichets.txt,
//               avec renvoi vers le bon guichet en cas d'erreur et temps mesuré ÉTAPE PAR ÉTAPE.
//   jalon 4 : - COÛT DE LA STÉRÉO : option --mono (un seul œil dessiné) ; temps de la scène et du panneau
//               mesurés à part ; médiane et 95e centile ; option --charge N pour amplifier le signal ;
//             - OPTIMISATION : option --optim 0|1|2 (0 = code d'origine, conservé pour comparer) ;
//             - PANNEAU : constantes nommées et calcul de la taille angulaire d'une lettre.
//
// Touches : T = station suivante (départ, puis chaque guichet) ; ESPACE = saisir / poser l'objet visé ;
//           E = prendre le ticket (au départ) ou le présenter (à un guichet) ;
//           I / K = écarter / rapprocher les yeux de 5 mm ; M = basculer mode A / mode B.
// Le simulateur : souris = tête ; en mode B, ZQSD ou le stick XR déplace en continu.
//
// Pose : --pose (compare la pose predite et non predite) ; --sans-prediction (utilise la pose non predite).
// Arguments (facultatifs) : --images N ; --mesure (vsync off, 600 images min., NkChrono) ;
//                           --objets CHEMIN ; --guichets CHEMIN ;
//                           --mono ; --charge N (1 à 16) ; --optim 0|1|2 (défaut 1) ;
//                           --mesure-son (niveau gauche/droite de l'appel, sans casque).
// Variables : NK_XR_SIM_POSE="lacet,tangage,x,y,z" fige la tête ; NK_XR_SIM_IPD=<m> ; NK_XR_SIM_HZ ;
//             NK_XR_SIM_LATENCY_MS ; NK_GFX_BACKEND ; NK_GPU.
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
#include "NKTime/NkChrono.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Text/NkTextRenderer.h"

#include "interface/interface.h"

#include "NKXR/NKXR.h"

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "MonProjetVR"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

        // Les touches : si le compilateur refuse un nom, c'est ici (et seulement ici) qu'on le change.
        const float32 kRayonStation = 1.0f;   // mètres autour d'une station (mode B)
        const NkKey kToucheTeleport = NkKey::NK_T;
        const NkKey kToucheSaisir = NkKey::NK_SPACE;
        const NkKey kToucheTicket = NkKey::NK_E;
        const NkKey kToucheEcartPlus = NkKey::NK_I;
        const NkKey kToucheEcartMoins = NkKey::NK_K;

        // La moitié de fenêtre d'un œil, en pixels.
        struct Panneau {
                float32 x, y, l, h;
        };

        // Le plan proche : un point plus près de l'œil que 5 cm n'est pas projeté.
        constexpr float32 kProche = 0.05f;

        // Nombre de lignes envoyées à Render2D : preuve que l'image est la même quel que soit le niveau d'optimisation.
        uint64 gLignes = 0;

        // ---------------------------------------------------------------------
        // Petits outils sur les textes (sans bibliothèque standard).
        // ---------------------------------------------------------------------
        void CopierTexte(char *dest, int32 max, const char *src) {
                int32 i = 0;
                while (src[i] != '\0' && i < max - 1) { dest[i] = src[i]; ++i; }
                dest[i] = '\0';
        }

        void Ajouter(char *dest, int32 max, const char *src) {
                int32 n = 0;
                while (dest[n] != '\0') ++n;
                int32 i = 0;
                while (src[i] != '\0' && n < max - 1) dest[n++] = src[i++];
                dest[n] = '\0';
        }

        bool MemeTexte(const char *a, const char *b) {
                while (*a != '\0' && *a == *b) { ++a; ++b; }
                return *a == *b;
        }

        bool EstEspace(char c) { return c == ' ' || c == '\t' || c == '\r'; }

        // Racine carrée par la méthode de Newton (assez précise pour des distances en mètres).
        float32 Racine(float32 x) {
                if (x <= 0.f) return 0.f;
                float32 r = x > 1.f ? x : 1.f;
                for (int32 i = 0; i < 20; ++i) r = 0.5f * (r + x / r);
                return r;
        }

        // ---------------------------------------------------------------------
        // Mesures de temps : une moyenne, un maximum, un nombre d'échantillons.
        // ---------------------------------------------------------------------
        // Les durées sont rangées dans des casiers de largeur fixe : cela donne la médiane et le 95e centile
        // (au demi-casier près) sans garder toutes les valeurs.
        constexpr int32 kCasiers = 2000;
        struct Mesure {
                float64 somme = 0.0;
                float64 maxi = 0.0;
                float64 largeur = 0.01;      // largeur d'un casier, en ms
                uint64 n = 0;
                uint32 casier[kCasiers];
                explicit Mesure(float64 largeurCasier = 0.01) : largeur(largeurCasier) {
                        for (int32 i = 0; i < kCasiers; ++i) casier[i] = 0;
                }
                void Ajouter(float64 ms) {
                        somme += ms;
                        if (ms > maxi) maxi = ms;
                        ++n;
                        int32 k = (int32)(ms / largeur);
                        if (k < 0) k = 0;
                        if (k >= kCasiers) k = kCasiers - 1;
                        ++casier[k];
                }
                float64 Moyenne() const { return n > 0 ? somme / (float64)n : 0.0; }
                // Le centile p (entre 0 et 1) : le milieu du casier où l'on atteint p * n échantillons.
                float64 Centile(float64 p) const {
                        if (n == 0) return 0.0;
                        const float64 cible = p * (float64)n;
                        float64 cumul = 0.0;
                        for (int32 i = 0; i < kCasiers; ++i) {
                                cumul += (float64)casier[i];
                                if (cumul >= cible) return ((float64)i + 0.5) * largeur;
                        }
                        return maxi;
                }
        };

        void AfficherMesures(const char *titre, const Mesure &image, const Mesure &attente, const Mesure &dessin,
                                                 const Mesure &scene, const Mesure &panneau) {
                const float64 m = image.Moyenne();
                logger.Infof("[MonProjetVR] MESURE %s : %llu images | temps d'image moyen %.3f ms (mediane %.3f, p95 %.3f, max %.3f) "
                                         "= %.1f images/s | attente WaitFrame %.3f ms\n",
                                         titre, (unsigned long long)image.n, (double)m, (double)image.Centile(0.5),
                                         (double)image.Centile(0.95), (double)image.maxi,
                                         (double)(m > 0.0 ? 1000.0 / m : 0.0), (double)attente.Moyenne());
                logger.Infof("[MonProjetVR] MESURE %s : preparation du dessin %.4f ms (mediane %.4f, p95 %.4f, max %.4f) "
                                         "dont scene %.4f ms et panneau %.4f ms\n",
                                         titre, (double)dessin.Moyenne(), (double)dessin.Centile(0.5), (double)dessin.Centile(0.95),
                                         (double)dessin.maxi, (double)scene.Moyenne(), (double)panneau.Moyenne());
        }

        // ---------------------------------------------------------------------
        // Les objets de la pièce.
        // ---------------------------------------------------------------------
        constexpr int32 kObjetsMax = 16;
        constexpr int32 kEtapesMax = 8;

        struct Objet {
                char nom[32];
                bool guichet;     // vrai pour un guichet, faux pour un banc
                NkVec3f centre;   // x, y (hauteur du bas : 0 = posé au sol), z, en mètres
                NkVec3f taille;   // largeur, hauteur, profondeur, en mètres
        };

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

        int32 LireFichierObjets(const char *contenu, Objet *objets, int32 max) {
                return chargerObjetsInterface(contenu, objets, max);
        }

        // L'ordre des guichets : une ligne "numero;nom" par guichet, dans l'ordre du parcours.
        int32 LireOrdre(const char *contenu, char noms[][32], int32 max) {
                int32 nb = 0;
                const char *s = contenu;
                while (*s != '\0' && nb < max) {
                        while (EstEspace(*s) || *s == '\n') ++s;
                        if (*s == '\0') break;
                        if (*s == '#') {
                                while (*s != '\n' && *s != '\0') ++s;
                                continue;
                        }
                        const char *debut = s;
                        const char *pointVirgule = nullptr;
                        while (*s != '\n' && *s != '\0') {
                                if (*s == ';' && pointVirgule == nullptr) pointVirgule = s;
                                ++s;
                        }
                        const char *q = (pointVirgule != nullptr) ? pointVirgule + 1 : debut;
                        while (q < s && EstEspace(*q)) ++q;
                        int32 n = 0;
                        for (; q < s && n < 31; ++q) noms[nb][n++] = *q;
                        while (n > 0 && EstEspace(noms[nb][n - 1])) --n;
                        noms[nb][n] = '\0';
                        if (n > 0) ++nb;
                }
                return nb;
        }

        // Cherche un fichier texte à plusieurs endroits (selon d'où le programme est lancé) et rend son contenu.
        bool LireTexte(const NkEntryState &state, const char *option, const char *nomFichier, NkString &contenu) {
                for (usize i = 0; i + 1 < state.args.Size(); ++i) {
                        if (state.args[i] == option) {
                                const char *c = state.args[i + 1].CStr();
                                if (NkFile::Exists(c)) {
                                        NkFile f(c);
                                        contenu = f.ReadAll();
                                        logger.Infof("[MonProjetVR] fichier lu : %s\n", c);
                                        return true;
                                }
                        }
                }
                const char *prefixes[6] = { "", "../", "../../", "../../../", "../../../../", "../../../../../" };
                char chemin[160];
                for (int32 p = 0; p < 6; ++p) {
                        for (int32 d = 0; d < 2; ++d) {
                                chemin[0] = '\0';
                                Ajouter(chemin, 160, prefixes[p]);
                                if (d == 0) Ajouter(chemin, 160, "src/interaction/");
                                Ajouter(chemin, 160, nomFichier);
                                if (!NkFile::Exists(chemin)) continue;
                                NkFile f(chemin);
                                contenu = f.ReadAll();
                                if (contenu.CStr()[0] == '\0') continue;
                                logger.Infof("[MonProjetVR] fichier lu : %s\n", chemin);
                                return true;
                        }
                }
                return false;
        }

        int32 ChargerObjets(const NkEntryState &state, Objet *objets, int32 max) {
                NkString contenu;
                if (LireTexte(state, "--objets", "objets.txt", contenu)) {
                        const int32 nb = LireFichierObjets(contenu.CStr(), objets, max);
                        if (nb > 0) {
                                logger.Infof("[MonProjetVR] %d objets lus depuis le fichier\n", (int)nb);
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
                if (CouperAuPanneau(p, ea, eb)) {
                        r2d->DrawLine(ea, eb, couleur, 2.f);
                        ++gLignes;
                }
        }

        // ---------------------------------------------------------------------
        // OPTIMISATION (jalon 4). Ce qui ne change pas pendant une image est calculé UNE fois par œil
        // (au lieu de l'être à chaque point projeté), et les 8 coins d'une boîte sont transformés une
        // seule fois (au lieu de 24 fois : 12 arêtes x 2 extrémités).
        // ---------------------------------------------------------------------
        struct OeilPret {
                NkQuatf conj;                        // conjugué de l'orientation de l'oeil
                NkVec3f pos;                         // position de l'oeil dans la piece (position XR + decalage)
                float32 gauche, droite, haut, bas;   // tangentes du champ de vision
                float32 invLargeur, invHauteur;      // 1 / (droite - gauche) et 1 / (haut - bas)
        };

        OeilPret PreparerOeil(const nkxr::NkXrView &vue, const NkVec3f &deca) {
                OeilPret o;
                o.conj = vue.orientation.Conjugate();
                o.pos = { vue.position.x + deca.x, vue.position.y + deca.y, vue.position.z + deca.z };
                o.gauche = math::NkTan(vue.fov.angleLeft);
                o.droite = math::NkTan(vue.fov.angleRight);
                o.haut = math::NkTan(vue.fov.angleUp);
                o.bas = math::NkTan(vue.fov.angleDown);
                o.invLargeur = 1.f / (o.droite - o.gauche);
                o.invHauteur = 1.f / (o.haut - o.bas);
                return o;
        }

        NkVec3f VersOeilP(const OeilPret &o, const NkVec3f &monde) {
                return o.conj * (monde - o.pos);
        }

        NkVec2f ProjeterP(const OeilPret &o, const Panneau &p, const NkVec3f &local) {
                const float32 tx = local.x / -local.z;
                const float32 ty = local.y / -local.z;
                return { p.x + (tx - o.gauche) * o.invLargeur * p.l, p.y + (o.haut - ty) * o.invHauteur * p.h };
        }

        // Un segment dont les extrémités sont DÉJÀ dans le repère de l'œil.
        void SegmentLocal(NkRender2D *r2d, const OeilPret &o, const Panneau &p, NkVec3f la, NkVec3f lb,
                                          const NkVec4f &couleur) {
                const bool aDevant = la.z <= -kProche, bDevant = lb.z <= -kProche;
                if (!aDevant && !bDevant) return;
                if (!aDevant || !bDevant) {
                        const float32 t = (-kProche - la.z) / (lb.z - la.z);
                        const NkVec3f coupe = { la.x + (lb.x - la.x) * t, la.y + (lb.y - la.y) * t, -kProche };
                        if (!aDevant) la = coupe; else lb = coupe;
                }
                NkVec2f ea = ProjeterP(o, p, la), eb = ProjeterP(o, p, lb);
                if (CouperAuPanneau(p, ea, eb)) {
                        r2d->DrawLine(ea, eb, couleur, 2.f);
                        ++gLignes;
                }
        }

        // Une boîte avec ses 8 coins transformés une fois. Si `elaguer` : une boîte entièrement derrière l'oeil,
        // ou entièrement du même côté hors du champ de vision, ne produirait aucune ligne : on ne la dessine pas.
        void DessinerBoiteRapide(NkRender2D *r2d, const OeilPret &o, const Panneau &p, const Objet &ob,
                                                         const NkVec4f &couleur, bool elaguer) {
                const float32 x0 = ob.centre.x - ob.taille.x * 0.5f, x1 = ob.centre.x + ob.taille.x * 0.5f;
                const float32 y0 = ob.centre.y, y1 = ob.centre.y + ob.taille.y;
                const float32 z0 = ob.centre.z - ob.taille.z * 0.5f, z1 = ob.centre.z + ob.taille.z * 0.5f;
                const NkVec3f m[8] = { { x0, y0, z0 }, { x1, y0, z0 }, { x1, y1, z0 }, { x0, y1, z0 },
                                                           { x0, y0, z1 }, { x1, y0, z1 }, { x1, y1, z1 }, { x0, y1, z1 } };
                NkVec3f c[8];
                for (int32 i = 0; i < 8; ++i) c[i] = VersOeilP(o, m[i]);
                if (elaguer) {
                        bool toutDerriere = true, tousDevant = true;
                        for (int32 i = 0; i < 8; ++i) {
                                if (c[i].z <= -kProche) toutDerriere = false;
                                else tousDevant = false;
                        }
                        if (toutDerriere) return;
                        if (tousDevant) {
                                bool aGauche = true, aDroite = true, enHaut = true, enBas = true;
                                for (int32 i = 0; i < 8; ++i) {
                                        const float32 tx = c[i].x / -c[i].z;
                                        const float32 ty = c[i].y / -c[i].z;
                                        if (tx >= o.gauche) aGauche = false;
                                        if (tx <= o.droite) aDroite = false;
                                        if (ty <= o.haut) enHaut = false;
                                        if (ty >= o.bas) enBas = false;
                                }
                                if (aGauche || aDroite || enHaut || enBas) return;
                        }
                }
                const int32 aretes[12][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, { 4, 5 }, { 5, 6 },
                                                                          { 6, 7 }, { 7, 4 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
                for (int32 a = 0; a < 12; ++a) SegmentLocal(r2d, o, p, c[aretes[a][0]], c[aretes[a][1]], couleur);
        }

        // Une boîte (un guichet, un banc, le ticket) : ses douze arêtes (code d'origine, niveau 0).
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

        // Ce que voit un œil : la grille au sol, les objets, le ticket tenu en main, l'avancement du parcours
        // (un carré par étape : plein = fait) et une petite croix au centre pour viser.
        void DessinerOeil(NkRender2D *r2d, const nkxr::NkXrView &vue, const NkVec3f &deca, const Panneau &p,
                                          const Objet *objets, int32 nb, int32 cible, int32 tenu,
                                          const Objet *ticket, int32 etape, int32 nbEtapes, int32 niveau) {
                r2d->FillRect({ p.x, p.y, p.l, p.h }, { 0.06f, 0.07f, 0.10f, 1.f });
                const bool rapide = (niveau >= 1);
                OeilPret oeilPret;
                if (rapide) oeilPret = PreparerOeil(vue, deca);
                const NkVec4f grille = { 0.30f, 0.32f, 0.38f, 1.f };
                for (int32 i = -6; i <= 6; ++i) {
                        const float32 k = (float32)i;
                        if (rapide)
                                SegmentLocal(r2d, oeilPret, p, VersOeilP(oeilPret, { k, 0.f, -12.f }),
                                                         VersOeilP(oeilPret, { k, 0.f, 2.f }), grille);
                        else
                                Segment(r2d, vue, deca, p, { k, 0.f, -12.f }, { k, 0.f, 2.f }, grille);
                }
                for (int32 j = -12; j <= 2; ++j) {
                        const float32 k = (float32)j;
                        if (rapide)
                                SegmentLocal(r2d, oeilPret, p, VersOeilP(oeilPret, { -6.f, 0.f, k }),
                                                         VersOeilP(oeilPret, { 6.f, 0.f, k }), grille);
                        else
                                Segment(r2d, vue, deca, p, { -6.f, 0.f, k }, { 6.f, 0.f, k }, grille);
                }
                for (int32 i = 0; i < nb; ++i) {
                        NkVec4f couleur = objets[i].guichet ? NkVec4f{ 0.95f, 0.60f, 0.20f, 1.f }
                                                                                                : NkVec4f{ 0.80f, 0.70f, 0.40f, 1.f };
                        if (i == cible) couleur = { 1.f, 1.f, 1.f, 1.f };
                        if (i == tenu) couleur = { 1.f, 0.30f, 0.30f, 1.f };
                        if (rapide)
                                DessinerBoiteRapide(r2d, oeilPret, p, objets[i], couleur, niveau >= 2);
                        else
                                DessinerBoite(r2d, vue, deca, p, objets[i], couleur);
                }
                if (ticket != nullptr) {
                        if (rapide)
                                DessinerBoiteRapide(r2d, oeilPret, p, *ticket, { 1.f, 0.95f, 0.30f, 1.f }, niveau >= 2);
                        else
                                DessinerBoite(r2d, vue, deca, p, *ticket, { 1.f, 0.95f, 0.30f, 1.f });
                }

                // L'avancement du parcours : un carré par étape, plein quand l'étape est faite.
                for (int32 k = 0; k < nbEtapes; ++k) {
                        const float32 x = p.x + 14.f + (float32)k * 26.f, y = p.y + 14.f;
                        if (k < etape)
                                r2d->FillRect({ x, y, 20.f, 20.f }, { 0.30f, 0.85f, 0.45f, 1.f });
                        else
                                r2d->DrawRect({ x, y, 20.f, 20.f }, { 0.60f, 0.62f, 0.68f, 1.f }, 2.f);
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

        // ---------------------------------------------------------------------
        // L'écart entre les yeux : on écarte ou on rapproche les deux yeux autour de leur milieu.
        // ---------------------------------------------------------------------
        float32 EcartYeux(const nkxr::NkXrView *vues) {
                const float32 dx = vues[1].position.x - vues[0].position.x;
                const float32 dy = vues[1].position.y - vues[0].position.y;
                const float32 dz = vues[1].position.z - vues[0].position.z;
                return Racine(dx * dx + dy * dy + dz * dz);
        }

        void AppliquerEcart(nkxr::NkXrView *vues, float32 ecartVoulu) {
                const float32 courant = EcartYeux(vues);
                if (courant < 1.0e-5f) return;
                const float32 k = ecartVoulu / courant;
                const float32 dx = vues[1].position.x - vues[0].position.x;
                const float32 dy = vues[1].position.y - vues[0].position.y;
                const float32 dz = vues[1].position.z - vues[0].position.z;
                const float32 mx = (vues[0].position.x + vues[1].position.x) * 0.5f;
                const float32 my = (vues[0].position.y + vues[1].position.y) * 0.5f;
                const float32 mz = (vues[0].position.z + vues[1].position.z) * 0.5f;
                vues[0].position = { mx - dx * 0.5f * k, my - dy * 0.5f * k, mz - dz * 0.5f * k };
                vues[1].position = { mx + dx * 0.5f * k, my + dy * 0.5f * k, mz + dz * 0.5f * k };
        }

        // La disparité : décalage horizontal, en pixels, du centre du premier objet visible entre l'œil
        // gauche et l'œil droit (chaque œil dans son panneau).
        bool Disparite(const nkxr::NkXrView *vues, const NkVec3f &deca, const Panneau *panneaux,
                                   const Objet *objets, int32 nb, const char *&nom, float32 &pixels) {
                for (int32 i = 0; i < nb; ++i) {
                        const NkVec3f c = { objets[i].centre.x, objets[i].centre.y + objets[i].taille.y * 0.5f,
                                                                objets[i].centre.z };
                        const NkVec3f l0 = VersOeil(vues[0], deca, c), l1 = VersOeil(vues[1], deca, c);
                        if (l0.z > -kProche || l1.z > -kProche) continue;
                        const NkVec2f a = Projeter(vues[0], panneaux[0], l0);
                        const NkVec2f b = Projeter(vues[1], panneaux[1], l1);
                        nom = objets[i].nom;
                        pixels = (a.x - panneaux[0].x) - (b.x - panneaux[1].x);
                        return true;
                }
                return false;
        }

        // ---------------------------------------------------------------------
        // Le panneau : fixe dans l'espace, au-dessus du guichet de la station. Ses coins sont projetes
        // dans chaque oeil, donc il a sa propre disparite. Position et taille PROVISOIRES.
        // ---------------------------------------------------------------------
        void AjouterNombre(char *dest, int32 max, int32 n) {
                char chiffres[12];
                int32 i = 11;
                chiffres[i] = '\0';
                do { chiffres[--i] = (char)('0' + n % 10); n /= 10; } while (n > 0 && i > 0);
                Ajouter(dest, max, chiffres + i);
        }

        // Les dimensions du panneau (en metres) et sa distance a la personne debout a la station : fixees ici,
        // utilisees pour le dessin ET pour le calcul de la taille angulaire des lettres.
        constexpr float32 kPanneauDemiLargeur = 1.0f;
        constexpr float32 kPanneauBas = 1.65f;
        constexpr float32 kPanneauHaut = 2.35f;
        constexpr float32 kPanneauDistance = 2.0f;

        // Arc tangente (radians) sans bibliotheque standard : reduction par deux demi-angles puis serie.
        float32 ArcTan(float32 x) {
                const bool negatif = x < 0.f;
                if (negatif) x = -x;
                const bool inverse = x > 1.f;
                if (inverse) x = 1.f / x;
                x = x / (1.f + Racine(1.f + x * x));
                x = x / (1.f + Racine(1.f + x * x));
                const float32 x2 = x * x;
                float32 r = 4.f * x * (1.f - x2 / 3.f + x2 * x2 / 5.f - x2 * x2 * x2 / 7.f);
                if (inverse) r = 1.5707963f - r;
                return negatif ? -r : r;
        }

        void DessinerPanneau(NkRender2D *r2d, NkTextRenderer *texte, NkFontHandle police, const nkxr::NkXrView &vue,
                                             const NkVec3f &deca, const Panneau &p, const char *const *lignes) {
                const NkVec3f hautGauche = { deca.x - kPanneauDemiLargeur, kPanneauHaut, deca.z - kPanneauDistance };
                const NkVec3f basDroit = { deca.x + kPanneauDemiLargeur, kPanneauBas, deca.z - kPanneauDistance };
                const NkVec3f a = VersOeil(vue, deca, hautGauche), b = VersOeil(vue, deca, basDroit);
                if (a.z > -kProche || b.z > -kProche) return;
                const NkVec2f pa = Projeter(vue, p, a), pb = Projeter(vue, p, b);
                const float32 l = pb.x - pa.x, h = pb.y - pa.y;
                // Hors de la moitie de cet oeil : on ne dessine pas (pour ne pas deborder sur l'autre).
                if (l <= 0.f || h <= 0.f || pa.x < p.x || pb.x > p.x + p.l || pa.y < p.y || pb.y > p.y + p.h) return;
                r2d->FillRect({ pa.x, pa.y, l, h }, { 0.02f, 0.02f, 0.04f, 1.f });
                r2d->DrawRect({ pa.x, pa.y, l, h }, { 1.f, 1.f, 1.f, 1.f }, 2.f);
                for (int32 i = 0; i < 3; ++i) {
                        float32 taille = h / 4.f;
                        const float32 largeur = texte->CalcTextWidth(lignes[i], police, taille);
                        if (largeur > l * 0.92f) taille *= l * 0.92f / largeur;
                        texte->DrawText({ pa.x + l * 0.04f, pa.y + h * (0.28f + 0.30f * (float32)i) }, lignes[i], police, taille);
                }
        }

        // La taille du panneau et d'une lettre, vue depuis la station : angle = 2 x arctan(taille / (2 x distance)).
        // La taille du texte est le quart de la hauteur du panneau (voir DessinerPanneau) ; la hauteur d'une majuscule
        // est estimee a 0,7 de cette taille (HYPOTHESE typographique : a verifier sur une capture d'ecran).
        void DecrirePanneau(float32 pxParDegre) {
                const float32 radEnDeg = 57.29578f;
                const float32 largeur = 2.f * kPanneauDemiLargeur;
                const float32 hauteur = kPanneauHaut - kPanneauBas;
                const float32 distance = kPanneauDistance;
                const float32 angleLargeur = 2.f * ArcTan(largeur * 0.5f / distance) * radEnDeg;
                const float32 angleHauteur = 2.f * ArcTan(hauteur * 0.5f / distance) * radEnDeg;
                const float32 lettre = 0.7f * (hauteur / 4.f);
                const float32 angleLettre = 2.f * ArcTan(lettre * 0.5f / distance) * radEnDeg;
                logger.Infof("[MonProjetVR] panneau : %.2f m x %.2f m a %.2f m = %.1f x %.1f deg ; lettre estimee %.3f m = %.2f deg = %.1f px\n",
                                         (double)largeur, (double)hauteur, (double)distance, (double)angleLargeur, (double)angleHauteur,
                                         (double)lettre, (double)angleLettre, (double)(angleLettre * pxParDegre));
        }

        uint64 LireImages(const NkEntryState &state) {
                for (usize i = 0; i + 1 < state.args.Size(); ++i) {
                        uint64 n = 0;
                        if (state.args[i] == "--images" && state.args[i + 1].ToUInt64(n)) return n;
                }
                return 0;
        }

        uint64 LireOption(const NkEntryState &state, const char *nom, uint64 defaut) {
                for (usize i = 0; i + 1 < state.args.Size(); ++i) {
                        uint64 n = 0;
                        if (state.args[i] == nom && state.args[i + 1].ToUInt64(n)) return n;
                }
                return defaut;
        }

        bool OptionPresente(const NkEntryState &state, const char *nom) {
                for (usize i = 0; i < state.args.Size(); ++i) {
                        if (state.args[i] == nom) return true;
                }
                return false;
        }

        // Ecart entre deux orientations (quaternions unitaires), en degres : la rotation relative d = b * conjugue(a)
        // a pour partie vectorielle sin(angle / 2) ; pour un petit angle, angle = 2 * sin(angle / 2).
        float32 EcartAngleDegres(const NkQuatf &a, const NkQuatf &b) {
                const NkQuatf d = b * a.Conjugate();
                return 2.f * Racine(d.x * d.x + d.y * d.y + d.z * d.z) * 57.29578f;
        }

        bool EstModeMesure(const NkEntryState &state) {
                for (usize i = 0; i < state.args.Size(); ++i) {
                        if (state.args[i] == "--mesure") return true;
                }
                return false;
        }

        bool AOption(const NkEntryState &state, const char *nom) {
                for (usize i = 0; i < state.args.Size(); ++i) {
                        if (state.args[i] == nom) return true;
                }
                return false;
        }

} // namespace

int nkmain(const NkEntryState &state) {
        if (AOption(state, "--mesure-son")) {
                MesurerSonGaucheDroite();
                return 0;
        }
        const bool modeMesure = EstModeMesure(state);
        const bool sansPrediction = OptionPresente(state, "--sans-prediction");
        const bool mesurePose = sansPrediction || OptionPresente(state, "--pose");
        const bool modeMono = OptionPresente(state, "--mono");
        int32 niveauOptim = (int32)LireOption(state, "--optim", 1);
        if (niveauOptim > 2) niveauOptim = 2;
        int32 charge = (int32)LireOption(state, "--charge", 1);
        if (charge < 1) charge = 1;
        if (charge > 16) charge = 16;
        const uint32 nbOeilsDessines = modeMono ? 1u : (uint32)nkxr::NK_XR_EYE_COUNT;
        uint64 imagesMax = LireImages(state);
        if (modeMesure && imagesMax < 600) imagesMax = 600;

        NkWindowConfig cfg;
        cfg.title = "MonProjetVR (NKXR + NKRenderer)";
        cfg.width = 960;
        cfg.height = 480;
        cfg.centered = true;
        cfg.vsync = !modeMesure;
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

        nkxr::NkXrActionSet actions;
        const nkxr::NkXrActionHandle actionDeplacement = actions.CreateAction(
                { "deplacement", nkxr::NkXrActionType::NK_XR_ACTION_VEC2, nkxr::NkXrActionUsage::NK_XR_USAGE_MOVE });
        const bool actionsAttachees = session->AttachActionSet(actions);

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
        if (modeMesure) {
                logger.Infof("[MonProjetVR] MODE MESURE : vsync desactivee, %llu images, NkChrono actif\n",
                                 (unsigned long long)imagesMax);
        }
        if (modeMono) {
                logger.Infof("[MonProjetVR] MODE MONO : un seul oeil rendu (comparaison cout stereo)\n");
        }

        logger.Infof("[MonProjetVR] CONFIG : %s, charge %d, optimisation niveau %d\n",
                                 modeMono ? "mono (un oeil)" : "stereo (deux yeux)", (int)charge, (int)niveauOptim);

        // Les objets, lus depuis le fichier texte.
        Objet objets[kObjetsMax];
        const int32 nbObjets = ChargerObjets(state, objets, kObjetsMax);

        // Les stations de téléportation : le départ, puis devant chaque guichet (dans l'ordre du fichier d'objets).
        NkVec3f stations[kObjetsMax + 1];
        int32 stationDeObjet[kObjetsMax];
        int32 nbStations = 0;
        stations[nbStations++] = { 0.f, 0.f, 0.f };
        for (int32 i = 0; i < nbObjets; ++i) {
                stationDeObjet[i] = -1;
                if (objets[i].guichet) {
                        stationDeObjet[i] = nbStations;
                        stations[nbStations++] = { objets[i].centre.x, 0.f, objets[i].centre.z + 2.f };
                }
        }
        int32 station = 0;
        NkVec3f decalage = stations[0];   // la personne a été déplacée de `decalage` par la téléportation
        PositionnerEcoute({ decalage.x, decalage.y, decalage.z });

        // L'ordre du parcours : LU dans guichets.txt (une ligne "numero;nom" par guichet).
        char noms[kEtapesMax][32];
        int32 stationAttendue[kEtapesMax];
        int32 nbEtapes = 0;
        {
                NkString contenuOrdre;
                if (LireTexte(state, "--guichets", "guichets.txt", contenuOrdre))
                        nbEtapes = LireOrdre(contenuOrdre.CStr(), noms, kEtapesMax);
        }
        if (nbEtapes > 0) {
                for (int32 k = 0; k < nbEtapes; ++k) {
                        stationAttendue[k] = -1;
                        char complet[64];
                        complet[0] = '\0';
                        Ajouter(complet, 64, "guichet ");
                        Ajouter(complet, 64, noms[k]);
                        for (int32 i = 0; i < nbObjets; ++i) {
                                if (objets[i].guichet && MemeTexte(objets[i].nom, complet)) stationAttendue[k] = stationDeObjet[i];
                        }
                        if (stationAttendue[k] < 0) {
                                logger.Infof("[MonProjetVR] guichet inconnu dans objets.txt : %s (station %d prise a la place)\n",
                                                         noms[k], (int)(k + 1));
                                stationAttendue[k] = (k + 1 < nbStations) ? k + 1 : 1;
                        }
                }
        } else {
                logger.Infof("[MonProjetVR] guichets.txt introuvable : l'ordre des guichets est celui du fichier d'objets\n");
                for (int32 i = 0; i < nbObjets && nbEtapes < kEtapesMax; ++i) {
                        if (!objets[i].guichet) continue;
                        stationAttendue[nbEtapes] = stationDeObjet[i];
                        CopierTexte(noms[nbEtapes], 32, objets[i].nom);
                        ++nbEtapes;
                }
        }
        logger.Infof("[MonProjetVR] parcours : %d etapes. Touches : T station suivante, E ticket, ESPACE saisir/poser, I/K ecart des yeux, M mode A/B\n",
                                 (int)nbEtapes);

        int32 tenu = -1;                  // l'objet tenu en main (-1 : aucun)
        float32 distanceTenue = 2.f;

        // Le parcours : le ticket, l'étape en cours, les erreurs, et les chronomètres.
        int32 ticket = 0, etape = 0, erreurs = 0, prochainNumero = 17;
        NkChrono chronoParcours, chronoEtape;
        Objet objetTicket;
        CopierTexte(objetTicket.nom, 32, "ticket");
        objetTicket.guichet = false;
        objetTicket.centre = { 0.f, 0.f, 0.f };
        objetTicket.taille = { 0.12f, 0.07f, 0.01f };

        // Les mesures de temps d'image.
        constexpr uint64 kEchauffement = 60;   // les premières images (démarrage) ne comptent pas
        NkChrono chronoImage, chronoAttente, chronoDessin, chronoSection;
        Mesure mesureImage(0.01), mesureAttente(0.002), mesureDessin(0.002), mesureScene(0.002), mesurePanneau(0.002);
        NkChrono chronoLocalise;
        Mesure mesureLocalise, ecartAngle, ecartPosition;   // LocateViews (ms) ; ecart pose predite / non predite (deg, mm)

        float32 ecartVoulu = 0.f;         // écart des yeux voulu, en mètres (0 = pas encore connu)
        bool ecartChange = false;

        uint64 derniereTouche = 0;        // anti-rebond : on ignore une touche répétée pendant 12 images
        bool vuesPretes = false;
        bool modeContinu = false;         // A = téléportation par T ; B = déplacement continu

        const float32 demi = (float32)devInit.width * 0.5f;
        const Panneau panneaux[nkxr::NK_XR_EYE_COUNT] = { { 0.f, 0.f, demi, (float32)devInit.height },
                                                                                                          { demi, 0.f, demi, (float32)devInit.height } };
        nkxr::NkXrView vues[nkxr::NK_XR_EYE_COUNT];
        uint64 image = 0, vuesLocalisees = 0;
        NkTextRenderer *texte = rEcran->GetTextRenderer();
        NkFontHandle police;
        if (texte != nullptr) police = texte->GetDefaultFont();
        bool tourne = true;
        while (tourne && fenetre.IsOpen()) {
                // Temps écoulé depuis le début de l'image précédente = temps d'image (attente de l'écran comprise).
                const float64 msImage = chronoImage.Reset().milliseconds;
                if (image >= kEchauffement) mesureImage.Ajouter(msImage);

                NkEvent *ev = nullptr;
                while (NkEvents().PollEvent(ev)) {
                        if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;

                        NkKeyPressEvent *touche = ev->As<NkKeyPressEvent>();
                        if (touche == nullptr || image < derniereTouche + 12) continue;
                        const NkKey cle = touche->GetKey();

                        if (cle == NkKey::NK_M) {
                                derniereTouche = image;
                                modeContinu = !modeContinu;
                                logger.Infof("[MonProjetVR] mode %s : %s\n", modeContinu ? "B" : "A",
                                                 modeContinu ? "deplacement continu au stick / ZQSD"
                                                             : "teleportation par T");
                        } else if (cle == kToucheTeleport) {
                                derniereTouche = image;
                                station = (station + 1) % nbStations;
                                decalage = stations[station];
                                PositionnerEcoute({ decalage.x, decalage.y, decalage.z });
                                logger.Infof("[MonProjetVR] teleportation : station %d sur %d\n", (int)(station + 1), (int)nbStations);
                        } else if (cle == kToucheSaisir && vuesPretes) {
                                derniereTouche = image;
                                if (tenu >= 0) {
                                        logger.Infof("[MonProjetVR] pose : %s\n", objets[tenu].nom);
                                        tenu = -1;
                                } else {
                                        float32 d = 2.f;
                                        const NkVec3f avantSaisie = vues[0].orientation * NkVec3f{ 0.f, 0.f, -1.f };
                                        const Position3 oeilSaisie = {
                                                vues[0].position.x + decalage.x,
                                                vues[0].position.y + decalage.y,
                                                vues[0].position.z + decalage.z
                                        };
                                        const Position3 regardSaisie = { avantSaisie.x, avantSaisie.y, avantSaisie.z };
                                        const int32 vise = saisirObjetInterface(objets, nbObjets, oeilSaisie, regardSaisie, d);
                                        if (vise >= 0) {
                                                tenu = vise;
                                                distanceTenue = d < 1.5f ? 1.5f : d;
                                                logger.Infof("[MonProjetVR] saisi : %s\n", objets[tenu].nom);
                                        }
                                }
                        } else if (cle == kToucheTicket) {
                                derniereTouche = image;
                                if (etape >= nbEtapes) {
                                        ticket = 0;
                                        etape = 0;
                                        erreurs = 0;
                                        logger.Infof("[MonProjetVR] nouveau parcours : retournez au depart (T) et prenez un ticket (E)\n");
                                } else if (ticket == 0) {
                                        if (station == 0) {
                                                ticket = prochainNumero++;
                                                etape = 0;
                                                erreurs = 0;
                                                (void)chronoParcours.Reset();
                                                (void)chronoEtape.Reset();
                                                logger.Infof("[MonProjetVR] ticket pris : numero %d. Prochain guichet : %s\n", (int)ticket, noms[0]);
                                                JouerAppelGuichet(EtapeInterface::Accueil, ticket);
                                        } else {
                                                logger.Infof("[MonProjetVR] prenez d'abord un ticket au depart (T pour y revenir)\n");
                                        }
                                } else if (station == 0) {
                                        logger.Infof("[MonProjetVR] presentez le ticket a un guichet : prochain guichet : %s\n", noms[etape]);
                                } else if (station < 0) {
                                        logger.Infof("[MonProjetVR] approchez-vous d'un guichet pour presenter le ticket\n");
                                } else if (station == stationAttendue[etape]) {
                                        const float64 sec = chronoEtape.Reset().seconds;
                                        logger.Infof("[MonProjetVR] ETAPE %d/%d (%s) terminee en %.2f s (ticket %d)\n", (int)(etape + 1),
                                                                 (int)nbEtapes, noms[etape], (double)sec, (int)ticket);
                                        JouerAppelGuichet(static_cast<EtapeInterface>(etape + 1), ticket);
                                        ++etape;
                                        if (etape >= nbEtapes)
                                                logger.Infof("[MonProjetVR] PARCOURS termine en %.2f s, %d erreur(s). E pour recommencer\n",
                                                                         (double)chronoParcours.Elapsed().seconds, (int)erreurs);
                                        else
                                                logger.Infof("[MonProjetVR] prochain guichet : %s\n", noms[etape]);
                                } else {
                                        ++erreurs;
                                        logger.Infof("[MonProjetVR] ce guichet vous renvoie vers : %s (erreur %d)\n", noms[etape], (int)erreurs);
                                }
                        } else if ((cle == kToucheEcartPlus || cle == kToucheEcartMoins) && ecartVoulu > 0.f) {
                                derniereTouche = image;
                                ecartVoulu += (cle == kToucheEcartPlus) ? 0.005f : -0.005f;
                                if (ecartVoulu > 0.085f) ecartVoulu = 0.085f;
                                if (ecartVoulu < 0.040f) ecartVoulu = 0.040f;
                                ecartChange = true;
                        }
                }
                nkxr::NkXrEvent xe;
                while (session->PollEvent(xe)) {
                        if (xe.type == nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED &&
                                xe.state == nkxr::NkXrSessionState::NK_XR_STATE_READY)
                                session->Begin();
                }
                if (actionsAttachees) (void)session->SyncActions();
                if (modeContinu && vuesPretes && msImage > 0.0) {
                        float32 avance = 0.f, droiteAxe = 0.f;
                        nkxr::NkXrActionStateVec2 etatDeplacement;
                        if (actionsAttachees && session->GetActionStateVec2(actionDeplacement, etatDeplacement) &&
                            etatDeplacement.active) {
                                avance = etatDeplacement.current.y;
                                droiteAxe = etatDeplacement.current.x;
                        }
                        if (NkInput.IsKeyDown(NkKey::NK_Z)) avance += 1.f;
                        if (NkInput.IsKeyDown(NkKey::NK_S)) avance -= 1.f;
                        if (NkInput.IsKeyDown(NkKey::NK_D)) droiteAxe += 1.f;
                        if (NkInput.IsKeyDown(NkKey::NK_Q)) droiteAxe -= 1.f;
                        if (avance != 0.f || droiteAxe != 0.f) {
                                const NkVec3f avant = vues[0].orientation * NkVec3f{ 0.f, 0.f, -1.f };
                                const NkVec3f droite = vues[0].orientation * NkVec3f{ 1.f, 0.f, 0.f };
                                const float32 pas = 1.5f * (float32)(msImage / 1000.0);
                                decalage.x += (avant.x * avance + droite.x * droiteAxe) * pas;
                                decalage.z += (avant.z * avance + droite.z * droiteAxe) * pas;
                                PositionnerEcoute({ decalage.x, decalage.y, decalage.z });
                        }
                        // En mode B, la station atteinte est déduite de la position : sans cela, le
                        // ticket ne peut être présenté qu'après une téléportation (touche T).
                        const float32 px = decalage.x + vues[0].position.x;
                        const float32 pz = decalage.z + vues[0].position.z;
                        int32 proche = -1;
                        for (int32 i = 0; i < nbStations; ++i) {
                                const float32 ex = px - stations[i].x;
                                const float32 ez = pz - stations[i].z;
                                if (ex * ex + ez * ez <= kRayonStation * kRayonStation) proche = i;
                        }
                        if (proche != station) {
                                station = proche;
                                if (station >= 0)
                                        logger.Infof("[MonProjetVR] mode B : arrivee a la station %d sur %d\n", (int)(station + 1), (int)nbStations);
                        }
                }
                if (!tourne) break;

                bool vuesOk = false;
                nkxr::NkXrFrameState fs;
                (void)chronoAttente.Reset();
                const bool xrImage = session->WaitFrame(fs);
                if (image >= kEchauffement) mesureAttente.Ajouter(chronoAttente.Elapsed().milliseconds);
                if (xrImage) {
                        session->BeginFrame();
                        const nkxr::NkXrSpace scene(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
                        // Prediction ACTIVE : la pose est demandee a l'instant d'affichage predit.
                        // INACTIVE (--sans-prediction) : une periode d'affichage plus tot, soit environ "maintenant" (supposition).
                        const nkxr::NkXrTime tempsPredit = fs.predictedDisplayTime;
                        const nkxr::NkXrTime tempsNonPredit = fs.predictedDisplayTime - fs.predictedDisplayPeriod;
                        (void)chronoLocalise.Reset();
                        vuesOk = session->LocateViews(scene, sansPrediction ? tempsNonPredit : tempsPredit, vues);
                        if (image >= kEchauffement) mesureLocalise.Ajouter(chronoLocalise.Elapsed().milliseconds);
                        if (vuesOk && mesurePose && image >= kEchauffement) {
                                nkxr::NkXrView vuesAutre[nkxr::NK_XR_EYE_COUNT];
                                if (session->LocateViews(scene, sansPrediction ? tempsPredit : tempsNonPredit, vuesAutre)) {
                                        ecartAngle.Ajouter((float64)EcartAngleDegres(vues[0].orientation, vuesAutre[0].orientation));
                                        const float32 dx = vues[0].position.x - vuesAutre[0].position.x;
                                        const float32 dy = vues[0].position.y - vuesAutre[0].position.y;
                                        const float32 dz = vues[0].position.z - vuesAutre[0].position.z;
                                        ecartPosition.Ajouter((float64)(Racine(dx * dx + dy * dy + dz * dz) * 1000.f));
                                }
                        }
                        if (vuesOk) {
                                ++vuesLocalisees;
                                vuesPretes = true;
                                if (ecartVoulu <= 0.f) {
                                        ecartVoulu = EcartYeux(vues);
                                        {
                                                const float32 fovH = (vues[0].fov.angleRight - vues[0].fov.angleLeft) * 57.29578f;
                                                const float32 fovV = (vues[0].fov.angleUp - vues[0].fov.angleDown) * 57.29578f;
                                                const float32 pxParDegre = fovH > 0.f ? panneaux[0].l / fovH : 0.f;
                                                logger.Infof("[MonProjetVR] champ de vision d'un oeil : %.1f x %.1f deg ; image d'un oeil %.0f x %.0f px ; %.2f px par degre\n",
                                                                         (double)fovH, (double)fovV, (double)panneaux[0].l, (double)panneaux[0].h,
                                                                         (double)pxParDegre);
                                                DecrirePanneau(pxParDegre);
                                        }
                                        logger.Infof("[MonProjetVR] ecart des yeux du simulateur : %.1f mm (I / K pour le regler)\n",
                                                                 (double)(ecartVoulu * 1000.f));
                                } else {
                                        AppliquerEcart(vues, ecartVoulu);
                                }
                                if (modeMono) {
                                        vues[1] = vues[0];
                                }
                                if (ecartChange) {
                                        ecartChange = false;
                                        const char *nomObjet = "";
                                        float32 px = 0.f;
                                        if (Disparite(vues, decalage, panneaux, objets, nbObjets, nomObjet, px))
                                                logger.Infof("[MonProjetVR] ecart des yeux : %.1f mm ; disparite de '%s' : %.1f px\n",
                                                                         (double)(ecartVoulu * 1000.f), nomObjet, (double)px);
                                        else
                                                logger.Infof("[MonProjetVR] ecart des yeux : %.1f mm\n", (double)(ecartVoulu * 1000.f));
                                }
                        }
                }

                // L'objet tenu suit le regard, posé au sol, à la distance où on l'a saisi.
                if (vuesOk && tenu >= 0) {
                        const NkVec3f avant = vues[0].orientation * NkVec3f{ 0.f, 0.f, -1.f };
                        const Position3 oeilTenue = {
                                (vues[0].position.x + vues[1].position.x) * 0.5f + decalage.x,
                                (vues[0].position.y + vues[1].position.y) * 0.5f + decalage.y,
                                (vues[0].position.z + vues[1].position.z) * 0.5f + decalage.z
                        };
                        const Position3 regardTenue = { avant.x, avant.y, avant.z };
                        deplacerObjetInterface(objets[tenu], oeilTenue, regardTenue, distanceTenue);
                }

                // Le ticket tenu en main : devant, un peu à droite et en dessous du regard.
                const bool ticketEnMain = (ticket > 0 && etape < nbEtapes);
                if (vuesOk && ticketEnMain) {
                        const NkVec3f avant = vues[0].orientation * NkVec3f{ 0.f, 0.f, -1.f };
                        const NkVec3f droite = vues[0].orientation * NkVec3f{ 1.f, 0.f, 0.f };
                        const float32 mx = (vues[0].position.x + vues[1].position.x) * 0.5f + decalage.x;
                        const float32 my = (vues[0].position.y + vues[1].position.y) * 0.5f + decalage.y;
                        const float32 mz = (vues[0].position.z + vues[1].position.z) * 0.5f + decalage.z;
                        objetTicket.centre = { mx + avant.x * 0.45f + droite.x * 0.18f,
                                                                   my + avant.y * 0.45f + droite.y * 0.18f - 0.285f,
                                                                   mz + avant.z * 0.45f + droite.z * 0.18f };
                }

                int32 cible = -1;
                if (vuesOk && tenu < 0) {
                        float32 d = 0.f;
                        cible = ObjetVise(vues[0], decalage, objets, nbObjets, d);
                }

                // Les trois lignes du panneau : etat du parcours, ticket, temps.
                char etat[64], detail[64];
                etat[0] = '\0';
                detail[0] = '\0';
                if (ticket == 0) {
                        Ajouter(etat, 64, instructionPour(EtapeInterface::PriseTicket).texte);
                        Ajouter(detail, 64, "En attente");
                } else {
                        Ajouter(detail, 64, "Ticket ");
                        AjouterNombre(detail, 64, ticket);
                        if (etape < nbEtapes) {
                                Ajouter(etat, 64, "Etape ");
                                AjouterNombre(etat, 64, etape + 1);
                                Ajouter(etat, 64, "/");
                                AjouterNombre(etat, 64, nbEtapes);
                                Ajouter(etat, 64, " : ");
                                Ajouter(etat, 64, noms[etape]);
                                Ajouter(detail, 64, "  -  temps ");
                                AjouterNombre(detail, 64, (int32)chronoParcours.Elapsed().seconds);
                                Ajouter(detail, 64, " s");
                        } else {
                                Ajouter(etat, 64, "Parcours termine");
                                Ajouter(detail, 64, "  -  erreurs ");
                                AjouterNombre(detail, 64, erreurs);
                        }
                }
                const char *lignes[3] = { "CENTRE DE SANTE", etat, detail };

                float64 msScene = 0.0, msPanneau = 0.0;
                (void)chronoDessin.Reset();
                if (rEcran->BeginFrame()) {
                        if (auto *r2d = rEcran->GetRender2D()) {
                                for (uint32 oeil = 0; oeil < nbOeilsDessines; ++oeil) {
                                        if (vuesOk) {
                                                (void)chronoSection.Reset();
                                                for (int32 c = 0; c < charge; ++c)
                                                        DessinerOeil(r2d, vues[oeil], decalage, panneaux[oeil], objets, nbObjets, cible, tenu,
                                                                                 ticketEnMain ? &objetTicket : nullptr, etape, nbEtapes, niveauOptim);
                                                msScene += chronoSection.Elapsed().milliseconds;
                                        }
                                        if (vuesOk && texte != nullptr) {
                                                (void)chronoSection.Reset();
                                                DessinerPanneau(r2d, texte, police, vues[oeil], decalage, panneaux[oeil], lignes);
                                                msPanneau += chronoSection.Elapsed().milliseconds;
                                        } else {
                                                r2d->FillRect({ panneaux[oeil].x, panneaux[oeil].y, panneaux[oeil].l, panneaux[oeil].h },
                                                                          { 0.2f, 0.05f, 0.05f, 1.f });
                                        }
                                }
                        }
                        // Fin de la préparation du dessin (avant la présentation à l'écran).
                        if (image >= kEchauffement) {
                                mesureDessin.Ajouter(chronoDessin.Elapsed().milliseconds);
                                mesureScene.Ajouter(msScene);
                                mesurePanneau.Ajouter(msPanneau);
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
                if (image > kEchauffement && image % 3000 == 0)
                        AfficherMesures("intermediaire", mesureImage, mesureAttente, mesureDessin, mesureScene, mesurePanneau);
                if (imagesMax != 0 && image >= imagesMax) tourne = false;
        }

        AfficherMesures("finale", mesureImage, mesureAttente, mesureDessin, mesureScene, mesurePanneau);
        logger.Infof("[MonProjetVR] RESULTAT;%s;charge=%d;optim=%d;images=%llu;image_moy=%.4f;image_med=%.4f;image_p95=%.4f;"
                                 "dessin_moy=%.5f;dessin_med=%.5f;dessin_p95=%.5f;scene=%.5f;panneau=%.5f;lignes_par_image=%.1f\n",
                                 modeMono ? "mono" : "stereo", (int)charge, (int)niveauOptim, (unsigned long long)mesureImage.n,
                                 (double)mesureImage.Moyenne(), (double)mesureImage.Centile(0.5), (double)mesureImage.Centile(0.95),
                                 (double)mesureDessin.Moyenne(), (double)mesureDessin.Centile(0.5), (double)mesureDessin.Centile(0.95),
                                 (double)mesureScene.Moyenne(), (double)mesurePanneau.Moyenne(),
                                 (double)gLignes / (double)(image > 0 ? image : 1));
        logger.Infof("[MonProjetVR] POSE : prediction %s ; LocateViews %.4f ms en moyenne (max %.4f) sur %llu appels\n",
                                 sansPrediction ? "INACTIVE" : "ACTIVE", (double)mesureLocalise.Moyenne(), (double)mesureLocalise.maxi,
                                 (unsigned long long)mesureLocalise.n);
        if (mesurePose && ecartAngle.n > 0)
                logger.Infof("[MonProjetVR] POSE : ecart pose predite / non predite : %.4f deg en moyenne (max %.4f) ; "
                                         "%.3f mm en moyenne (max %.3f) sur %llu images\n",
                                         (double)ecartAngle.Moyenne(), (double)ecartAngle.maxi, (double)ecartPosition.Moyenne(),
                                         (double)ecartPosition.maxi, (unsigned long long)ecartAngle.n);
        logger.Infof("[MonProjetVR] %llu images, vues localisees : %llu\n", (unsigned long long)image,
                                 (unsigned long long)vuesLocalisees);
        nkxr::NkXrSession::Destroy(session);
        NkRenderer::Destroy(rEcran);
        NkDeviceFactory::Destroy(device);
        ArreterAppel();
        return vuesLocalisees > 0 ? 0 : 5;
}
