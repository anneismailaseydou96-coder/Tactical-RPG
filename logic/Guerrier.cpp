// ============================================================================
// GUERRIER.CPP — TEMPS REEL CONTINU
// ============================================================================

#include "Guerrier.h"
#include "Environnement.h"
#include <iostream>
#include <cmath>
#include <cstdlib>

Guerrier::Guerrier(int id, int equipe, float x, float y, float z)
    : Agent(id, equipe, x, y, z)
{
    this->pv = 150;
    this->pvMax = 150;
    this->stats.attaque = 25;
    this->stats.defense = 8;
    this->stats.porteeAttaque = 1.5f;
    this->stats.vitesseDeplacement = 1.0f;
    this->stats.chanceCritique = 0.10f;
    this->stats.multiplicateurCrit = 2.0f;
    this->stats.cooldownAttaque = 1;
    this->cooldownSpecialMax = 4.0f;
    this->cooldownSpecial = 0.0f;
    this->temerite = 0.75f;
    this->altruisme = 0.35f;
    this->strategie = 0.45f;
    this->agressivite = 0.85f;
}

void Guerrier::competenceSpeciale()
{
    if (!specialPret())
        return;
    Agent *ennemi = trouverEnnemiLePlusProche();
    if (!ennemi)
        return;

    float dist = distanceA(ennemi);
    if (dist > stats.porteeAttaque)
    {
        float dx = ennemi->getX() - x, dy = ennemi->getY() - y;
        float d = std::sqrt(dx * dx + dy * dy);
        if (d > 0.1f)
            deplacer((dx / d) * 3.0f, (dy / d) * 3.0f, 0);
    }

    dist = distanceA(ennemi);
    if (dist <= stats.porteeAttaque * 1.5f)
    {
        int degats = stats.attaque * 2;
        ennemi->subirDegats(degats);
        if (environnement)
        {
            LogicVisualEffect fx;
            fx.type = LogicEffectType::ATTAQUE_EPEE;
            fx.startX = x;
            fx.startY = y;
            fx.endX = ennemi->getX();
            fx.endY = ennemi->getY();
            fx.remainingLife = 1.2f;
            fx.totalLife = 1.2f;
            fx.equipe = equipe;
            fx.r = 255;
            fx.g = 50;
            fx.b = 30;
            fx.a = 255;
            environnement->ajouterEffet(fx);
        }
        if (ennemi->estMort())
            envoyerMessage("ENNEMI_ELIMINE", ennemi->getId(),
                           ennemi->getX(), ennemi->getY(), ennemi->getZ());
    }
    cooldownSpecial = cooldownSpecialMax;
}

std::vector<ObjectifGOAP> Guerrier::genererObjectifs()
{
    std::vector<ObjectifGOAP> objectifs;
    ObjectifGOAP eliminer("ELIMINER_ENNEMI", 80.0f * agressivite);
    eliminer.etatCible.setFait("ENNEMI_MORT", true);
    objectifs.push_back(eliminer);
    ObjectifGOAP capturer("CAPTURER_BASE", 40.0f * strategie);
    capturer.etatCible.setFait("BASE_CAPTUREE", true);
    objectifs.push_back(capturer);
    if (getPourcentagePv() < 0.25f)
    {
        ObjectifGOAP survivre("SURVIVRE", 90.0f);
        survivre.etatCible.setFait("EN_DANGER", false);
        survivre.etatCible.setFait("EN_POSITION", true);
        objectifs.push_back(survivre);
    }
    if (getPourcentagePv() < 0.6f)
    {
        ObjectifGOAP bonus("RAMASSER_BONUS", (1.0f - getPourcentagePv()) * 85.0f);
        bonus.etatCible.setFait("BONUS_RAMASSE", true);
        objectifs.push_back(bonus);
    }
    return objectifs;
}

void Guerrier::decider()
{
    // ── Ordres du Chef ──────────────────────────────────────────────────
    int cibleOrdre = -1;
    float ordreX = -1, ordreY = -1, ordreZ = 0;
    bool ordreRegrouper = false, ordreFlanquer = false, ordreAvancer = false;

    for (const Message &msg : boiteAuxLettres)
    {
        if (msg.type == "ORDRE_CIBLE")
            cibleOrdre = msg.cibleId;
        else if (msg.type == "ORDRE_REGROUPER")
        {
            ordreRegrouper = true;
            ordreX = msg.posX;
            ordreY = msg.posY;
            ordreZ = msg.posZ;
        }
        else if (msg.type == "ORDRE_FLANQUER")
        {
            ordreFlanquer = true;
            ordreX = msg.posX;
            ordreY = msg.posY;
            ordreZ = msg.posZ;
        }
        else if (msg.type == "ORDRE_AVANCER")
        {
            ordreAvancer = true;
            ordreX = msg.posX;
            ordreY = msg.posY;
            ordreZ = msg.posZ;
        }
    }
    boiteAuxLettres.clear();

    if (cibleOrdre >= 0 && environnement)
    {
        ordreRecu = "Cible #" + std::to_string(cibleOrdre);
        actionCourante = "Attaque ordre chef";
        Agent *cible = environnement->getAgentParId(cibleOrdre);
        if (cible && !cible->estMort())
        {
            std::cout << "[Guerrier #" << id << "] Ordre reçu → attaque #" << cibleOrdre << std::endl;
            cibleCombat = cible;
            if (distanceA(cible) <= stats.porteeAttaque)
                attaquer(cible);
            else
                deplacerVers(cible->getX(), cible->getY(), 0);
            return;
        }
    }
    if (ordreFlanquer)
    {
        ordreRecu = "Flanquer";
        actionCourante = "Flanquement";
        cibleCombat = nullptr;
        float dx = x - ordreX, dy = y - ordreY;
        float d = std::sqrt(dx * dx + dy * dy) + 0.001f;
        deplacerVers(-dy / d * 2.0f + ordreX, dx / d * 2.0f + ordreY, ordreZ);
        return;
    }
    if ((ordreRegrouper || ordreAvancer) && ordreX >= 0)
    {
        ordreRecu = ordreRegrouper ? "Regrouper" : "Avancer";
        actionCourante = "Suit ordre chef";
        cibleCombat = nullptr;
        deplacerVers(ordreX, ordreY, ordreZ);
        return;
    }

    // ── Charge ──────────────────────────────────────────────────────────
    if (specialPret() && !ennemisProches.empty())
    {
        Agent *ennemi = trouverEnnemiLePlusProche();
        if (ennemi && distanceA(ennemi) < 4.0f)
        {
            competenceSpeciale();
            return;
        }
    }

    // ── GOAP ────────────────────────────────────────────────────────────
    if (deciderAvecGOAP())
        return;

    // ── Fallback ────────────────────────────────────────────────────────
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
    }
    else if (action.nom == "FUIR")
    {
        actionCourante = "Fuit!";
        ordreRecu = "";
        cibleCombat = nullptr;
        if (!ennemisProches.empty())
        {
            Agent *e = trouverEnnemiLePlusProche();
            float dx = x - e->getX(), dy = y - e->getY();
            float d = std::sqrt(dx * dx + dy * dy);
            if (d > 0.1f)
                deplacerVers(x + dx / d * 4.0f, y + dy / d * 4.0f, 0);
        }
    }
    else if (action.nom == "AIDER" && action.cible)
    {
        actionCourante = "Aide #" + std::to_string(action.cible->getId());
        ordreRecu = "";
        cibleCombat = nullptr;
        deplacerVers(action.cible->getX(), action.cible->getY(), 0);
    }
    else if (action.nom == "SE_REGROUPER")
    {
        actionCourante = "Se regroupe";
        ordreRecu = "";
        cibleCombat = nullptr;
        if (!alliesProches.empty())
        {
            float cx = 0, cy = 0;
            int n = 0;
            for (Agent *a : alliesProches)
            {
                cx += a->getX();
                cy += a->getY();
                n++;
            }
            deplacerVers(cx / n, cy / n, 0);
        }
        else if (environnement)
        {
            deplacerVers(environnement->getLargeur() / 2.f, environnement->getHauteur() / 2.f, 0);
        }
    }
    else if (action.nom == "PATROUILLER")
    {
        actionCourante = "Patrouille";
        ordreRecu = "";
        cibleCombat = nullptr;
        // Toutes les bases capturées ? → mode offensif
        bool toutesCapturees = true;
        for (const Base &b : environnement->getBases())
        {
            if (b.getEquipe() != equipe)
            {
                toutesCapturees = false;
                break;
            }
            if (toutesCapturees || !ennemisProches.empty())
            {
                // Compter les ennemis visibles
                int nbEnnemis = (int)ennemisProches.size();
                int nbAllies = (int)alliesProches.size();

                if (nbEnnemis == 1)
                {
                    // Ennemi solo → chasse seul
                    Agent *e = trouverEnnemiLePlusProche();
                    if (e)
                        deplacerVers(e->getX(), e->getY(), 0);
                    attaquer(e);
                }
                else if (nbEnnemis > 1 && nbAllies < 2)
                {
                    // Groupe ennemi mais seul → se regrouper d'abord
                    envoyerMessage("BESOIN_AIDE", id, x, y, z);
                    if (environnement)
                    {
                        std::vector<Agent *> eq = environnement->getAgentsDansEquipe(equipe);
                        float cx = 0, cy = 0;
                        int n = 0;
                        for (Agent *a : eq)
                            if (a->getId() != id)
                            {
                                cx += a->getX();
                                cy += a->getY();
                                n++;
                            }
                        if (n > 0)
                            deplacerVers(cx / n, cy / n, 0);
                    }
                }
                else if (nbEnnemis > 1 && nbAllies >= 2)
                {
                    // Groupe ennemi avec allies → attaque coordonnée
                    Agent *e = trouverEnnemiLePlusProche();
                    if (e)
                        deplacerVers(e->getX(), e->getY(), 0);
                    attaquer(e);
                }
            }
            else
            {
                // Bases pas toutes capturées → aller capturer
                const auto &bases = environnement->getBases();
                float distMin = 1e9f;
                float bx = x, by = y;
                for (const Base &b : bases)
                {
                    if (b.getEquipe() == equipe)
                        continue;
                    float d = distanceAPos(b.getX(), b.getY(), 0);
                    if (d < distMin)
                    {
                        distMin = d;
                        bx = b.getX();
                        by = b.getY();
                    }
                }
                deplacerVers(bx, by, 0);
            }
        }
    }
}