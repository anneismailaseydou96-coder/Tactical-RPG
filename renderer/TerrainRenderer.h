// ============================================================================
// TERRAINRENDERER.H — Sol avec grille de decor (herbe, eau, fleurs)
// ============================================================================
// MODIFIE v4 :
//   - Fallback : inclut les 2 ponts (meme logique que Environnement.cpp)
//   - Ponts rendus avec une texture de planches (DrawCube)
// ============================================================================

#pragma once
#include "raylib.h"
#include "raymath.h"
#include "RenderConfig.h"
#include "GameState.h"
#include "CameraController.h"
#include <cmath>
#include <algorithm>

class TerrainRenderer
{
public:
    void drawGrid(const GameSnapshot &snap) const
    {
        float w = snap.gridW * RC::CELL;
        float h = snap.gridH * RC::CELL;

        DrawPlane({w * .5f, RC::FLOOR_Y - 0.01f, h * .5f}, {w * 1.4f, h * 1.4f}, RC::GRASS_A);

        bool hasGrid = !snap.grid.empty() &&
                       (int)snap.grid.size() >= snap.gridH &&
                       (int)snap.grid[0].size() >= snap.gridW;

        int pont1Y = snap.gridH / 4;
        int pont2Y = snap.gridH * 3 / 4;

        for (int iy = 0; iy < snap.gridH; iy++)
        {
            for (int ix = 0; ix < snap.gridW; ix++)
            {

                CellType ct = CellType::HERBE;
                bool isBridge = false;
                // ─────────── LOGIQUE ───────────
                if (hasGrid)
                {
                    ct = snap.grid[iy][ix].type;
                }
                // ─────────── PONTS ───────────
                bool onBridge = (iy >= pont1Y - 1 && iy <= pont1Y + 1) ||
                                (iy >= pont2Y - 1 && iy <= pont2Y + 1);
                if (onBridge)
                {
                    ct = CellType::HERBE;
                    isBridge = true;
                }

                Vector3 p = {
                    ix * RC::CELL + RC::CELL * .5f,
                    RC::FLOOR_Y,
                    iy * RC::CELL + RC::CELL * .5f};

                // ─────────── PONT ───────────
                if (isBridge)
                {
                    Color plank = {140, 110, 70, 255};
                    Color plankDark = {110, 85, 55, 255};
                    p.y = RC::FLOOR_Y + 0.005f;

                    DrawPlane(p, {RC::CELL * .96f, RC::CELL * .96f}, plank);

                    for (int pl = 0; pl < 3; pl++)
                    {
                        float pz = p.z - RC::CELL * 0.3f + pl * RC::CELL * 0.3f;
                        DrawCube({p.x, p.y + 0.008f, pz},
                                 RC::CELL * 0.9f, 0.01f, 0.03f, plankDark);
                    }
                    continue;
                }

                // ─────────── RENDU ───────────
                switch (ct)
                {
                case CellType::FLEUR:
                {
                    int hash = (ix * 73 + iy * 137) % 7;
                    Color gc = (hash < 3) ? RC::GRASS_A : (hash < 5) ? RC::GRASS_B
                                                                     : RC::GRASS_C;
                    p.y = RC::FLOOR_Y + 0.001f * (hash % 3);

                    DrawPlane(p, {RC::CELL * .98f, RC::CELL * .98f}, gc);
                    drawFlower(p, ix, iy);
                }
                break;
                case CellType::ROCHE:
                {
                    int hash = (ix * 53 + iy * 97) % 5;
                    p.y = RC::FLOOR_Y + 0.002f;

                    // Base grey rocky color
                    Color rocheColor = {
                        (unsigned char)std::clamp(110 + hash * 4, 0, 255),
                        (unsigned char)std::clamp(100 + hash * 3, 0, 255),
                        (unsigned char)std::clamp(90 + hash * 2, 0, 255),
                        255};
                    DrawPlane(p, {RC::CELL * .98f, RC::CELL * .98f}, rocheColor);

                    // Small rock pebble on top for texture
                    DrawCube({p.x, p.y + 0.02f, p.z},
                             RC::CELL * 0.3f, 0.04f, RC::CELL * 0.3f,
                             Color{80, 72, 65, 255});
                }
                break;

                case CellType::HERBE:
                default:
                {
                    int hash = (ix * 73 + iy * 137) % 7;
                    Color c = (hash < 3) ? RC::GRASS_A : (hash < 5) ? RC::GRASS_B
                                                                    : RC::GRASS_C;

                    p.y = RC::FLOOR_Y + 0.001f * (hash % 3);

                    DrawPlane(p, {RC::CELL * .98f, RC::CELL * .98f}, c);
                }
                break;
                }
            }
        }
    }

    void drawHeatmap(const GameSnapshot &snap, int equipe) const
    {
        auto it = snap.cartesChaleur.find(equipe);
        if (it == snap.cartesChaleur.end())
            return;
        for (const HeatCell &hc : it->second)
        {
            if (hc.intensite < 0.05f)
                continue;
            float r = std::min(1.f, hc.intensite / RC::HEAT_MAX);
            Color c = {255, (unsigned char)(80 - r * 40), 15, (unsigned char)(r * 120)};
            Vector3 p = {hc.cx * RC::CELL + RC::CELL * .5f,
                         RC::FLOOR_Y + RC::SLAB_H + .01f + hc.cz * RC::Z_SCALE,
                         hc.cy * RC::CELL + RC::CELL * .5f};
            DrawCylinder(p, RC::CELL * .8f, RC::CELL * .6f, .04f, 12, c);
        }
    }

    void drawBorder(const GameSnapshot &snap) const
    {
        float w = snap.gridW * RC::CELL, h = snap.gridH * RC::CELL;
        Color s = {120, 115, 105, 255};
        float wH = .15f, wW = .2f;
        DrawCube({w * .5f, wH * .5f, -wW * .5f}, w + wW * 2, wH, wW, s);
        DrawCube({w * .5f, wH * .5f, h + wW * .5f}, w + wW * 2, wH, wW, s);
        DrawCube({-wW * .5f, wH * .5f, h * .5f}, wW, wH, h, s);
        DrawCube({w + wW * .5f, wH * .5f, h * .5f}, wW, wH, h, s);
    }

private:
    void drawFlower(Vector3 base, int ix, int iy) const
    {
        unsigned hash = (unsigned)(ix * 2654435761u + iy * 340573321u);
        int variant = hash % 3;

        Color petal;
        if (variant == 0)
            petal = RC::FLOWER_PETAL_A;
        else if (variant == 1)
            petal = RC::FLOWER_PETAL_B;
        else
            petal = RC::FLOWER_PETAL_C;

        float ox = ((hash >> 4) % 10 - 5) * 0.08f;
        float oz = ((hash >> 8) % 10 - 5) * 0.08f;
        float fx = base.x + ox;
        float fz = base.z + oz;

        float stemH = 0.2f + ((hash >> 12) % 10) * 0.01f;
        DrawCylinder({fx, base.y + 0.01f, fz}, 0.02f, 0.015f, stemH, 4, RC::FLOWER_STEM);

        float sway = sinf((float)GetTime() * 2.5f + ix + iy) * 0.02f;
        DrawSphere({fx + sway, base.y + stemH + 0.06f, fz}, 0.07f, petal);
        DrawSphere({fx + sway, base.y + stemH + 0.08f, fz}, 0.03f, {255, 230, 50, 255});
    }
};