// ============================================================================
// GUERRIER.H — MODIFIE : surcharges GOAP
// ============================================================================
#ifndef GUERRIER_H
#define GUERRIER_H

#include "Agent.h"

class Guerrier : public Agent {
protected:
    // ── GOAP : objectifs et actions specifiques au Guerrier ──────────────
    std::vector<ObjectifGOAP> genererObjectifs() override;

public:
    Guerrier(int id, int equipe, float x, float y, float z = 0.0f);
    void decider() override;
    void competenceSpeciale() override;
    Agent* creerClone(int newId, float nx, float ny) override {
        Guerrier* clone = new Guerrier(newId, equipe, nx, ny, z);
        clone->pv = clone->pvMax / 2;
        return clone;
    }
};

#endif