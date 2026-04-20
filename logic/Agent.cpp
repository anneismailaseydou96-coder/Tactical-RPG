// ============================================================================
// AGENT.CPP — TEMPS REEL CONTINU
// ============================================================================

#include "Agent.h"
#include "Environnement.h"
#include "Base.h"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <cstdlib>

// ============================================================================
// CONSTRUCTEUR
// ============================================================================
Agent::Agent(int id, int equipe, float x, float y, float z)
    : id(id), equipe(equipe), x(x), y(y), z(z),
      pv(100), pvMax(100),
      cooldownRestant(0.0f), cooldownSpecial(0.0f), cooldownSpecialMax(5.0f),
      porteePerception(6.0f),
      environnement(nullptr),
      temerite(0.5f), altruisme(0.5f), strategie(0.5f), agressivite(0.5f),
      bonusAttaque(1.0f), bonusDefense(0.0f),
      bonusVitesse(1.0f), vitesseBase(1.0f)
{
}

// ============================================================================
// MISE A JOUR TEMPS REEL — appelee chaque frame avec dt
// ============================================================================
void Agent::miseAjour(float dt)
    {
        if (!initialise)
            {
                vitesseBase = stats.vitesseDeplacement;
                initialise = true;
            }

        if (cooldownRestant > 0.0f) cooldownRestant -= dt;
        if (cooldownSpecial > 0.0f) cooldownSpecial -= dt;

        timerPerception -= dt;
        if (timerPerception <= 0.0f)
            {
                percevoir();
                timerPerception = FREQ_PERCEPTION;
            }

        timerDecision -= dt;
        if (timerDecision <= 0.0f)
            {
                decider();
                timerDecision = FREQ_DECISION;
            }

        // ── Deplacement ─────────────────────────────────────────────────
        if (aUneCibleMvt && environnement)
            {
                float targetX = cibleMvtX, targetY = cibleMvtY;
                if (!cheminCache.empty() && etapeChemin < (int)cheminCache.size())
                    {
                        targetX = cheminCache[etapeChemin].first;
                        targetY = cheminCache[etapeChemin].second;
                    }

                float dx = targetX - x;
                float dy = targetY - y;
                float dist = std::sqrt(dx*dx + dy*dy);

                if (dist < 0.3f)
                    {
                        if (!cheminCache.empty() && etapeChemin < (int)cheminCache.size() - 1)
                            etapeChemin++;
                        else
                            {
                                aUneCibleMvt = false;
                                cheminCache.clear();
                                etapeChemin = 0;
                            }
                    }
                else
                    {
                        float pas = stats.vitesseDeplacement * dt * 1.2f;
                        if (pas > dist) pas = dist;
                        float nx = x + (dx / dist) * pas;
                        float ny = y + (dy / dist) * pas;

                        if (environnement->estPositionValide(nx, ny, z) &&
                            !environnement->estEau(nx, ny))
                            {
                                x = nx;
                                y = ny;
                                tentativesBloquees = 0;
                            }
                        else if (cheminCache.empty() && environnement->estEau(nx, ny))
                            {
                                cheminCache = environnement->trouverChemin(x, y, cibleMvtX, cibleMvtY);
                                etapeChemin = 0;
                                if (cheminCache.empty()) aUneCibleMvt = false;
                            }
                        else
                            {
                                tentativesBloquees++;
                                if (tentativesBloquees > 15)
                                    {
                                        float ox = ((rand()%3)-1) * 0.3f;
                                        float oy = ((rand()%3)-1) * 0.3f;
                                        if (environnement->estPositionValide(x+ox, y+oy, z) &&
                                            !environnement->estEau(x+ox, y+oy))
                                            { x += ox; y += oy; }
                                        tentativesBloquees = 0;
                                    }
                            }
                    }
            }

        // ── Attaque automatique ──────────────────────────────────────────
        if (cibleCombat && !cibleCombat->estMort() && peutAttaquer())
            {
                if (distanceA(cibleCombat) <= stats.porteeAttaque)
                    attaquer(cibleCombat);
            }
        else if (cibleCombat && cibleCombat->estMort())
            cibleCombat = nullptr;

        agir();
    }
// ============================================================================
// PERCEPTION
// ============================================================================
void Agent::percevoir() {
    alliesProches.clear();
    ennemisProches.clear();
    if (!environnement) return;

    std::vector<Agent*> proches =
        environnement->getAgentsProches(x, y, z, porteePerception);

    for (Agent* a : proches) {
        if (!a || a->estMort()) continue;
        if (estAllie(a))       alliesProches.push_back(a);
        else if (estEnnemi(a)) ennemisProches.push_back(a);
    }
}

// ============================================================================
// DEPLACEMENT DIRECT (charge, kiting immediat)
// ============================================================================
void Agent::deplacer(float dx, float dy, float dz) {
    if (!environnement) return;

    float dist = std::sqrt(dx*dx + dy*dy + dz*dz);
    float maxDist = stats.vitesseDeplacement;
    if (dist > maxDist && dist > 0.01f) {
        dx = (dx / dist) * maxDist;
        dy = (dy / dist) * maxDist;
        dz = (dz / dist) * maxDist;
    }

    float nx = x + dx, ny = y + dy, nz = z + dz;

    if (environnement->estPositionValide(nx, ny, nz) &&
        environnement->estCaseLibre(nx, ny, nz)) {
        x = nx; y = ny; z = nz;
    }
}

// ============================================================================
// DEPLACEMENT VERS — donne un ORDRE, le mouvement est continu
// ============================================================================
void Agent::deplacerVers(float tx, float ty, float tz) {
    if (!environnement) return;
    float dx = tx - x, dy = ty - y;
    float d = std::sqrt(dx*dx + dy*dy);
    if (d < 0.3f) return;

    cibleMvtX = tx + offsetFormationX;
    cibleMvtY = ty + offsetFormationY;
    cibleMvtZ = tz;
    aUneCibleMvt = true;

// Toujours calculer un chemin si pas déjà fait
if (cheminCache.empty())
    {
        // Vérifier si chemin direct passe par l'eau
        bool cheminBloque = false;
        float stepX = (tx - x) / 10.0f;
        float stepY = (ty - y) / 10.0f;
        for (int i = 1; i <= 10; i++)
            {
                if (environnement->estEau(x + stepX*i, y + stepY*i))
                    { cheminBloque = true; break; }
            }
        if (cheminBloque)
            {
                cheminCache = environnement->trouverChemin(x, y, tx, ty);
                etapeChemin = 0;
            }
    
    } else {
        cheminCache.clear();
        etapeChemin = 0;
    }
}

bool Agent::peutSeDeplacerVers(float nx, float ny, float nz) const {
    if (!environnement) return false;
    return environnement->estPositionValide(nx, ny, nz) &&
           environnement->estCaseLibre(nx, ny, nz);
}

// ============================================================================
// COMBAT
// ============================================================================
void Agent::attaquer(Agent* cible) {
    if (!cible || cible->estMort() || estAllie(cible)) return;
    float dist = distanceA(cible);
    if (dist > stats.porteeAttaque) return;
    if (cooldownRestant > 0.0f) return;

    float degatsBase = (float)stats.attaque * bonusAttaque;
    bool critique = ((float)rand() / RAND_MAX) < stats.chanceCritique;
    if (critique) degatsBase *= stats.multiplicateurCrit;

    int degatsFinaux = std::max(1, (int)degatsBase - cible->getStats().defense
                                                    - (int)cible->bonusDefense);
    cible->subirDegats(degatsFinaux);

    // Cooldown en secondes
    cooldownRestant = (float)stats.cooldownAttaque * 0.8f;

    // Effet visuel
    if (environnement) {
        LogicVisualEffect fx;
        if (stats.porteeAttaque > 2.0f) {
            fx.type = LogicEffectType::TIR_PROJECTILE;
            fx.remainingLife = 1.8f;
            fx.totalLife = 1.8f;
        } else {
            fx.type = LogicEffectType::ATTAQUE_EPEE;
            fx.remainingLife = 1.2f;
            fx.totalLife = 1.2f;
        }
        fx.startX = x; fx.startY = y;
        fx.endX = cible->getX(); fx.endY = cible->getY();
        fx.equipe = equipe;
        if (equipe == 1) { fx.r=100; fx.g=160; fx.b=255; fx.a=255; }
        else             { fx.r=255; fx.g=100; fx.b=80;  fx.a=255; }
        if (critique) { fx.r=255; fx.g=215; fx.b=0; fx.a=255; }
        environnement->ajouterEffet(fx);
    }
    std::cout << "[EQ" << equipe << "] Agent #" << id << " attaque #" 
          << cible->getId() << " (-" << degatsFinaux << " PV)" << std::endl;

    if (cible->estMort()) {
        envoyerMessage("ENNEMI_ELIMINE", cible->getId(),
                       cible->getX(), cible->getY(), cible->getZ());
    }
}

// ============================================================================
// DEGATS ET SOINS
// ============================================================================
void Agent::subirDegats(int degats) {
    if (degats <= 0) return;
    pv -= degats;
    if (pv < 0) pv = 0;
    if (pv < pvMax * 0.3f && pv > 0)
        envoyerMessage("BESOIN_AIDE", id, x, y, z);
}

void Agent::recevoirSoin(int quantite) {
    if (quantite <= 0 || estMort()) return;
    pv = std::min(pvMax, pv + quantite);
}

// ============================================================================
// COMMUNICATION
// ============================================================================
void Agent::recevoirMessage(const Message& m) { boiteAuxLettres.push_back(m); }

void Agent::envoyerMessage(const std::string& type, int cibleId,
                            float px, float py, float pz) {
    if (!environnement) return;
    environnement->diffuserMessage(Message(id, type, cibleId, px, py, pz));
}

// ============================================================================
// UTILITAIRES
// ============================================================================
float Agent::distanceA(const Agent* autre) const {
    if (!autre) return std::numeric_limits<float>::max();
    float dx = autre->getX()-x, dy = autre->getY()-y, dz = autre->getZ()-z;
    return std::sqrt(dx*dx + dy*dy + dz*dz);
}

float Agent::distanceAPos(float tx, float ty, float tz) const {
    float dx = tx-x, dy = ty-y, dz = tz-z;
    return std::sqrt(dx*dx + dy*dy + dz*dz);
}

bool Agent::estAllie(const Agent* a) const  { return a && a->getEquipe() == equipe; }
bool Agent::estEnnemi(const Agent* a) const { return a && a->getEquipe() != equipe; }

Agent* Agent::trouverEnnemiLePlusProche() {
    Agent* r = nullptr; float d = 1e9f;
    for (Agent* e : ennemisProches) {
        float dd = distanceA(e);
        if (dd < d) { d = dd; r = e; }
    }
    return r;
}

Agent* Agent::trouverAllieLePlusBleffe() {
    Agent* r = nullptr; float p = 1.0f;
    for (Agent* a : alliesProches) {
        float pp = a->getPourcentagePv();
        if (pp < p) { p = pp; r = a; }
    }
    return r;
}

// ============================================================================
// UTILITY-BASED (inchange)
// ============================================================================
float Agent::evaluerAttaque(Agent* ennemi) {
    if (!ennemi || ennemi->estMort()) return 0.0f;
    float score = 0.0f;
    float dist = distanceA(ennemi);
    score += std::max(0.f, 1.f - (dist / porteePerception)) * 50.f;
    score += (1.f - ennemi->getPourcentagePv()) * strategie * 30.f;
    score += agressivite * 45.f;
    if (dist <= stats.porteeAttaque) score += 30.f;
    if (peutAttaquer()) score += 15.f;
    score += std::min(1.f, (float)alliesProches.size() / 2.f) * 20.f;
    if (getPourcentagePv() < 0.2f) score *= 0.3f;
    score += temerite * 15.f;
    return score;
}

float Agent::evaluerFuite() {
    float pvPct = getPourcentagePv();
    if (pvPct > 0.35f) return 3.0f;
    float score = (1.f - pvPct) * 35.f;
    score += (float)ennemisProches.size() * 10.f;
    score += (1.f - temerite) * 20.f;
    if (!alliesProches.empty()) score *= 0.3f;
    return score;
}

float Agent::evaluerAide(Agent* allie) {
    if (!allie || allie->estMort() || allie->getPourcentagePv() > 0.6f) return 0.0f;
    float score = (1.f - allie->getPourcentagePv()) * 35.f;
    score += altruisme * 30.f;
    score += std::max(0.f, 1.f - (distanceA(allie)/porteePerception)) * 10.f;
    if (getPourcentagePv() < 0.3f) score *= 0.2f;
    if (!ennemisProches.empty()) score *= 0.4f;
    return score;
}

float Agent::evaluerRegroupement() {
    float score = 0.0f;
    if (alliesProches.empty()) score += 25.f;
    else score += std::max(0.f, 1.f - (float)alliesProches.size()/4.f) * 15.f;
    score += strategie * 15.f;
    if (!ennemisProches.empty()) score *= 0.2f;
    return score;
}

float Agent::evaluerCapture(const Base* base) {
    if (!base || base->getEquipe() == equipe) return 0.0f;
    float score = 0.0f;
    float dist = distanceAPos(base->getX(), base->getY(), base->getZ());
    score += std::max(0.f, 1.f - (dist / 15.f)) * 35.f;
    if (base->getEquipe() != 0) score += 25.f; else score += 12.f;
    score += strategie * 20.f;
    if (!ennemisProches.empty()) score *= 0.2f;
    if (getPourcentagePv() < 0.3f) score *= 0.3f;
    return score;
}

ActionPossible Agent::choisirMeilleureAction() {
    std::vector<ActionPossible> actions;
    for (Agent* e : ennemisProches)
        actions.push_back(ActionPossible("ATTAQUER", evaluerAttaque(e), e));
    actions.push_back(ActionPossible("FUIR", evaluerFuite()));
    for (Agent* a : alliesProches)
        if (a->getPourcentagePv() < 0.6f)
            actions.push_back(ActionPossible("AIDER", evaluerAide(a), a));
    actions.push_back(ActionPossible("SE_REGROUPER", evaluerRegroupement()));
    actions.push_back(ActionPossible("PATROUILLER", 8.f));
    if (environnement) {
        const auto& bases = environnement->getBases();
        for (size_t i = 0; i < bases.size(); i++) {
            float score = evaluerCapture(&bases[i]);
            if (score > 5.0f)
                actions.push_back(ActionPossible("CAPTURER", score, nullptr,
                    bases[i].getX(), bases[i].getY(), bases[i].getZ()));
        }
    }
    ActionPossible best = actions[0];
    for (const auto& a : actions)
        if (a.score > best.score) best = a;
    return best;
}

void Agent::afficherEtat() const {
    std::cout << "Agent " << id << " [Eq" << equipe << "] (" << x << "," << y
              << ") PV:" << pv << "/" << pvMax << std::endl;
}

// ============================================================================
// GOAP
// ============================================================================
EtatMonde Agent::genererEtatMonde() {
    EtatMonde etat;
    etat.setFait("ENNEMI_EN_VUE", !ennemisProches.empty());
    etat.setFait("ENNEMI_A_PORTEE", false);
    for (Agent* e : ennemisProches) {
        if (distanceA(e) <= stats.porteeAttaque) {
            etat.setFait("ENNEMI_A_PORTEE", true); break;
        }
    }
    etat.setFait("PV_BAS", getPourcentagePv() < 0.3f);
    etat.setFait("PV_MOYEN", getPourcentagePv() < 0.6f);
    etat.setFait("ALLIE_BLESSE", false);
    for (Agent* a : alliesProches) {
        if (a->getPourcentagePv() < 0.5f) { etat.setFait("ALLIE_BLESSE", true); break; }
    }
    etat.setFait("SPECIAL_PRET", specialPret());
    etat.setFait("COOLDOWN_PRET", peutAttaquer());
    etat.setFait("ALLIES_PROCHES", alliesProches.size() >= 2);
    etat.setFait("EN_DANGER", ennemisProches.size() > alliesProches.size() + 1);
    etat.setFait("ENNEMI_MORT", false);
    etat.setFait("ALLIE_SOIGNE", false);
    etat.setFait("EN_POSITION", false);
    etat.setFait("BASE_PROCHE", false);
    if (environnement) {
        for (const Base& b : environnement->getBases()) {
            if (b.getEquipe() != equipe && distanceAPos(b.getX(), b.getY(), b.getZ()) < 5.0f) {
                etat.setFait("BASE_PROCHE", true); break;
            }
        }
        const Collectible* bonus = environnement->trouverCollectibleProche(x, y, porteePerception);
        etat.setFait("COLLECTIBLE_PROCHE", bonus != nullptr);
    }
    etat.setFait("BONUS_RAMASSE", false);
    return etat;
}

std::vector<ObjectifGOAP> Agent::genererObjectifs() {
    std::vector<ObjectifGOAP> objectifs;
    ObjectifGOAP eliminer("ELIMINER_ENNEMI", 60.0f * agressivite);
    eliminer.etatCible.setFait("ENNEMI_MORT", true);
    objectifs.push_back(eliminer);
    ObjectifGOAP positionner("SE_POSITIONNER", 30.0f * strategie);
    positionner.etatCible.setFait("EN_POSITION", true);
    objectifs.push_back(positionner);
    ObjectifGOAP capturer("CAPTURER_BASE", 40.0f * strategie);
    capturer.etatCible.setFait("BASE_CAPTUREE", true);
    objectifs.push_back(capturer);
    if (getPourcentagePv() < 0.6f) {
        float urgence = (1.0f - getPourcentagePv()) * 85.0f;
        ObjectifGOAP bonus("RAMASSER_BONUS", urgence);
        bonus.etatCible.setFait("BONUS_RAMASSE", true);
        objectifs.push_back(bonus);
    }
    return objectifs;
}

std::vector<ActionGOAP> Agent::genererActionsGOAP() {
    std::vector<ActionGOAP> actions;
    ActionGOAP atk("ATTAQUER", 1.0f);
    atk.preconditions["ENNEMI_A_PORTEE"] = true;
    atk.preconditions["COOLDOWN_PRET"] = true;
    atk.effets["ENNEMI_MORT"] = true;
    if (!ennemisProches.empty()) atk.cible = trouverEnnemiLePlusProche();
    actions.push_back(atk);

    ActionGOAP approcher("SE_RAPPROCHER", 1.5f);
    approcher.preconditions["ENNEMI_EN_VUE"] = true;
    approcher.effets["ENNEMI_A_PORTEE"] = true;
    if (!ennemisProches.empty()) approcher.cible = trouverEnnemiLePlusProche();
    actions.push_back(approcher);

    ActionGOAP fuir("FUIR", 2.0f);
    fuir.preconditions["EN_DANGER"] = true;
    fuir.effets["EN_DANGER"] = false;
    fuir.effets["EN_POSITION"] = true;
    actions.push_back(fuir);

    ActionGOAP pos("SE_POSITIONNER", 1.2f);
    pos.effets["EN_POSITION"] = true;
    actions.push_back(pos);

    ActionGOAP cap("CAPTURER", 2.5f);
    cap.preconditions["BASE_PROCHE"] = true;
    cap.effets["BASE_CAPTUREE"] = true;
    actions.push_back(cap);

    ActionGOAP ramasser("RAMASSER_BONUS", 0.8f);
    ramasser.preconditions["COLLECTIBLE_PROCHE"] = true;
    ramasser.preconditions["PV_MOYEN"] = true;
    ramasser.effets["BONUS_RAMASSE"] = true;
    actions.push_back(ramasser);

    return actions;
}

bool Agent::executerActionGOAP(const ActionGOAP& action) {
    if (action.nom == "ATTAQUER") {
        if (action.cible && !action.cible->estMort()) {
            cibleCombat = action.cible;
            if (distanceA(action.cible) > stats.porteeAttaque)
                deplacerVers(action.cible->getX(), action.cible->getY(), 0);
            return true;
        }
    }
    else if (action.nom == "SE_RAPPROCHER") {
        if (action.cible && !action.cible->estMort()) {
            cibleCombat = action.cible;
            deplacerVers(action.cible->getX(), action.cible->getY(), 0);
            return true;
        }
    }
    else if (action.nom == "FUIR") {
        cibleCombat = nullptr;
        if (environnement) {
            const InfluenceMap& im = environnement->getInfluenceMap();
            float safeX, safeY;
            if (im.trouverPositionFuite(x, y, 6.0f, safeX, safeY)) {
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
    else if (action.nom == "SE_POSITIONNER") {
        cibleCombat = nullptr;
        if (environnement) {
            const InfluenceMap& im = environnement->getInfluenceMap();
            float bestX, bestY;
            if (im.trouverMeilleurePosition(x, y, 5.0f,
                    1.0f - temerite, altruisme * 0.5f, strategie, bestX, bestY)) {
                deplacerVers(bestX, bestY, 0);
                return true;
            }
        }
    }
    else if (action.nom == "CAPTURER") {
        cibleCombat = nullptr;
        if (environnement) {
            const Base* meilleure = nullptr;
            float distMin = 1e9f;
            for (const Base& b : environnement->getBases()) {
                if (b.getEquipe() != equipe) {
                    float d = distanceAPos(b.getX(), b.getY(), b.getZ());
                    if (d < distMin) { distMin = d; meilleure = &b; }
                }
            }
            if (meilleure) { deplacerVers(meilleure->getX(), meilleure->getY(), 0); return true; }
        }
    }
    else if (action.nom == "RAMASSER_BONUS") {
        cibleCombat = nullptr;
        if (environnement) {
            const Collectible* bonus = environnement->trouverCollectibleProche(x, y, porteePerception + 4.0f);
            if (bonus) { deplacerVers(bonus->x, bonus->y, 0); return true; }
        }
    }
    return false;
}

bool Agent::deciderAvecGOAP() {
    timerReplanification += FREQ_DECISION; // Accumule le temps

    if (planCourant.empty() || etapePlan >= (int)planCourant.size() ||
        timerReplanification >= REPLANIFICATION_INTERVAL) {

        EtatMonde etat = genererEtatMonde();
        std::vector<ObjectifGOAP> objectifs = genererObjectifs();
        std::vector<ActionGOAP> actionsDisponibles = genererActionsGOAP();

        std::sort(objectifs.begin(), objectifs.end(),
            [](const ObjectifGOAP& a, const ObjectifGOAP& b) { return a.priorite > b.priorite; });

        planCourant.clear();
        for (const ObjectifGOAP& obj : objectifs) {
            planCourant = GOAPPlanner::planifier(etat, obj.etatCible, actionsDisponibles, 4);
            if (!planCourant.empty()) break;
        }
        etapePlan = 0;
        timerReplanification = 0.0f;
    }

    if (!planCourant.empty() && etapePlan < (int)planCourant.size()) {
        bool ok = executerActionGOAP(planCourant[etapePlan]);
        if (ok) etapePlan++;
        return ok;
    }
    return false;
}