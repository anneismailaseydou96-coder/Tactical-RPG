// ============================================================================
// RENDERCONFIG.H — Constantes visuelles centralisees
// ============================================================================
// MODIFIE : Ajout couleurs collectibles
// ============================================================================

#pragma once
#include "raylib.h"
#include "raymath.h"

namespace RC
{

    constexpr int TARGET_FPS = 60;
    const char *WINDOW_TITLE = "Tactical RPG 3D — Tournament";

    // ── Layout dynamique ────────────────────────────────────────────────
    inline int screenW() { return GetScreenWidth(); }
    inline int screenH() { return GetScreenHeight(); }
    inline int dashboardH()
    {
        int h = screenH() / 4; 
        return (h < 200) ? 200 : h;
    }
    inline int viewportH() { return screenH() - dashboardH(); }
    inline int viewportW() { return screenW(); }
    inline int dashboardY() { return viewportH(); }

    // ── Camera ──────────────────────────────────────────────────────────
    constexpr float CAM_DIST_INIT = 38.f, CAM_PITCH_INIT = 42.f, CAM_YAW_INIT = 225.f;
    constexpr float CAM_ORBIT_SPD = 0.35f, CAM_ZOOM_SPD = 2.5f;
    constexpr float CAM_ZOOM_MIN = 8.f, CAM_ZOOM_MAX = 80.f;
    constexpr float CAM_PAN_SPD = 0.04f, CAM_FOV = 50.f;

    // ── Terrain ─────────────────────────────────────────────────────────
    constexpr float CELL = 2.f, FLOOR_Y = 0.f, SLAB_H = 0.05f, Z_SCALE = 2.5f;

    // ── Agents ──────────────────────────────────────────────────────────
    constexpr float BODY_R = 0.36f, BODY_H = 0.85f, HEAD_R = 0.22f, CHEF_SCALE = 1.25f;
    constexpr int SLICES = 12, RINGS = 8;
    constexpr float HP_W = 1.1f, HP_H = 0.11f, HP_ABOVE = 0.35f;

    // ── Couleurs terrain ────────────────────────────────────────────────
    constexpr Color SKY_COLOR = {135, 190, 230, 255};
    constexpr Color GRASS_A = {58, 120, 42, 255};
    constexpr Color GRASS_B = {72, 140, 52, 255};
    constexpr Color GRASS_C = {48, 105, 35, 255};
    constexpr Color DIRT_COLOR = {140, 105, 65, 255};

    constexpr Color FLOWER_PETAL_A = {220, 60, 80, 255};
    constexpr Color FLOWER_PETAL_B = {240, 200, 50, 255};
    constexpr Color FLOWER_PETAL_C = {180, 80, 220, 255};
    constexpr Color FLOWER_STEM = {40, 100, 30, 255};

    // ── Arbres ──────────────────────────────────────────────────────────
    constexpr Color TRUNK_DARK = {85, 55, 30, 255};
    constexpr Color TRUNK_LIGHT = {110, 75, 40, 255};
    constexpr Color LEAF_DARK = {30, 85, 25, 255};
    constexpr Color LEAF_MID = {45, 115, 35, 255};
    constexpr Color LEAF_LIGHT = {65, 145, 50, 255};
    constexpr Color LEAF_YELLOW = {130, 150, 40, 255};

    // ── Equipes ─────────────────────────────────────────────────────────
    constexpr Color T1_BODY = {40, 80, 170, 255}, T1_HEAD = {70, 130, 220, 255}, T1_GLOW = {30, 70, 200, 100};
    constexpr Color T2_BODY = {180, 40, 35, 255}, T2_HEAD = {220, 70, 60, 255}, T2_GLOW = {200, 30, 25, 100};

    // ── Roles ───────────────────────────────────────────────────────────
    constexpr Color ROLE_GUERRIER = {220, 175, 40, 255}, ROLE_ARCHER = {60, 180, 60, 255};
    constexpr Color ROLE_SOIGNEUR = {200, 200, 240, 255}, ROLE_CHEF = {255, 215, 0, 255};

    // ── Bases ───────────────────────────────────────────────────────────
    constexpr Color BASE_NEUTRE = {180, 170, 150, 200}, BASE_T1 = {50, 100, 200, 200}, BASE_T2 = {200, 50, 40, 200};

    // ── Collectibles ────────────────────────────────────────────────────
    constexpr Color COLLECT_FLASK = {50, 220, 120, 255};  // Fiole verte
    constexpr Color COLLECT_GLOW = {80, 255, 150, 100};   // Halo
    constexpr Color COLLECT_LIQUID = {30, 180, 90, 230};  // Liquide interieur
    constexpr Color COLLECT_CROSS = {255, 255, 255, 220}; // Croix de soin

    // ── Chaleur & particules ────────────────────────────────────────────
    constexpr float HEAT_H = 0.07f, HEAT_MAX = 3.f;
    constexpr float PART_SPD = 5.5f, PART_LIFE = 0.75f, PART_SZ = 0.11f;

    // ── Flash & auto ────────────────────────────────────────────────────
    constexpr float FLASH_DUR = 0.18f, AUTO_DELAY = 1.0f;

    // ── Effets visuels ──────────────────────────────────────────────────
    constexpr float EFFECT_TIR_DURATION = 0.5f;
    constexpr float EFFECT_EPEE_DURATION = 0.3f;

    // ── Dashboard ───────────────────────────────────────────────────────
    constexpr Color DASH_BG = {15, 18, 25, 250};
    constexpr Color DASH_BORDER = {60, 65, 75, 255};
    constexpr Color DASH_TITLE = {230, 225, 210, 255};
    constexpr Color DASH_NORMAL = {185, 180, 170, 255};
    constexpr Color DASH_HOT = {255, 210, 60, 255};
    constexpr Color DASH_DIM = {95, 95, 100, 255};
    constexpr Color DASH_T1 = {85, 145, 255, 255};
    constexpr Color DASH_T2 = {255, 85, 85, 255};
    constexpr Color HP_GREEN = {45, 200, 45, 255};
    constexpr Color HP_ORANGE = {230, 180, 0, 255};
    constexpr Color HP_RED = {240, 45, 45, 255};

    // ── Tournoi ─────────────────────────────────────────────────────────
    constexpr Color VICTORY_GOLD = {255, 215, 0, 255};
    constexpr Color DEFEAT_RED = {200, 30, 30, 255};
    constexpr Color ROUND_TEXT = {200, 200, 210, 255};

    // ───────────── TEMPLE : STYLE PIERRE MÉDIÉVALE ─────────────

    // Base (fondations, légèrement plus sombre)
    constexpr Color TEMPLE_BASE = {85, 85, 95, 255};

    // Murs principaux (pierre neutre)
    constexpr Color TEMPLE_WALL = {145, 145, 155, 255};

    // Parties hautes / détails (plus clair pour contraste)
    constexpr Color TEMPLE_LIGHT = {185, 185, 195, 255};

    // ───────────── ÉQUIPES (teinte subtile, pas flashy) ─────────────

    // Bleu-gris froid (équipe 1)
    constexpr Color TEMPLE_T1 = {110, 130, 160, 255};

    // Rouge-gris chaud (équipe 2)
    constexpr Color TEMPLE_T2 = {160, 120, 120, 255};

    // ───────────── GLOW (très discret, presque invisible) ─────────────

    constexpr Color TEMPLE_GLOW_T1 = {110, 130, 160, 25};
    constexpr Color TEMPLE_GLOW_T2 = {160, 120, 120, 25};

    // ───────────── NEUTRE ─────────────

    constexpr Color TEMPLE_NEUTRAL = {135, 135, 145, 255};

    // ───────────── REFLETS (léger highlight pierre) ─────────────

    constexpr Color RIVER_SHINE = {200, 200, 210, 80};
}