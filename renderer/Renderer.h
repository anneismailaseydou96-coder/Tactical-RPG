// ============================================================================
// RENDERER.H — Facade principale du rendu 3D
// ============================================================================
// MODIFIE : Ajout drawCollectibles (fioles lumineuses flottantes)
// ============================================================================

#pragma once
#include "raylib.h"
#include "raymath.h"
#include "RenderConfig.h"
#include "GameState.h"
#include "CameraController.h"
#include "TerrainRenderer.h"
#include "AgentRenderer3D.h"
#include "ParticleSystem3D.h"
#include "EffectRenderer.h"
#include "UIRenderer.h"
#include <vector>
#include <cmath>
#include <string>

class Renderer
{
private:
    OrbitalCamera cam;
    TerrainRenderer terrainR;
    AgentRenderer3D agentR;
    ParticleSystem3D particles;
    EffectRenderer effectR;
    UIRenderer uiR;

    int selectedId = -1;
    bool showHeat = true;
    int equipeHeat = 1;
    bool autoPlay = false;

    std::vector<int> flashIds;
    float flashTimer = 0.0f;

    // ── Modeles 3D
    Model forestModel;
    bool forestLoaded = false;
    Model vieModel;
    bool vieLoaded = false;
    Model forceModel;
    bool forceLoaded = false;
    Model vitesseModel;
    bool vitesseLoaded = false;
    Model cloneModel;
    bool cloneLoaded = false;

    // ── Personnages GLB
    Model warriorModel;
    bool warriorLoaded = false;
    Model archerModel;
    bool archerLoaded = false;
    Model healerModel;
    bool healerLoaded = false;
    Model bossModel;
    bool bossLoaded = false;

    struct TreeSeed
    {
        float scaleT, scaleL, rotY;
        int variant;
    };
    std::vector<TreeSeed> treeSeeds;
    bool treeSeedsInit = false;

    RenderTexture2D viewport3D;
    bool viewportCreated = false;
    int lastVpW = 0, lastVpH = 0;

public:
    void init(int gridW, int gridH)
    {
        InitWindow(1280, 800, RC::WINDOW_TITLE);
        SetTargetFPS(RC::TARGET_FPS);
        SetExitKey(KEY_ESCAPE);

        cam.centerOn(gridW, gridH);

        if (FileExists("assets/vie/scene.gltf"))
        {
            vieModel = LoadModel("assets/vie/scene.gltf");
            vieLoaded = true;
        }
        if (FileExists("assets/foret/scene.gltf") && FileExists("assets/foret/scene.bin"))
        {
            forestModel = LoadModel("assets/foret/scene.gltf");
            forestLoaded = true;
        }
        if (FileExists("assets/force/scene.gltf"))
        {
            forceModel = LoadModel("assets/force/scene.gltf");
            forceLoaded = true;
        }
        if (FileExists("assets/vitesse/scene.gltf"))
        {
            vitesseModel = LoadModel("assets/vitesse/scene.gltf");
            vitesseLoaded = true;
        }
        if (FileExists("assets/cloner/scene.gltf"))
        {
            cloneModel = LoadModel("assets/cloner/scene.gltf");
            cloneLoaded = true;
        }
        printf("vie=%d force=%d vitesse=%d clone=%d\n",
               vieLoaded, forceLoaded, vitesseLoaded, cloneLoaded);

        // Chargement des personnages GLTF
        if (FileExists("assets/characters/warrior.gltf"))
        {
            warriorModel = LoadModel("assets/characters/warrior.gltf");
            warriorLoaded = true;
            TraceLog(LOG_INFO, "GLB: warrior.glb charge");
        }
        else
        {
            TraceLog(LOG_WARNING, "GLB: warrior.glb absent → fallback procedural");
        }

        if (FileExists("assets/characters/archer.gltf"))
        {
            archerModel = LoadModel("assets/characters/archer.gltf");
            archerLoaded = true;
            TraceLog(LOG_INFO, "GLB: archer.glb charge");
        }
        else
        {
            TraceLog(LOG_WARNING, "GLB: archer.glb absent → fallback procedural");
        }

        if (FileExists("assets/characters/healer.gltf"))
        {
            healerModel = LoadModel("assets/characters/healer.gltf");
            healerLoaded = true;
            TraceLog(LOG_INFO, "GLB: healer.glb charge");
        }
        else
        {
            TraceLog(LOG_WARNING, "GLB: healer.glb absent → fallback procedural");
        }

        if (FileExists("assets/characters/boss.gltf"))
        {
            bossModel = LoadModel("assets/characters/boss.gltf");
            bossLoaded = true;
            TraceLog(LOG_INFO, "GLB: boss.glb charge");
        }
        else
        {
            TraceLog(LOG_WARNING, "GLB: boss.glb absent → fallback procedural");
        }

        agentR.setModels(
            &warriorModel, &warriorLoaded,
            &archerModel, &archerLoaded,
            &healerModel, &healerLoaded,
            &bossModel, &bossLoaded);

        printf("vie=%d force=%d vitesse=%d clone=%d\n",
               vieLoaded, forceLoaded, vitesseLoaded, cloneLoaded);

        createViewport();
    }

    void close()
    {
        if (forestLoaded)
            UnloadModel(forestModel);
        if (warriorLoaded)
            UnloadModel(warriorModel);
        if (archerLoaded)
            UnloadModel(archerModel);
        if (healerLoaded)
            UnloadModel(healerModel);
        if (bossLoaded)
            UnloadModel(bossModel);
        if (vieLoaded)
            UnloadModel(vieModel);
        if (forceLoaded)
            UnloadModel(forceModel);
        if (vitesseLoaded)
            UnloadModel(vitesseModel);
        if (cloneLoaded)
            UnloadModel(cloneModel);
        if (viewportCreated)
            UnloadRenderTexture(viewport3D);
        CloseWindow();
    }

    bool shouldClose() const { return WindowShouldClose(); }
    bool isAutoPlay() const { return autoPlay; }

    bool processInput(const GameSnapshot &snap)
    {
        cam.process();
        bool step = false;
        if (IsKeyPressed(KEY_SPACE))
            step = true;
        if (IsKeyPressed(KEY_A))
            autoPlay = !autoPlay;
        if (IsKeyPressed(KEY_H))
        {
            if (!showHeat)
            {
                showHeat = true;
                equipeHeat = 1;
            }
            else if (equipeHeat == 1)
                equipeHeat = 2;
            else
                showHeat = false;
        }

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        {
            Vector2 m = GetMousePosition();
            printf("Click: %.0f,%.0f | viewportH: %d\n", m.x, m.y, RC::viewportH());
            {
                selectedId = pickAgent(snap, m);
            }
        }
        return step;
    }

    bool isEnterPressed() const { return IsKeyPressed(KEY_ENTER); }

    void notifyAttack(float x, float y, float z, int) { particles.spawnAttack(x, y, z); }
    void notifyHeal(float x, float y, float z) { particles.spawnHeal(x, y, z); }
    void notifyDeath(float x, float y, float z) { particles.spawnDeath(x, y, z); }

    void drawFrame(const GameSnapshot &snap)
    {
        float dt = GetFrameTime();
        particles.update(dt);

        int vpW = RC::screenW();
        int vpH = RC::screenH() - RC::dashboardH();
        if (vpW != lastVpW || vpH != lastVpH)
            createViewport();

        if (!treeSeedsInit && !snap.arbres.empty())
        {
            treeSeeds.resize(snap.arbres.size());
            for (size_t i = 0; i < snap.arbres.size(); i++)
            {
                unsigned h = (unsigned)(i * 2654435761u);
                treeSeeds[i] = {0.7f + (h % 100) / 150.f, 0.8f + ((h >> 8) % 100) / 200.f,
                                (float)((h >> 16) % 360), (int)((h >> 24) % 4)};
            }
            treeSeedsInit = true;
        }

        // ════════════════════════════════════════════════════════════════
        // ETAPE 1 : Rendu 3D dans la RenderTexture
        // ════════════════════════════════════════════════════════════════
        BeginTextureMode(viewport3D);
        ClearBackground(RC::SKY_COLOR);
        BeginMode3D(cam.cam);
        terrainR.drawGrid(snap);
        terrainR.drawBorder(snap);
        if (showHeat)
            terrainR.drawHeatmap(snap, equipeHeat);
        drawTrees(snap);
        drawBases(snap);
        drawCollectibles(snap);
        agentR.drawAll(snap, selectedId, flashIds, flashTimer, cam.cam);
        effectR.drawEffects(snap);
        particles.draw();

        // Marqueurs des ordres du chef
        float t = (float)GetTime();
        for (const auto &line : snap.logActions)
        {
            // Parse "[EQ1][Chef] Avancez vers (8,10)"
            if (line.find("Avancez vers") != std::string::npos ||
                line.find("Regroupez") != std::string::npos)
            {
                // Extraire les coordonnées si présentes
                size_t p1 = line.find("(");
                size_t p2 = line.find(")");
                if (p1 != std::string::npos && p2 != std::string::npos)
                {
                    std::string coords = line.substr(p1 + 1, p2 - p1 - 1);
                    float mx = 0, my = 0;
                    sscanf(coords.c_str(), "%f,%f", &mx, &my);
                    Vector3 mp = OrbitalCamera::toWorld(mx + .5f, my + .5f, 0);

                    // Cercle clignotant
                    float pulse = 0.5f + 0.5f * sinf(t * 4.0f);
                    Color mc = line.find("EQ1") != std::string::npos ? RC::DASH_T1 : RC::DASH_T2;
                    mc.a = (unsigned char)(pulse * 200);
                    DrawCircle3D(mp, 1.5f * RC::CELL, {1, 0, 0}, 90.0f, mc);
                    DrawSphere(mp, 0.2f, mc);
                }
            }
        }
        EndMode3D();

        drawSkyGradient(vpW);
        agentR.drawFloatingTexts(snap, cam.cam);
        EndTextureMode();

        // ════════════════════════════════════════════════════════════════
        // ETAPE 2 : Composition finale
        // ════════════════════════════════════════════════════════════════
        BeginDrawing();
        ClearBackground(BLACK);

        DrawTexturePro(viewport3D.texture,
                       {0, 0, (float)vpW, -(float)vpH},
                       {0, 0, (float)vpW, (float)vpH},
                       {0, 0}, 0.0f, WHITE);

        uiR.draw(snap, selectedId, autoPlay);
        EndDrawing();
    }

private:
    void createViewport()
    {
        if (viewportCreated)
            UnloadRenderTexture(viewport3D);
        lastVpW = RC::screenW();
        lastVpH = RC::screenH() - RC::dashboardH();
        if (lastVpW < 1)
            lastVpW = 1;
        if (lastVpH < 1)
            lastVpH = 1;
        viewport3D = LoadRenderTexture(lastVpW, lastVpH);
        viewportCreated = true;
    }
    void drawSkyGradient(int w) const
    {
        for (int y = 0; y < 100; y++)
        {
            float t = (float)y / 100.f;
            DrawLine(0, y, w, y,
                     {(unsigned char)(100 + t * 35), (unsigned char)(160 + t * 30),
                      (unsigned char)(220 + t * 10), (unsigned char)(50 - t * 45)});
        }
    }

    // ── Collectibles : fioles lumineuses flottantes ─────────────────────
    void drawCollectibles(const GameSnapshot &snap) const
    {
        float time = (float)GetTime();

        for (const auto &c : snap.collectibles)
        {
            if (!c.actif)
                continue;

            Vector3 pos = OrbitalCamera::toWorld(c.x + 0.5f, c.y + 0.5f, 0);

            // Flottement vertical
            float bob = sinf(time * 2.5f + c.id * 1.7f) * 0.15f;
            pos.y = RC::FLOOR_Y + 0.5f + bob;

            // ── Halo au sol ─────────────────────────────────────────────
            float pulseR = 0.6f + 0.15f * sinf(time * 3.0f + c.id);
            Color groundGlow = RC::COLLECT_GLOW;
            groundGlow.a = (unsigned char)(60 + 30 * sinf(time * 2.0f + c.id));
            DrawCylinder({pos.x, RC::FLOOR_Y + 0.01f, pos.z},
                         pulseR, pulseR, 0.01f, 12, groundGlow);

            // ── Fiole (corps) ───────────────────────────────────────────
            DrawCylinder({pos.x, pos.y - 0.15f, pos.z},
                         0.12f, 0.15f, 0.3f, 8, RC::COLLECT_FLASK);

            // ── Goulot ──────────────────────────────────────────────────
            DrawCylinder({pos.x, pos.y + 0.15f, pos.z},
                         0.06f, 0.08f, 0.1f, 6, {180, 160, 140, 255});

            // ── Liquide interieur (visible par transparence) ────────────
            float liquidH = 0.2f * (0.7f + 0.3f * sinf(time * 1.5f + c.id));
            Color liquid = RC::COLLECT_LIQUID;
            liquid.a = (unsigned char)(180 + 40 * sinf(time * 2.0f));
            DrawCylinder({pos.x, pos.y - 0.12f, pos.z},
                         0.09f, 0.11f, liquidH, 6, liquid);

            // ── Croix de soin flottante au-dessus ───────────────────────
            float crossY = pos.y + 0.4f + sinf(time * 3.0f + c.id) * 0.05f;
            float crossSize = 0.06f;
            Color crossCol = RC::COLLECT_CROSS;
            crossCol.a = (unsigned char)(160 + 60 * sinf(time * 4.0f));
            DrawCube({pos.x, crossY, pos.z},
                     crossSize * 3, crossSize, crossSize * 0.5f, crossCol);
            DrawCube({pos.x, crossY, pos.z},
                     crossSize * 0.5f, crossSize, crossSize * 3, crossCol);

            // ── Halo lumineux autour ────────────────────────────────────
            Color halo = RC::COLLECT_GLOW;
            halo.a = (unsigned char)(40 + 25 * sinf(time * 2.5f + c.id * 0.5f));
            DrawSphere(pos, 0.35f, halo);

            // ── Particules qui montent ───────────────────────────────────
            for (int p = 0; p < 3; p++)
            {
                float pAngle = time * 2.0f + p * 2.09f + c.id;
                float pr = 0.2f;
                float py = pos.y + fmodf(time * 0.8f + p * 0.33f, 1.0f) * 0.8f;
                Vector3 pp = {
                    pos.x + cosf(pAngle) * pr,
                    py,
                    pos.z + sinf(pAngle) * pr};
                Color pc = RC::COLLECT_FLASK;
                pc.a = (unsigned char)(120 - 80 * fmodf(time * 0.8f + p * 0.33f, 1.0f));
                DrawSphere(pp, 0.03f, pc);
            }
        }
    }

    // ── Arbres (inchange) ───────────────────────────────────────────────
    void drawTrees(const GameSnapshot &snap) const
    {
        for (size_t i = 0; i < snap.arbres.size(); i++)
        {
            Vector3 b = OrbitalCamera::toWorld(
                snap.arbres[i].x + .5f, snap.arbres[i].y + .5f, snap.arbres[i].z);
            if (forestLoaded)
            {
                DrawModelEx(forestModel, b, {0, 1, 0},
                            (i < treeSeeds.size() ? treeSeeds[i].rotY : 0), {.25f, .25f, .25f}, WHITE);
                continue;
            }
            float sT = (i < treeSeeds.size()) ? treeSeeds[i].scaleT : 1.f;
            float sL = (i < treeSeeds.size()) ? treeSeeds[i].scaleL : 1.f;
            int v = (i < treeSeeds.size()) ? treeSeeds[i].variant : 0;
            drawTree(b, sT, sL, v);
        }
    }

    void drawTree(Vector3 b, float sT, float sL, int v) const
    {
        float tH = .9f * sT, tR = .1f * sT;
        Color tk = (v % 2 == 0) ? RC::TRUNK_DARK : RC::TRUNK_LIGHT;
        DrawCylinder(b, tR * 1.2f, tR * .7f, tH, 8, tk);
        float lB = b.y + tH * .65f;
        Color cols[4] = {RC::LEAF_DARK, RC::LEAF_MID, RC::LEAF_LIGHT, RC::LEAF_YELLOW};
        Color mc = cols[v];
        DrawSphere({b.x, lB + .35f * sL, b.z}, .55f * sL, mc);
        DrawSphere({b.x + .08f * sL, lB + .7f * sL, b.z - .05f * sL}, .42f * sL,
                   {(unsigned char)(mc.r + 15), (unsigned char)(mc.g + 20), (unsigned char)(mc.b + 5), 255});
        DrawSphere({b.x - .05f * sL, lB + 1.f * sL, b.z + .04f * sL}, .3f * sL,
                   {(unsigned char)(mc.r + 25), (unsigned char)(mc.g + 30), (unsigned char)(mc.b + 10), 255});
        DrawCylinder({b.x, b.y + .01f, b.z}, .7f * sL, .65f * sL, .01f, 10, {20, 40, 15, 50});
    }

    // ── Bases / chateaux (inchange) ─────────────────────────────────────
    void drawBases(const GameSnapshot &snap) const
    {

        for (const BaseSnapshot &bs : snap.bases)
        {
            Vector3 p = OrbitalCamera::toWorld(bs.x + .5f, bs.y + .5f, bs.z);
            p.y = RC::FLOOR_Y;

            // Couleur selon le type
            // Couleur de base selon le type
            Color bc;
            switch (bs.type)
            {
            case TypeBase::VIE:
                bc = GREEN;
                break;
            case TypeBase::FORCE:
                bc = RED;
                break;
            case TypeBase::VITESSE:
                bc = BLUE;
                break;
            case TypeBase::SPAWN:
                bc = YELLOW;
                break;
            default:
                bc = GRAY;
                break;
            }

            // Si capturé, mélange avec la couleur de l'équipe
            if (bs.equipe == 1)
                bc = {(unsigned char)((bc.r + RC::BASE_T1.r) / 2),
                      (unsigned char)((bc.g + RC::BASE_T1.g) / 2),
                      (unsigned char)((bc.b + RC::BASE_T1.b) / 2), 255};
            if (bs.equipe == 2)
                bc = {(unsigned char)((bc.r + RC::BASE_T2.r) / 2),
                      (unsigned char)((bc.g + RC::BASE_T2.g) / 2),
                      (unsigned char)((bc.b + RC::BASE_T2.b) / 2), 255};
            drawTemple(p, bc, bs);

            float rr = bs.rayonCapture * RC::CELL * (1.f + .08f * sinf((float)GetTime() * 2.5f));
            Color rc2 = bc;
            rc2.a = 40;
            DrawCylinder({p.x, p.y + .015f, p.z}, rr, rr, .015f, 24, rc2);

            if (bs.equipe != 0)
            {
                DrawCylinder({p.x, p.y + .5f, p.z}, .04f, .03f, 3.2f, 6, {80, 70, 60, 255});
                float fY = p.y + 3.5f, sw = .12f * sinf((float)GetTime() * 3.f + bs.id * 2.f);
                Color fc = (bs.equipe == 1) ? Color{50, 100, 220, 255} : Color{220, 50, 40, 255};
                Vector3 f1 = {p.x + .05f, fY, p.z}, f2 = {p.x + .6f + sw, fY - .15f, p.z}, f3 = {p.x + .05f, fY - .4f, p.z};
                DrawTriangle3D(f1, f2, f3, fc);
                DrawTriangle3D(f3, f2, f1, fc);
            }
        }
    }
    void drawTemple(Vector3 p, Color col, const BaseSnapshot &bs) const
    {
        float t = (float)GetTime();
        float pulse = 0.7f + 0.3f * sinf(t * 1.3f + bs.id * 2.0f);
        Color wallCol = {
            (unsigned char)(RC::TEMPLE_WALL.r * 0.7f + col.r * 0.3f),
            (unsigned char)(RC::TEMPLE_WALL.g * 0.7f + col.g * 0.3f),
            (unsigned char)(RC::TEMPLE_WALL.b * 0.7f + col.b * 0.3f),
            255};

        // Soubassement hexagonal
        DrawCylinder({p.x, 0.05f, p.z}, 1.7f, 1.8f, 0.10f, 6, RC::TEMPLE_BASE);
        DrawCylinder({p.x, 0.15f, p.z}, 1.55f, 1.65f, 0.08f, 6, RC::TEMPLE_WALL);

        // Runes rotatives
        for (int s = 0; s < 12; s++)
        {
            float ra = (float)s * 0.524f + t * 0.2f;
            float rAlpha = 0.5f + 0.5f * sinf(t * 2.f + (float)s);
            Color rc = col;
            rc.a = (unsigned char)(rAlpha * 70);
            DrawSphere({p.x + cosf(ra) * 1.6f, 0.16f, p.z + sinf(ra) * 1.6f}, 0.025f, rc);
        }

        float baseY = 0.23f, wallH = 1.3f, wallT = 0.18f, halfW = 1.1f;

        // Murs
        DrawCube({p.x, baseY + wallH * 0.5f, p.z - halfW}, halfW * 2, wallH, wallT, wallCol);
        DrawCube({p.x - 0.5f, baseY + wallH * 0.5f, p.z + halfW}, 1.0f, wallH, wallT, wallCol);
        DrawCube({p.x + 0.5f, baseY + wallH * 0.5f, p.z + halfW}, 1.0f, wallH, wallT, wallCol);
        DrawCube({p.x + halfW, baseY + wallH * 0.5f, p.z}, wallT, wallH, halfW * 2, wallCol);
        DrawCube({p.x - halfW, baseY + wallH * 0.5f, p.z}, wallT, wallH, halfW * 2, wallCol);
        DrawCube({p.x, baseY + wallH * 0.8f, p.z + halfW}, 0.4f, wallH * 0.4f, wallT, wallCol);
        DrawCube({p.x, baseY + 0.3f, p.z + halfW + 0.01f}, 0.35f, 0.6f, 0.06f, wallCol);

        // Fenêtres pulsantes
        Color winGlow = col;
        winGlow.a = (unsigned char)(pulse * 60);
        DrawSphere({p.x - 0.5f, baseY + wallH * 0.6f, p.z - halfW - 0.02f}, 0.06f, winGlow);
        DrawSphere({p.x + 0.5f, baseY + wallH * 0.6f, p.z - halfW - 0.02f}, 0.06f, winGlow);
        DrawSphere({p.x + halfW + 0.02f, baseY + wallH * 0.6f, p.z - 0.5f}, 0.06f, winGlow);
        DrawSphere({p.x + halfW + 0.02f, baseY + wallH * 0.6f, p.z + 0.5f}, 0.06f, winGlow);

        // 4 tours
        float tOff = 0.95f;
        Vector3 tPos[4] = {{p.x - tOff, baseY, p.z - tOff}, {p.x + tOff, baseY, p.z - tOff}, {p.x - tOff, baseY, p.z + tOff}, {p.x + tOff, baseY, p.z + tOff}};
        for (int i = 0; i < 4; i++)
        {
            DrawCylinder(tPos[i], 0.28f, 0.32f, wallH + 0.6f, 6, RC::TEMPLE_LIGHT);
            for (int c = 0; c < 6; c++)
            {
                float ca = (float)c * 1.047f;
                DrawCube({tPos[i].x + cosf(ca) * 0.25f, baseY + wallH + 0.63f, tPos[i].z + sinf(ca) * 0.25f},
                         0.08f, 0.12f, 0.08f, wallCol);
            }
            DrawCylinder({tPos[i].x, baseY + wallH + 0.7f, tPos[i].z}, 0.38f, 0, 0.55f, 6, col);
            DrawSphere({tPos[i].x, baseY + wallH + 1.15f, tPos[i].z}, 0.06f, RC::RIVER_SHINE);
        }

        // Donjon
        float keepY = baseY + wallH, keepH = 1.0f;
        DrawCylinder({p.x, keepY, p.z}, 0.55f, 0.60f, 0.15f, 6, RC::TEMPLE_LIGHT);
        DrawCylinder({p.x, keepY + 0.15f, p.z}, 0.45f, 0.50f, keepH, 6, RC::TEMPLE_WALL);
        for (int w = 0; w < 4; w++)
        {
            float wa = (float)w * 1.571f + 0.3f;
            DrawSphere({p.x + cosf(wa) * 0.48f, keepY + 0.5f, p.z + sinf(wa) * 0.48f}, 0.05f, winGlow);
        }
        DrawCylinder({p.x, keepY + 0.15f + keepH, p.z}, 0.50f, 0, 0.6f, 6, col);

        // Flèche
        float spireH = 3.0f, spireY = keepY + 0.15f + keepH + 0.6f;
        DrawCylinder({p.x, spireY, p.z}, 0.06f, 0.12f, 0.4f, 6, RC::TEMPLE_LIGHT);
        DrawCylinder({p.x, spireY + 0.4f, p.z}, 0.05f, 0.06f, spireH * 0.7f, 6, RC::TEMPLE_WALL);
        DrawCylinder({p.x, spireY + 0.4f + spireH * 0.7f, p.z}, 0.05f, 0, spireH * 0.3f, 6, col);

        // Cristaux spirale
        for (int i = 0; i < 5; i++)
        {
            float sa = t * 1.2f + (float)i * 1.257f;
            float sr = 0.3f + 0.1f * sinf(t * 0.8f + (float)i);
            float sy = spireY + 0.3f + (float)i * 0.55f;
            DrawCylinder({p.x + cosf(sa) * sr, sy, p.z + sinf(sa) * sr}, 0.04f, 0.06f, 0.2f, 5, col);
            DrawSphere({p.x + cosf(sa) * sr, sy + 0.14f, p.z + sinf(sa) * sr}, 0.035f, RC::RIVER_SHINE);
        }

        // Cristal suprême double
        float bobY = spireY + 0.4f + spireH + 0.1f + 0.1f * sinf(t * 1.5f);
        DrawCylinder({p.x, bobY, p.z}, 0.12f, 0, 0.4f, 6, col);
        DrawCylinder({p.x, bobY + 0.2f, p.z}, 0, 0.12f, 0.4f, 6, {(unsigned char)(col.r * 0.75f), (unsigned char)(col.g * 0.75f), (unsigned char)(col.b * 0.75f), 255});
        DrawSphere({p.x, bobY + 0.2f, p.z}, 0.07f, RC::RIVER_SHINE);
        float starPulse = 0.5f + 0.5f * sinf(t * 3.f);
        Color starHalo = col;
        starHalo.a = (unsigned char)(starPulse * 80);
        DrawCylinder({p.x, bobY + 0.2f, p.z}, 0.25f, 0.25f, 0.008f, 12, starHalo);

        // Anneaux orbitaux
        for (int ring = 0; ring < 2; ring++)
        {
            float ringY = spireY + 0.5f + ring * 1.2f, ringR = 0.7f + ring * 0.2f;
            int dots = 10 + ring * 4;
            for (int s = 0; s < dots; s++)
            {
                float da = (float)s * 6.283f / (float)dots + t * (0.4f + ring * 0.15f);
                Color dc = col;
                dc.a = (unsigned char)(20 + 12 * sinf(t * 2.5f + (float)s + ring));
                DrawSphere({p.x + cosf(da) * ringR, ringY, p.z + sinf(da) * ringR}, 0.02f, dc);
            }
        }

        // Symbole selon le type
        switch (bs.type)
        {
        case TypeBase::VIE:
            // Croix verte qui pulse
            DrawCube({p.x, keepY + 0.8f, p.z}, 0.15f, 0.6f, 0.15f, GREEN);
            DrawCube({p.x, keepY + 1.0f, p.z}, 0.5f, 0.15f, 0.15f, GREEN);
            break;
        case TypeBase::FORCE:
            // Epee rouge
            DrawCube({p.x, keepY + 0.7f, p.z}, 0.1f, 0.8f, 0.1f, RED);
            DrawCube({p.x, keepY + 0.7f, p.z}, 0.4f, 0.1f, 0.1f, RED);
            break;
        case TypeBase::VITESSE:
            // Eclair bleu
            DrawCylinder({p.x, keepY + 0.5f, p.z}, 0.05f, 0.2f, 0.7f, 4, BLUE);
            break;
        case TypeBase::SPAWN:
            // Etoile jaune
            DrawCylinder({p.x, keepY + 0.8f, p.z}, 0.4f, 0.4f, 0.1f, 12, YELLOW);
            DrawCylinder({p.x, keepY + 0.8f, p.z}, 0.25f, 0.25f, 0.15f, 12, GOLD);
            break;
        }
        // Bannière multi-segments
        if (bs.equipe != 0)
        {
            float fY = bobY + 0.45f;
            float w1 = 0.12f * sinf(t * 3.0f), w2 = 0.08f * sinf(t * 2.4f + 1.3f), w3 = 0.05f * sinf(t * 2.0f + 2.5f);
            Color fc = {(unsigned char)(col.r * 0.9f), (unsigned char)(col.g * 0.9f), (unsigned char)(col.b * 0.9f), 255};
            Color fd = {(unsigned char)(col.r * 0.55f), (unsigned char)(col.g * 0.55f), (unsigned char)(col.b * 0.55f), 255};
            Vector3 v[5];
            v[0] = {p.x + 0.05f, fY, p.z};
            v[1] = {p.x + 0.4f + w1, fY - 0.08f, p.z};
            v[2] = {p.x + 0.5f + w2, fY - 0.22f, p.z};
            v[3] = {p.x + 0.45f + w3, fY - 0.35f, p.z};
            v[4] = {p.x + 0.05f, fY - 0.42f, p.z};
            DrawTriangle3D(v[0], v[1], v[2], fc);
            DrawTriangle3D(v[0], v[2], v[4], fc);
            DrawTriangle3D(v[2], v[3], v[4], fc);
            for (int i = 0; i < 5; i++)
                v[i].z += 0.015f;
            DrawTriangle3D(v[0], v[2], v[1], fd);
            DrawTriangle3D(v[0], v[4], v[2], fd);
            DrawTriangle3D(v[2], v[4], v[3], fd);
            float rX = p.x + 0.25f + w1 * 0.4f, rY = fY - 0.18f, rP = 0.5f + 0.5f * sinf(t * 4.5f);
            DrawSphere({rX, rY, p.z + 0.008f}, 0.035f * rP, RC::RIVER_SHINE);
        }

        // Halo + ombre
        Color halo = col;
        halo.a = (unsigned char)(pulse * 50);
        DrawCylinder({p.x, RC::FLOOR_Y + 0.005f, p.z}, 2.0f, 2.0f, 0.01f, 16, halo);
        DrawCube({p.x, RC::FLOOR_Y + 0.003f, p.z}, 3.4f, 0.006f, 3.4f, {10, 14, 20, 60});
    }

    int pickAgent(const GameSnapshot &snap, Vector2 mouse) const
    {
        int best = -1;
        float bd = 35.f;
        float bestCamDist = 1e9f;

        for (const auto &a : snap.agents)
        {
            if (a.estMort)
                continue;
            Vector3 wp = OrbitalCamera::toWorld(a.x + .5f, a.y + .5f, a.z);
            Vector2 sp = GetWorldToScreenEx(wp, cam.cam, RC::viewportW(), RC::viewportH());
            float d = sqrtf((sp.x - mouse.x) * (sp.x - mouse.x) +
                            (sp.y - mouse.y) * (sp.y - mouse.y));
            if (d < bd)
            {
                // Si plusieurs agents dans le rayon, prendre le plus proche de la caméra
                float camDist = Vector3Distance(wp, cam.cam.position);
                if (camDist < bestCamDist)
                {
                    bestCamDist = camDist;
                    best = a.id;
                }
            }
        }
        return best;
    }
};