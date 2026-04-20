// ============================================================================
// SOIGNEUR.H — MODIFIE : surcharges GOAP
// ============================================================================
#ifndef SOIGNEUR_H
#define SOIGNEUR_H

#include "Agent.h"

class Soigneur : public Agent {
protected:
    // ── GOAP : objectifs et actions specifiques au Soigneur ─────────────
    std::vector<ObjectifGOAP> genererObjectifs() override;
    std::vector<ActionGOAP> genererActionsGOAP() override;
    bool executerActionGOAP(const ActionGOAP& action) override;

public:
    Soigneur(int id, int equipe, float x, float y, float z = 0.0f);
    void decider() override;
    void soigner(Agent* cible);
    void competenceSpeciale() override;
    Agent* creerClone(int newId, float nx, float ny) override {
        Soigneur* clone = new Soigneur(newId, equipe, nx, ny, z);
        clone->pv = clone->pvMax / 2;
        return clone;
    }
};

#endif
