# Le ticket numéroté

## Rôle
À son arrivée, le visiteur prend un ticket numéroté qu'il tient en main et qu'il présente à chaque guichet. Le ticket matérialise sa place dans la file et le guichet appelé.

## Contenu du ticket
- un numéro entier (attribué par l'accueil) ;
- le guichet courant où le visiteur doit se présenter ;
- l'étape accomplie (accueil, caisse ou consultation).

## Règles
- Le ticket est présenté à chaque guichet avant d'être servi.
- Chaque guichet vérifie que le visiteur est attendu à cette étape (voir `src/guichets.cpp`).
- Si le visiteur se présente au mauvais guichet, le guichet le renvoie vers le bon.
- Le numéro est appelé à voix haute depuis le guichet concerné, avec un son spatialisé placé au guichet.
- Entre deux appels, le visiteur attend sur les bancs de la salle d'attente.
