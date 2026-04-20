// ============================================================================
// GAMESTATE.H — Donnees pures entre logique et renderer
// ============================================================================
// MODIFIE : Ajout CollectibleSnapshot, EffectType::SOIN_ZONE
// ============================================================================

#pragma once
#include <vector>
#include <string>
#include <unordered_map>
#include "../logic/Base.h"

enum class AgentRole { GUERRIER, ARCHER, SOIGNEUR, CHEF };
enum class AnimState { IDLE, MOVING, ATTACKING, HIT, HEALING, DYING, DEAD };

enum class CellType {
    HERBE,
    FLEUR,
    ROCHE
};

struct Cell {
    CellType type = CellType::HERBE;
};

enum class EffectType {
    TIR_PROJECTILE,
    ATTAQUE_EPEE,
    SOIN_ZONE
};

struct VisualEffect {
    EffectType type;
    float startX, startY;
    float endX, endY;
    unsigned char r, g, b, a;
    float remainingLife;
    float totalLife;
    int   equipe;
};

enum class TournamentState {
    EN_COURS,
    TRANSITION_ROUND,
    VICTOIRE_TOTALE,
    DEFAITE
};

struct AgentSnapshot {
    int       id, equipe;
    float     x, y, z;
    float     prevX, prevY, prevZ;
    int       pv, pvMax;
    AgentRole role;
    bool      estMort, estChef;
    float     temerite, altruisme, strategie, agressivite;
    int       cooldownRestant;
    bool      specialPret;
    std::string actionCourante;  // ce que l'agent fait actuellement
    std::string ordreRecu;       // ordre du chef en cours

    AnimState anim       = AnimState::IDLE;
    float     animTimer  = 0.0f;
    float     targetDirX = 0.0f, targetDirZ = 0.0f;
    float     deathTimer = 0.0f;
};

struct BaseSnapshot {
    int id; float x, y, z;
    int equipe; bool capturee;
    float rayonCapture;
    int toursDeCapture;
    TypeBase type; 
};

struct MarqueurOrdre
    {
        float x, y;
        int equipe;
        std::string type;
        float timer;
    };

// ── Collectible visible par le renderer ─────────────────────────────────
struct CollectibleSnapshot {
    int   id;
    float x, y;
    int   pvBonus;
    bool  actif;
};

struct FloatingText {
    float x, y, z;
    int   value;
    float timer;
    bool  isHeal;
    bool  isCritical;
};

struct TreePos { float x, y, z; };
struct HeatCell { float cx, cy, cz; float intensite; };

// ============================================================================
// GAMESNAPSHOT — Etat complet du jeu pour le renderer
// ============================================================================
struct GameSnapshot {
    int  tourCourant = 0;
    int  gridW = 20, gridH = 20, gridD = 5;
    bool partieFinie = false;
    int  equipeGagnante = -1;
    float lerpT = 1.0f;
    int  toursDomEq1 = 0, toursDomEq2 = 0;
    std::vector<MarqueurOrdre> marqueurs;

    std::vector<AgentSnapshot>     agents;
    std::vector<BaseSnapshot>      bases;
    std::vector<TreePos>           arbres;
    std::vector<FloatingText>      floatingTexts;
    std::unordered_map<int, std::vector<HeatCell>> cartesChaleur;
    std::vector<std::string>       logActions;

    std::vector<std::vector<Cell>> grid;
    std::vector<VisualEffect>      activeEffects;

    // ── Collectibles ────────────────────────────────────────────────────
    std::vector<CollectibleSnapshot> collectibles;

    // ── Tournoi ─────────────────────────────────────────────────────────
    int              roundActuel     = 1;
    int              roundsGagnes    = 0;
    int              roundsPerdus    = 0;
    int              scoreEquipe1    = 0;
    int              scoreEquipe2    = 0;
    TournamentState  tournamentState = TournamentState::EN_COURS;
    std::string      messageTransition = "";
};