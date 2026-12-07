// Gestion des guichets du centre de santé VR-33.
// Lit l'ordre des guichets depuis un fichier, valide la séquence d'accueil ->
// caisse -> consultation, et renvoie vers le bon guichet en cas d'erreur.
#ifndef GUICHETS_H
#define GUICHETS_H

#include <string>
#include <vector>

// Un guichet du centre de santé.
struct Guichet {
    std::string nom;   // nom du guichet (ex: "accueil", "caisse", "consultation")
    int ordre;         // rang de visite dans la séquence (1 = premier)
};

// Lit le fichier d'ordre des guichets et renvoie la liste ordonnée.
// Chaque ligne non vide et non commentée est un guichet.
std::vector<Guichet> chargerOrdreGuichets(const std::string &chemin);

// Donne le guichet que le visiteur doit présenter après `actuel`.
// Renvoie le bon guichet même si le visiteur s'est trompé d'ordre (renvoi
// automatique vers le guichet attendu à ce stade).
const Guichet *guichetSuivant(const std::vector<Guichet> &guichets,
                              const std::string &actuel);

// Indique si `nom` est le guichet attendu à l'étape `etape` (1-indexé).
bool estGuichetAttendu(const std::vector<Guichet> &guichets,
                       const std::string &nom, int etape);

#endif // GUICHETS_H
