// ============================================================================
// ENVIRONNEMENT.CPP — Le monde du jeu
// ============================================================================
// MODIFIE : Integration InfluenceMap
//   - Constructeur : initialiser influenceMap
//   - recalculerInfluence() : recalcul a chaque tour
//   - executerTour() : Phase 2.5 avant la phase IA
// ============================================================================

#include "Environnement.h"
#include "Agent.h"
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include "ChefEquipe.h"
#include "ChefEquipe.h"
#include "Guerrier.h"
#include "Archer.h"
#include "Soigneur.h"
using namespace std;

// ============================================================================
// CONSTRUCTEUR — Terrain avec riviere large et lac
// ============================================================================
Environnement::Environnement(int l, int h, int p)
    : largeur(l), hauteur(h), profondeur(p),
      toursDominationEq1(0), toursDominationEq2(0)
{
    // ── Grille de terrain ───────────────────────────────────────────────
    grilleTerrain.resize(hauteur, std::vector<TerrainType>(largeur, TerrainType::HERBE));

    for (int i = 0; i < 20; i++) {
    int rx = rand() % largeur;
    int ry = rand() % hauteur;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            int px = rx+dx, py = ry+dy;
            if (px >= 0 && px < largeur && py >= 0 && py < hauteur)
                grilleTerrain[py][px] = TerrainType::ROCHE;
        }
}
        
    // Fleurs eparses
    for (int i = 0; i < 30; i++) {
        int fx = rand() % largeur;
        int fy = rand() % hauteur;
        if (grilleTerrain[fy][fx] == TerrainType::HERBE)
            grilleTerrain[fy][fx] = TerrainType::FLEUR;
    }

    addBases(3);
    addArbres(40);

    // ── Initialiser la carte d'influence ──────────────────────
    influenceMap.initialiser(largeur, hauteur, 2.0f);

    // ── Collectibles : 5 bonus de vie sur la carte ──────────────────────
    spawnCollectibles(5);
}

Environnement::~Environnement() {
    for (Agent* a : agents) delete a;
    agents.clear(); agentsMap.clear();
}

// ============================================================================
// GESTION DES AGENTS
// ============================================================================
void Environnement::ajouterAgent(Agent* a)
    {
        if (!a || agentsMap.count(a->getId())) return;
        agents.push_back(a);
        agentsMap[a->getId()] = a;
        a->setEnvironnement(this);
        
        // Offset de formation unique basé sur l'ID
        int idx = agents.size() - 1;
        float angle = (float)idx * 0.8f;
        float rayon = 0.8f + (idx / 5) * 0.6f;
        a->setOffsetFormation(cosf(angle) * rayon, sinf(angle) * rayon);
    }

    
void Environnement::supprimerAgent(int id) {
    auto itMap = agentsMap.find(id);
    if (itMap == agentsMap.end()) return;
    for (auto it = agents.begin(); it != agents.end(); ++it) {
        if ((*it)->getId() == id) { delete *it; agents.erase(it); break; }
    }
    agentsMap.erase(itMap);
}

Agent* Environnement::getAgentParId(int id) {
    auto it = agentsMap.find(id);
    return (it != agentsMap.end()) ? it->second : nullptr;
}

void Environnement::diffuserMessage(const Message& m) { fileMessages.push_back(m); }

std::vector<Agent*> Environnement::getAgentsProches(float x, float y, float z, float rayon) {
    std::vector<Agent*> res;
    float r2 = rayon * rayon;
    for (Agent* a : agents) {
        if (!a || a->estMort()) continue;
        float dx=a->getX()-x, dy=a->getY()-y, dz=a->getZ()-z;
        float d2 = dx*dx+dy*dy+dz*dz;
        if (d2 <= r2 && d2 > 0.001f) res.push_back(a);
    }
    return res;
}

std::vector<Agent*> Environnement::getAgentsDansEquipe(int equipe) {
    std::vector<Agent*> res;
    for (Agent* a : agents)
        if (a && !a->estMort() && a->getEquipe() == equipe) res.push_back(a);
    return res;
}

// ── Cartes de chaleur ───────────────────────────────────────────────────
void Environnement::deposerChaleur(int eq, float x, float y, float z, float i) {
    cartesChaleur[eq].deposerChaleur(x, y, z, i);
}
float Environnement::getIntensiteMenace(int eq, float x, float y, float z) const {
    auto it = cartesChaleur.find(eq);
    return (it == cartesChaleur.end()) ? 0.0f : it->second.getIntensiteA(x, y, z);
}
bool Environnement::trouverZoneDangereuse(int eq, float& ox, float& oy, float& oz) const {
    auto it = cartesChaleur.find(eq);
    return (it != cartesChaleur.end()) && it->second.trouverZonePlusDangereuse(ox, oy, oz);
}
void Environnement::afficherCarteChaleur(int eq) const {
    auto it = cartesChaleur.find(eq);
    if (it != cartesChaleur.end()) it->second.afficher();
}

// ============================================================================
// NOUVEAU : RECALCUL DE LA CARTE D'INFLUENCE
// ============================================================================
// Appelee au DEBUT de executerTour(), AVANT la phase IA.
// Reinitialise puis remplit les 3 couches a partir de l'etat courant.
// ============================================================================
void Environnement::recalculerInfluence() {
    influenceMap.reinitialiser();

    // ── Couche DANGER : chaque agent est un danger pour l'equipe ennemie ──
    for (const Agent* a : agents) {
        if (!a || a->estMort()) continue;

        // Cet agent represente du danger pour l'equipe adverse
        float intensity = 1.0f + (float)a->getStats().attaque / 20.0f;
        influenceMap.ajouterDanger(a->getX(), a->getY(), intensity, 4);
    }

    // ── Couche SUPPORT : chaque agent vivant genere du support ────────────
    for (const Agent* a : agents) {
        if (!a || a->estMort()) continue;
        influenceMap.ajouterSupport(a->getX(), a->getY(), 1.0f, 3);
    }

    // ── Couche STRATEGIQUE : bases non-capturees ou ennemies ──────────────
    for (const Base& b : bases) {
        float strat = (b.getEquipe() == 0) ? 1.5f : 2.0f;
        influenceMap.ajouterStrategique(b.getX(), b.getY(), strat, 5);
    }
}

// ============================================================================
// POSITION VALIDE ET CASE LIBRE
// ============================================================================
bool Environnement::estPositionValide(float x, float y, float z) const {
    return x >= 0 && x < largeur && y >= 0 && y < hauteur && z >= 0 && z < profondeur;
}

bool Environnement::estEau(float x, float y) const {
    (void)x; (void)y;
    return false; 
}

bool Environnement::estCaseLibre(float x, float y, float z) const {
    if (!estPositionValide(x, y, z)) return false;

    int ix = (int)std::round(x);
    int iy = (int)std::round(y);
    if (ix >= 0 && ix < largeur && iy >= 0 && iy < hauteur) {
        TerrainType t = grilleTerrain[iy][ix];
        if (t == TerrainType::ROCHE)
            return false;
    }

    for (const Agent* a : agents) {
        if (!a || a->estMort()) continue;
    if (abs(a->getX()-x) < 1.0f && abs(a->getY()-y) < 1.0f)
        return false;    }
    return true;
}

// ============================================================================
// BOUCLE DE SIMULATION — MODIFIEE : Phase 2.5 InfluenceMap
// ============================================================================
// ============================================================================
// BOUCLE TEMPS REEL — appelee chaque frame avec dt
// ============================================================================
void Environnement::verifierSuccessionChef()
    {
        for (int eq = 1; eq <= 2; eq++)
            {
                bool aUnChef = false;
                for (Agent* a : agents)
                    if (a && !a->estMort() && a->getEquipe() == eq && dynamic_cast<ChefEquipe*>(a))
                        { aUnChef = true; break; }

                if (!aUnChef)
                    {
                        // Trouver le guerrier avec le plus de PV
                        Agent* meilleur = nullptr;
                        int pvMax = 0;
                        for (Agent* a : agents)
                            if (a && !a->estMort() && a->getEquipe() == eq
                                && !dynamic_cast<ChefEquipe*>(a))
                                if (a->getPv() > pvMax) { pvMax = a->getPv(); meilleur = a; }

                        if (meilleur)
                            {
                                // Créer un nouveau chef à la position du meilleur agent
                                int newId = meilleur->getId();
                                float nx = meilleur->getX(), ny = meilleur->getY();

                                // Supprimer l'ancien agent
                                supprimerAgent(newId);

                                // Créer le nouveau chef avec le même ID
                                ChefEquipe* nouveauChef = new ChefEquipe(newId, eq, nx, ny, 0.0f);
                                nouveauChef->recevoirSoin(pvMax - nouveauChef->getPv());
                                ajouterAgent(nouveauChef);

                                cout << "Equipe " << eq << " : Agent " << newId
                                     << " devient le nouveau chef !" << endl;
                            }
                    }
            }
    }


void Environnement::update(float dt) {
    // Phase 1 : Messages (chaque frame)
    for (const auto& msg : fileMessages) {
        Agent* emetteur = getAgentParId(msg.emetteurId);
        if (!emetteur || emetteur->estMort()) continue;
        for (Agent* a : agents)
            if (a && !a->estMort() && a->getId() != msg.emetteurId
                && a->getEquipe() == emetteur->getEquipe())
                a->recevoirMessage(msg);
    }
    fileMessages.clear();

    // Phase 2 : Decroissance chaleur (toutes les 1s)
    timerChaleur += dt;
    if (timerChaleur >= 1.0f) {
        for (auto& p : cartesChaleur) p.second.decroitreTour();
        timerChaleur = 0.0f;
    }

    // Phase 3 : Influence map (toutes les 0.5s)
    timerInfluence += dt;
    if (timerInfluence >= 0.5f) {
        recalculerInfluence();
        timerInfluence = 0.0f;
    }

    // Phase 4 : IA de chaque agent (chaque frame, avec dt)
    for (Agent* a : agents)
        if (a && !a->estMort()) a->miseAjour(dt);

    // Phase 5 : Nettoyage morts
    for (size_t i = 0; i < agents.size(); ) {
        if (agents[i]->estMort()) {
            int mid = agents[i]->getId();
            delete agents[i]; agentsMap.erase(mid);
            agents.erase(agents.begin() + i);
        } else ++i;
    }

    // Phase 4.5 : Succession du chef
    verifierSuccessionChef();

    // Phase 6 : Collectibles (toutes les 0.5s)
    timerCollect += dt;
    if (timerCollect >= 0.5f) {
        verifierRamassage();
        respawnCollectibles();
        timerCollect = 0.0f;
    }

    // Phase 7 : Bases (toutes les 0.5s)
    timerBases += dt;
    if (timerBases >= 0.5f) {
        verifierCaptures();
        appliquerBonusBases();
        verifierVictoireParBases();
        timerBases = 0.0f;
    }

    // Phase 8 : Effets visuels (chaque frame)
    mettreAjourEffets(dt);
}

// Compatibilite : wrapper tour par tour
void Environnement::executerTour() {
    update(0.6f);
}



// ============================================================================
// EFFETS VISUELS
// ============================================================================
void Environnement::mettreAjourEffets(float deltaTime) {
    for (auto& fx : effetsActifs)
        fx.remainingLife -= deltaTime;
    effetsActifs.erase(
        std::remove_if(effetsActifs.begin(), effetsActifs.end(),
            [](const LogicVisualEffect& fx) { return fx.remainingLife <= 0.0f; }),
        effetsActifs.end());
}

// ============================================================================
// BASES — Evitent l'eau
// ============================================================================
// ============================================================================
// BASES — Placement symetrique (1 par cote + 1 au centre pres d'un pont)
// ============================================================================
// L'ancien placement mettait 2 bases du meme cote de la riviere, ce qui
// donnait une victoire par domination quasi-immediate a l'equipe favorisee.
// ============================================================================
void Environnement::addBases(int n) {
    if (n >= 3) {
        float b0x = 4.0f, b0y = hauteur / 2.0f;
        if (estEau(b0x, b0y)) b0x = 3.0f;
        bases.push_back(Base(0, b0x, b0y, 0.0f, TypeBase::FORCE));

        float b1x = largeur / 2.0f, b1y = hauteur * 3.0f / 4.0f;
        if (estEau(b1x, b1y))
            for (int dx = 0; dx <= 3; dx++) {
                if (!estEau(b1x+dx, b1y)) { b1x+=dx; break; }
                if (!estEau(b1x-dx, b1y)) { b1x-=dx; break; }
            }
        bases.push_back(Base(1, b1x, b1y, 0.0f, TypeBase::VITESSE));

        float b2x = largeur - 4.0f, b2y = hauteur / 2.0f;
        if (estEau(b2x, b2y)) b2x = largeur - 3.0f;
        bases.push_back(Base(2, b2x, b2y, 0.0f, TypeBase::VIE));

        // Base SPAWN au centre haut si n >= 4, sinon on en ajoute une
        // Pour 3 bases : on peut garder 3 ou passer a 4
        // Ici on ajoute une 4e base SPAWN
        float b3x = largeur / 2.0f, b3y = hauteur / 4.0f;
        if (estEau(b3x, b3y))
            for (int dx = 0; dx <= 3; dx++) {
                if (!estEau(b3x+dx, b3y)) { b3x+=dx; break; }
                if (!estEau(b3x-dx, b3y)) { b3x-=dx; break; }
            }
        bases.push_back(Base(3, b3x, b3y, 0.0f, TypeBase::SPAWN));
    }
}

void Environnement::addArbres(int n) {
    for (int i = 0; i < n; i++) {
        float ax = (float)(rand() % largeur);
        float ay = (float)(rand() % hauteur);
        bool bad = false;

        for (const Base& b : bases) {
            float dx=ax-b.getX(), dy=ay-b.getY();
            if (std::sqrt(dx*dx+dy*dy) < 3.5f) { bad = true; break; }
        }
        if (!bad && estEau(ax, ay)) bad = true;

        if (!bad) arbres.push_back({ax, ay, 0.0f});
    }
}

// ── Captures ────────────────────────────────────────────────────────────
void Environnement::verifierCaptures() {
    for (Base& base : bases) {
        int c1 = 0, c2 = 0;
        for (const Agent* a : agents) {
            if (!a || a->estMort()) continue;
            float dx = a->getX()-base.getX(), dy = a->getY()-base.getY();
            if (std::sqrt(dx*dx+dy*dy) <= base.getRayonCapture()) {
                if (a->getEquipe() == 1) c1++;
                else if (a->getEquipe() == 2) c2++;
            }
        }

        bool ennemyPresent = (c1 > 0 && c2 > 0);

        // Si les deux equipes sont presentes → base contestee → liberer
        if (ennemyPresent && base.estCapturee()) {
            base.liberer();
            continue;
        }

        int equipePresente = (c1 > 0) ? 1 : (c2 > 0 ? 2 : 0);
        base.updateCapture(timerBases, equipePresente, ennemyPresent);
    }
}

void Environnement::spawnnerAgent(const Base& base)
    {
        // Chercher si le chef de l'équipe est dans la base
        ChefEquipe* chef = nullptr;
        for (Agent* a : agents)
            {
                if (!a || a->estMort() || a->getEquipe() != base.getEquipe()) continue;
                ChefEquipe* c = dynamic_cast<ChefEquipe*>(a);
                if (!c) continue;
                float dx = a->getX()-base.getX(), dy = a->getY()-base.getY();
                if (std::sqrt(dx*dx+dy*dy) <= base.getRayonCapture())
                    { chef = c; break; }
            }

        // Compter les types dans l'équipe
        int nbGuerriers=0, nbArchers=0, nbSoigneurs=0, nbChefs=0, nbEnnemis=0;
        for (Agent* a : agents)
            {
                if (!a || a->estMort()) continue;
                if (a->getEquipe() == base.getEquipe())
                    {
                        if (dynamic_cast<Guerrier*>(a))    nbGuerriers++;
                        else if (dynamic_cast<Archer*>(a)) nbArchers++;
                        else if (dynamic_cast<Soigneur*>(a)) nbSoigneurs++;
                        else if (dynamic_cast<ChefEquipe*>(a)) nbChefs++;
                    }
                else nbEnnemis++;
            }

        Agent* clone = nullptr;
        float nx = base.getX() + ((rand()%3)-1) * 0.8f;
        float ny = base.getY() + ((rand()%3)-1) * 0.8f;
        if (!estPositionValide(nx, ny) || estEau(nx, ny)) return;

        if (chef)
            {
                // Chef dans la base → spawn intelligent
                if (nbChefs == 0)
                    clone = new ChefEquipe(prochainIdAgent++, base.getEquipe(), nx, ny);
                else if (nbSoigneurs == 0 && nbGuerriers > 0)
                    clone = new Soigneur(prochainIdAgent++, base.getEquipe(), nx, ny);
                else if (nbEnnemis > nbGuerriers + nbArchers)
                    clone = new Guerrier(prochainIdAgent++, base.getEquipe(), nx, ny);
                else if (nbArchers < nbGuerriers / 2)
                    clone = new Archer(prochainIdAgent++, base.getEquipe(), nx, ny);
                else
                    clone = new Guerrier(prochainIdAgent++, base.getEquipe(), nx, ny);
            }
        else
            {
                // Pas de chef dans la base → clone de l'agent le plus proche
                Agent* modele = nullptr;
                float distMin = 1e9f;
                for (Agent* a : agents)
                    {
                        if (!a || a->estMort() || a->getEquipe() != base.getEquipe()) continue;
                        if (dynamic_cast<ChefEquipe*>(a)) continue; // pas de clone de chef
                        float dx = a->getX()-base.getX(), dy = a->getY()-base.getY();
                        float d = std::sqrt(dx*dx+dy*dy);
                        if (d < distMin) { distMin = d; modele = a; }
                    }
                if (!modele) return;
                clone = modele->creerClone(prochainIdAgent++, nx, ny);
            }

        if (clone)
            {
                ajouterAgent(clone);
                std::cout << "[MAP] SPAWN agent #" << clone->getId() << " equipe " << base.getEquipe() << std::endl;
            }
    }

// ── Bonus bases ─────────────────────────────────────────────────────────
void Environnement::appliquerBonusBases() {
    // Reset tous les bonus
    for (Agent* a : agents) {
        if (a && !a->estMort()) {
            a->setBonusAttaque(1.0f);
            a->setBonusDefense(0.0f);
            a->resetBonusVitesse();
        }
    }

    for (Base& base : bases) {
        if (!base.estCapturee() || base.getEquipe() == 0) continue;

        // Spawn : declenche independamment de la position des agents
        if (base.updateSpawn(0.5f)) {
            spawnnerAgent(base);
        }

        // Buffs positionnels : agent doit etre dans rayon * 1.5
        for (Agent* a : agents) {
            if (!a || a->estMort() || a->getEquipe() != base.getEquipe()) continue;

            // Pour FORCE/VITESSE/VIE : dans le rayon * 1.5 de la base
            // Pour SPAWN : pas de condition de position pour buff
            float dx = a->getX()-base.getX(), dy = a->getY()-base.getY();
            float dist = std::sqrt(dx*dx+dy*dy);
            bool dansRayon = (dist <= base.getRayonCapture() * 1.5f);

            switch (base.getType()) {
                case TypeBase::FORCE:
                    if (dansRayon)
                        a->setBonusAttaque(base.getBonusMoral());
                    break;
                case TypeBase::VITESSE:
                    if (dansRayon)
                        a->setBonusVitesse(1.35f);
                    break;
                case TypeBase::VIE:
                    if (dansRayon && a->getPv() < a->getPvMax())
                        a->recevoirSoin(base.getRegenParTour());
                    break;
                case TypeBase::SPAWN:
                    break;
            }
        }
    }

    // Appliquer le bonus vitesse effectif
    for (Agent* a : agents) {
        if (a && !a->estMort())
            a->applyBonusVitesse();
    }
}

// ── Victoire domination ─────────────────────────────────────────────────
int Environnement::verifierVictoireParBases() {
    int basesEq1 = 0, basesEq2 = 0;
    for (Base& base : bases) {
        if (base.getEquipe() == 1) basesEq1++;
        else if (base.getEquipe() == 2) basesEq2++;
        base.incrementerTours();
    }

    if (basesEq1 >= 2) {
        toursDominationEq1++;
        toursDominationEq2 = 0;
        if (toursDominationEq1 >= TOURS_POUR_VICTOIRE) {
            return 1;
        }
    }
    else if (basesEq2 >= 2) {
        toursDominationEq2++;
        toursDominationEq1 = 0;
        if (toursDominationEq2 >= TOURS_POUR_VICTOIRE) {
            return 2;
        }
    }
    else {
        toursDominationEq1 = 0;
        toursDominationEq2 = 0;
    }
    return 0;
}

// ============================================================================
// COLLECTIBLES — Bonus de vie ramassables
// ============================================================================

void Environnement::spawnCollectibles(int n) {
    for (int i = 0; i < n; i++) {
        int attempts = 0;
        float cx, cy;
        bool ok = false;

        while (attempts < 30 && !ok) {
            cx = 1.0f + (float)(rand() % (largeur - 2));
            cy = 1.0f + (float)(rand() % (hauteur - 2));
            ok = true;

            // Eviter l'eau
            if (estEau(cx, cy)) { ok = false; attempts++; continue; }

            // Eviter les bases (rayon 3)
            for (const Base& b : bases) {
                float dx = cx - b.getX(), dy = cy - b.getY();
                if (std::sqrt(dx*dx + dy*dy) < 3.0f) { ok = false; break; }
            }

            // Eviter les autres collectibles (rayon 2)
            for (const Collectible& c : collectibles) {
                float dx = cx - c.x, dy = cy - c.y;
                if (std::sqrt(dx*dx + dy*dy) < 2.0f) { ok = false; break; }
            }

            attempts++;
        }

        if (ok) {
            // Bonus entre 20 et 40 PV
            int bonus = 20 + rand() % 21;
            collectibles.push_back(Collectible(prochainCollectibleId++, cx, cy, bonus));
        }
    }
}

void Environnement::verifierRamassage() {
    for (Collectible& c : collectibles) {
        if (!c.actif) continue;

        for (Agent* a : agents) {
            if (!a || a->estMort()) continue;

            float dx = a->getX() - c.x, dy = a->getY() - c.y;
            float dist = std::sqrt(dx*dx + dy*dy);

            if (dist < 1.0f) {
                // Ramasser le collectible
                a->recevoirSoin(c.pvBonus);
                std::cout << "Agent " << a->getId() << " ramasse un bonus (+"
                          << c.pvBonus << " PV)!" << std::endl;

                // Effet visuel de soin
                LogicVisualEffect fx;
                fx.type = LogicEffectType::SOIN_ZONE;
                fx.startX = c.x; fx.startY = c.y;
                fx.endX = c.x; fx.endY = c.y;
                fx.r = 50; fx.g = 255; fx.b = 100; fx.a = 255;
                fx.remainingLife = 1.8f;
                fx.totalLife = 1.8f;
                fx.equipe = a->getEquipe();
                ajouterEffet(fx);

                c.actif = false;
                c.toursAvantRespawn = RESPAWN_DELAY;
                break;
            }
        }
    }
}

void Environnement::respawnCollectibles() {
    for (Collectible& c : collectibles) {
        if (c.actif) continue;

        c.toursAvantRespawn--;
        if (c.toursAvantRespawn <= 0) {
            // Respawn a un nouvel emplacement
            int attempts = 0;
            bool ok = false;
            while (attempts < 20 && !ok) {
                c.x = 1.0f + (float)(rand() % (largeur - 2));
                c.y = 1.0f + (float)(rand() % (hauteur - 2));
                ok = !estEau(c.x, c.y);
                for (const Base& b : bases) {
                    float dx = c.x - b.getX(), dy = c.y - b.getY();
                    if (std::sqrt(dx*dx + dy*dy) < 3.0f) { ok = false; break; }
                }
                attempts++;
            }
            if (ok) {
                c.pvBonus = 20 + rand() % 21;
                c.actif = true;
            }
        }
    }
}
