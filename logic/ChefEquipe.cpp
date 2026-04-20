// ============================================================================
// CHEFEQUIPE.CPP — TEMPS REEL CONTINU
// ============================================================================

#include "ChefEquipe.h"
#include "Environnement.h"
#include "Soigneur.h"
#include "Archer.h"
#include "Guerrier.h"
#include <iostream>
#include <cmath>

ChefEquipe::ChefEquipe(int id, int equipe, float x, float y, float z)
    : Agent(id, equipe, x, y, z),
      ennemiFocusId(-1), zoneCritiqueX(0), zoneCritiqueY(0), zoneCritiqueZ(0),
      aZoneCritique(false), timerOrdre(0.0f)
{
    this->pv = 160; this->pvMax = 160;
    this->stats.attaque = 22; this->stats.defense = 7;
    this->stats.porteeAttaque = 1.5f; this->stats.vitesseDeplacement = 0.9f;
    this->stats.chanceCritique = 0.12f; this->stats.multiplicateurCrit = 2.0f;
    this->stats.cooldownAttaque = 1;
    this->cooldownSpecialMax = 6.0f;
    this->cooldownSpecial = 0.0f;
    this->porteePerception = 8.0f;
    this->temerite = 0.60f; this->altruisme = 0.70f;
    this->strategie = 0.95f; this->agressivite = 0.65f;
}

void ChefEquipe::competenceSpeciale() {
    if (!specialPret() || !environnement) return;
    int allies_boostes = 0;
    std::vector<Agent*> proches = environnement->getAgentsProches(x, y, z, 4.0f);
    for (Agent* a : proches) {
        if (a && !a->estMort() && estAllie(a)) { a->setBonusAttaque(1.20f); allies_boostes++; }
    }
    if (allies_boostes > 0) cooldownSpecial = cooldownSpecialMax;
}

void ChefEquipe::decider() {
    analyserMessages();
    consulterCarteChaleur();

    timerOrdre += FREQ_DECISION;

    // ── Détection stalemate ─────────────────────────────────────────
    std::vector<Agent*> eq = environnement ? environnement->getAgentsDansEquipe(equipe) : std::vector<Agent*>{};
    bool peuDAllies = (int)eq.size() <= 2;
    bool ennemisPresents = !ennemisProches.empty();

    if (peuDAllies && ennemisPresents)
        timerStalmate += FREQ_DECISION;
    else
        timerStalmate = 0.0f;

    if (timerOrdre >= FREQ_ORDRE) {
        emettreOrdres();
        timerOrdre = 0.0f;
    }

    if (specialPret() && !ennemisProches.empty() && !alliesProches.empty())
        competenceSpeciale();

    combattre();
}
void ChefEquipe::analyserMessages() {
    for (const Message& msg : boiteAuxLettres) {
        if (msg.type == "ENNEMI_REPERE" && environnement)
            environnement->deposerChaleur(equipe, msg.posX, msg.posY, msg.posZ, 1.5f);
        else if (msg.type == "BESOIN_AIDE" && environnement)
            environnement->deposerChaleur(equipe, msg.posX, msg.posY, msg.posZ, 1.0f);
        else if (msg.type == "ENNEMI_ELIMINE")
            if (msg.cibleId == ennemiFocusId) ennemiFocusId = -1;
    }
    boiteAuxLettres.clear();
}

void ChefEquipe::consulterCarteChaleur() {
    if (!environnement) return;
    for (Agent* e : ennemisProches)
        environnement->deposerChaleur(equipe, e->getX(), e->getY(), e->getZ(), 1.2f);
    aZoneCritique = environnement->trouverZoneDangereuse(
        equipe, zoneCritiqueX, zoneCritiqueY, zoneCritiqueZ);
}
void ChefEquipe::emettreOrdres() {
    if (!environnement) return;

    std::vector<Agent*> eq = environnement->getAgentsDansEquipe(equipe);

    // ── Stalemate : forcer attaque ou aller spawn ───────────────────
    if (timerStalmate >= SEUIL_STALEMATE) {
        if ((int)eq.size() >= 2) {
            Agent* cible = trouverEnnemiLePlusProche();
            if (cible) {
                std::cout << "[EQ" << equipe << "][Chef] STALEMATE - ATTAQUE FORCEE sur #"
                          << cible->getId() << "!" << std::endl;
                envoyerMessage("ORDRE_CIBLE", cible->getId(),
                               cible->getX(), cible->getY(), cible->getZ());
                timerStalmate = 0.0f;
                return;
            }
        } else {
            for (const Base& b : environnement->getBases()) {
                if (b.getEquipe() == equipe && b.getType() == TypeBase::SPAWN) {
                    std::cout << "[EQ" << equipe << "][Chef] STALEMATE - Va au SPAWN!" << std::endl;
                    envoyerMessage("ORDRE_REGROUPER", -1, b.getX(), b.getY(), 0.0f);
                    deplacerVers(b.getX(), b.getY(), 0);
                    timerStalmate = 0.0f;
                    return;
                }
            }
        }
    }

    // ── Priorité : Soigneur > Archer > Guerrier > Chef ──────────────
    if (!ennemisProches.empty()) {
        Agent* focus = nullptr;
        int prioriteMax = -1;
        for (Agent* e : ennemisProches) {
            if (!e || e->estMort()) continue;
            int priorite = 0;
            if (dynamic_cast<Soigneur*>(e))      priorite = 4;
            else if (dynamic_cast<Archer*>(e))   priorite = 3;
            else if (dynamic_cast<Guerrier*>(e)) priorite = 2;
            else                                  priorite = 1;
            if (priorite > prioriteMax) { prioriteMax = priorite; focus = e; }
        }
        if (focus) {
            std::string role = dynamic_cast<Soigneur*>(focus) ? "Soigneur" :
                               dynamic_cast<Archer*>(focus)   ? "Archer"   :
                               dynamic_cast<Guerrier*>(focus) ? "Guerrier" : "Chef";
            std::cout << "[EQ" << equipe << "][Chef] Ciblez le " << role
                      << " #" << focus->getId() << "!" << std::endl;
            ennemiFocusId = focus->getId();
            envoyerMessage("ORDRE_CIBLE", ennemiFocusId,
                           focus->getX(), focus->getY(), focus->getZ());
        }
    } else if (aZoneCritique) {
        std::cout << "[EQ" << equipe << "][Chef] Avancez vers ("
                  << (int)zoneCritiqueX << "," << (int)zoneCritiqueY << ")!" << std::endl;
        envoyerMessage("ORDRE_AVANCER", -1, zoneCritiqueX, zoneCritiqueY, zoneCritiqueZ);
    }

    // ── Regrouper si dispersés ───────────────────────────────────────
    if (eq.size() >= 2) {
        float disp = 0.0f;
        for (Agent* a : eq) if (a->getId() != id) disp += distanceA(a);
        disp /= (eq.size() - 1);
        if (disp > porteePerception * 0.8f) {
            std::cout << "[EQ" << equipe << "][Chef] Regroupez-vous!" << std::endl;
            envoyerMessage("ORDRE_REGROUPER", -1, x, y, z);
        }
    }

    // ── Flanquer si supériorité numérique ───────────────────────────
    if (!ennemisProches.empty() && (int)eq.size() > (int)ennemisProches.size() + 1) {
        Agent* ec = trouverEnnemiLePlusProche();
        if (ec) {
            std::cout << "[EQ" << equipe << "][Chef] Flanquez #" << ec->getId() << "!" << std::endl;
            envoyerMessage("ORDRE_FLANQUER", ec->getId(),
                           ec->getX(), ec->getY(), ec->getZ());
        }
    }
}
std::vector<ObjectifGOAP> ChefEquipe::genererObjectifs() {
    std::vector<ObjectifGOAP> objectifs;
    ObjectifGOAP capturer("CAPTURER_BASE", 70.0f * strategie);
    capturer.etatCible.setFait("BASE_CAPTUREE", true);
    objectifs.push_back(capturer);
    if (!ennemisProches.empty()) {
        ObjectifGOAP eliminer("ELIMINER_ENNEMI", 65.0f * agressivite);
        eliminer.etatCible.setFait("ENNEMI_MORT", true);
        objectifs.push_back(eliminer);
    }
    if (getPourcentagePv() < 0.25f) {
        ObjectifGOAP survivre("SURVIVRE", 95.0f);
        survivre.etatCible.setFait("EN_DANGER", false);
        survivre.etatCible.setFait("EN_POSITION", true);
        objectifs.push_back(survivre);
    }
    ObjectifGOAP pos("POSITION_STRATEGIQUE", 50.0f * strategie);
    pos.etatCible.setFait("EN_POSITION", true);
    objectifs.push_back(pos);
    return objectifs;
}

void ChefEquipe::combattre()
    {
        if (deciderAvecGOAP()) return;

        ActionPossible action = choisirMeilleureAction();
        if (action.nom == "ATTAQUER" && action.cible)
            {
                actionCourante = "Attaque #" + std::to_string(action.cible->getId());
                ordreRecu = "";
                cibleCombat = action.cible;
                deplacerVers(action.cible->getX(), action.cible->getY(), 0);
                attaquer(action.cible);
            }
        else if (action.nom == "CAPTURER")
            {
                actionCourante = "Capture base";
                ordreRecu = "";
                cibleCombat = nullptr;
                deplacerVers(action.posX, action.posY, action.posZ);
                envoyerMessage("ORDRE_AVANCER", -1, action.posX, action.posY, action.posZ);
            }
        else if (action.nom == "FUIR" && getPourcentagePv() < 0.25f)
            {
                actionCourante = "Fuit - critique!";
                ordreRecu = "";
                cibleCombat = nullptr;
                if (!ennemisProches.empty())
                    {
                        Agent* e = trouverEnnemiLePlusProche();
                        float dx = x - e->getX(), dy = y - e->getY();
                        float d = std::sqrt(dx*dx + dy*dy);
                        if (d > 0.1f) deplacerVers(x + dx/d * 4.0f, y + dy/d * 4.0f, 0);
                    }
            }
        else if (action.nom == "SE_REGROUPER" && environnement)
            {
                actionCourante = "Regroupe ses troupes";
                ordreRecu = "";
                cibleCombat = nullptr;
                std::vector<Agent*> eq = environnement->getAgentsDansEquipe(equipe);
                float cx=0, cy=0; int n=0;
                for (Agent* a : eq) if (a->getId()!=id) { cx+=a->getX(); cy+=a->getY(); n++; }
                if (n > 0) deplacerVers(cx/n, cy/n, 0);
            }
        else if (action.nom == "PATROUILLER")
            {
                cibleCombat = nullptr;
                bool toutesCapturees = true;
                for (const Base& b : environnement->getBases())
                    if (b.getEquipe() != equipe) { toutesCapturees = false; break; }

                if (toutesCapturees || !ennemisProches.empty())
                    {
                        int nbEnnemis = (int)ennemisProches.size();
                        int nbAllies  = (int)alliesProches.size();
                        if (nbEnnemis == 1)
                            {
                                actionCourante = "Chasse ennemi solo";
                                Agent* e = trouverEnnemiLePlusProche();
                                if (e) { deplacerVers(e->getX(), e->getY(), 0); attaquer(e); }
                            }
                        else if (nbEnnemis > 1 && nbAllies < 2)
                            {
                                actionCourante = "Attend renforts";
                                envoyerMessage("BESOIN_AIDE", id, x, y, z);
                                std::vector<Agent*> eq = environnement->getAgentsDansEquipe(equipe);
                                float cx=0, cy=0; int n=0;
                                for (Agent* a : eq)
                                    if (a->getId()!=id) { cx+=a->getX(); cy+=a->getY(); n++; }
                                if (n > 0) deplacerVers(cx/n, cy/n, 0);
                            }
                        else if (nbEnnemis > 1 && nbAllies >= 2)
                            {
                                actionCourante = "Attaque groupee";
                                Agent* e = trouverEnnemiLePlusProche();
                                if (e) { deplacerVers(e->getX(), e->getY(), 0); attaquer(e); }
                            }
                    }
                else if (aZoneCritique)
                    {
                        actionCourante = "Vers zone critique";
                        deplacerVers(zoneCritiqueX, zoneCritiqueY, zoneCritiqueZ);
                    }
                else
                    {
                        actionCourante = "Capture base";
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

void ChefEquipe::afficherEtat() const {
    Agent::afficherEtat();
}
