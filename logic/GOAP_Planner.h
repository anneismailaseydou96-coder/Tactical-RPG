// ============================================================================
// GOAP_PLANNER.H — Goal-Oriented Action Planning (header-only)
// ============================================================================
// Systeme de planification par recherche A*.
//
// L'agent definit :
//   - Un EtatMonde (ensemble de faits booleens)
//   - Des ActionGOAP (preconditions + effets + cout)
//   - Des ObjectifGOAP (etat cible + priorite)
//
// Le planificateur trouve la sequence d'actions optimale pour atteindre
// un objectif depuis l'etat courant. Le plan est execute tour par tour
// et re-calcule quand il est invalide ou termine.
// ============================================================================

#ifndef GOAP_PLANNER_H
#define GOAP_PLANNER_H

#include <string>
#include <unordered_map>
#include <vector>
#include <queue>
#include <algorithm>
#include <functional>
#include <cmath>

class Agent;

// ============================================================================
// ETAT DU MONDE — Ensemble de faits (nom -> booleen)
// ============================================================================
// Represente l'etat percu du monde par un agent a un instant donne.
// Exemples de faits : "ENNEMI_EN_VUE", "PV_BAS", "SPECIAL_PRET"...
// ============================================================================
struct EtatMonde {
    std::unordered_map<std::string, bool> faits;

    void setFait(const std::string& nom, bool valeur) {
        faits[nom] = valeur;
    }

    bool getFait(const std::string& nom) const {
        auto it = faits.find(nom);
        return it != faits.end() && it->second;
    }

    // ── Verifie si cet etat satisfait tous les faits requis d'un objectif ──
    // Seuls les faits marques "true" dans l'objectif sont exiges.
    bool satisfait(const EtatMonde& objectif) const {
        for (const auto& paire : objectif.faits) {
            if (paire.second) {
                auto it = faits.find(paire.first);
                if (it == faits.end() || !it->second) return false;
            }
        }
        return true;
    }

    // ── Distance heuristique : nombre de faits manquants ───────────────────
    int distance(const EtatMonde& objectif) const {
        int d = 0;
        for (const auto& paire : objectif.faits) {
            if (paire.second) {
                auto it = faits.find(paire.first);
                if (it == faits.end() || it->second != paire.second) d++;
            }
        }
        return d;
    }

    // ── Applique des effets sur une copie de cet etat ──────────────────────
    EtatMonde appliquerEffets(
        const std::unordered_map<std::string, bool>& effets) const
    {
        EtatMonde resultat = *this;
        for (const auto& paire : effets)
            resultat.faits[paire.first] = paire.second;
        return resultat;
    }
};

// ============================================================================
// ACTION GOAP — Une action planifiable avec preconditions et effets
// ============================================================================
// Chaque action a :
//   - nom : identifiant ("ATTAQUER", "RECULER", "SE_POSITIONNER"...)
//   - preconditions : faits qui doivent etre vrais pour pouvoir executer
//   - effets : faits modifies apres execution
//   - cout : cout de l'action (pour la recherche A*)
//   - cible/position : contexte d'execution (quel ennemi, ou aller)
// ============================================================================
struct ActionGOAP {
    std::string nom;
    std::unordered_map<std::string, bool> preconditions;
    std::unordered_map<std::string, bool> effets;
    float cout;

    // Contexte d'execution (rempli lors de la generation)
    Agent* cible = nullptr;
    float posX = 0, posY = 0, posZ = 0;

    ActionGOAP() : cout(1.0f) {}
    ActionGOAP(const std::string& n, float c = 1.0f)
        : nom(n), cout(c) {}

    // ── Verifie si les preconditions sont remplies dans l'etat donne ───────
    bool estRealisable(const EtatMonde& etat) const {
        for (const auto& paire : preconditions) {
            auto it = etat.faits.find(paire.first);
            bool etatValeur = (it != etat.faits.end()) && it->second;
            if (etatValeur != paire.second) return false;
        }
        return true;
    }

    // ── Applique les effets de l'action sur un etat ────────────────────────
    EtatMonde appliquer(const EtatMonde& etat) const {
        return etat.appliquerEffets(effets);
    }
};

// ============================================================================
// OBJECTIF GOAP — Un but avec une priorite
// ============================================================================
// L'agent genere plusieurs objectifs possibles chaque tour.
// Le systeme de selection (Boltzmann) choisit parmi eux.
// ============================================================================
struct ObjectifGOAP {
    std::string nom;
    EtatMonde etatCible;
    float priorite;

    ObjectifGOAP() : priorite(0.0f) {}
    ObjectifGOAP(const std::string& n, float p)
        : nom(n), priorite(p) {}
};

// ============================================================================
// PLANIFICATEUR GOAP — Recherche A* forward
// ============================================================================
// Explore l'espace des etats en appliquant des actions depuis l'etat initial
// jusqu'a atteindre un etat qui satisfait l'objectif.
//
// Limites de securite :
//   - profondeurMax = 6 (plans de 6 actions max)
//   - MAX_ITERATIONS = 200 (evite l'explosion combinatoire)
// ============================================================================
class GOAPPlanner {
private:
    struct Noeud {
        EtatMonde etat;
        float coutG;       // Cout cumule depuis le depart
        float coutH;       // Heuristique (distance a l'objectif)
        float coutF;       // Total = G + H
        int parent;        // Index du noeud parent
        int actionIndex;   // Index de l'action qui a mene ici

        bool operator>(const Noeud& other) const {
            return coutF > other.coutF;
        }
    };

public:
    // ── Trouve un plan (sequence d'actions) pour atteindre l'objectif ──────
    static std::vector<ActionGOAP> planifier(
        const EtatMonde& etatActuel,
        const EtatMonde& objectif,
        const std::vector<ActionGOAP>& actionsDisponibles,
        int profondeurMax = 6)
    {
        if (etatActuel.satisfait(objectif))
            return {};  // Deja a l'objectif

        std::vector<Noeud> noeuds;
        std::priority_queue<
            std::pair<float, int>,
            std::vector<std::pair<float, int>>,
            std::greater<std::pair<float, int>>
        > ouverts;

        // ── Noeud initial ──────────────────────────────────────────────────
        Noeud initial;
        initial.etat = etatActuel;
        initial.coutG = 0;
        initial.coutH = (float)etatActuel.distance(objectif);
        initial.coutF = initial.coutH;
        initial.parent = -1;
        initial.actionIndex = -1;
        noeuds.push_back(initial);
        ouverts.push({initial.coutF, 0});

        int iterations = 0;
        const int MAX_ITERATIONS = 200;

        while (!ouverts.empty() && iterations < MAX_ITERATIONS) {
            iterations++;
            int courantIdx = ouverts.top().second;
            ouverts.pop();

            // ── Copie locale car le vector peut realloquer ─────────────────
            EtatMonde etatCourant = noeuds[courantIdx].etat;
            float coutCourant = noeuds[courantIdx].coutG;

            // ── Objectif atteint → reconstruire le chemin ──────────────────
            if (etatCourant.satisfait(objectif)) {
                std::vector<ActionGOAP> plan;
                int idx = courantIdx;
                while (idx > 0 && noeuds[idx].actionIndex >= 0) {
                    plan.push_back(actionsDisponibles[noeuds[idx].actionIndex]);
                    idx = noeuds[idx].parent;
                }
                std::reverse(plan.begin(), plan.end());
                return plan;
            }

            // ── Verifier la profondeur ─────────────────────────────────────
            int profondeur = 0;
            {
                int i = courantIdx;
                while (i > 0) { i = noeuds[i].parent; profondeur++; }
            }
            if (profondeur >= profondeurMax) continue;

            // ── Expansion : essayer chaque action possible ─────────────────
            for (int a = 0; a < (int)actionsDisponibles.size(); a++) {
                const ActionGOAP& action = actionsDisponibles[a];
                if (!action.estRealisable(etatCourant)) continue;

                EtatMonde nouvelEtat = action.appliquer(etatCourant);
                float newG = coutCourant + action.cout;
                float newH = (float)nouvelEtat.distance(objectif);

                Noeud nouveau;
                nouveau.etat = nouvelEtat;
                nouveau.coutG = newG;
                nouveau.coutH = newH;
                nouveau.coutF = newG + newH;
                nouveau.parent = courantIdx;
                nouveau.actionIndex = a;

                int newIdx = (int)noeuds.size();
                noeuds.push_back(nouveau);
                ouverts.push({nouveau.coutF, newIdx});
            }
        }

        return {};  // Aucun plan trouve
    }
};

#endif
