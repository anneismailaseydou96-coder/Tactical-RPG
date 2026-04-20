// ============================================================================
// ARCHER.H — MODIFIE : surcharges GOAP
// ============================================================================
#ifndef ARCHER_H
#define ARCHER_H

#include "Agent.h"

class Archer : public Agent {
protected:
    // ── GOAP : objectifs et actions specifiques a l'Archer ──────────────
    std::vector<ObjectifGOAP> genererObjectifs() override;
    std::vector<ActionGOAP> genererActionsGOAP() override;
    bool executerActionGOAP(const ActionGOAP& action) override;

public:
    Archer(int id, int equipe, float x, float y, float z = 0.0f);
    void decider() override;
    void competenceSpeciale() override;
    Agent* creerClone(int newId, float nx, float ny) override {
        Archer* clone = new Archer(newId, equipe, nx, ny, z);
        clone->pv = clone->pvMax / 2;
        return clone;
    }
};

#endif
