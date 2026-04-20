// ============================================================================
// AGENT.H — Classe de base abstraite — TEMPS REEL CONTINU
// ============================================================================

#ifndef AGENT_H
#define AGENT_H

#include <vector>
#include <string>
#include <limits>
#include <utility>
#include "GOAP_Planner.h"

class Environnement;
class Agent;
class Base;
struct Collectible;

struct Message {
    int emetteurId;
    std::string type;
    int cibleId;
    float posX, posY, posZ;
    Message(int id = 0, const std::string& t = "", int cible = -1,
            float x = 0, float y = 0, float z = 0)
        : emetteurId(id), type(t), cibleId(cible), posX(x), posY(y), posZ(z) {}
};

struct ActionPossible {
    std::string nom;
    float score;
    Agent* cible;
    float posX, posY, posZ;
    ActionPossible(const std::string& n = "", float s = 0.0f,
                   Agent* c = nullptr, float x = 0, float y = 0, float z = 0)
        : nom(n), score(s), cible(c), posX(x), posY(y), posZ(z) {}
};

struct StatsCombat {
    int   attaque;
    int   defense;
    float porteeAttaque;
    float vitesseDeplacement;
    float chanceCritique;
    float multiplicateurCrit;
    int   cooldownAttaque;
    int   puissanceSoin;
    float porteeSoin;
    std::string actionCourante;
    std::string ordreRecu;
    StatsCombat()
        : attaque(10), defense(0), porteeAttaque(1.5f),
          vitesseDeplacement(1.0f), chanceCritique(0.05f),
          multiplicateurCrit(2.0f), cooldownAttaque(1),
          puissanceSoin(0), porteeSoin(0.0f) {}
};

class Agent {
protected:
    int id;
    int equipe;
    float x, y, z;
    int pv;
    int pvMax;
    StatsCombat stats;
    std::string actionCourante;
    std::string ordreRecu;

    // ── Cooldowns en SECONDES (float) ───────────────────────────────────
    float cooldownRestant;
    float cooldownSpecial;
    float cooldownSpecialMax;

    float porteePerception;
    Environnement* environnement;
    std::vector<Agent*> alliesProches;
    std::vector<Agent*> ennemisProches;
    std::vector<Message> boiteAuxLettres;
    float temerite, altruisme, strategie, agressivite;
    float bonusAttaque;
    float bonusDefense;
    float bonusVitesse;
    float vitesseBase;
    bool  initialise = false;
    float offsetFormationX = 0.0f;
    float offsetFormationY = 0.0f;
    float timerRecalcul = 0.0f;
    int tentativesBloquees = 0;

    // ── Timers temps reel ───────────────────────────────────────────────
    float timerDecision   = 0.0f;
    float timerPerception = 0.0f;
    static constexpr float FREQ_DECISION   = 0.8f;   // Decider toutes les 0.8s
    static constexpr float FREQ_PERCEPTION = 0.4f;   // Percevoir toutes les 0.4s

    // ── Cible de deplacement continu ────────────────────────────────────
    float cibleMvtX = -1, cibleMvtY = -1, cibleMvtZ = 0;
    bool  aUneCibleMvt = false;
    std::vector<std::pair<float,float>> cheminCache;
    int etapeChemin = 0;

    // ── Cible de combat ────────────────────────────────────────────────
    Agent* cibleCombat = nullptr;

    // ── GOAP ────────────────────────────────────────────────────────────
    std::vector<ActionGOAP> planCourant;
    int etapePlan = 0;
    float timerReplanification = 0.0f;
    static constexpr float REPLANIFICATION_INTERVAL = 2.0f;

    // ── Utility-based ──────────────────────────────────────────────────
    virtual float evaluerAttaque(Agent* ennemi);
    virtual float evaluerFuite();
    virtual float evaluerAide(Agent* allie);
    virtual float evaluerRegroupement();
    virtual float evaluerCapture(const Base* base);
    ActionPossible choisirMeilleureAction();

    // ── GOAP ────────────────────────────────────────────────────────────
    virtual EtatMonde genererEtatMonde();
    virtual std::vector<ObjectifGOAP> genererObjectifs();
    virtual std::vector<ActionGOAP> genererActionsGOAP();
    virtual bool executerActionGOAP(const ActionGOAP& action);
    bool deciderAvecGOAP();

public:
    Agent(int id, int equipe, float x, float y, float z = 0.0f);
    virtual ~Agent() {}

    int   getId()       const { return id; }
    int   getEquipe()   const { return equipe; }
    float getX()        const { return x; }
    float getY()        const { return y; }
    float getZ()        const { return z; }
    int   getPv()       const { return pv; }
    int   getPvMax()    const { return pvMax; }

    void  setBonusVitesse(float b) { bonusVitesse = b; }
    float getBonusVitesse()  const { return bonusVitesse; }
    void  resetBonusVitesse()      { stats.vitesseDeplacement = vitesseBase; }

    const StatsCombat& getStats() const { return stats; }
    float getPorteePerception() const { return porteePerception; }
    float getPourcentagePv()    const { return (float)pv / (float)pvMax; }
    float getCooldownRestant()  const { return cooldownRestant; }
    bool  peutAttaquer()        const { return cooldownRestant <= 0.0f; }
    bool  specialPret()         const { return cooldownSpecial <= 0.0f; }
    bool  estEnMouvement()      const { return aUneCibleMvt; }

    float getTemerite()    const { return temerite; }
    float getAltruisme()   const { return altruisme; }
    float getStrategie()   const { return strategie; }
    float getAgressivite() const { return agressivite; }

    const std::string& getActionCourante() const { return actionCourante; }
    const std::string& getOrdreRecu()      const { return ordreRecu; }

    void setTemerite  (float v) { temerite    = std::max(0.f, std::min(1.f, v)); }
    void setAltruisme (float v) { altruisme   = std::max(0.f, std::min(1.f, v)); }
    void setStrategie (float v) { strategie   = std::max(0.f, std::min(1.f, v)); }
    void setAgressivite(float v){ agressivite = std::max(0.f, std::min(1.f, v)); }

    void setEnvironnement(Environnement* env) { environnement = env; }
    Environnement* getEnvironnement() const   { return environnement; }

    void setBonusAttaque(float b)  { bonusAttaque = b; }
    void setBonusDefense(float b)  { bonusDefense = b; }
    float getBonusAttaque() const  { return bonusAttaque; }
    void setOffsetFormation(float ox, float oy)
    {
        offsetFormationX = ox;
        offsetFormationY = oy;
    }

    virtual void miseAjour(float dt);
    virtual void percevoir();
    virtual void decider() = 0;
    virtual void agir() {}

    virtual void deplacer(float dx, float dy, float dz = 0.0f);
    void deplacerVers(float tx, float ty, float tz = 0.0f);
    bool peutSeDeplacerVers(float nx, float ny, float nz = 0.0f) const;

    virtual Agent* creerClone(int newId, float nx, float ny) = 0;
    void applyBonusVitesse() {
    stats.vitesseDeplacement = vitesseBase * bonusVitesse;
}

    virtual void attaquer(Agent* cible);
    virtual void competenceSpeciale() {}
    void subirDegats(int degats);
    void recevoirSoin(int quantite);
    bool estMort() const { return pv <= 0; }

    void recevoirMessage(const Message& m);
    void envoyerMessage(const std::string& type, int cibleId = -1,
                        float posX = 0, float posY = 0, float posZ = 0);
    void viderBoiteAuxLettres() { boiteAuxLettres.clear(); }

    float distanceA(const Agent* autre) const;
    float distanceAPos(float tx, float ty, float tz) const;
    bool  estAllie(const Agent* autre) const;
    bool  estEnnemi(const Agent* autre) const;
    Agent* trouverEnnemiLePlusProche();
    Agent* trouverAllieLePlusBleffe();

    virtual void afficherEtat() const;
};

#endif