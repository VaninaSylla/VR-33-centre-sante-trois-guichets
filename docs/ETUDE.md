# ETUDE (ANI-IA-5089)

Étude mesurée du projet VR-33 : comparer deux modes de déplacement pour une
personne qui découvre à la fois le centre de santé et le casque de réalité virtuelle.

## Question
Lequel des deux modes de déplacement permet à une personne novice de passer les
trois guichets dans l'ordre (accueil, caisse, consultation) avec le moins
d'erreurs et le plus de confort, sans ralentir le parcours ?

## Les deux modes comparés
- **Mode A — téléportation par stations** (touche T) : la personne saute de la
  station de départ vers le guichet suivant, un guichet à la fois.
- **Mode B — déplacement continu au stick** : la personne avance en continu
  dans la pièce.

## Protocole (écrit avant la première séance de l'étude, le 20/12/2026)
- **Cinq personnes** testées, une séance chacune.
- Chaque personne fait **deux passages** : un avec le mode A, un avec le mode B.
  L'ordre des modes est **alterné** d'une personne à l'autre pour limiter
  l'effet d'apprentissage (A-B, B-A, A-B, B-A, A-B).
- Consignes identiques pour tous : prendre un ticket au départ, présenter le
  ticket à l'accueil, aller à la caisse, puis à la consultation. Même pièce,
  même fichier `src/interaction/objets.txt`, même ordre de guichets lu depuis
  `src/interaction/guichets.txt`, même panneau d'interface.
- Chaque personne porte le casque ; une deuxième tête (module réseau) accueille
  la personne et l'oriente si besoin.
- **Variables mesurées** : temps écoulé à chaque étape (prise du ticket,
  accueil, caisse, consultation), temps total, nombre de guichets refusés
  (erreurs de présentation), temps d'image en ms, cadence en images/s, écart
  entre les yeux (IPD), et inconfort ressenti noté par la personne sur une
  échelle de 0 à 10.
- Chaque chiffre est écrit dans `MESURES.md` avec **sa machine, sa méthode et
  sa date**. Les résultats bruts sont gardés dans le dépôt, pas seulement une
  moyenne.

## Déroulé d'une séance
1. Expliquer le parcours et les deux modes à la personne, sans montrer lequel
   sera utilisé en premier.
2. Lancer la mesure du temps d'image sur la machine utilisée (avant le passage).
3. Passage mode A : on note les temps par étape, les erreurs, l'inconfort.
4. Passage mode B : mêmes relevés.
5. Demander à la personne quel mode elle préfère et pourquoi ; noter sa réponse.

## Données déjà disponibles (essais techniques, avant l'étude à 5 personnes)
Voir `MESURES.md` pour le détail machine/méthode/date.
- Paolo, 13/12/2026 : exemple MonProjetVR construit avec Jenga 2.12.1 en 13,58 s ;
  environ 143 images/s mesurées à l'écran, avec une synchronisation verticale
  activée (le chiffre reflète le rythme de l'écran, pas le coût réel du dessin).
- Paolo, 16/12/2026 : IPD 0,050 → 143,8 images/s ; IPD 0,075 → 142,8 images/s ;
  écart inférieur à 1 %.
- Paolo, 16/12/2026 : parcours complet 3/3, 0 erreur, durées 0,60 s / 0,50 s /
  0,50 s (total 1,60 s) — il s'agit d'un test de fonctionnement avec appuis
  rapides, **pas** d'un temps d'usager.
- Paolo, 16/12/2026 : panneau à trois lignes lisible dans les deux yeux ;
  4741 images avec le panneau, 6,942 ms en moyenne.
- Ces essais ne remplacent pas l'étude : les **cinq personnes** restent à tester.

## Limites connues
- La synchronisation verticale fige la cadence autour de 143 images/s : pour
  mesurer le vrai coût du dessin, il faut lire le chronomètre interne du
  programme (`NkChrono` dans `src/main.cpp`).
- Les deux captures IPD n'ont pas la même orientation de tête : on ne peut pas
  en conclure sur l'effet de l'écart des yeux.
- Le kit R3D 1.1.0 n'est pas encore installé sur la machine de Vanina : son
  temps d'image et sa participation à la passation restent à faire.

## Ce qui reste à faire
- Installer le kit et mesurer le temps d'image sur chaque machine.
- Ajouter le son placé de l'appel du numéro au guichet concerné (module interface).
- Passer l'étude avec les cinq personnes et écrire les résultats bruts dans
  `MESURES.md`, puis rédiger `docs/ESSAI.md` pour la personne servie.
