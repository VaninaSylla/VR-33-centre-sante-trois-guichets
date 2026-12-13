#ifndef TICKET_H
#define TICKET_H

#include <string>

struct Ticket {
    int numero;
    std::string guichetCourant;
    int etape;
    bool valide;
};

Ticket creerTicket(int numero);
bool presenterTicket(Ticket &ticket, const std::string &guichet, int etapeAttendue);
void validerEtape(Ticket &ticket, const std::string &prochainGuichet);
int numeroTicket(const Ticket &ticket);

#endif
