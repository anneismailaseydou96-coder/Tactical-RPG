// ============================================================================
// CARTECHALEUR.H — Carte de chaleur des menaces (header-only)
// ============================================================================
#ifndef CARTECHALEUR_H
#define CARTECHALEUR_H

#include <vector>
#include <iostream>
#include <algorithm>
#include <cmath>

class CarteChaleur {
public:
    struct Cellule {
        float cx, cy, cz;
        float intensite;
        Cellule(float x, float y, float z, float i)
            : cx(x), cy(y), cz(z), intensite(i) {}
    };

private:
    std::vector<Cellule> cellules;
    float tailleCell;
    float decroissance;

public:
    CarteChaleur(float tailleCell = 2.0f, float decroissance = 0.75f)
        : tailleCell(tailleCell), decroissance(decroissance) {}

    void deposerChaleur(float x, float y, float z, float intensite = 1.0f) {
        float cx = std::round(x / tailleCell) * tailleCell;
        float cy = std::round(y / tailleCell) * tailleCell;
        float cz = std::round(z / tailleCell) * tailleCell;

        for (Cellule& c : cellules) {
            if (std::abs(c.cx-cx)<0.1f && std::abs(c.cy-cy)<0.1f && std::abs(c.cz-cz)<0.1f) {
                c.intensite = std::min(3.0f, c.intensite + intensite);
                return;
            }
        }
        cellules.emplace_back(cx, cy, cz, intensite);
    }

    float getIntensiteA(float x, float y, float z) const {
        float cx = std::round(x / tailleCell) * tailleCell;
        float cy = std::round(y / tailleCell) * tailleCell;
        float cz = std::round(z / tailleCell) * tailleCell;
        for (const Cellule& c : cellules)
            if (std::abs(c.cx-cx)<0.1f && std::abs(c.cy-cy)<0.1f && std::abs(c.cz-cz)<0.1f)
                return c.intensite;
        return 0.0f;
    }

    bool trouverZonePlusDangereuse(float& outX, float& outY, float& outZ) const {
        if (cellules.empty()) return false;
        const Cellule* best = &cellules[0];
        for (const Cellule& c : cellules)
            if (c.intensite > best->intensite) best = &c;
        outX = best->cx; outY = best->cy; outZ = best->cz;
        return true;
    }

    void decroitreTour() {
        for (Cellule& c : cellules) c.intensite *= decroissance;
        cellules.erase(
            std::remove_if(cellules.begin(), cellules.end(),
                           [](const Cellule& c){ return c.intensite < 0.05f; }),
            cellules.end());
    }

    void afficher() const {
        for (const Cellule& c : cellules)
            if (c.intensite > 0.1f)
                std::cout << "   Zone (" << c.cx << "," << c.cy << ") I=" << c.intensite << std::endl;
    }

    const std::vector<Cellule>& getCellules() const { return cellules; }
};

#endif
