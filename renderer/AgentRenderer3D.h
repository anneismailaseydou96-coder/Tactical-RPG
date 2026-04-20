// ============================================================================
// AGENTRENDERER3D.H — Rendu des agents avec GLB ou fallback procedural
// ============================================================================
// Animations : IDLE, MOVING (bob), ATTACKING (fente), HIT (recul+flash),
//              HEALING (glow vert), DYING (shrink+fade)
// Modeles   : warrior.glb, archer.glb, healer.glb, boss.glb
// Fallback  : Primitives (cylindres/spheres) si GLB absent
// ============================================================================

#pragma once
#include "raylib.h"
#include "raymath.h"
#include "RenderConfig.h"
#include "GameState.h"
#include "CameraController.h"
#include <vector>
#include <cmath>
#include <algorithm>

class AgentRenderer3D
{
public:
    // ── Modeles GLB (setModels() appele depuis Renderer::init()) ────────
    Model *mWarrior = nullptr;
    bool *mWarriorLoaded = nullptr;
    Model *mArcher = nullptr;
    bool *mArcherLoaded = nullptr;
    Model *mHealer = nullptr;
    bool *mHealerLoaded = nullptr;
    Model *mBoss = nullptr;
    bool *mBossLoaded = nullptr;

    void setModels(Model *w, bool *wl,
                   Model *a, bool *al,
                   Model *h, bool *hl,
                   Model *b, bool *bl)
    {
        mWarrior = w;
        mWarriorLoaded = wl;
        mArcher = a;
        mArcherLoaded = al;
        mHealer = h;
        mHealerLoaded = hl;
        mBoss = b;
        mBossLoaded = bl;
    }

    static constexpr float GLB_SCALE = 100.0f;

    // ── Couleurs ────────────────────────────────────────────────────────
    static Color bodyColor(const AgentSnapshot &a) { return a.equipe == 1 ? RC::T1_BODY : RC::T2_BODY; }
    static Color headColor(const AgentSnapshot &a)
    {
        switch (a.role)
        {
        case AgentRole::GUERRIER:
            return RC::ROLE_GUERRIER;
        case AgentRole::ARCHER:
            return RC::ROLE_ARCHER;
        case AgentRole::SOIGNEUR:
            return RC::ROLE_SOIGNEUR;
        case AgentRole::CHEF:
            return RC::ROLE_CHEF;
        }
        return WHITE;
    }
    static Color glowColor(const AgentSnapshot &a) { return a.equipe == 1 ? RC::T1_GLOW : RC::T2_GLOW; }

    // ── Rendu d'un agent ────────────────────────────────────────────────
    void drawAgent(const AgentSnapshot &a, bool selected, const Camera3D &cam) const
    {
        if (a.anim == AnimState::DEAD)
            return;
        if (a.estMort && a.anim != AnimState::DYING)
            return;

        float scale = a.estChef ? RC::CHEF_SCALE : 1.0f;
        float bR = RC::BODY_R * scale, bH = RC::BODY_H * scale, hR = RC::HEAD_R * scale;
        Vector3 base = OrbitalCamera::toWorld(a.x + .5f, a.y + .5f, a.z);
        float t = a.animTimer;

        // ── DYING ────────────────────────────────────────────────────────
        if (a.anim == AnimState::DYING)
        {
            float shrink = std::max(0.05f, 1.f - a.deathTimer * .8f);
            bR *= shrink;
            bH *= shrink;
            hR *= shrink;
            base.y -= a.deathTimer * .3f;
            unsigned char da = (unsigned char)(255 * (1.f - a.deathTimer * .7f));
            Color dc = {255, (unsigned char)(100 * (1.f - a.deathTimer)), (unsigned char)(80 * (1.f - a.deathTimer)), da};
            drawBody(a, base, bR, bH, hR, dc, dc, selected, cam);
            return;
        }

        // ── ATTACKING (fente) ────────────────────────────────────────────
        if (a.anim == AnimState::ATTACKING && t < 1.f)
        {
            float at = (t < .35f) ? t / .35f : (t < .65f) ? 1.f - (t - .35f) / .3f
                                                          : 0.f;
            base.x += a.targetDirX * at * .6f * RC::CELL;
            base.z += a.targetDirZ * at * .6f * RC::CELL;
        }

        // ── HIT (recul + tremblement) ────────────────────────────────────
        bool isHit = false;
        if (a.anim == AnimState::HIT && t < 1.f)
        {
            isHit = true;
            float ht = (t < .2f) ? t / .2f : std::max(0.f, 1.f - (t - .2f) / .8f);
            base.x += a.targetDirX * ht * .25f * RC::CELL;
            base.z += a.targetDirZ * ht * .25f * RC::CELL;
            base.x += sinf(t * 40.f) * .04f * (1.f - t);
            base.z += cosf(t * 35.f) * .04f * (1.f - t);
        }

        // ── HEALING (monte) ──────────────────────────────────────────────
        if (a.anim == AnimState::HEALING && t < 1.f)
            base.y += sinf(t * 3.14159f) * .15f;

        // ── MOVING (bob) ─────────────────────────────────────────────────
        if (a.anim == AnimState::MOVING && t < 1.f)
            base.y += sinf(t * 6.28f) * .03f;

        Color bC = bodyColor(a), hC = headColor(a);

        // Flash rouge si touche
        if (isHit)
        {
            float fi = (t < .3f) ? 1.f : std::max(0.f, 1.f - (t - .3f) / .7f);
            bC.r = (unsigned char)std::min(255, bC.r + (int)(fi * 120));
            bC.g = (unsigned char)std::max(0, bC.g - (int)(fi * 80));
            bC.b = (unsigned char)std::max(0, bC.b - (int)(fi * 80));
            if (fi > .5f)
                hC = WHITE;
        }

        // Vert si soigne
        if (a.anim == AnimState::HEALING && t < .7f)
        {
            bC.g = (unsigned char)std::min(255, bC.g + 80);
            hC.g = (unsigned char)std::min(255, hC.g + 80);
        }

        drawBody(a, base, bR, bH, hR, bC, hC, selected, cam);
    }

    void drawAll(const GameSnapshot &snap, int selId,
             const std::vector<int> &, float, const Camera3D &cam) const
    {
        std::vector<const AgentSnapshot *> sorted;
        for (const auto &a : snap.agents)
            {
                sorted.push_back(&a);}
                std::sort(sorted.begin(), sorted.end(),
                  [&cam](const AgentSnapshot *a, const AgentSnapshot *b)
                  {
                      return Vector3Distance(cam.position, OrbitalCamera::toWorld(a->x + .5f, a->y + .5f, a->z)) > Vector3Distance(cam.position, OrbitalCamera::toWorld(b->x + .5f, b->y + .5f, b->z));
                  });
        for (const auto *a : sorted)
            drawAgent(*a, a->id == selId, cam);
        
    }

    // ── Nombres flottants de degats/soins ────────────────────────────────
    void drawFloatingTexts(const GameSnapshot &snap, const Camera3D &cam) const
    {
        for (const FloatingText &ft : snap.floatingTexts)
        {
            if (ft.timer <= 0)
                continue;
            float alpha = ft.timer;
            float rise = (1.f - ft.timer) * 2.5f;

            Vector3 pos = OrbitalCamera::toWorld(ft.x + .5f, ft.y + .5f, ft.z);
            pos.y += 2.0f + rise;

            Vector2 sp = GetWorldToScreen(pos, cam);
            if (sp.x < 0 || sp.x > GetScreenWidth() || sp.y < 0 || sp.y > GetScreenHeight())
                continue;

            char buf[16];
            if (ft.isHeal)
                snprintf(buf, sizeof(buf), "+%d", ft.value);
            else
                snprintf(buf, sizeof(buf), "-%d", ft.value);

            int fontSize = ft.isCritical ? 22 : 16;
            Color c = ft.isHeal
                          ? Color{40, 220, 60, (unsigned char)(alpha * 255)}
                          : Color{255, 50, 40, (unsigned char)(alpha * 255)};
            if (ft.isCritical && !ft.isHeal)
                c = {255, 200, 30, (unsigned char)(alpha * 255)};

            int tw = MeasureText(buf, fontSize);
            DrawText(buf, (int)sp.x - tw / 2, (int)sp.y, fontSize, c);
        }
    }

private:
    // ── Recupere le modele GLB selon le role ─────────────────────────────
    // Retourne nullptr si non charge → fallback procedural
    Model *modelForRole(const AgentSnapshot &a) const
    {
        switch (a.role)
        {
        case AgentRole::GUERRIER:
            return mWarrior;

        case AgentRole::ARCHER:
            return mArcher;

        case AgentRole::SOIGNEUR:
            return mHealer;

        case AgentRole::CHEF:
            return mBoss ? mBoss : mWarrior;
        }
        return nullptr;
    }

    // ── Calcul de la rotation Y selon la direction de la cible ───────────
    float facingAngle(const AgentSnapshot &a, const Camera3D &cam) const
    {
        // Si l'agent a une direction de deplacement/attaque, on l'utilise
        if (fabsf(a.targetDirX) > 0.01f || fabsf(a.targetDirZ) > 0.01f)
            return atan2f(a.targetDirX, a.targetDirZ) * RAD2DEG;
        // Sinon, face a la camera
        Vector3 base = OrbitalCamera::toWorld(a.x + .5f, a.y + .5f, a.z);
        return atan2f(cam.position.x - base.x, cam.position.z - base.z) * RAD2DEG;
    }

    // ── Rendu du corps : GLB ou fallback procedural ──────────────────────
    void drawBody(const AgentSnapshot &a, Vector3 base,
                  float bR, float bH, float hR,
                  Color bC, Color hC,
                  bool sel, const Camera3D &cam) const
    {

        // ── Anneau de selection au sol ────────────────────────────────────
        float rR = bR * 1.6f;
        if (sel)
            rR *= 1.f + .15f * sinf((float)GetTime() * 6.f);
        Color gc = glowColor(a);
        gc.a = sel ? 200 : 80;
        DrawCylinder({base.x, base.y + .02f, base.z}, rR, rR, .04f, RC::SLICES, gc);

        // ── Couronne chef (toujours affichee, meme avec GLB) ─────────────
        if (a.estChef)
        {
            float cY = base.y + bH + hR + .05f + .08f * sinf((float)GetTime() * 2.5f);
            DrawCylinder({base.x, cY, base.z}, bR * .55f, 0, .35f * RC::CHEF_SCALE, 4, RC::ROLE_CHEF);
        }

        // ── Rendu GLB ────────────────────────────────────────────────────
        Model *mdl = modelForRole(a);
        if (mdl)
        {
            float s = GLB_SCALE;

            DrawModelEx(
                *mdl,
                base,
                {1, 0, 0},
                -90.0f,
                {s, s, s},
                WHITE);

            Vector3 hPos = {base.x, base.y + bH + hR, base.z};
            drawHP(a, hPos, hR, cam);
            return;
        }
        // ── Fallback procedural (si GLB absent) ──────────────────────────
        Vector3 top = {base.x, base.y + bH, base.z};
        Vector3 hPos = {base.x, top.y + hR, base.z};

        // Corps
        DrawCylinder(base, bR, bR * .85f, bH, RC::SLICES, bC);
        Color ol = {(unsigned char)(bC.r / 2), (unsigned char)(bC.g / 2), (unsigned char)(bC.b / 2), 180};
        DrawCylinderWires(base, bR + .02f, bR * .87f, bH, RC::SLICES, ol);

        // Tete
        DrawSphere(hPos, hR, hC);
        DrawSphereWires(hPos, hR + .01f, RC::RINGS, RC::SLICES, ol);

        // Arme (epee / arc / baton)
        float yw = atan2f(cam.position.x - base.x, cam.position.z - base.z);
        float wx = base.x + sinf(yw + 1.2f) * (bR + .12f);
        float wz = base.z + cosf(yw + 1.2f) * (bR + .12f);
        if (a.role == AgentRole::GUERRIER || a.role == AgentRole::CHEF)
            DrawCylinder({wx, base.y + bH * .3f, wz}, .02f, .015f, bH * .7f, 4, {180, 180, 190, 255});
        else if (a.role == AgentRole::ARCHER)
            DrawCylinder({wx, base.y + bH * .4f, wz}, .015f, .015f, bH * .6f, 4, {120, 80, 40, 255});
        else if (a.role == AgentRole::SOIGNEUR)
            DrawCylinder({wx, base.y + bH * .3f, wz}, .025f, .02f, bH * .65f, 4, {200, 200, 240, 255});

        // Barre de vie
        drawHP(a, hPos, hR, cam);
    }

    void drawHP(const AgentSnapshot &a, Vector3 hPos, float hR, const Camera3D &cam) const
    {
        float f = (a.pvMax > 0) ? (float)a.pv / a.pvMax : 0;
        float bY = hPos.y + hR + RC::HP_ABOVE;
        Vector3 cR = Vector3Normalize(Vector3CrossProduct(
            Vector3Subtract(cam.target, cam.position), cam.up));
        float hw = RC::HP_W * .5f;
        Vector3 bL = {hPos.x - cR.x * hw, bY, hPos.z - cR.z * hw};
        Vector3 bR2 = {hPos.x + cR.x * hw, bY, hPos.z + cR.z * hw};
        DrawLine3D(bL, bR2, {30, 30, 30, 200});
        Color hpC = (f > .6f) ? RC::HP_GREEN : (f > .3f) ? RC::HP_ORANGE
                                                         : RC::HP_RED;
        float fW = hw * 2.f * f - hw;
        if (f > 0)
            DrawLine3D(bL, {hPos.x + cR.x * fW, bY, hPos.z + cR.z * fW}, hpC);
    }
};
