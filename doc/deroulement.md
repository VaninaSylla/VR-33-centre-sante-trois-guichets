# Déroulement de la tâche chronométrée

La visite se mesure étape par étape, pas seulement au total.

1. **Accueil** : le visiteur prend un ticket numéroté. Temps mesuré à cette étape.
2. **Salle d'attente** : le visiteur attend sur les bancs jusqu'à ce que son numéro soit appelé.
3. **Caisse** : le visiteur présente son ticket à la caisse. Chaque guichet l'envoie au suivant.
4. **Salle d'attente** : attente sur les bancs jusqu'au prochain appel.
5. **Salle de consultation** : le visiteur se présente à la consultation, dernier guichet.

Si le visiteur passe les guichets dans le mauvais ordre, le guichet concerné le renvoie vers le bon guichet (lu depuis `donnees/ordre_guichets.txt`). Le son d'appel du numéro est placé au guichet concerné.
