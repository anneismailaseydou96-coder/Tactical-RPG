// ============================================================================
// SOIGNEUR.CPP — TEMPS REEL CONTINU
// ============================================================================

#include "Soigneur.h"
#include "Environnement.h"
#include <iostream>
#include <cmath>

Soigneur::Soigneur(int id, int equipe, float x, float y, float z)
    : Agent(id, equipe, x, y, z)
{
    this->pv = 90; this->pvMax = 90;
    this->stats.attaque = 8; this->stats.defense = 5;
    this->stats.porteeAttaque = 1.5f; this->stats.vitesseDeplacement = 1.1f;
    this->stats.chanceCritique = 0.05f; this->stats.multiplicateurCrit = 1.5f;
    this->stats.cooldownAttaque = 2;
    this->stats.puissanceSoin = 30; this->stats.porteeSoin = 2.5f;
    this->cooldownSpecialMax = 5.0f;
    this->cooldownSpecial = 0.0f;
    this->porteePerception = 6.0f;
    this->temerite = 0.15f; this->altruisme = 0.95f;
    this->strategie = 0.70f; this->agressivite = 0.10f;
}

void Soigneur::soigner(Agent* cible) {
    if (!cible || cible->estMort()) return;
    float dist = distanceA(cible);
    if (dist > stats.porteeSoin) return;
    cible->recevoirSoin(stats.puissanceSoin);
}

void Soigneur::competenceSpeciale() {
    if (!specialPret() || !environnement) return;
    int soinsEffectues = 0;
    std::vector<Agent*> proches = environnement->getAgentsProches(x, y, z, 3.0f);
    for (Agent* a : proches) {
        if (!a || a->estMort() || !estAllie(a)) continue;
        if (a->getPourcentagePv() < 0.95f) { a->recevoirSoin(stats.puissanceSoin / 2); soinsEffectues++; }
    }
    if (getPourcentagePv() < 0.95f) { recevoirSoin(stats.puissanceSoin / 2); soinsEffectues++; }
    if (soinsEffectues > 0) cooldownSpecial = cooldownSpecialMax;
}

std::vector<ObjectifGOAP> Soigneur::genererObjectifs() {
    std::vector<ObjectifGOAP> objectifs;
    ObjectifGOAP soigner_obj("SOIGNER_ALLIE", 90.0f * altruisme);
    soigner_obj.etatCible.setFait("ALLIE_SOIGNE", true);
    objectifs.push_back(soigner_obj);
    ObjectifGOAP securite("SECURITE", 70.0f);
    securite.etatCible.setFait("EN_POSITION", true);
    securite.etatCible.setFait("EN_DANGER", false);
    objectifs.push_back(securite);
    if (getPourcentagePv() < 0.6f) {
        ObjectifGOAP bonus("RAMASSER_BONUS", (1.0f - getPourcentagePv()) * 85.0f);
        bonus.etatCible.setFait("BONUS_RAMASSE", true);
        objectifs.push_back(bonus);
    }
    return objectifs;
}

std::vector<ActionGOAP> Soigneur::genererActionsGOAP() {
    auto actions = Agent::genererActionsGOAP();
    ActionGOAP soin("SOIGNER", 0.5f);
    soin.preconditions["ALLIE_BLESSE"] = true;
    soin.effets["ALLIE_SOIGNE"] = true;
    soin.cible = trouverAllieLePlusBleffe();
    actions.push_back(soin);
    ActionGOAP zone("SOIN_DE_ZONE", 0.3f);
    zone.preconditions["SPECIAL_PRET"] = true;
    zone.preconditions["ALLIE_BLESSE"] = true;
    zone.effets["ALLIE_SOIGNE"] = true;
    actions.push_back(zone);
    ActionGOAP rapprocher("SE_RAPPROCHER_ALLIE", 1.0f);
    rapprocher.preconditions["ALLIE_BLESSE"] = true;
    rapprocher.effets["ALLIE_SOIGNE"] = true;
    rapprocher.cible = trouverAllieLePlusBleffe();
    actions.push_back(rapprocher);
    return actions;
}

bool Soigneur::executerActionGOAP(const ActionGOAP& action) {
    if (action.nom == "SOIGNER") {
        Agent* cible_soin = action.cible;
        if (!cible_soin || cible_soin->estMort()) cible_soin = trouverAllieLePlusBleffe();
        if (cible_soin && !cible_soin->estMort()) {
            if (distanceA(cible_soin) <= stats.porteeSoin) {
                soigner(cible_soin);
                envoyerMessage("SOIN_EFFECTUE", cible_soin->getId(), x, y, z);
            } else {
                deplacerVers(cible_soin->getX(), cible_soin->getY(), 0);
            }
            return true;
        }
        return false;
    }
    else if (action.nom == "SOIN_DE_ZONE") {
        if (specialPret()) { competenceSpeciale(); return true; }
        return false;
    }
    else if (action.nom == "SE_RAPPROCHER_ALLIE") {
        Agent* cible_soin = action.cible;
        if (!cible_soin || cible_soin->estMort()) cible_soin = trouverAllieLePlusBleffe();
        if (cible_soin && !cible_soin->estMort()) {
            deplacerVers(cible_soin->getX(), cible_soin->getY(), 0);
            return true;
        }
        return false;
    }
    return Agent::executerActionGOAP(action);
}
void Soigneur::decider()
    {
        float ordreX = -1, ordreY = -1, ordreZ = 0;
        bool ordreRegrouper = false;
        for (const Message& msg : boiteAuxLettres)
            if (msg.type == "ORDRE_REGROUPER")
                { ordreRegrouper = true; ordreX = msg.posX; ordreY = msg.posY; ordreZ = msg.posZ; }
        boiteAuxLettres.clear();

        if (specialPret())
            {
                int blessesProches = 0;
                for (Agent* a : alliesProches)
                    if (a->getPourcentagePv() < 0.7f) blessesProches++;
                if (blessesProches >= 2 || getPourcentagePv() < 0.5f)
                    { competenceSpeciale(); return; }
            }

        // ── Colle aux alliés ────────────────────────────────────────────
        if (!alliesProches.empty()) {
            float cx = 0, cy = 0;
            for (Agent* a : alliesProches) { cx += a->getX(); cy += a->getY(); }
            cx /= alliesProches.size();
            cy /= alliesProches.size();

            // If too far from the group center, regroup first
            if (distanceAPos(cx, cy, 0) > 4.0f) {
                actionCourante = "Rejoint le groupe";
                deplacerVers(cx, cy, 0);
                return;
            }
        }

        // Fuite si ennemi trop proche
        if (!ennemisProches.empty())
            {
                Agent* ep = trouverEnnemiLePlusProche();
                if (ep && distanceA(ep) < 3.0f && alliesProches.empty())
                    {
                        actionCourante = "Fuit - en danger!";
                        ordreRecu = "";
                        cibleCombat = nullptr;
                        if (environnement)
                            {
                                const InfluenceMap& im = environnement->getInfluenceMap();
                                float safeX, safeY;
                                if (im.trouverPositionFuite(x, y, 5.0f, safeX, safeY))
                                    {
                                        deplacerVers(safeX, safeY, 0);
                                        envoyerMessage("SOIGNEUR_EN_DANGER", id, x, y, z);
                                        return;
                                    }
                            }
                        float dx = x - ep->getX(), dy = y - ep->getY();
                        float d = std::sqrt(dx*dx + dy*dy);
                        if (d > 0.1f) deplacerVers(x + dx/d * 4.0f, y + dy/d * 4.0f, 0);
                        envoyerMessage("SOIGNEUR_EN_DANGER", id, x, y, z);
                        return;
                    }
            }

        if (ordreRegrouper && ordreX >= 0)
            {
                ordreRecu = "Regrouper";
                actionCourante = "Suit ordre chef";
                cibleCombat = nullptr;
                deplacerVers(ordreX, ordreY, ordreZ);
                return;
            }

        if (deciderAvecGOAP()) return;

        // Fallback
        Agent* plusBlesse = trouverAllieLePlusBleffe();
        if (plusBlesse && plusBlesse->getPourcentagePv() < 0.5f)
            {
                if (distanceA(plusBlesse) <= stats.porteeSoin)
                    {
                        actionCourante = "Soigne #" + std::to_string(plusBlesse->getId());
                        ordreRecu = "";
                        soigner(plusBlesse);
                        envoyerMessage("SOIN_EFFECTUE", plusBlesse->getId(), x, y, z);
                    }
                else
                    {
                        actionCourante = "Va soigner #" + std::to_string(plusBlesse->getId());
                        ordreRecu = "";
                        deplacerVers(plusBlesse->getX(), plusBlesse->getY(), 0);
                    }
                return;
            }

        ActionPossible action = choisirMeilleureAction();
        if (action.nom == "AIDER" && action.cible)
            {
                actionCourante = "Aide #" + std::to_string(action.cible->getId());
                ordreRecu = "";
                if (distanceA(action.cible) <= stats.porteeSoin) soigner(action.cible);
                else deplacerVers(action.cible->getX(), action.cible->getY(), 0);
            }
        else if (action.nom == "CAPTURER")
            {
                actionCourante = "Capture base";
                ordreRecu = "";
                deplacerVers(action.posX, action.posY, action.posZ);
            }
        else if (action.nom == "SE_REGROUPER" || action.nom == "PATROUILLER")
            {
                actionCourante = "Se regroupe";
                ordreRecu = "";
                if (!alliesProches.empty())
                    {
                        float cx=0, cy=0;
                        for (Agent* a : alliesProches) { cx+=a->getX(); cy+=a->getY(); }
                        float n = (float)alliesProches.size();
                        if (distanceAPos(cx/n, cy/n, 0) > 3.0f) deplacerVers(cx/n, cy/n, 0);
                    }
            }
    }