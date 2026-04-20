// ============================================================================
// ARCHER.CPP — TEMPS REEL CONTINU
// ============================================================================

#include "Archer.h"
#include "Environnement.h"
#include <iostream>
#include <cmath>
#include <cstdlib>

Archer::Archer(int id, int equipe, float x, float y, float z)
    : Agent(id, equipe, x, y, z)
{
    this->pv = 80; this->pvMax = 80;
    this->stats.attaque = 15; this->stats.defense = 3;
    this->stats.porteeAttaque = 4.0f; this->stats.vitesseDeplacement = 1.2f;
    this->stats.chanceCritique = 0.15f; this->stats.multiplicateurCrit = 2.5f;
    this->stats.cooldownAttaque = 1;
    this->cooldownSpecialMax = 5.0f;
    this->cooldownSpecial = 0.0f;
    this->porteePerception = 8.0f;
    this->temerite = 0.25f; this->altruisme = 0.55f;
    this->strategie = 0.80f; this->agressivite = 0.55f;
}

void Archer::competenceSpeciale() {
    if (!specialPret() || ennemisProches.empty()) return;
    Agent* cible = nullptr; float pvMin = 1.0f;
    for (Agent* e : ennemisProches) {
        if (distanceA(e) <= stats.porteeAttaque * 1.2f) {
            float pct = e->getPourcentagePv();
            if (pct < pvMin) { pvMin = pct; cible = e; }
        }
    }
    if (!cible) cible = trouverEnnemiLePlusProche();
    if (!cible) return;

    int degats = stats.attaque * 3;
    cible->subirDegats(degats);
    if (environnement) {
        LogicVisualEffect fx;
        fx.type = LogicEffectType::TIR_PROJECTILE;
        fx.startX = x; fx.startY = y;
        fx.endX = cible->getX(); fx.endY = cible->getY();
        fx.remainingLife = 2.0f; fx.totalLife = 2.0f;
        fx.equipe = equipe;
        fx.r = 255; fx.g = 215; fx.b = 0; fx.a = 255;
        environnement->ajouterEffet(fx);
    }
    if (cible->estMort())
        envoyerMessage("ENNEMI_ELIMINE", cible->getId(),
                       cible->getX(), cible->getY(), cible->getZ());
    cooldownSpecial = cooldownSpecialMax;
}

std::vector<ObjectifGOAP> Archer::genererObjectifs() {
    std::vector<ObjectifGOAP> objectifs;
    ObjectifGOAP tirer("TIRER", 75.0f);
    tirer.etatCible.setFait("ENNEMI_MORT", true);
    objectifs.push_back(tirer);
    if (!ennemisProches.empty()) {
        Agent* ep = trouverEnnemiLePlusProche();
        if (ep && distanceA(ep) < 3.0f) {
            ObjectifGOAP kiter("KITER", 95.0f);
            kiter.etatCible.setFait("EN_POSITION", true);
            kiter.etatCible.setFait("EN_DANGER", false);
            objectifs.push_back(kiter);
        }
    }
    ObjectifGOAP capturer("CAPTURER_BASE", 35.0f * strategie);
    capturer.etatCible.setFait("BASE_CAPTUREE", true);
    objectifs.push_back(capturer);
    if (getPourcentagePv() < 0.6f) {
        ObjectifGOAP bonus("RAMASSER_BONUS", (1.0f - getPourcentagePv()) * 85.0f);
        bonus.etatCible.setFait("BONUS_RAMASSE", true);
        objectifs.push_back(bonus);
    }
    return objectifs;
}

std::vector<ActionGOAP> Archer::genererActionsGOAP() {
    auto actions = Agent::genererActionsGOAP();
    ActionGOAP tir("TIR_PUISSANT", 0.8f);
    tir.preconditions["SPECIAL_PRET"] = true;
    tir.preconditions["ENNEMI_EN_VUE"] = true;
    tir.effets["ENNEMI_MORT"] = true;
    actions.push_back(tir);
    ActionGOAP reculer("RECULER", 1.0f);
    reculer.preconditions["EN_DANGER"] = true;
    reculer.effets["EN_DANGER"] = false;
    reculer.effets["EN_POSITION"] = true;
    actions.push_back(reculer);
    return actions;
}

bool Archer::executerActionGOAP(const ActionGOAP& action) {
    if (action.nom == "TIR_PUISSANT") {
        if (specialPret() && !ennemisProches.empty()) {
            competenceSpeciale();
            return true;
        }
        return false;
    }
    else if (action.nom == "RECULER") {
        cibleCombat = nullptr;
        if (environnement) {
            const InfluenceMap& im = environnement->getInfluenceMap();
            float safeX, safeY;
            if (im.trouverPositionTir(x, y, 5.0f, safeX, safeY)) {
                deplacerVers(safeX, safeY, 0);
                return true;
            }
        }
        if (!ennemisProches.empty()) {
            Agent* e = trouverEnnemiLePlusProche();
            float dx = x - e->getX(), dy = y - e->getY();
            float d = std::sqrt(dx*dx + dy*dy);
            if (d > 0.1f) deplacerVers(x + dx/d * 4.0f, y + dy/d * 4.0f, 0);
            return true;
        }
    }
    return Agent::executerActionGOAP(action);
}

void Archer::decider() {
    if (environnement && !ennemisProches.empty()) {
        for (Agent* e : ennemisProches)
            environnement->deposerChaleur(equipe, e->getX(), e->getY(), e->getZ(), 1.0f);
    }
    if (!ennemisProches.empty()) {
        Agent* ep = trouverEnnemiLePlusProche();
        if (ep) envoyerMessage("ENNEMI_REPERE", ep->getId(),
                               ep->getX(), ep->getY(), ep->getZ());
    }

    float ordreX = -1, ordreY = -1, ordreZ = 0;
    bool ordreRegrouper = false, ordreAvancer = false;
    for (const Message& msg : boiteAuxLettres) {
        if (msg.type == "ORDRE_REGROUPER") {
            ordreRegrouper = true; ordreX = msg.posX; ordreY = msg.posY; ordreZ = msg.posZ;
        } else if (msg.type == "ORDRE_AVANCER") {
            ordreAvancer = true; ordreX = msg.posX; ordreY = msg.posY; ordreZ = msg.posZ;
        }
    }
    boiteAuxLettres.clear();

    if ((ordreRegrouper || ordreAvancer) && ordreX >= 0) {
        ordreRecu = ordreRegrouper ? "Regrouper" : "Avancer";
        actionCourante = "Suit ordre chef";
        cibleCombat = nullptr;
        float dist = distanceAPos(ordreX, ordreY, ordreZ);
        if (dist > 3.5f) deplacerVers(ordreX, ordreY, ordreZ);
        return;
    }

    if (deciderAvecGOAP()) return;

    // ── Kiting d'urgence ────────────────────────────────────────────────
    if (!ennemisProches.empty()) {
        Agent* ep = trouverEnnemiLePlusProche();
        if (ep && distanceA(ep) < 2.5f) {
            actionCourante = "Kite - recule!";
            ordreRecu = "";
            cibleCombat = nullptr;
            float dx = x - ep->getX(), dy = y - ep->getY();
            float d = std::sqrt(dx*dx + dy*dy);
            if (d > 0.1f) deplacerVers(x + dx/d * 4.0f, y + dy/d * 4.0f, 0);
            return;
        }
    }

    if (specialPret() && !ennemisProches.empty()) {
        Agent* ep = trouverEnnemiLePlusProche();
        if (ep && distanceA(ep) <= stats.porteeAttaque * 1.2f) {
            competenceSpeciale();
            return;
        }
    }

    ActionPossible action = choisirMeilleureAction();
    if (action.nom == "ATTAQUER" && action.cible) {  
        actionCourante = "Tire sur #" + std::to_string(action.cible->getId());
        ordreRecu = "";  
        cibleCombat = action.cible;
        if (distanceA(action.cible) > stats.porteeAttaque)
            deplacerVers(action.cible->getX(), action.cible->getY(), 0);
        attaquer(action.cible); 
    }
    else if (action.nom == "CAPTURER") {
        actionCourante = "Capture base";
        ordreRecu = "";
        cibleCombat = nullptr;
        deplacerVers(action.posX, action.posY, action.posZ);
    }
    else if (action.nom == "FUIR") {
        actionCourante = "Fuit!";
        ordreRecu = "";
        cibleCombat = nullptr;
        if (!ennemisProches.empty()) {
            Agent* e = trouverEnnemiLePlusProche();
            float dx = x - e->getX(), dy = y - e->getY();
            float d = std::sqrt(dx*dx + dy*dy);
            if (d > 0.1f) deplacerVers(x + dx/d * 4.0f, y + dy/d * 4.0f, 0);
        }
    }

    else if (action.nom == "PATROUILLER")
    {
        actionCourante = "Patrouille";
        ordreRecu = "";
        cibleCombat = nullptr;
        // Toutes les bases capturées ? → mode offensif
        bool toutesCapturees = true;
        for (const Base& b : environnement->getBases())
            if (b.getEquipe() != equipe) { toutesCapturees = false; break; }
        if (toutesCapturees || !ennemisProches.empty())
                {
                    // Compter les ennemis visibles
                    int nbEnnemis = (int)ennemisProches.size();
                    int nbAllies  = (int)alliesProches.size();

                if (nbEnnemis == 1)
                        {
                            // Ennemi solo → chasse seul
                            Agent* e = trouverEnnemiLePlusProche();
                            if (e) deplacerVers(e->getX(), e->getY(), 0);
                            attaquer(e);
                        }
                else if (nbEnnemis > 1 && nbAllies < 2)
                        {
                            // Groupe ennemi mais seul → se regrouper d'abord
                            envoyerMessage("BESOIN_AIDE", id, x, y, z);
                            if (environnement)
                                {
                                    std::vector<Agent*> eq = environnement->getAgentsDansEquipe(equipe);
                                    float cx = 0, cy = 0; int n = 0;
                                    for (Agent* a : eq)
                                        if (a->getId() != id) { cx += a->getX(); cy += a->getY(); n++; }
                                    if (n > 0) deplacerVers(cx/n, cy/n, 0);
                                }
                        }
                    else if (nbEnnemis > 1 && nbAllies >= 2)
                        {
                            // Groupe ennemi avec allies → attaque coordonnée
                            Agent* e = trouverEnnemiLePlusProche();
                            if (e) deplacerVers(e->getX(), e->getY(), 0);
                            attaquer(e);
                        }
                }
            else
                {
                    // Bases pas toutes capturées → aller capturer
                    const auto& bases = environnement->getBases();
                    float distMin = 1e9f;
                    float bx = x, by = y;
                    for (const Base& b : bases)
                        {
                            if (b.getEquipe() == equipe) continue;
                            float d = distanceAPos(b.getX(), b.getY(), 0);
                            if (d < distMin) { distMin = d; bx = b.getX(); by = b.getY(); }
                        }
                    deplacerVers(bx, by, 0);
                }
        }
}

