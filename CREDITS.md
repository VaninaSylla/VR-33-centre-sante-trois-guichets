# CREDITS

Tout ce que l'équipe n'a pas fait elle-même, avec sa source.

## Outils et kits
- Kit R3D 1.1.0 (NKXR, NKRenderer, NKRHI, NKAudio) : Nkentseu / Rihen Universe.
  Source : https://github.com/Rihen-Universe/Nkentseu-Kits/releases/tag/r3d-v1.1.0
- Jenga et NKCode (version 1.7.2 ou plus récente) : Nkentseu.

## Modèles 3D, images, sons
- [à compléter : chaque fichier importé avec sa source et sa licence]

## Textes
- Le sujet et le cadre du projet : plateforme Rihen, projet de décembre en VR.
- Exemple MonProjetVR du kit R3D 1.1.0 (auteur : TEUGUIA TADJUIDJE Rodolf Séderis,
  Rihen) : base de VR33.jenga et de src/main.cpp. Source : kit R3D 1.1.0,
  Exemples/MonProjetVR.
- src/interaction/guichets.txt et la décision 3 de DECISIONS.md : rédigés par Paolo.
- src/main.cpp (objets lus depuis un fichier, téléportation, saisie) et
  src/interaction/objets.txt : rédigés par Paolo, à partir de l'exemple MonProjetVR
  du kit R3D.
- src/interface/interface.cpp et interface.h (texte du panneau, position du son,
  chrono par étape) : rédigés par Vanina.


- Paolo, 16/12/2026 : correction BOM et avertissements, notes de mesures, code du panneau de src/main.cpp .

- Claude (Anthropic), 18/12/2026 : code du son placé (appel du numéro) dans src/main.cpp, d'après les en-têtes NKAudio du kit (Paolo).

- Claude (Anthropic), 18/12/2026 : code du son placé (appel du numéro) dans src/main.cpp, d'après les en-têtes NKAudio du kit (Paolo).

- Claude (Anthropic), 20/12/2026 : code de la comparaison de prédiction de pose (options --pose et --sans-prediction) dans src/main.cpp (Paolo).
- src/main.cpp (jalon 4 : options --mono, --charge et --optim, médiane et 95e centile, calcul de la lettre du panneau) et outils/mesurer.ps1 : rédigés avec l'aide de Claude (Anthropic), relus, compilés et testés par Paolo sur sa machine.
- Décision 5 de DECISIONS.md, journal de la semaine 4 et section de MESURES.md du jalon 4 : rédigés avec l'aide de Claude (Anthropic) à partir de mes mesures, relus et validés par Paolo.
