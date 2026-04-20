// ============================================================================
// ENVIRONNEMENT.H — Le monde du jeu
// ============================================================================
// MODIFIE : Ajout Collectibles (bonus de vie) + SOIN_ZONE effect type
// ============================================================================

#ifndef ENVIRONNEMENT_H
#define ENVIRONNEMENT_H

#include <vector>
#include <unordered_map>
#include <string>
#include <cmath>
#include "CarteChaleur.h"
#include "InfluenceMap.h"
#include "Pathfinder.h"
#include "Base.h"
#include "Agent.h"

class Agent;
struct Message;

struct Pos3D { float x, y, z; };

enum class TerrainType {
    HERBE,
    FLEUR,
    ROCHE
};

enum class LogicEffectType {
    TIR_PROJECTILE,
    ATTAQUE_EPEE,
    SOIN_ZONE
};

struct LogicVisualEffect {
    LogicEffectType type;
    float startX, startY;
    float endX, endY;
    unsigned char r, g, b, a;
    float remainingLife;
    float totalLife;
    int   equipe;
};

// ── Collectible : bonus de vie ramassable ───────────────────────────────
struct Collectible {
    int   id;
    float x, y;
    int   pvBonus;
    bool  actif;
    int   toursAvantRespawn;

    Collectible(int i = 0, float cx = 0, float cy = 0, int pv = 25)
        : id(i), x(cx), y(cy), pvBonus(pv), actif(true), toursAvantRespawn(0) {}
};

class Environnement {
private:
    int largeur, hauteur, profondeur;
    int prochainIdAgent = 100; // IDs pour agents spawnes

    std::vector<Agent*> agents;
    std::unordered_map<int, Agent*> agentsMap;
    std::vector<Message> fileMessages;
    std::unordered_map<int, CarteChaleur> cartesChaleur;

    std::vector<Base> bases;
    std::vector<Pos3D> arbres;

    int toursDominationEq1;
    int toursDominationEq2;
    static const int TOURS_POUR_VICTOIRE = 5;

    std::vector<std::vector<TerrainType>> grilleTerrain;
    std::vector<LogicVisualEffect> effetsActifs;
    InfluenceMap influenceMap;

    // ── Collectibles ────────────────────────────────────────────────────
    std::vector<Collectible> collectibles;
    int prochainCollectibleId = 0;
    static const int RESPAWN_DELAY = 8;

    // ── Timers temps reel ────────────────────────────────────────────────
    float timerChaleur    = 0.0f;
    float timerBases      = 0.0f;
    float timerInfluence  = 0.0f;
    float timerCollect    = 0.0f;

public:
    Environnement(int l, int h, int p = 1);
    ~Environnement();

    void ajouterAgent(Agent* a);
    void supprimerAgent(int id);
    Agent* getAgentParId(int id);
    void diffuserMessage(const Message& m);
    void spawnnerAgent(const Base& base);

    std::vector<Agent*> getAgentsProches(float x, float y, float z, float rayon);
    std::vector<Agent*> getAgentsDansEquipe(int equipe);

    void  deposerChaleur(int equipe, float x, float y, float z, float intensite = 1.0f);
    float getIntensiteMenace(int equipe, float x, float y, float z) const;
    bool  trouverZoneDangereuse(int equipe, float& outX, float& outY, float& outZ) const;
    void  afficherCarteChaleur(int equipe) const;

    void recalculerInfluence();
    const InfluenceMap& getInfluenceMap() const { return influenceMap; }

    void executerTour();
    void verifierSuccessionChef();
    void update(float dt);

    int getLargeur()    const { return largeur; }
    int getHauteur()    const { return hauteur; }
    int getProfondeur() const { return profondeur; }
    const std::vector<Agent*>& getAllAgents() const { return agents; }

    bool estPositionValide(float x, float y, float z = 0.f) const;
    bool estCaseLibre     (float x, float y, float z = 0.f) const;
    bool estEau(float x, float y) const;

    std::vector<std::pair<float,float>> trouverChemin(
        float fromX, float fromY, float toX, float toY) const {
        std::vector<std::vector<bool>> bloque(hauteur, std::vector<bool>(largeur, false));
        for (int gy = 0; gy < hauteur; gy++)
            for (int gx = 0; gx < largeur; gx++)
                bloque[gy][gx] = (grilleTerrain[gy][gx] == TerrainType::ROCHE);
        return Pathfinder::trouverChemin(bloque, largeur, hauteur,
                                          fromX, fromY, toX, toY);
    }

    void addBases(int n);
    void addArbres(int n = 40);
    void verifierCaptures();
    void appliquerBonusBases();
    int  verifierVictoireParBases();
    const std::vector<Base>& getBases() const { return bases; }
    const std::vector<Pos3D>& getArbres() const { return arbres; }

    // ── Collectibles ────────────────────────────────────────────────────
    void spawnCollectibles(int n);
    void verifierRamassage();
    void respawnCollectibles();
    const std::vector<Collectible>& getCollectibles() const { return collectibles; }

    const Collectible* trouverCollectibleProche(float px, float py, float rayon) const {
        const Collectible* best = nullptr;
        float bestDist = rayon;
        for (const auto& c : collectibles) {
            if (!c.actif) continue;
            float dx = c.x - px, dy = c.y - py;
            float d = std::sqrt(dx*dx + dy*dy);
            if (d < bestDist) { bestDist = d; best = &c; }
        }
        return best;
    }

    int getToursDomination(int equipe) const {
        return (equipe == 1) ? toursDominationEq1 : toursDominationEq2;
    }

    const std::vector<CarteChaleur::Cellule>& getCellulesChaleur(int equipe) const {
        static const std::vector<CarteChaleur::Cellule> vide;
        auto it = cartesChaleur.find(equipe);
        if (it == cartesChaleur.end()) return vide;
        return it->second.getCellules();
    }

    const std::vector<std::vector<TerrainType>>& getGrilleTerrain() const { return grilleTerrain; }

    TerrainType getTerrainAt(int gx, int gy) const {
        if (gy < 0 || gy >= hauteur || gx < 0 || gx >= largeur)
            return TerrainType::HERBE;
        return grilleTerrain[gy][gx];
    }

    void ajouterEffet(const LogicVisualEffect& fx) { effetsActifs.push_back(fx); }
    void mettreAjourEffets(float deltaTime);
    const std::vector<LogicVisualEffect>& getEffetsActifs() const { return effetsActifs; }

    void initialiserCompteurs() {}

    void resetPourNouveauRound() {
        for (Agent* a : agents) delete a;
        agents.clear(); agentsMap.clear();
        fileMessages.clear(); effetsActifs.clear(); cartesChaleur.clear();
        collectibles.clear(); prochainCollectibleId = 0;
        for (Base& b : bases) b.liberer();
        toursDominationEq1 = 0; toursDominationEq2 = 0;
        timerChaleur = 0; timerBases = 0; timerInfluence = 0; timerCollect = 0;
    }
};

#endif
