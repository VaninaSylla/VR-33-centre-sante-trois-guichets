// Gestion des guichets du centre de santé VR-33.
// Lit l'ordre des guichets depuis un fichier, valide la séquence d'accueil ->
// caisse -> consultation, et renvoie vers le bon guichet en cas d'erreur.
#include "guichets.h"

#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

namespace {
    std::string trim(const std::string &s) {
        auto debut = std::find_if_not(s.begin(), s.end(),
                                      [](unsigned char c) { return std::isspace(c); });
        auto fin = std::find_if_not(s.rbegin(), s.rend(),
                                    [](unsigned char c) { return std::isspace(c); }).base();
        return (debut < fin) ? std::string(debut, fin) : std::string();
    }

    bool estCommentaire(const std::string &s) {
        return !s.empty() && s[0] == '#';
    }
}

std::vector<Guichet> chargerOrdreGuichets(const std::string &chemin) {
    std::vector<Guichet> guichets;
    std::ifstream fichier(chemin);
    if (!fichier.is_open()) {
        return guichets;
    }
    std::string ligne;
    int rang = 1;
    while (std::getline(fichier, ligne)) {
        std::string nom = trim(ligne);
        if (nom.empty() || estCommentaire(nom)) {
            continue;
        }
        // On ignore une éventuelle mention de renvoi "nom -> cible".
        auto pos = nom.find("->");
        if (pos != std::string::npos) {
            nom = trim(nom.substr(0, pos));
        }
        guichets.push_back({nom, rang});
        ++rang;
    }
    return guichets;
}

const Guichet *guichetSuivant(const std::vector<Guichet> &guichets,
                              const std::string &actuel) {
    for (size_t i = 0; i + 1 < guichets.size(); ++i) {
        if (guichets[i].nom == actuel) {
            return &guichets[i + 1];
        }
    }
    // Le visiteur est arrivé à la fin ou s'est trompé : on le renvoie au premier
    // guichet de la séquence (accueil) pour reprendre dans le bon ordre.
    if (!guichets.empty()) {
        return &guichets[0];
    }
    return nullptr;
}

bool estGuichetAttendu(const std::vector<Guichet> &guichets,
                       const std::string &nom, int etape) {
    if (etape < 1 || etape > (int)guichets.size()) {
        return false;
    }
    return guichets[etape - 1].nom == nom;
}
