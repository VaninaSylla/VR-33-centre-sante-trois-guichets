#include "interface.h"

#include <cmath>

#include "NKAudio/NkAudio.h"

namespace audio = nkentseu::audio;
using namespace nkentseu;

namespace {

constexpr float32 kFrequenceAppel = 880.0f;
constexpr float32 kDureeAppel = 0.45f;
float32 phaseAppel = 0.0f;
audio::AudioHandle appelEnCours = audio::AUDIO_HANDLE_INVALID;

bool AssurerAudio() {
        static bool initialise = false;
        if (!initialise)
                initialise = audio::AudioEngine::Instance().Initialize();
        return initialise;
}

void GenererAppel(float32 *tampon, int32 trames, int32 canaux) {
        for (int32 i = 0; i < trames; ++i) {
                const float32 temps = phaseAppel / 48000.0f;
                float32 valeur = 0.0f;
                if (temps < kDureeAppel) {
                        const float32 attaque = temps < 0.01f ? temps / 0.01f : 1.0f;
                        const float32 fin = temps > (kDureeAppel - 0.05f)
                                                    ? (kDureeAppel - temps) / 0.05f
                                                    : 1.0f;
                        valeur = 0.25f * attaque * fin *
                                 sinf(2.0f * 3.14159265358979323846f * kFrequenceAppel * temps);
                }
                for (int32 canal = 0; canal < canaux; ++canal)
                        tampon[i * canaux + canal] = valeur;
                ++phaseAppel;
        }
}

}

const Instruction &instructionPour(EtapeInterface e) {
    static const Instruction prise = {
        "Bienvenue",
        "Prenez un ticket a l'entree, puis presentez-vous a l'accueil."
    };
    static const Instruction accueil = {
        "Accueil",
        "Presentez votre ticket au guichet d'accueil."
    };
    static const Instruction caisse = {
        "Caisse",
        "Allez maintenant a la caisse, avec le meme ticket."
    };
    static const Instruction consultation = {
        "Consultation",
        "Presentez-vous en salle de consultation."
    };
    static const Instruction termine = {
        "Parcours termine",
        "Vous avez passe les trois guichets. Merci."
    };

    switch (e) {
        case EtapeInterface::Accueil:      return accueil;
        case EtapeInterface::Caisse:       return caisse;
        case EtapeInterface::Consultation: return consultation;
        case EtapeInterface::Termine:      return termine;
        case EtapeInterface::PriseTicket:
        default:                           return prise;
    }
}

const char *nomGuichetPourEtape(EtapeInterface e) {
    switch (e) {
        case EtapeInterface::Accueil:      return "accueil";
        case EtapeInterface::Caisse:       return "caisse";
        case EtapeInterface::Consultation: return "consultation";
        default:                           return "";
    }
}

Position3 positionSonGuichet(EtapeInterface e) {
    // Positions de depart, coherentes avec la piece 4 m x 4 m.
    // Les vraies positions viendront de src/piece/ (Iris).
    switch (e) {
        case EtapeInterface::Accueil:      return { -1.70f, 1.10f, -0.90f };
        case EtapeInterface::Caisse:       return { -1.70f, 1.10f,  0.90f };
        case EtapeInterface::Consultation: return {  1.70f, 1.10f,  0.00f };
        default:                           return {  0.00f, 1.60f,  0.00f };
    }
}

void PositionnerEcoute(Position3 p) {
    if (!AssurerAudio())
        return;
    audio::AudioEngine::Instance().SetListenerPosition(p.x, p.y, p.z);
}

void JouerAppelGuichet(EtapeInterface e, int numeroTicket) {
    if (!AssurerAudio())
        return;
    audio::AudioEngine &moteur = audio::AudioEngine::Instance();
    if (appelEnCours.IsValid())
        moteur.Stop(appelEnCours);
    phaseAppel = 0.0f;

    const Position3 p = positionSonGuichet(e);
    audio::VoiceParams parametres;
    parametres.bus = "Voice";
    parametres.volume = 0.8f;
    parametres.pitch = 1.0f + (numeroTicket % 5) * 0.04f;
    parametres.source3d.position[0] = p.x;
    parametres.source3d.position[1] = p.y;
    parametres.source3d.position[2] = p.z;
    parametres.source3d.positional = true;
    parametres.source3d.minDistance = 1.0f;
    parametres.source3d.maxDistance = 12.0f;

    appelEnCours = moteur.PlayProcedural(
        [](float32 *tampon, int32 trames, int32 canaux) { GenererAppel(tampon, trames, canaux); },
        parametres);
}

void ArreterAppel() {
    if (appelEnCours.IsValid())
        audio::AudioEngine::Instance().Stop(appelEnCours);
    appelEnCours = audio::AUDIO_HANDLE_INVALID;
}

void MesurerSonGaucheDroite() {
    if (!AssurerAudio())
        return;
    audio::AudioEngine &moteur = audio::AudioEngine::Instance();
    moteur.SetListenerPosition(0.0f, 1.60f, 0.0f);
    moteur.SetListenerOrientation(0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f);

    const EtapeInterface cas[2] = { EtapeInterface::Accueil, EtapeInterface::Consultation };
    for (int32 c = 0; c < 2; ++c) {
        const Position3 p = positionSonGuichet(cas[c]);
        audio::VoiceParams parametres;
        parametres.bus = "Master";
        parametres.volume = 1.0f;
        parametres.source3d.position[0] = p.x;
        parametres.source3d.position[1] = p.y;
        parametres.source3d.position[2] = p.z;
        parametres.source3d.positional = true;
        parametres.source3d.minDistance = 1.0f;
        parametres.source3d.maxDistance = 12.0f;

        phaseAppel = 0.0f;
        const audio::AudioHandle h = moteur.PlayProcedural(
            [](float32 *tampon, int32 trames, int32 canaux) { GenererAppel(tampon, trames, canaux); },
            parametres);
        float32 tampon[512];
        float64 gauche = 0.0;
        float64 droite = 0.0;
        int32 blocs = 0;
        for (int32 i = 0; i < 40; ++i) {
            moteur.RenderToBuffer(tampon, 256, 2);
            for (int32 t = 0; t < 256; ++t) {
                gauche += (float64)tampon[t * 2] * (float64)tampon[t * 2];
                droite += (float64)tampon[t * 2 + 1] * (float64)tampon[t * 2 + 1];
            }
            ++blocs;
        }
        moteur.Stop(h);
        const float64 n = (float64)blocs * 256.0;
        const float64 rmsG = sqrt(gauche / n);
        const float64 rmsD = sqrt(droite / n);
        const char *nom = nomGuichetPourEtape(cas[c]);
        if (rmsG > rmsD)
            printf("[MonProjetVR] SON mesure %s (x=%.2f) : gauche %.4f / droite %.4f -> plus fort a gauche\n", nom, (double)p.x, (double)rmsG, (double)rmsD);
        else
            printf("[MonProjetVR] SON mesure %s (x=%.2f) : gauche %.4f / droite %.4f -> plus fort a droite\n", nom, (double)p.x, (double)rmsG, (double)rmsD);
    }
}

ChronoEtapes::ChronoEtapes()
    : debutSec(-1.0), dernierSec(-1.0),
      tempsParEtape{0.0, 0.0, 0.0, 0.0}, etapesFaites(0) {}

void ChronoEtapes::demarrer(double tSec) {
    debutSec = tSec;
    dernierSec = tSec;
    etapesFaites = 0;
    for (int i = 0; i < 4; ++i) {
        tempsParEtape[i] = 0.0;
    }
}

void ChronoEtapes::validerEtape(EtapeInterface e, double tSec) {
    (void)e;
    if (etapesFaites >= 4) {
        return;
    }
    tempsParEtape[etapesFaites] = tSec - dernierSec;
    dernierSec = tSec;
    ++etapesFaites;
}

double ChronoEtapes::total() const {
    double somme = 0.0;
    for (int i = 0; i < etapesFaites; ++i) {
        somme += tempsParEtape[i];
    }
    return somme;
}
