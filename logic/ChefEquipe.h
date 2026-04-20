// ============================================================================
// CHEFEQUIPE.H — TEMPS REEL
// ============================================================================
#ifndef CHEFEQUIPE_H
#define CHEFEQUIPE_H

#include "Agent.h"

class ChefEquipe : public Agent {
private:
    int   ennemiFocusId;
    float zoneCritiqueX, zoneCritiqueY, zoneCritiqueZ;
    bool  aZoneCritique;
    float timerOrdre;
    static constexpr float FREQ_ORDRE = 1.5f; // Secondes entre ordres
    float timerStalmate = 0.0f;
    static constexpr float SEUIL_STALEMATE = 5.0f; // secondes sans kill

    void analyserMessages();
    void consulterCarteChaleur();
    void emettreOrdres();
    void combattre();

protected:
    std::vector<ObjectifGOAP> genererObjectifs() override;

public:
    ChefEquipe(int id, int equipe, float x, float y, float z = 0.0f);
    void decider() override;
    void competenceSpeciale() override;
    void afficherEtat() const override;
    Agent* creerClone(int newId, float nx, float ny) override {
        ChefEquipe* clone = new ChefEquipe(newId, equipe, nx, ny, z);
        clone->pv = clone->pvMax / 2;
        return clone;
    }
};

#endif
