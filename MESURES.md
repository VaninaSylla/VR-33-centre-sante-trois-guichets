# MESURES

Chaque chiffre est écrit avec sa machine, sa méthode et sa date.

## Temps d'image (S1)
| Membre | Machine (CPU / GPU / RAM) | Méthode | Résultat | Date |
|---|---|---|---|---|
| Paolo | [à compléter] | [à compléter] | [à mesurer] | [date] |
| Vanina | [à compléter] | [à compléter] | [à mesurer] | [date] |

Note : Vanina n'a pas encore le kit R3D 1.1.0 installé. Le temps d'image sera
mesuré dès l'installation (aucun chiffre n'est inventé).

## Cadence : prédiction de pose active / inactive
[à mesurer plus tard]

## Coût de la stéréo, avant / après optimisation (S4)
[à mesurer plus tard]

## Machine de Paolo (13/12/2026)
- Processeur : Intel Core i5-11400H, 2,70 GHz ; 16 Go de RAM ; Windows.
- Cartes graphiques : NVIDIA GeForce RTX 3050 Laptop GPU et Intel UHD Graphics (portable à deux cartes).
- Construction `jenga build` (Debug, Jenga 2.12.1, clang-mingw), exemple MonProjetVR : 13,58 s.
- Le temps d'image (ms par image) n'est pas encore mesuré : il le sera dans le code.

## Ce que j'ai vu à l'écran (Paolo, 13/12/2026)
- Machine : voir plus haut (i5-11400H, RTX 3050 Laptop retenue par Vulkan, 16 Go).
- Méthode : j'ai divisé le nombre d'images affiché par le programme à la fin (« 3456 images », « 10496 images »)
  par la durée entre la première image et la dernière ligne du journal (horodatage du journal).
- Résultat : environ 143 images par seconde (24,2 s) puis 144 (73,0 s), soit environ 7 ms par image en moyenne.
- Limite : la synchronisation verticale est activée (vsync), donc ce chiffre reflète sans doute le rythme
  de l'écran et non le coût réel du dessin. Le vrai temps d'image sera mesuré dans le code.
- Constat : le simulateur localise les vues à chaque image (« vues localisees » = nombre d'images).
