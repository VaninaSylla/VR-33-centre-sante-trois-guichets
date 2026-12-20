# VR-33 - Le centre de santé et ses trois guichets

## Sujet
Rebâtir en réalité virtuelle, au mètre, une pièce réelle : le centre de santé de quartier avec ses trois guichets.

## Tâche chronométrée
Passer à l'accueil, puis à la caisse, puis en salle de consultation, **dans cet ordre**. La personne vient pour la première fois et ne sait pas par où commencer : elle prend un ticket numéroté, se présente aux guichets dans l'ordre, et chaque guichet l'envoie au suivant. Son numéro est appelé à voix haute, depuis le guichet concerné. Elle attend sur les bancs de la salle d'attente entre deux appels.

## Ce qui est propre à ce sujet
- l'ordre des guichets est lu dans un fichier ;
- un guichet renvoie vers le bon guichet en cas d'erreur de passage ;
- un ticket numéroté est tenu en main et présenté à chaque guichet ;
- l'appel du numéro émet un son placé au guichet concerné ;
- les bancs de la salle d'attente sont le lieu où l'on attend d'être appelé ;
- le temps se mesure **étape par étape**, pas seulement au total.

## Équipe (trinôme)
- NGONO NGUIETSI VANINA SYLLA (ngonovaninaviky@gmail.com) cette branche
- BILOA ABADJECK PAOLO VALERY STELANE
- ESSOUCK IRIS CLARA

## Jalons
- Jalon 1 : 30 nov. – 06 déc. 2026
- Jalon 2 : 07 déc. – 13 déc. 2026 (ce dépôt)
- Jalon 3 : 14 déc. – 20 déc. 2026
- Jalon 4 : 21 déc. – 27 déc. 2026
- Jalon 5 : 28 déc. 2026 – 03 janv. 2027
- Jalon 6 : 04 janv. – 10 janv. 2027

## Prérequis éthique (S1)
Obtenir l'accord du centre avant toute mesure ou photo. Aucune personne soignée sur les photos. Sans cet accord, l'équipe change de sujet dès la première semaine.

## Construction
- Kit graphique : **R3D 1.1.0** (un seul kit, contient NKXR), placé dans `Kits/R3D` (dossier ignoré par Git).
- Jenga 2.12.1 avec le compilateur clang 18 / libc++ fourni par NKCode 1.7.2.
- Construire : `jenga build`, puis lancer : `jenga run`.
