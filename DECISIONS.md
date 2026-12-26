# DECISIONS

## Décision 1 : mode de déplacement (semaine 2)

**Problème** : la personne servie vient pour la première fois dans un centre de santé
et n'a jamais mis de casque. Le déplacement doit être confortable (pas de nausée)
et simple, car elle passe par trois guichets dans l'ordre.

**Option A : déplacement continu au stick**
- Avantages : plus fluide et naturel.
- Inconvénients : risque de mal des transports pour un débutant.

**Option B : téléportation entre des stations (le départ, puis devant chaque guichet)**
- Avantages : peu de risque de nausée, facile à apprendre.
- Inconvénients : moins libre, la personne peut perdre ses repères.

**Choix** : option B, touche T (une station à la fois).

**Raison** : le confort compte autant que la vitesse, et l'ordre des stations suit
celui des guichets.

## Décision 2 : présentation du panneau d'interface (semaine 2)

**Problème** : la personne servie doit savoir quoi faire à chaque étape (prise du
ticket, accueil, caisse, consultation) sans mode d'emploi écrit. Le panneau doit
rester lisible et ne pas encombrer la pièce.

**Option A : un seul panneau qui met à jour son texte selon l'étape en cours**
- Avantages : un seul objet à placer, consigne toujours au bon endroit, peu
  d'encombrement.
- Inconvénients : il faut gérer le changement de texte ; si on le rate, la
  personne peut voir l'étape précédente.

**Option B : un panneau fixe à chaque guichet**
- Avantages : l'information est au bon endroit physique, pas de mise à jour.
- Inconvénients : trois objets à placer et à lire, la pièce est encombrée,
  information redondante.

**Choix** : option A (un seul panneau qui suit l'étape).

**Raison** : une seule consigne visible à la fois, moins d'encombrement, cohérent
avec un parcours linéaire accueil -> caisse -> consultation.

## Décision 3 : format du fichier de l'ordre des guichets (semaine 2)

**Problème** : l'ordre des guichets doit être lu dans un fichier et non écrit dans le code,
et un guichet doit renvoyer vers le bon en cas d'erreur.

**Option A** : un fichier texte simple, une ligne par guichet (numéro;nom).
Facile à écrire et à relire, sans bibliothèque. Peu extensible.

**Option B** : un fichier JSON. Extensible (positions, sons) mais plus lourd à lire.

**Choix** : option A (à confirmer avec l'équipe).

**Raison** : pour trois guichets, un texte suffit ; le renvoi se calcule à partir de l'ordre.

## Décision 4 : quel son d'appel garder dans main.cpp (semaine 3)

**Problème** : Vanina et moi avons chacun écrit un son d'appel du numéro, et les deux versions de main.cpp se sont heurtées à la fusion.

**Option A : le son du module interface (Vanina)** : un bip généré, positionné au guichet, branché dans main.cpp. Avantage : c'est son module, un seul moteur audio initialisé. Inconvénient : positions écrites dans le code, orientation de la tête non envoyée au moteur, pas de HRTF.

**Option B : mon son (branche paolo, commit 9feac6f)** : accord de deux notes avec HRTF synthétique, positions lues dans objets.txt, position et orientation de la tête envoyées. Inconvénient : j'ai entendu un bip des deux côtés, le placement n'est pas démontré.

**Choix** : option A dans main.cpp ; l'option B reste dans l'historique de la branche paolo pour la comparer.

**Raison** : éviter deux moteurs audio et ne pas écraser le module d'une coéquipière. Aucune des deux versions n'a prouvé le placement du son : à confirmer avec l'équipe.

## Décision 4 : quel son d'appel garder dans main.cpp (semaine 3)

**Problème** : Vanina et moi avons chacun écrit un son d'appel du numéro, et les deux versions de main.cpp se sont heurtées à la fusion.

**Option A : le son du module interface (Vanina)** : un bip généré, positionné au guichet, branché dans main.cpp. Avantage : c'est son module, un seul moteur audio initialisé. Inconvénient : positions écrites dans le code, orientation de la tête non envoyée au moteur, pas de HRTF.

**Option B : mon son (branche paolo, commit 9feac6f)** : accord de deux notes avec HRTF synthétique, positions lues dans objets.txt, position et orientation de la tête envoyées. Inconvénient : j'ai entendu un bip des deux côtés, le placement n'est pas démontré.

**Choix** : option A dans main.cpp ; l'option B reste dans l'historique de la branche paolo pour la comparer.

**Raison** : éviter deux moteurs audio et ne pas écraser le module d'une coéquipière. Aucune des deux versions n'a prouvé le placement du son : à confirmer avec l'équipe.

## Décision 5 : optimiser en factorisant les calculs plutôt qu'en éliminant des objets (semaine 4)

**Problème** : en stéréo, la scène coûte deux fois plus qu'en mono (x2,08 mesuré). Il faut réduire le coût du dessin côté processeur sans changer l'image.

**Option A** : factoriser (niveau 1) : constantes de l'œil calculées une fois par image, 8 coins de boîte transformés une fois au lieu de 24.

**Option B** : en plus de A, éliminer les boîtes entièrement hors du champ de vision (niveau 2).

**Choix** : option A, niveau 1 par défaut (--optim 1) ; le niveau 2 reste disponible dans le programme comme essai.

**Raison** : mesuré sur ma machine (voir MESURES.md) : A réduit la scène de 40,9 % (charge 1) et 44,1 % (charge 8) ; B n'apporte rien (0,0541 contre 0,0527 ms en face des objets ; 0,0143 contre 0,0147 ms de dos, plages de passages qui se recouvrent), le test d'élimination coûtant autant que ce qu'il évite. Le nombre de lignes tracées est identique (138 par image), donc l'image est la même. Limites : construction Debug, processeur seulement, scène simple.
