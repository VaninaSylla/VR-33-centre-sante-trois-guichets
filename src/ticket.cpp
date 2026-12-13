#include "ticket.h"

Ticket creerTicket(int numero) {
    Ticket t;
    t.numero = numero;
    t.guichetCourant = "accueil";
    t.etape = 0;
    t.valide = false;
    return t;
}

bool presenterTicket(Ticket &ticket, const std::string &guichet, int etapeAttendue) {
    if (guichet != ticket.guichetCourant) return false;
    if (ticket.etape + 1 != etapeAttendue) return false;
    ticket.valide = true;
    return true;
}

void validerEtape(Ticket &ticket, const std::string &prochainGuichet) {
    if (!ticket.valide) return;
    ++ticket.etape;
    ticket.guichetCourant = prochainGuichet;
    ticket.valide = false;
}

int numeroTicket(const Ticket &ticket) {
    return ticket.numero;
}
