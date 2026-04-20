// ============================================================================
// PATHFINDER.H — Recherche de chemin A* sur grille 2D (header-only)
// ============================================================================
// A* 8-directionnel. Prend une grille de booleens (true = bloque).
// Aucune dependance sur TerrainType ni Environnement.
//
// Usage :
//   auto chemin = Pathfinder::trouverChemin(grilleBlocage, largeur, hauteur,
//                                            startX, startY, goalX, goalY);
// ============================================================================

#ifndef PATHFINDER_H
#define PATHFINDER_H

#include <vector>
#include <queue>
#include <cmath>
#include <algorithm>
#include <unordered_set>
#include <utility>

class Pathfinder {
private:
    struct Noeud {
        int x, y;
        float g, h, f;
        int parentIdx;
    };

    static int toKey(int x, int y, int largeur) {
        return y * largeur + x;
    }

public:

    // ════════════════════════════════════════════════════════════════════
    // TROUVER CHEMIN
    // ════════════════════════════════════════════════════════════════════
    // bloque[y][x] = true si la case est infranchissable
    // Positions en coordonnees monde (float), converties en grille.
    // Retourne les waypoints (sans la position de depart).
    // ════════════════════════════════════════════════════════════════════
    static std::vector<std::pair<float,float>> trouverChemin(
        const std::vector<std::vector<bool>>& bloque,
        int largeur, int hauteur,
        float fromX, float fromY,
        float toX, float toY,
        int maxIterations = 400)
    {
        int sx = std::max(0, std::min(largeur - 1, (int)std::round(fromX)));
        int sy = std::max(0, std::min(hauteur - 1, (int)std::round(fromY)));
        int gx = std::max(0, std::min(largeur - 1, (int)std::round(toX)));
        int gy = std::max(0, std::min(hauteur - 1, (int)std::round(toY)));

        if (sx == gx && sy == gy) return {};

        // Si la destination est bloquee, trouver la case libre la plus proche
        if (estBloque(bloque, gx, gy, largeur, hauteur)) {
            if (!trouverCaseLibreProche(bloque, largeur, hauteur, gx, gy))
                return {};
        }

        std::vector<Noeud> noeuds;
        noeuds.reserve(256);

        std::priority_queue<
            std::pair<float, int>,
            std::vector<std::pair<float, int>>,
            std::greater<std::pair<float, int>>
        > ouverts;

        std::unordered_set<int> fermes;

        Noeud start;
        start.x = sx; start.y = sy;
        start.g = 0;
        start.h = heuristique(sx, sy, gx, gy);
        start.f = start.h;
        start.parentIdx = -1;
        noeuds.push_back(start);
        ouverts.push({start.f, 0});

        static const int DX[8] = {-1, 0, 1, -1, 1, -1, 0, 1};
        static const int DY[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
        static const float COUT[8] = {1.41f,1.0f,1.41f,1.0f,1.0f,1.41f,1.0f,1.41f};

        int iterations = 0;

        while (!ouverts.empty() && iterations < maxIterations) {
            iterations++;

            auto top = ouverts.top();
            ouverts.pop();
            int bestIdx = top.second;

            int cx = noeuds[bestIdx].x;
            int cy = noeuds[bestIdx].y;
            int key = toKey(cx, cy, largeur);

            if (fermes.count(key)) continue;
            fermes.insert(key);

            if (cx == gx && cy == gy) {
                return reconstruireChemin(noeuds, bestIdx);
            }

            for (int d = 0; d < 8; d++) {
                int nx = cx + DX[d];
                int ny = cy + DY[d];

                if (nx < 0 || nx >= largeur || ny < 0 || ny >= hauteur) continue;
                if (fermes.count(toKey(nx, ny, largeur))) continue;
                if (estBloque(bloque, nx, ny, largeur, hauteur)) continue;

                // Diagonales : verifier les coins
                if (DX[d] != 0 && DY[d] != 0) {
                    if (estBloque(bloque, cx + DX[d], cy, largeur, hauteur) ||
                        estBloque(bloque, cx, cy + DY[d], largeur, hauteur))
                        continue;
                }

                float newG = noeuds[bestIdx].g + COUT[d];
                float newH = heuristique(nx, ny, gx, gy);

                Noeud voisin;
                voisin.x = nx;
                voisin.y = ny;
                voisin.g = newG;
                voisin.h = newH;
                voisin.f = newG + newH;
                voisin.parentIdx = bestIdx;

                int newIdx = (int)noeuds.size();
                noeuds.push_back(voisin);
                ouverts.push({voisin.f, newIdx});
            }
        }

        return {};
    }

private:

    static float heuristique(int ax, int ay, int bx, int by) {
        float dx = (float)(ax - bx);
        float dy = (float)(ay - by);
        return std::sqrt(dx * dx + dy * dy);
    }

    static bool estBloque(const std::vector<std::vector<bool>>& bloque,
                           int x, int y, int largeur, int hauteur) {
        if (x < 0 || x >= largeur || y < 0 || y >= hauteur) return true;
        return bloque[y][x];
    }

    static bool trouverCaseLibreProche(
        const std::vector<std::vector<bool>>& bloque,
        int largeur, int hauteur, int& x, int& y)
    {
        for (int r = 1; r <= 5; r++) {
            for (int dy = -r; dy <= r; dy++) {
                for (int dx = -r; dx <= r; dx++) {
                    if (std::abs(dx) != r && std::abs(dy) != r) continue;
                    int nx = x + dx, ny = y + dy;
                    if (nx >= 0 && nx < largeur && ny >= 0 && ny < hauteur) {
                        if (!bloque[ny][nx]) {
                            x = nx; y = ny;
                            return true;
                        }
                    }
                }
            }
        }
        return false;
    }

    static std::vector<std::pair<float,float>> reconstruireChemin(
        const std::vector<Noeud>& noeuds, int finalIdx)
    {
        std::vector<std::pair<float,float>> chemin;
        int idx = finalIdx;

        while (idx >= 0) {
            const Noeud& n = noeuds[idx];
            chemin.push_back({(float)n.x, (float)n.y});
            idx = n.parentIdx;
        }

        std::reverse(chemin.begin(), chemin.end());

        if (!chemin.empty()) chemin.erase(chemin.begin());

        return chemin;
    }
};

#endif