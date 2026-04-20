// ============================================================================
// SNAPSHOTBUILDER.H — Pont logique/renderer — TEMPS REEL
// ============================================================================
// Simplifie : pas d'interpolation, prevX = x, AnimState via estEnMouvement()
// ============================================================================

#pragma once
#include "../logic/Environnement.h"
#include "../logic/Agent.h"
#include "../logic/Base.h"
#include "../logic/ChefEquipe.h"
#include "../logic/Guerrier.h"
#include "../logic/Archer.h"
#include "../logic/Soigneur.h"
#include "../renderer/GameState.h"
#include <vector>
#include <string>
#include <unordered_map>
#include <tuple>
#include <iostream>

inline AgentRole detectRole(const Agent* a) {
    if (dynamic_cast<const ChefEquipe*>(a)) return AgentRole::CHEF;
    if (dynamic_cast<const Guerrier*>(a))   return AgentRole::GUERRIER;
    if (dynamic_cast<const Archer*>(a))     return AgentRole::ARCHER;
    if (dynamic_cast<const Soigneur*>(a))   return AgentRole::SOIGNEUR;
    return AgentRole::GUERRIER;
}

struct PrevPositions {
    std::unordered_map<int, std::tuple<float,float,float>> pos;
    void save(const Environnement& env) {
        pos.clear();
        for (const Agent* a : env.getAllAgents())
            if (a) pos[a->getId()] = {a->getX(), a->getY(), a->getZ()};
    }
    bool get(int id, float& px, float& py, float& pz) const {
        auto it = pos.find(id);
        if (it == pos.end()) return false;
        px = std::get<0>(it->second);
        py = std::get<1>(it->second);
        pz = std::get<2>(it->second);
        return true;
    }
};

// ── Snapshot d'un agent — temps reel (pas d'interpolation) ──────────────
inline AgentSnapshot snapshotAgent(const Agent* a, const PrevPositions&) {
    AgentSnapshot s;
    s.id = a->getId();
    s.equipe = a->getEquipe();
    s.x = a->getX(); s.y = a->getY(); s.z = a->getZ();
    // Pas d'interpolation : prev = current
    s.prevX = s.x; s.prevY = s.y; s.prevZ = s.z;
    s.pv = a->getPv(); s.pvMax = a->getPvMax();
    s.estMort = a->estMort();
    s.role = detectRole(a);
    s.estChef = (s.role == AgentRole::CHEF);
    s.temerite = a->getTemerite();
    s.altruisme = a->getAltruisme();
    s.strategie = a->getStrategie();
    s.agressivite = a->getAgressivite();
    s.cooldownRestant = (int)std::ceil(a->getCooldownRestant());
    s.specialPret = a->specialPret();
    s.actionCourante = a->getActionCourante();
    s.ordreRecu      = a->getOrdreRecu();
    // Animation basee sur le mouvement reel
    s.anim = a->estEnMouvement() ? AnimState::MOVING : AnimState::IDLE;
    return s;
}

inline CellType terrainToCellType(TerrainType t) {
    switch (t) {
        case TerrainType::HERBE:            return CellType::HERBE;
        case TerrainType::ROCHE: return CellType::ROCHE;
        case TerrainType::FLEUR:            return CellType::FLEUR;
    }
    return CellType::HERBE;
}

inline VisualEffect convertEffect(const LogicVisualEffect& fx) {
    VisualEffect vfx;
    switch (fx.type) {
        case LogicEffectType::TIR_PROJECTILE: vfx.type = EffectType::TIR_PROJECTILE; break;
        case LogicEffectType::ATTAQUE_EPEE:   vfx.type = EffectType::ATTAQUE_EPEE;   break;
        case LogicEffectType::SOIN_ZONE:      vfx.type = EffectType::SOIN_ZONE;      break;
    }
    vfx.startX = fx.startX; vfx.startY = fx.startY;
    vfx.endX = fx.endX;     vfx.endY = fx.endY;
    vfx.r = fx.r; vfx.g = fx.g; vfx.b = fx.b; vfx.a = fx.a;
    vfx.remainingLife = fx.remainingLife;
    vfx.totalLife = fx.totalLife;
    vfx.equipe = fx.equipe;
    return vfx;
}

// ============================================================================
// BUILDSNAPSHOT
// ============================================================================
inline GameSnapshot buildSnapshot(const Environnement& env,
                                   int tour,
                                   const std::vector<std::string>& log,
                                   const PrevPositions& prev) {
    GameSnapshot snap;
    snap.tourCourant = tour;
    snap.gridW = env.getLargeur();
    snap.gridH = env.getHauteur();
    snap.gridD = env.getProfondeur();
    snap.logActions = log;
    snap.lerpT = 1.0f;
    snap.toursDomEq1 = env.getToursDomination(1);
    snap.toursDomEq2 = env.getToursDomination(2);

    for (const Agent* a : env.getAllAgents())
        if (a) snap.agents.push_back(snapshotAgent(a, prev));

    for (const Base& b : env.getBases()) {
        BaseSnapshot bs;
        bs.id = b.getId(); bs.x = b.getX(); bs.y = b.getY(); bs.z = b.getZ();
        bs.equipe = b.getEquipe(); bs.capturee = b.estCapturee();
        bs.rayonCapture = b.getRayonCapture();
        bs.toursDeCapture = b.getToursDeCapture();
        bs.type = b.getType();  
        snap.bases.push_back(bs);
    }

    for (const Pos3D& p : env.getArbres())
        snap.arbres.push_back({p.x, p.y, p.z});

    for (int eq=1; eq<=2; ++eq) {
        std::vector<HeatCell> hc;
        for (const auto& c : env.getCellulesChaleur(eq))
            hc.push_back({c.cx, c.cy, c.cz, c.intensite});
        snap.cartesChaleur[eq] = hc;
    }

    const auto& grille = env.getGrilleTerrain();
    snap.grid.resize(grille.size());
    for (size_t y = 0; y < grille.size(); y++) {
        snap.grid[y].resize(grille[y].size());
        for (size_t gx = 0; gx < grille[y].size(); gx++)
            snap.grid[y][gx].type = terrainToCellType(grille[y][gx]);
    }

    for (const auto& fx : env.getEffetsActifs())
        snap.activeEffects.push_back(convertEffect(fx));

    for (const auto& c : env.getCollectibles()) {
        CollectibleSnapshot cs;
        cs.id = c.id; cs.x = c.x; cs.y = c.y;
        cs.pvBonus = c.pvBonus; cs.actif = c.actif;
        snap.collectibles.push_back(cs);
    }

    // ── Victoire par ELIMINATION UNIQUEMENT ────────────────────────────
    if (tour >= 1) {
        bool e1alive = false, e2alive = false;
        for (const auto& a : snap.agents) {
            if (!a.estMort) {
                if (a.equipe == 1) e1alive = true;
                if (a.equipe == 2) e2alive = true;
            }
        }
        if (!e1alive && e2alive) { snap.partieFinie = true; snap.equipeGagnante = 2; }
        else if (!e2alive && e1alive) { snap.partieFinie = true; snap.equipeGagnante = 1; }
    }

    return snap;
}