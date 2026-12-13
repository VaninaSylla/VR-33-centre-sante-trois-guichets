#include "interface.h"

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
