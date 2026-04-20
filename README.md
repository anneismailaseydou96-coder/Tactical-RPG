# Tactical Game

> **Simulation multi-agents de combat autonome en temps réel**
> Projet LIFPROJET — Licence 3 Informatique — Université Claude Bernard Lyon 1



## Sommaire

- [Objectifs du projet](#objectifs-du-projet)
- [Aperçu](#aperçu)
- [Installation](#installation)
- [Utilisation](#utilisation)
- [Organisation du code](#organisation-du-code)
- [Algorithmes et techniques utilisés](#algorithmes-et-techniques-utilisés)
- [Auteurs et encadrement](#auteurs-et-encadrement)

---

## Objectifs du projet

**Tactical Game** est une simulation multi-agents en temps réel dans laquelle deux équipes de 15 agents autonomes s'affrontent sans intervention humaine. Le joueur est **spectateur** : il observe les stratégies qui émergent des décisions individuelles de chaque agent.

Concrètement, le projet démontre :

- **L'autonomie des agents** : chaque agent perçoit son environnement, évalue ses options et agit de sa propre initiative. Aucune unité n'est téléguidée.
- **L'intelligence collective** : les comportements d'équipe (flanquement, concentration de tirs, retraite synchronisée, protection des soigneurs) émergent sans être programmés explicitement.
- **La coordination distribuée** : les agents communiquent via des messages directs et via une carte de chaleur partagée. Un Chef d'équipe diffuse des ordres tactiques mais aucune unité n'est obligée de les suivre aveuglément.
- **La robustesse** : mort du Chef suivie d'une succession automatique, déroute quand une équipe est lourdement défaite, génération de renforts par les bases contrôlées.

Le jeu se joue en **3 rounds** dans un format tournoi. L'équipe qui remporte un round reçoit un bonus de statistiques pour le round suivant. La première à 2 victoires gagne le tournoi. Une équipe peut gagner un round de deux façons : soit par **élimination** de l'adversaire, soit par **domination** du terrain (contrôler ≥ 2 bases pendant 20 secondes consécutives).

---

## Aperçu

La carte : grille 20 × 20 avec une rivière centrale traversée par deux ponts, 4 bases capturables aux stats différentes (FORCE, VITESSE, VIE, SPAWN), des fioles de soin disséminées.

Les agents :

| Rôle | Quantité | Spécialité |
|---|---|---|
| **Guerrier** | 6 par équipe | Combat rapproché, gros PV |
| **Archer** | 5 par équipe | Tir à distance, coups critiques |
| **Soigneur** | 3 par équipe | Restaure les PV des alliés |
| **Chef d'équipe** | 1 par équipe | Coordonne, donne des ordres, buff d'attaque |

Les équipes sont distinguées visuellement par une **cape de couleur** derrière chaque agent et par une **teinte bleutée ou rougeâtre** appliquée sur les modèles 3D.

---

## Installation

### Prérequis

- Un compilateur **C++17** (g++ ≥ 9, clang ≥ 10, ou MSVC 2019+)
- **CMake** ≥ 3.15
- **raylib** ≥ 5.0
- Git

### Installation sur Linux (Ubuntu / Debian)

```bash
# 1. Installer les dépendances système
sudo apt update
sudo apt install build-essential cmake git \
                 libgl1-mesa-dev libx11-dev libxrandr-dev \
                 libxi-dev libxcursor-dev libxinerama-dev \
                 libasound2-dev

# 2. Installer raylib (si pas déjà installé)
git clone https://github.com/raysan5/raylib.git
cd raylib/src
make PLATFORM=PLATFORM_DESKTOP
sudo make install
cd ../..

# 3. Cloner et compiler Tactical Game
git clone https://forge.univ-lyon1.fr/p2307501/lifprojet.git
cd lifprojet
mkdir build && cd build
cmake ..
make -j$(nproc)

# 4. Lancer
./tactical_game
```

### Installation sur macOS

```bash
# Prérequis : Homebrew installé
brew install cmake raylib

git clone https://forge.univ-lyon1.fr/p2307501/lifprojet.git
cd lifprojet
mkdir build && cd build
cmake ..
make -j$(sysctl -n hw.ncpu)
./tactical_game
```

### Installation sur Windows

Avec **MSYS2 / MinGW-w64** :

```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake \
          mingw-w64-x86_64-raylib

git clone https://forge.univ-lyon1.fr/p2307501/lifprojet.git
cd lifprojet
mkdir build && cd build
cmake .. -G "MinGW Makefiles"
mingw32-make
tactical_game.exe
```

Avec **Visual Studio 2019 ou 2022** : ouvrir le dossier avec « Open Folder », Visual Studio détecte automatiquement le `CMakeLists.txt`. Il faut installer raylib séparément (via vcpkg par exemple : `vcpkg install raylib`).

### En cas de problème de compilation

Si raylib n'est pas trouvée par CMake, spécifier son emplacement :

```bash
cmake .. -DCMAKE_PREFIX_PATH=/chemin/vers/raylib
```

Si les modèles 3D ne se chargent pas au lancement, vérifier que le dossier `assets/` est bien copié à côté de l'exécutable dans `build/`. Le jeu retombe automatiquement sur un rendu procédural à base de primitives si les modèles sont absents, donc il reste jouable.

---

## Utilisation

### Lancement

```bash
cd build
./tactical_game
```

Le jeu démarre directement. Les deux équipes apparaissent de part et d'autre de la carte et commencent à se déplacer. Aucune action du joueur n'est nécessaire.

### Commandes

| Touche / Souris | Effet |
|---|---|
| `Espace` | Pause / reprise |
| `Entrée` | Passer au round suivant (écran de transition) |
| Clic gauche sur un agent | Sélectionner un agent, voir ses stats |
| Molette | Zoom avant / arrière |
| Clic droit glissé | Faire pivoter la caméra (orbitale) |
| Clic milieu glissé | Déplacer la caméra (pan) |
| `Échap` | Quitter |

### Observation

Les événements intéressants à observer pendant une partie :

- Le **chiffre jaune** qui apparaît au-dessus d'un agent touché affiche les dégâts subis
- Les **cercles de capture** autour des châteaux changent de couleur selon l'équipe qui les contrôle
- Quand une équipe entre en **déroute**, tous ses agents font demi-tour et courent vers le bord de carte
- Quand le **Chef d'équipe** meurt, un Guerrier allié est promu automatiquement dans les 2 secondes

---

## Organisation du code

Le projet est structuré en **trois couches strictement découplées**. Cette séparation garantit que modifier le rendu ne casse pas l'IA, et vice versa.

```
lifprojet/
├── CMakeLists.txt              # Configuration du build
├── README.md                   # Ce fichier
├── main.cpp                    # Point d'entrée
│
├── logic/                      # ─── COUCHE 1 : LOGIQUE ───
│   ├── Agent.h / .cpp          # Classe abstraite de tout agent
│   ├── Guerrier.h / .cpp       # Rôle combat rapproché
│   ├── Archer.h / .cpp         # Rôle combat à distance
│   ├── Soigneur.h / .cpp       # Rôle soin d'alliés
│   ├── ChefEquipe.h / .cpp     # Rôle coordination + ordres
│   ├── Environnement.h / .cpp  # Monde simulé, boucle update()
│   ├── Base.h / .cpp           # Bases capturables (4 types)
│   ├── GOAPPlanner.h / .cpp    # Planification d'actions
│   ├── InfluenceMap.h / .cpp   # Cartes tactiques DANGER/SUPPORT/STRATEGIC
│   ├── CarteChaleur.h / .cpp   # Communication par stigmergie
│   ├── Pathfinder.h / .cpp     # Algorithme A*
│   └── Message.h               # Types de messages entre agents
│
├── bridge/                     # ─── COUCHE 2 : PONT ───
│   ├── SnapshotBuilder.h       # Convertit l'état logique en snapshot POD
│   └── LogCapture.h            # Redirige std::cout vers le journal UI
│
├── renderer/                   # ─── COUCHE 3 : RENDU ───
│   ├── GameState.h             # Structures de données du snapshot
│   ├── Renderer.h              # Orchestrateur de rendu
│   ├── AgentRenderer3D.h       # Rendu 3D des agents (GLB + capes)
│   ├── TerrainRenderer.h       # Rendu du terrain et de l'eau
│   ├── EffectRenderer.h        # Projectiles, soins, effets visuels
│   ├── UIRenderer.h            # HUD, barres de vie, panneaux latéraux
│   ├── ParticleSystem3D.h      # Système de particules
│   ├── CameraController.h      # Caméra orbitale avec zoom/pan
│   └── RenderConfig.h          # Constantes de couleurs et dimensions
│
├── app/
│   └── GameApp.h               # Boucle principale, gestion du tournoi
│
└── assets/                     # Modèles 3D et textures
    ├── warrior.glb
    ├── archer.glb
    ├── healer.glb
    └── boss.glb
```

### Rôle de chaque couche

**`logic/` (backend pur)** — C'est le cerveau du jeu. Tous les calculs d'IA, les règles, les combats, le pathfinding et les mécaniques de jeu sont ici. Aucun fichier de cette couche n'inclut `raylib.h`. Cette couche peut théoriquement tourner en mode *headless* (sans rendu) pour les tests.

**`bridge/` (adaptateur)** — Un pont minimaliste qui convertit l'état de la logique en une structure de données brute (`GameSnapshot`) que le rendu peut consommer. Aucune logique métier ici, juste du transport.

**`renderer/` (frontend)** — La couche d'affichage 3D basée sur raylib. Elle reçoit un snapshot et dessine ce qu'elle voit. Elle n'a aucune connaissance des règles du jeu ni des algorithmes de décision.

**`app/`** — Contient `GameApp` qui orchestre le tout : boucle principale à 60 Hz, appel à `env.update(dt)`, construction du snapshot, appel au rendu, détection de fin de round.

### Où trouver quoi ?

| Vous cherchez... | Fichier à consulter |
|---|---|
| Le cycle de vie d'un agent (percevoir/décider/agir) | `logic/Agent.cpp` → `miseAjour()` |
| Le scoring des actions (Utility AI) | `logic/Agent.cpp` → `evaluer*()` et `choisirMeilleureAction()` |
| La sélection stochastique (Boltzmann) | `logic/Agent.cpp` → `choisirMeilleureAction()` |
| La planification par objectifs (GOAP) | `logic/GOAPPlanner.cpp` |
| Les ordres du Chef et la succession | `logic/ChefEquipe.cpp`, `logic/Environnement.cpp` → `verifierSuccession()` |
| Le système de déroute | `logic/Environnement.cpp` → `verifierDeroute()` et `retirerAgentsFuis()` |
| Les cartes d'influence (DANGER/SUPPORT/STRATEGIC) | `logic/InfluenceMap.cpp`, `logic/Environnement.cpp` → `recalculerInfluencePerEquipe()` |
| Les messages entre agents | `logic/Message.h`, `logic/Agent.cpp` → `envoyerMessage()`, `recevoirMessage()` |
| La carte de chaleur (stigmergie) | `logic/CarteChaleur.cpp` |
| Le pathfinding A* | `logic/Pathfinder.cpp` |
| Les capes colorées et tint des équipes | `renderer/AgentRenderer3D.h` → `drawCape()`, `teamTint()` |
| La détection de fin de partie | `app/GameApp.h` → `construireSnapshot()` |

---

## Algorithmes et techniques utilisés

| Technique | Utilisée dans | Rôle |
|---|---|---|
| **Utility-Based AI** | `Agent::choisirMeilleureAction()` | Chaque action candidate reçoit un score multicritère (distance, PV, personnalité, contexte). C'est le socle de la décision. |
| **GOAP** (Goal-Oriented Action Planning) | `GOAPPlanner.cpp` | Quand une seule action ne suffit pas, chaîne plusieurs actions pour atteindre un but (ex : se rapprocher → éliminer défenseurs → capturer base). |
| **Sélection Boltzmann** (softmax sampling) | `Agent::choisirMeilleureAction()` | Tire l'action au hasard, pondérée par exp(score / T). Évite le déterminisme pur de l'argmax et produit de la diversité comportementale. |
| **Cartes d'influence** par équipe | `InfluenceMap.cpp` | Trois couches (DANGER, SUPPORT, STRATÉGIQUE) qui guident les fonctions d'évaluation selon le contexte spatial. |
| **Stigmergie** (carte de chaleur) | `CarteChaleur.cpp` | Communication indirecte : les agents déposent de la chaleur aux positions ennemies repérées, le Chef consulte la carte pour décider où engager. |
| **Messages typés** | `Message.h` | Communication directe intra-équipe (`ENNEMI_REPERE`, `BESOIN_AIDE`, `ORDRE_CIBLE`, etc.). |
| **A\*** (Hart-Nilsson-Raphael) | `Pathfinder.cpp` | Plus court chemin sur la grille en contournant eau et obstacles. Chemins mis en cache par agent pour éviter le recalcul. |
| **Déroute collective** | `Environnement::verifierDeroute()` | Bascule d'état pour une équipe perdant ≥ 75 % de ses agents, ou en infériorité 5 contre 1. Les agents concernés fuient vers le bord de carte. |
| **Succession du Chef** | `Environnement::verifierSuccession()` | À la mort du Chef, le Guerrier allié avec les plus hauts PV est promu automatiquement dans les 2 secondes. |

---

## Auteurs et encadrement

**Étudiants (L3 Informatique, Lyon 1)** :

- Ismaila Seydou HANNE
- CHANSON HAUANI
- WOLDEYOHANNES BINYAM EYOB
- ABEBE BEKALU TADELLE

**Encadrant** : Samir AKNINE

**Dépôt** : https://forge.univ-lyon1.fr/p2307501/lifprojet

**Date de soutenance** : 20 avril 2026

---

*Ce projet a été réalisé dans le cadre du module LIFPROJET de Licence 3 Informatique à l'Université Claude Bernard Lyon 1, année universitaire 2025–2026.*