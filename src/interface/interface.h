#ifndef INTERFACE_H
#define INTERFACE_H

#include <string>

enum class EtapeInterface {
    PriseTicket,
    Accueil,
    Caisse,
    Consultation,
    Termine
};

struct Instruction {
    const char *titre;
    const char *texte;
};

const Instruction &instructionPour(EtapeInterface e);

const char *nomGuichetPourEtape(EtapeInterface e);

struct Position3 {
    float x;
    float y;
    float z;
};

Position3 positionSonGuichet(EtapeInterface e);

struct ChronoEtapes {
    double debutSec;
    double dernierSec;
    double tempsParEtape[4];
    int etapesFaites;

    ChronoEtapes();
    void demarrer(double tSec);
    void validerEtape(EtapeInterface e, double tSec);
    double total() const;
};

#endif // INTERFACE_H
