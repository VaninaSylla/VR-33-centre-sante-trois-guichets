#ifndef INTERFACE_H
#define INTERFACE_H

#include <cmath>
#include <cstdlib>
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

namespace interface_detail {

inline bool EstBlanc(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

inline float LireNombre(const char *&s) {
    while (*s == ' ' || *s == '\t') ++s;
    char *fin = nullptr;
    const float valeur = std::strtof(s, &fin);
    if (fin == s) return 0.f;
    s = fin;
    return valeur;
}

}

template <typename T>
int chargerObjetsInterface(const char *contenu, T *objets, int max) {
    int nb = 0;
    const char *s = contenu;
    while (*s != '\0' && nb < max) {
        while (interface_detail::EstBlanc(*s)) ++s;
        if (*s == '\0') break;
        if (*s == '#') {
            while (*s != '\0' && *s != '\n') ++s;
            continue;
        }
        const char *debut = s;
        while (*s != '\0' && *s != ';' && *s != '\n') ++s;
        int n = 0;
        for (const char *p = debut; p < s && n < 31; ++p) objets[nb].nom[n++] = *p;
        while (n > 0 && interface_detail::EstBlanc(objets[nb].nom[n - 1])) --n;
        objets[nb].nom[n] = '\0';
        objets[nb].guichet = false;
        objets[nb].centre = { 0.f, 0.f, 0.f };
        objets[nb].taille = { 1.f, 1.f, 1.f };

        bool valide = (*s == ';');
        if (valide) {
            ++s;
            const char *type = s;
            while (*s != '\0' && *s != ';' && *s != '\n') ++s;
            valide = (*s == ';');
            if (valide) {
                objets[nb].guichet = (*type == 'g');
                ++s;
                float v[6];
                for (int i = 0; i < 6 && valide; ++i) {
                    v[i] = interface_detail::LireNombre(s);
                    if (i < 5) {
                        if (*s != ';') valide = false;
                        else ++s;
                    }
                }
                if (valide) {
                    objets[nb].centre = { v[0], v[1], v[2] };
                    objets[nb].taille = { v[3], v[4], v[5] };
                }
            }
        }
        while (*s != '\0' && *s != '\n') ++s;
        if (valide) ++nb;
    }
    return nb;
}

template <typename T>
int saisirObjetInterface(const T *objets, int nb, Position3 oeil, Position3 regard, float portee) {
    int choix = -1;
    float meilleur = 0.f;
    for (int i = 0; i < nb; ++i) {
        const float dx = objets[i].centre.x - oeil.x;
        const float dy = objets[i].centre.y - oeil.y;
        const float dz = objets[i].centre.z - oeil.z;
        const float dist2 = dx * dx + dy * dy + dz * dz;
        if (dist2 <= 0.0001f || dist2 > portee * portee) continue;
        const float dist = std::sqrt(dist2);
        const float dot = (dx * regard.x + dy * regard.y + dz * regard.z) / dist;
        if (dot < 0.55f) continue;
        const float score = dist - dot * 2.f;
        if (choix < 0 || score < meilleur) {
            choix = i;
            meilleur = score;
        }
    }
    return choix;
}

template <typename T>
void deplacerObjetInterface(T &objet, Position3 oeil, Position3 regard, float distance) {
    objet.centre.x = oeil.x + regard.x * distance;
    objet.centre.y = 0.f;
    objet.centre.z = oeil.z + regard.z * distance;
}

Position3 positionSonGuichet(EtapeInterface e);

void PositionnerEcoute(Position3 p);

void JouerAppelGuichet(EtapeInterface e, int numeroTicket);

void ArreterAppel();

void MesurerSonGaucheDroite();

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
