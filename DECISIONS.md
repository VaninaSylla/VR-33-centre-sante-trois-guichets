# DECISIONS

## Décision 1 : mode de déplacement (semaine 2)

**Problème** : la personne servie vient pour la première fois dans un centre de santé
et n'a jamais mis de casque. Le déplacement doit être confortable (pas de nausée)
et simple à comprendre, car elle passe par trois guichets dans l'ordre.

**Option A : téléportation** (on pointe un endroit, on s'y retrouve)
- Avantages : peu de risque de nausée, facile à apprendre.
- Inconvénients : moins naturel, la personne peut perdre ses repères.

**Option B : déplacement continu au stick**
- Avantages : plus fluide et naturel.
- Inconvénients : risque de mal des transports pour un débutant.

**Choix** : téléportation (à confirmer avec l'équipe).

<<<<<<< HEAD
**Raison** : le confort compte autant que la vitesse, et la personne servie est novice.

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
=======
**Raison** : le confort compte autant que la vitesse, et la personne servie est novice.
>>>>>>> paolo

## Décision 2 : format du fichier de l'ordre des guichets (semaine 2)

**Problème** : l'ordre des guichets doit être lu dans un fichier et non écrit dans le code,
et un guichet doit renvoyer vers le bon en cas d'erreur.

**Option A** : un fichier texte simple, une ligne par guichet (numéro;nom).
Facile à écrire et à relire, sans bibliothèque. Peu extensible.

**Option B** : un fichier JSON. Extensible (positions, sons) mais plus lourd à lire.

**Choix** : option A (à confirmer avec l'équipe).

**Raison** : pour trois guichets, un texte suffit ; le renvoi se calcule à partir de l'ordre.

## Décision 2 : format du fichier de l'ordre des guichets (semaine 2)

**Problème** : l'ordre des guichets doit être lu dans un fichier et non écrit dans le code,
et un guichet doit renvoyer vers le bon en cas d'erreur.

**Option A** : un fichier texte simple, une ligne par guichet (numéro;nom).
Facile à écrire et à relire, sans bibliothèque. Peu extensible.

**Option B** : un fichier JSON. Extensible (positions, sons) mais plus lourd à lire.

**Choix** : option A (à confirmer avec l'équipe).

**Raison** : pour trois guichets, un texte suffit ; le renvoi se calcule à partir de l'ordre.

## Décision 3 : mode de déplacement, téléportation par stations (semaine 2)

**Problème** : la personne servie n'a jamais mis de casque : le déplacement doit être confortable
et simple, et la tâche passe par trois guichets dans l'ordre.

**Option A** : déplacement continu (on avance en continu). Fluide, mais risque de nausée pour un débutant.

**Option B** : téléportation entre des stations (le départ, puis devant chaque guichet). Peu de risque
de nausée, facile à apprendre, mais moins libre.

**Choix** : option B, touche T (une station à la fois).

**Raison** : le confort compte autant que la vitesse ; l'ordre des stations suit celui des guichets.

## Décision 3 : mode de déplacement, téléportation par stations (semaine 2)

**Problème** : la personne servie n'a jamais mis de casque : le déplacement doit être confortable
et simple, et la tâche passe par trois guichets dans l'ordre.

**Option A** : déplacement continu. Fluide, mais risque de nausée pour un débutant.

**Option B** : téléportation entre des stations (le départ, puis devant chaque guichet). Peu de risque
de nausée, facile à apprendre, mais moins libre.

**Choix** : option B, touche T (une station à la fois).

**Raison** : le confort compte autant que la vitesse ; l'ordre des stations suit celui des guichets.
