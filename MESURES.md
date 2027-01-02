# MESURES

Chaque chiffre est écrit avec sa machine, sa méthode et sa date.

## Temps d'image (S1)
| Membre | Machine (CPU / GPU / RAM) | Méthode | Résultat | Date |
|---|---|---|---|---|
| Paolo | [à compléter] | [à compléter] | [à mesurer] | [date] |
| Vanina | i7-13620H / RTX 4050 Laptop / 15,7 Go | `VR33.exe --mesure --images 600`, vsync off, NkChrono après 60 images d'échauffement | 540 images comptées, 6,942 ms moy. (max 8,618), 144,1 img/s ; WaitFrame 0,017 ms ; dessin 0,262 ms (max 1,077) | 20/12/2026 |

Note : le kit R3D 1.1.0 de Vanina est installé et la mesure technique est faite (voir la section du 20/12/2026).
Ce chiffre n'est pas encore une mesure d'usager : l'étude IA-5089 avec cinq personnes reste à faire.
Aucun casque VR n'est à notre disposition pour l'instant : les passages se feront d'abord en NKXR Simulator, avec le confort noté comme celui de l'écran.

## Cadence : prédiction de pose active / inactive
Essai du 20/12/2026 : voir la section « Prédiction de pose » plus bas.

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
## Mesure technique de Vanina (20/12/2026, 10:29)
- Machine : 13th Gen Intel Core i7-13620H, NVIDIA GeForce RTX 4050 Laptop GPU retenue par Vulkan, 15,7 Go de RAM, Windows.
- Méthode : `VR33.exe --mesure --images 600` avec `NK_FPS_CAP=0` ; option `--mesure` qui désactive la vsync et force au moins 600 images, puis `NkChrono` lit le temps d'image à partir de la 61e image.
- Résultat : 600 images jouées, 540 images comptées, 6,942 ms par image en moyenne (max 8,618), 144,1 images/s.
- Attente `WaitFrame` : 0,017 ms ; préparation du dessin : 0,262 ms en moyenne (max 1,077).
- Limite : c'est un essai technique automatique, sans participant et sans mode B humain ; il ne remplace pas les cinq passages de l'étude IA-5089.
- Limite matérielle : aucun casque VR n'est disponible dans l'équipe pour l'instant. Les cinq passages prévus se feront en NKXR Simulator (souris = tête, ZQSD = déplacement en mode B) ; une séance avec `NK_XR_BACKEND=openxr` sera ajoutée séparément dès qu'un casque sera disponible.

- Précision (Paolo, 20/12/2026) : les mesures de son ci-dessus viennent de la version de src/main.cpp du commit 9feac6f (branche paolo : HRTF synthétique, positions lues dans objets.txt). Depuis la fusion du 20/12/2026, src/main.cpp de la branche commune utilise le son du module interface (Vanina) ; le son est à re-mesurer avec cette version.

## Prédiction de pose (Paolo, 20/12/2026, 17:59-18:00)
- Machine : i5-11400H, RTX 3050 Laptop (Vulkan), simulateur NKXR, fenêtre 960x480, vsync. Méthode : VR33.exe --pose --images 3600, puis VR33.exe --sans-prediction --images 3600 ; NkChrono après 60 images d'échauffement.
- Prédiction active (pose demandée à predictedDisplayTime) : 3540 images, 6,942 ms par image (max 10,794), 144,0 images/s ; LocateViews 0,0026 ms (max 0,0449) ; écart pose prédite / non prédite : 0,0000 deg et 0,000 mm. Écart nul : la tête simulée n'a pas bougé pendant cet essai (déduction), cet essai ne compare donc rien.
- Prédiction inactive (pose demandée une période d'affichage plus tôt, supposée proche de « maintenant ») : 3540 images, 6,950 ms par image (max 38,135), 143,9 images/s ; LocateViews 0,0027 ms (max 0,3871) ; écart pose prédite / non prédite : 0,1573 deg en moyenne (max 5,9369), 0,029 mm en moyenne (max 3,259).
- Ce que cela montre : quand la tête bouge, la pose prédite et la pose non prédite diffèrent de 0,16 deg en moyenne ; l'appel à LocateViews coûte environ 0,003 ms, négligeable devant 6,94 ms ; la cadence est la même (144,0 et 143,9 images/s).
- Limites : les mouvements de souris ne sont pas les mêmes dans les deux essais (le premier sans mouvement de tête) ; le pic de 38,135 ms de l'essai inactif n'est pas expliqué et n'est pas attribué à la prédiction ; l'instant « non prédit » est une supposition ; angle calculé par l'approximation des petits angles ; aucun casque, confort non évalué. À refaire avec un mouvement de souris comparable dans les deux essais.

## Coût de la stéréo, avant / après optimisation (Paolo, 25/12/2026)
- Machine : i5-11400H, RTX 3050 Laptop (Vulkan), 16 Go, Windows, branchée sur secteur, OBS fermé. Construction Debug (jenga build, Jenga 2.12.1, clang-mingw). Simulateur NKXR, fenêtre 960x480 (480x480 par œil, champ de vision 70x70 degrés).
- Méthode : outils\mesurer.ps1 lance VR33.exe --mesure (vsync désactivée) avec la tête figée (NK_XR_SIM_POSE="0,0,0,1.7,0" : la scène est la même à chaque lancement), 3 passages par condition, conditions alternées. Chaque lancement : 6000 images dont 60 d'échauffement non comptées (charge 1) ; 3000 images avec la scène dessinée 8 fois par œil (charge 8, pour amplifier le signal). Le temps est lu avec NkChrono autour des appels de dessin (processeur seulement).
- Code mesuré : le code d'origine (9fac1ac) est conservé dans le même programme (--optim 0) ; la version optimisée (07ee0f9) est --optim 1 (constantes de l'œil calculées une fois par image, 8 coins de boîte transformés une fois au lieu de 24) et --optim 2 (en plus, élimination des boîtes hors champ). --mono dessine un seul œil.
- Fichiers bruts : docs\mesures-jalon4-charge1.csv et docs\mesures-jalon4-charge8.csv (un résumé par condition dans les fichiers -resume).

### Résultats, charge 1 (moyenne des 3 passages ; entre parenthèses : minimum à maximum)
| Condition | Scène (ms) | Préparation du dessin (ms) | Lignes par image | Temps d'image (ms) |
|---|---|---|---|---|
| mono, code d'origine | 0,0429 (0,0422 à 0,0436) | 0,1057 (0,1018 à 0,1105) | 69 | 6,942 |
| stéréo, code d'origine | 0,0891 (0,0886 à 0,0897) | 0,1670 (0,1664 à 0,1681) | 138 | 6,943 |
| stéréo, niveau 1 | 0,0527 (0,0524 à 0,0530) | 0,1301 (0,1283 à 0,1318) | 138 | 6,943 |
| stéréo, niveau 2 | 0,0541 (0,0540 à 0,0541) | 0,1329 (0,1312 à 0,1358) | 138 | 6,942 |
| mono, niveau 2 | 0,0277 (0,0276 à 0,0278) | 0,0887 (0,0884 à 0,0890) | 69 | 6,942 |

### Résultats, charge 8
| Condition | Scène (ms) | Préparation du dessin (ms) | Lignes par image | Temps d'image (ms) |
|---|---|---|---|---|
| mono, code d'origine | 0,3038 (0,3016 à 0,3073) | 0,3656 (0,3620 à 0,3718) | 552 | 6,943 |
| stéréo, code d'origine | 0,6040 (0,5939 à 0,6099) | 0,6792 (0,6664 à 0,6877) | 1104 | 6,943 |
| stéréo, niveau 1 | 0,3379 (0,3342 à 0,3429) | 0,4111 (0,4062 à 0,4182) | 1104 | 6,943 |
| stéréo, niveau 2 | 0,3422 (0,3392 à 0,3452) | 0,4145 (0,4097 à 0,4200) | 1104 | 6,943 |
| mono, niveau 2 | 0,1791 (0,1748 à 0,1816) | 0,2458 (0,2339 à 0,2524) | 552 | 6,943 |

### Ce que cela montre
- Coût de la stéréo (code d'origine, temps de la scène) : +0,0462 ms, soit x2,08 en charge 1 ; +0,3002 ms, soit x1,99 en charge 8. La scène coûte deux fois plus avec deux yeux : chaque œil redessine tout (69 lignes par œil, 138 en stéréo). Sur la préparation du dessin entière le rapport est plus faible (x1,58 puis x1,86) car une part fixe (effacement, panneau de texte) ne double pas.
- Part du budget d'une image (6,94 ms à 144 images par seconde) : la préparation du dessin en stéréo représente 2,4 % de la période avant optimisation (0,167 ms) et 1,9 % après (0,1329 ms) ; avec la scène dessinée 8 fois : 9,8 % avant (0,6792 ms) et 6,0 % après (0,4145 ms).
- Le temps d'image total ne distingue ni mono ni stéréo (6,942 à 6,943 ms dans toutes les conditions) : la cadence est plafonnée à environ 144 images par seconde même avec la vsync désactivée. Seule la mesure côté processeur du dessin est donc sensible.
- Optimisation (stéréo, code d'origine contre niveau 2) : scène -39,3 % en charge 1 (0,0891 à 0,0541 ms) et -43,3 % en charge 8 (0,6040 à 0,3422 ms) ; préparation du dessin entière -20,4 % puis -39,0 %. Par ligne tracée : environ 0,65 microseconde avant, 0,39 après.
- Même image : le nombre de lignes tracées par image est identique avant et après (138 et 1104).
- L'optimisation ne supprime pas le facteur deux de la stéréo : après optimisation, la scène coûte encore x1,95 (charge 1) et x1,91 (charge 8) du mono, car chaque œil a sa propre projection.
- Le gain vient du niveau 1 (calculs partagés). Le niveau 2 (élimination des boîtes hors champ) n'apporte rien dans cette scène : il est un peu plus lent que le niveau 1 (+2,7 % en charge 1, écart supérieur à la dispersion entre passages ; +1,3 % en charge 8, du même ordre que cette dispersion), car la tête fixe regarde les cinq objets, tous visibles. L'effet de l'élimination quand on tourne le dos aux objets n'est pas mesuré dans cette section.

### Limites
- Mesure côté processeur uniquement : le temps du processeur graphique n'est pas mesuré.
- Construction Debug : les gains pourraient différer en Release (non mesuré dans cette section).
- Scène très simple (5 objets, une grille), tête figée face aux objets ; la charge 8 est artificielle (elle répète la même scène) et ne représente pas une scène plus riche.
- Un seul ordinateur, un seul jour ; 3 passages par condition, avec un écart entre passages de 0,2 % à 8 % selon la condition (minimum à maximum dans les tableaux).
- Un essai préliminaire de 600 images, 1 passage, a donné des valeurs cohérentes (gain de 39,8 % sur la scène) ; il n'est pas utilisé dans les tableaux.

## Élimination des boîtes hors champ : tête tournée vers l'arrière (Paolo, 25/12/2026)
- Même méthode que la section précédente (charge 1, 3000 images par lancement, 3 passages, conditions alternées), avec NK_XR_SIM_POSE="180,0,0,1.7,0" : la tête regarde vers l'arrière, les cinq objets sont derrière elle. Résultat constaté : 0 ligne tracée par image dans les cinq conditions (même la grille n'est pas visible depuis cette pose).
- Résultats, scène en ms (moyenne des 3 passages ; minimum à maximum) : mono code d'origine 0,0128 (0,0126 à 0,0130) ; stéréo code d'origine 0,0224 (0,0221 à 0,0225) ; stéréo niveau 1 0,0147 (0,0145 à 0,0148) ; stéréo niveau 2 0,0143 (0,0142 à 0,0146) ; mono niveau 2 0,0089 (0,0089 à 0,0090). Préparation du dessin entière : 0,0501 ; 0,0603 ; 0,0517 ; 0,0518 ; 0,0465 ms. Fichiers : docs\mesures-jalon4-dos.csv et docs\mesures-jalon4-dos-resume.csv.
- Constat : même quand les cinq objets sont derrière la tête, l'élimination (niveau 2) ne donne pas de gain mesurable sur le niveau 1 (0,0143 contre 0,0147 ms, plages de passages qui se recouvrent). Le niveau 1 réduit déjà la scène de 34,4 % par rapport au code d'origine (0,0224 à 0,0147 ms).
- Explication probable, non mesurée séparément : dans mon code, le test d'élimination est fait après la transformation des 8 coins ; il n'évite donc que les 12 appels de tracé de la boîte, qui sortaient déjà immédiatement quand les points sont derrière l'œil. Le test coûte autant que ce qu'il évite. Même sans rien à dessiner, la scène coûte encore 0,0143 ms en stéréo : c'est le coût fixe des transformations de la grille et des coins.
- Gain du niveau 1 seul (le niveau retenu), par rapport au code d'origine : scène -40,9 % en charge 1 (0,0891 à 0,0527 ms) et -44,1 % en charge 8 (0,6040 à 0,3379 ms) ; préparation du dessin entière -22,1 % et -39,5 %. Elle représente alors 1,9 % (charge 1) et 5,9 % (charge 8) de la période d'une image de 6,94 ms.
- Conclusion : le niveau 1 est retenu comme optimisation ; le niveau 2 reste dans le programme (option --optim 2) comme essai sans gain.

## Coût de la stéréo et optimisation en Release (Paolo, 27/12/2026)
- Machine : i5-11400H, RTX 3050 Laptop (Vulkan), 16 Go, Windows, sur secteur, OBS fermé. Construction Release (jenga build --config Release).
- Méthode : outils\mesurer.ps1, tête figée (0,0,0,1.7,0), 3 passages par condition ; 6000 images (charge 1) ou 3000 images (charge 8). NK_LOG_CONSOLE=1 pour que le script lise le résultat. Processeur seulement.

| Scène, ms : moyenne (min à max) | Charge 1 | Charge 8 |
|---|---|---|
| mono, code d'origine | 0,0215 (0,0207 à 0,0229) | 0,1527 (0,1487 à 0,1575) |
| stéréo, code d'origine | 0,0395 (0,0390 à 0,0398) | 0,2861 (0,2843 à 0,2892) |
| stéréo, niveau 1 | 0,0254 (0,0248 à 0,0263) | 0,1695 (0,1689 à 0,1698) |
| stéréo, niveau 2 | 0,0260 (0,0257 à 0,0266) | 0,1731 (0,1726 à 0,1736) |
| mono, niveau 2 | 0,0147 (0,0144 à 0,0152) | 0,0939 (0,0931 à 0,0952) |

- Coût de la stéréo (code d'origine) : x1,84 (charge 1), x1,87 (charge 8).
- Gain du niveau 1 sur la scène : -35,7 % (charge 1), -40,8 % (charge 8) ; sur la préparation du dessin entière : -14,9 % (0,0818 à 0,0696 ms) et -35,9 % (0,3291 à 0,2111 ms).
- Le niveau 2 est un peu plus lent que le niveau 1 (charge 8 : plages séparées ; charge 1 : plages qui se recouvrent). Le choix du niveau 1 est confirmé.
- Même nombre de lignes avant et après (138 et 1104).
- Comparaison avec Debug : en stéréo, code d'origine, la scène est environ 2,3 fois (charge 1) et 2,1 fois (charge 8) plus rapide en Release.

## Taille des lettres du panneau, vérifiée sur capture (Paolo, 27/12/2026)
- Machine : i5-11400H, RTX 3050 Laptop, simulateur NKXR, construction Debug, 480 x 480 px par oeil, champ de vision 70 degrés.
- Méthode : capture de la fenêtre à l'échelle 1:1 (docs/panneau-jalon4.png), hauteur des majuscules comptée en pixels (précision d'environ 1 px). Distance focale : 240 / tan(35°) = 342,8 px.
- Panneau : 2,00 x 0,70 m à 2,00 m (environ 343 x 121 px sur la capture).
- Lignes 1 et 2 : 18 px = 0,105 m = 3,0 degrés. Ligne 3 : 15 px = 0,088 m = 2,5 degrés.
- L'estimation du journal (0,122 m, 24 px) était trop haute : elle supposait une majuscule de 0,7 em et convertissait avec la moyenne de 6,86 px par degré, plus forte que la valeur au centre de l'image (environ 6,0).
- Choix : position et taille conservées, le texte étant lisible sur la capture (jugement visuel). Pour garder le même angle à une distance d, la hauteur de majuscule est h = 2 x d x tan(angle / 2).
- Limite : lecture sur écran avec le simulateur, pas dans un casque.

## Mesure du son gauche / droite (Vanina, 23/12/2026)
- Machine : i7-13620H, RTX 4050 Laptop, 15,7 Go, Windows. Méthode : `VR33.exe --mesure-son` (mode ajouté dans `src/interface/interface.cpp`), moteur NKAudio rendu hors temps réel avec `RenderToBuffer` (256 trames x 40 blocs), écoute placée au départ `(0; 1,60; 0)` regardant vers `-Z`. Ce mode re-mesure le son de la version fusionnée du module interface.
- Source accueil `(-1,70; 1,10; -0,90)` : RMS gauche 0,0804 / RMS droite 0,0200 -> plus fort à gauche.
- Source consultation `(1,70; 1,10; 0,00)` : RMS gauche 0,0000 / RMS droite 0,0929 -> plus fort à droite.
- Constat : la spatialisation place bien l'appel du côté du guichet concerné.
- Limite : mesure en tampon stéréo du moteur (pas de HRTF/binaural casque), sans casque VR disponible. Une mesure sur casque OpenXR reste à faire.

## Passation : mode A (téléportation) et mode B (continu), 5 personnes (Paolo, 02/01/2027)
- Machine PAOLO-66 (i5-11400H, RTX 3050 Laptop), simulateur NKXR, construction Debug, sans casque. Participants : proches de Paolo (cousins et frères), accord demandé. Ordre : A-B, B-A, A-B, B-A, A-B. Fichiers bruts : docs/passation/.

| Personne | Temps A (s) | Erreurs A | Inconfort A | Temps B (s) | Erreurs B | Inconfort B | Préférence finale |
|---|---|---|---|---|---|---|---|
| P1 | 15,27 | 0 | 5 | 14,78 | 0 | 7 | B |
| P2 | 16,97 | 3 | 5 | 14,62 | 0 | 5 | contradictoire |
| P3 | 7,58 | 0 | 8 | 29,35 | 0 | 6 | B |
| P4 | 3,74 | 0 | 2 | 15,95 | 0 | 7 | B |
| P5 | 2,31 | 0 | 5 | 18,29 | 0 | 7 | B |

- Temps médian : A 7,58 s, B 15,95 s. Erreurs : A 3, B 0. Inconfort moyen : A 5,0, B 6,4.
- Temps d'image moyen des 10 séances retenues : 6,942 à 7,025 ms.
- P1 et P2 n'avaient pas terminé leur premier essai en mode B (retour en mode A avec la touche virgule). Ils l'ont refait ; les premiers essais sont gardés (fichiers -essai1).
- Limites : 5 proches, de nuit, sur écran ; effet d'apprentissage, surtout pour les essais refaits ; en mode A certaines étapes durent moins de 1 s (appuis rapides) ; échelle d'inconfort (0 = à l'aise, 10 = très mal) peut-être comprise comme une note de satisfaction. Ces résultats décrivent ces séances et ne permettent pas de généraliser.
