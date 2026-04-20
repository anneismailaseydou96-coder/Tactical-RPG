// ============================================================================
// INFLUENCE_MAP.H — Carte d'influence a 3 couches (header-only)
// ============================================================================
// Remplace la CarteChaleur unidimensionnelle par un systeme riche a 3 couches :
//
//   1. DANGER     : influence ennemie (position des ennemis, zones de tir)
//   2. SUPPORT    : influence alliee (position des allies, zones de soin)
//   3. STRATEGIQUE: valeur objective (bases capturables, points cles)
//
// Chaque couche est une grille 2D dont les valeurs se propagent autour
// des sources avec un falloff lineaire. La carte est recalculee chaque
// tour par l'Environnement avant la phase IA des agents.
//
// Les agents consultent la carte pour :
//   - Moduler leurs scores d'utilite (evaluerAttaque, evaluerFuite...)
//   - Trouver des positions optimales (tir, fuite, regroupement)
//   - Le GOAP : definir les faits "EN_DANGER", "EN_SECURITE", etc.
// ============================================================================

#ifndef INFLUENCE_MAP_H
#define INFLUENCE_MAP_H

#include <vector>
#include <cmath>
#include <algorithm>
#include <iostream>

// ============================================================================
// CELLULE D'INFLUENCE — Une case de la grille avec 3 valeurs
// ============================================================================
struct CelluleInfluence {
    float danger     = 0.0f;   // Menace ennemie
    float support    = 0.0f;   // Presence alliee
    float strategique = 0.0f;  // Valeur objective (bases, positions cles)

    // ── Score pondere : combine les 3 couches selon des poids ──────────────
    // pdDanger positif = on FUIT le danger → score negatif
    // pdSupport positif = on CHERCHE le support → score positif
    // pdStrat positif = on CHERCHE la valeur strategique → score positif
    float getScore(float pdDanger, float pdSupport, float pdStrat) const {
        return -pdDanger * danger + pdSupport * support + pdStrat * strategique;
    }
};

// ============================================================================
// CARTE D'INFLUENCE — Grille 2D avec propagation
// ============================================================================
class InfluenceMap {
private:
    int largeurGrille, hauteurGrille;
    float tailleCellule;
    float decroissance;
    std::vector<std::vector<CelluleInfluence>> grille;

    // ── Conversion coordonnees monde → grille ──────────────────────────────
    int toGrilleX(float x) const {
        return std::max(0, std::min(largeurGrille - 1,
                                    (int)(x / tailleCellule)));
    }
    int toGrilleY(float y) const {
        return std::max(0, std::min(hauteurGrille - 1,
                                    (int)(y / tailleCellule)));
    }

    // ── Propagation d'influence autour d'un point ──────────────────────────
    // L'intensite decroit lineairement avec la distance.
    // couche : 0 = danger, 1 = support, 2 = strategique
    void propagerInfluence(int cx, int cy, float intensite,
                            int couche, int rayon = 3)
    {
        for (int dy = -rayon; dy <= rayon; dy++) {
            for (int dx = -rayon; dx <= rayon; dx++) {
                int nx = cx + dx, ny = cy + dy;
                if (nx < 0 || nx >= largeurGrille ||
                    ny < 0 || ny >= hauteurGrille)
                    continue;

                float dist = std::sqrt((float)(dx * dx + dy * dy));
                if (dist > (float)rayon) continue;

                float falloff = intensite *
                    std::max(0.0f, 1.0f - dist / (float)(rayon + 1));

                switch (couche) {
                    case 0: grille[ny][nx].danger     += falloff; break;
                    case 1: grille[ny][nx].support     += falloff; break;
                    case 2: grille[ny][nx].strategique += falloff; break;
                }
            }
        }
    }

public:
    // ── Constructeurs ──────────────────────────────────────────────────────
    InfluenceMap()
        : largeurGrille(0), hauteurGrille(0),
          tailleCellule(2.0f), decroissance(0.7f) {}

    InfluenceMap(int largeurMonde, int hauteurMonde,
                  float tailleCel = 2.0f, float decr = 0.7f)
        : tailleCellule(tailleCel), decroissance(decr)
    {
        largeurGrille = (int)std::ceil((float)largeurMonde / tailleCellule);
        hauteurGrille = (int)std::ceil((float)hauteurMonde / tailleCellule);
        grille.resize(hauteurGrille,
                      std::vector<CelluleInfluence>(largeurGrille));
    }

    void initialiser(int largeurMonde, int hauteurMonde, float tc = 2.0f) {
        tailleCellule = tc;
        largeurGrille = (int)std::ceil((float)largeurMonde / tailleCellule);
        hauteurGrille = (int)std::ceil((float)hauteurMonde / tailleCellule);
        grille.assign(hauteurGrille,
                      std::vector<CelluleInfluence>(largeurGrille));
    }

    // ── Remise a zero complete de toutes les couches ───────────────────────
    void reinitialiser() {
        for (auto& ligne : grille)
            for (auto& c : ligne)
                c = CelluleInfluence();
    }

    // ====================================================================
    // AJOUT D'INFLUENCE — Appele par Environnement lors du recalcul
    // ====================================================================

    void ajouterDanger(float x, float y, float intensite, int rayon = 3) {
        propagerInfluence(toGrilleX(x), toGrilleY(y), intensite, 0, rayon);
    }

    void ajouterSupport(float x, float y, float intensite, int rayon = 3) {
        propagerInfluence(toGrilleX(x), toGrilleY(y), intensite, 1, rayon);
    }

    void ajouterStrategique(float x, float y, float intensite, int rayon = 4) {
        propagerInfluence(toGrilleX(x), toGrilleY(y), intensite, 2, rayon);
    }

    // ====================================================================
    // LECTURE DE L'INFLUENCE — Appele par les agents
    // ====================================================================

    float getDanger(float x, float y) const {
        if (largeurGrille == 0) return 0.0f;
        return grille[toGrilleY(y)][toGrilleX(x)].danger;
    }

    float getSupport(float x, float y) const {
        if (largeurGrille == 0) return 0.0f;
        return grille[toGrilleY(y)][toGrilleX(x)].support;
    }

    float getStrategique(float x, float y) const {
        if (largeurGrille == 0) return 0.0f;
        return grille[toGrilleY(y)][toGrilleX(x)].strategique;
    }

    const CelluleInfluence& getCellule(float x, float y) const {
        return grille[toGrilleY(y)][toGrilleX(x)];
    }

    float getTailleCellule() const { return tailleCellule; }
    int getLargeurGrille()   const { return largeurGrille; }
    int getHauteurGrille()   const { return hauteurGrille; }

    // ====================================================================
    // RECHERCHE DE POSITIONS OPTIMALES
    // ====================================================================

    // ── Recherche generique : meilleure position dans un rayon ──────────
    // pdDanger, pdSupport, pdStrat : poids pour chaque couche.
    // Un poids negatif pour le danger = on fuit le danger.
    bool trouverMeilleurePosition(float fromX, float fromY, float rayon,
                                   float pdDanger, float pdSupport,
                                   float pdStrat,
                                   float& outX, float& outY) const
    {
        if (largeurGrille == 0) return false;

        int cx = toGrilleX(fromX), cy = toGrilleY(fromY);
        int r = std::max(1, (int)(rayon / tailleCellule));

        float meilleurScore = -1e9f;
        int bestX = cx, bestY = cy;
        bool found = false;

        for (int dy = -r; dy <= r; dy++) {
            for (int dx = -r; dx <= r; dx++) {
                int nx = cx + dx, ny = cy + dy;
                if (nx < 0 || nx >= largeurGrille ||
                    ny < 0 || ny >= hauteurGrille)
                    continue;
                float dist = std::sqrt((float)(dx * dx + dy * dy));
                if (dist > (float)r) continue;

                float score = grille[ny][nx].getScore(
                    pdDanger, pdSupport, pdStrat);

                if (score > meilleurScore) {
                    meilleurScore = score;
                    bestX = nx;
                    bestY = ny;
                    found = true;
                }
            }
        }

        if (found) {
            outX = (bestX + 0.5f) * tailleCellule;
            outY = (bestY + 0.5f) * tailleCellule;
        }
        return found;
    }

    // ── Position de fuite : faible danger, fort support ────────────────────
    bool trouverPositionFuite(float fromX, float fromY, float rayon,
                               float& outX, float& outY) const
    {
        return trouverMeilleurePosition(
            fromX, fromY, rayon, 2.0f, 1.5f, 0.0f, outX, outY);
    }

    // ── Position de tir : danger modere, support, valeur strat ─────────────
    bool trouverPositionTir(float fromX, float fromY, float rayon,
                             float& outX, float& outY) const
    {
        return trouverMeilleurePosition(
            fromX, fromY, rayon, 1.0f, 1.0f, 0.5f, outX, outY);
    }

    // ── Position strategique : forte valeur objective ──────────────────────
    bool trouverPositionStrategique(float fromX, float fromY, float rayon,
                                     float& outX, float& outY) const
    {
        return trouverMeilleurePosition(
            fromX, fromY, rayon, 0.5f, 0.3f, 2.0f, outX, outY);
    }

    // ====================================================================
    // ANALYSE GLOBALE
    // ====================================================================

    // ── Zone la plus dangereuse de toute la carte ──────────────────────────
    // Remplacement direct de CarteChaleur::trouverZonePlusDangereuse()
    bool trouverZonePlusDangereuse(float& outX, float& outY) const {
        if (largeurGrille == 0) return false;

        float maxDanger = 0.0f;
        int bestX = 0, bestY = 0;

        for (int y = 0; y < hauteurGrille; y++) {
            for (int x = 0; x < largeurGrille; x++) {
                if (grille[y][x].danger > maxDanger) {
                    maxDanger = grille[y][x].danger;
                    bestX = x;
                    bestY = y;
                }
            }
        }
        if (maxDanger < 0.05f) return false;

        outX = (bestX + 0.5f) * tailleCellule;
        outY = (bestY + 0.5f) * tailleCellule;
        return true;
    }

    // ── Decroissance temporelle de toutes les couches ──────────────────────
    void decroitre() {
        for (auto& ligne : grille) {
            for (auto& c : ligne) {
                c.danger     *= decroissance;
                c.support    *= decroissance;
                c.strategique *= decroissance;
            }
        }
    }

    // ── Debug : afficher les zones a forte intensite ───────────────────────
    void afficher() const {
        for (int y = 0; y < hauteurGrille; y++) {
            for (int x = 0; x < largeurGrille; x++) {
                const auto& c = grille[y][x];
                if (c.danger > 0.1f || c.support > 0.1f ||
                    c.strategique > 0.1f)
                {
                    float wx = (x + 0.5f) * tailleCellule;
                    float wy = (y + 0.5f) * tailleCellule;
                    std::cout << "   IM(" << wx << "," << wy << ")"
                              << " D=" << c.danger
                              << " S=" << c.support
                              << " V=" << c.strategique << std::endl;
                }
            }
        }
    }
};

#endif
