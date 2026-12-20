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

## Essais de l'écart entre les yeux et cadence (Paolo, 16/12/2026)
- Machine : i5-11400H, RTX 3050 Laptop retenue par Vulkan, 16 Go (voir plus haut). Simulateur NKXR, fenêtre 960x480.
- Méthode : deux lancements avec NK_XR_SIM_IPD (variable d'environnement du simulateur) ; j'ai divisé le nombre d'images
  affiché à la fin par la durée entre la première image et la dernière ligne du journal.
- NK_XR_SIM_IPD = 0,050 : 39507 images en 274,7 s, soit 143,8 images/s (environ 6,95 ms par image).
- NK_XR_SIM_IPD = 0,075 : 6064 images en 42,5 s, soit 142,8 images/s (environ 7,00 ms par image).
- Constat : la cadence est la même à moins de 1 % près. Elle reste proche de 143 images/s : le vsync cale sans doute la
  boucle sur l'écran, ce n'est donc pas le coût réel du dessin.
- Limite : les deux captures n'ont pas la même orientation de tête (souris), je n'en tire pas l'effet de l'écart des yeux.

## Essai du parcours et de la cadence (Paolo, 16/12/2026, 21:15)
- Même machine, simulateur NKXR, fenêtre 960x480.
- 25423 images : 6,944 ms en moyenne (max 17,264), soit 144,0 images/s ; WaitFrame 0,007 ms ; préparation du dessin 0,094 ms (max 0,625).
- Étape 1/3 (accueil) terminée en 13,24 s, ticket 17.
- Disparité de « guichet accueil » : 30,7 px à 68 mm, 32,9 px à 73 mm, 35,2 px à 78 mm.

## Parcours complet (Paolo, 16/12/2026, 21:26)
- Ticket 17, étapes accueil, caisse, consultation : 3/3, 0 erreur.
- Durées : 0,60 s, 0,50 s, 0,50 s ; total 1,60 s. Test de fonctionnement (appuis rapides), pas un temps d'usager.
- Sans ticket, les guichets refusent et renvoient au départ.
- 1858 images : 6,942 ms en moyenne (max 10,690), 144,0 images/s.

## Panneau lisible (Paolo, 16/12/2026, 22:07)
- Panneau à trois lignes, lisible dans les deux yeux (simulateur, fenêtre 960x480). Position et taille provisoires.
- 4741 images avec le panneau : 6,942 ms en moyenne (max 11,641), soit 144,0 images/s.
- Préparation du dessin : 0,095 ms (max 0,560).
- Parcours : 3/3, 2 erreurs de guichet, 23,66 s (essai de fonctionnement).

## Son placé à l'appel du numéro (Paolo, 20/12/2026, 16:46)
- Sortie : WASAPI, 48000 Hz, 2 canaux, tampon de 1056 images (environ 22 ms, calculé : 1056 / 48000).
- HRTF synthétique : 36 azimuts x 9 élévations x 128 échantillons.
- Appel joué au guichet de l'étape (accueil, caisse, consultation), à la position du guichet.
- Cadence avec le son : 8824 images, 6,943 ms en moyenne (max 15,993), 144,0 images/s ; préparation du dessin 0,102 ms (max 1,197).
- Ce que j'ai entendu : un long bip, des deux côtés. Je n'ai pas constaté de placement net à gauche ou à droite : la spatialisation n'est pas démontrée.
- Piste (non testée) : le son de l'appel est peut-être stéréo alors que la spatialisation HRTF attend peut-être un son mono ; je n'ai pas vérifié ce point dans les en-têtes.
