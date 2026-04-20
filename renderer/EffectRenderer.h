// ============================================================================
// EFFECTRENDERER.H — Rendu des effets visuels temporaires
// ============================================================================
// MODIFIE : Ajout SOIN_ZONE, projectiles ameliores, slash plus large
// ============================================================================

#pragma once
#include "raylib.h"
#include "raymath.h"
#include "RenderConfig.h"
#include "GameState.h"
#include "CameraController.h"
#include <cmath>

class EffectRenderer {
public:

    void drawEffects(const GameSnapshot& snap) const {
        for (const VisualEffect& fx : snap.activeEffects) {
            if (fx.remainingLife <= 0.0f) continue;

            float progress = 1.0f - (fx.remainingLife / fx.totalLife);
            Color col = {fx.r, fx.g, fx.b, fx.a};

            switch (fx.type) {
                case EffectType::TIR_PROJECTILE:
                    drawProjectile(fx, progress, col);
                    break;
                case EffectType::ATTAQUE_EPEE:
                    drawSwordSlash(fx, progress, col);
                    break;
                case EffectType::SOIN_ZONE:
                    drawHealZone(fx, progress, col);
                    break;
            }
        }
    }

private:

    // ── TIR_PROJECTILE : FLECHE visible qui vole de A vers B ─────────────
    void drawProjectile(const VisualEffect& fx, float progress, Color col) const {
        // ── Position interpolee avec arc parabolique ────────────────────
        float cx = fx.startX + (fx.endX - fx.startX) * progress;
        float cy = fx.startY + (fx.endY - fx.startY) * progress;

        Vector3 pos = OrbitalCamera::toWorld(cx + 0.5f, cy + 0.5f, 0);
        float arc = sinf(progress * 3.14159f) * 2.0f;
        pos.y += 1.0f + arc;

        // ── Direction de la fleche ──────────────────────────────────────
        float nextP = std::min(1.0f, progress + 0.05f);
        float nx = fx.startX + (fx.endX - fx.startX) * nextP;
        float ny = fx.startY + (fx.endY - fx.startY) * nextP;
        Vector3 nextPos = OrbitalCamera::toWorld(nx + 0.5f, ny + 0.5f, 0);
        nextPos.y += 1.0f + sinf(nextP * 3.14159f) * 2.0f;

        Vector3 dir = {nextPos.x - pos.x, nextPos.y - pos.y, nextPos.z - pos.z};
        float dirLen = sqrtf(dir.x*dir.x + dir.y*dir.y + dir.z*dir.z);
        if (dirLen < 0.001f) { dir = {1, 0, 0}; dirLen = 1.0f; }
        dir.x /= dirLen; dir.y /= dirLen; dir.z /= dirLen;

        // ── Hampe de la fleche (ligne epaisse) ──────────────────────────
        float shaftLen = 0.8f;
        Vector3 tail = {
            pos.x - dir.x * shaftLen,
            pos.y - dir.y * shaftLen,
            pos.z - dir.z * shaftLen
        };

        // Dessiner la hampe comme 3 lignes decalees (epaisseur)
        Color shaftCol = {180, 140, 80, 255}; // Bois
        for (float off = -0.02f; off <= 0.02f; off += 0.02f) {
            Vector3 p1 = {pos.x, pos.y + off, pos.z};
            Vector3 p2 = {tail.x, tail.y + off, tail.z};
            DrawLine3D(p1, p2, shaftCol);
            Vector3 p3 = {pos.x + off, pos.y, pos.z};
            Vector3 p4 = {tail.x + off, tail.y, tail.z};
            DrawLine3D(p3, p4, shaftCol);
        }

        // ── Pointe de la fleche (sphere + cone simule) ──────────────────
        Color tipCol = {200, 200, 210, 255}; // Metal
        DrawSphere(pos, 0.1f, tipCol);

        // Triangle lumineux a la pointe
        Color pointGlow = col;
        pointGlow.a = 200;
        DrawSphere({pos.x + dir.x * 0.12f, pos.y + dir.y * 0.12f,
                    pos.z + dir.z * 0.12f}, 0.06f, pointGlow);

        // ── Empennage (plumes a l'arriere) ──────────────────────────────
        Color featherCol = {220, 220, 230, 180};
        for (int f = 0; f < 3; f++) {
            float fAngle = f * 2.094f; // 120 degres
            Vector3 feather = {
                tail.x + cosf(fAngle) * 0.08f,
                tail.y + sinf(fAngle) * 0.08f,
                tail.z
            };
            DrawLine3D(tail, feather, featherCol);
        }

        // ── Trainee lumineuse derriere la fleche ────────────────────────
        for (int i = 1; i <= 8; i++) {
            float tp = progress - i * 0.025f;
            if (tp < 0) continue;
            float tx = fx.startX + (fx.endX - fx.startX) * tp;
            float ty = fx.startY + (fx.endY - fx.startY) * tp;
            Vector3 trail = OrbitalCamera::toWorld(tx + 0.5f, ty + 0.5f, 0);
            trail.y += 1.0f + sinf(tp * 3.14159f) * 2.0f;

            float alpha = 0.5f - i * 0.055f;
            if (alpha <= 0) continue;
            Color tc = col;
            tc.a = (unsigned char)(alpha * 255);
            float ts = 0.06f * (1.0f - i * 0.08f);
            if (ts > 0.01f) DrawSphere(trail, ts, tc);
        }

        // ── Halo autour de la fleche ────────────────────────────────────
        Color glow = col;
        glow.a = 60;
        DrawSphere(pos, 0.25f, glow);

        // ── Explosion a l'impact ────────────────────────────────────────
        if (progress > 0.85f) {
            float impactI = (progress - 0.85f) / 0.15f;
            Vector3 target = OrbitalCamera::toWorld(fx.endX + 0.5f, fx.endY + 0.5f, 0);
            target.y += 1.0f;

            // Flash blanc
            Color flash = {255, 255, 230, (unsigned char)(impactI * 255)};
            DrawSphere(target, 0.25f * impactI, flash);

            // Onde de choc
            Color shockwave = col;
            shockwave.a = (unsigned char)((1.0f - impactI) * 150);
            float shockR = impactI * 1.0f;
            DrawCylinder({target.x, target.y, target.z},
                         shockR, shockR, 0.02f, 12, shockwave);

            // Etincelles
            for (int s = 0; s < 4; s++) {
                float sAngle = s * 1.57f + impactI * 3.0f;
                float sr = impactI * 0.6f;
                Vector3 sp = {
                    target.x + cosf(sAngle) * sr,
                    target.y + impactI * 0.5f,
                    target.z + sinf(sAngle) * sr
                };
                Color sc = {255, 255, 180, (unsigned char)((1.0f - impactI) * 255)};
                DrawSphere(sp, 0.05f, sc);
            }
        }
    }

    // ── ATTAQUE_EPEE : arc de slash large ───────────────────────────────
    void drawSwordSlash(const VisualEffect& fx, float progress, Color col) const {
        Vector3 attackerPos = OrbitalCamera::toWorld(fx.startX + 0.5f, fx.startY + 0.5f, 0);
        attackerPos.y += 0.7f;

        float dx = fx.endX - fx.startX;
        float dy = fx.endY - fx.startY;
        float d = sqrtf(dx*dx + dy*dy);
        if (d < 0.01f) { dx = 1.0f; dy = 0.0f; d = 1.0f; }
        dx /= d; dy /= d;

        float baseAngle = atan2f(dy, dx);
        float sweepRange = 1.2f; // ~70 degres

        // Intensite avec flash d'impact
        float intensity;
        if (progress < 0.15f)
            intensity = progress / 0.15f; // Montee rapide
        else if (progress < 0.5f)
            intensity = 1.0f; // Pleine puissance
        else
            intensity = std::max(0.0f, 1.0f - (progress - 0.5f) / 0.5f); // Fondu

        float slashR = 1.4f;
        int segments = 12;
        float startSweep = baseAngle - sweepRange;
        float endSweep   = baseAngle - sweepRange + progress * sweepRange * 2.0f;

        // ── Arc principal (3 couches d'epaisseur) ───────────────────────
        for (int layer = -1; layer <= 1; layer++) {
            float yOffset = layer * 0.06f;
            float layerAlpha = (layer == 0) ? 1.0f : 0.6f;

            for (int i = 0; i < segments; i++) {
                float t0 = startSweep + (endSweep - startSweep) * ((float)i / segments);
                float t1 = startSweep + (endSweep - startSweep) * ((float)(i+1) / segments);

                Vector3 p0 = {
                    attackerPos.x + cosf(t0) * slashR * RC::CELL,
                    attackerPos.y + yOffset,
                    attackerPos.z + sinf(t0) * slashR * RC::CELL
                };
                Vector3 p1 = {
                    attackerPos.x + cosf(t1) * slashR * RC::CELL,
                    attackerPos.y + yOffset,
                    attackerPos.z + sinf(t1) * slashR * RC::CELL
                };

                Color lineCol = col;
                lineCol.a = (unsigned char)(intensity * layerAlpha * 255.0f);
                DrawLine3D(p0, p1, lineCol);
            }
        }

        // ── Pointe du slash (etincelle) ─────────────────────────────────
        if (intensity > 0.3f) {
            float sweepAngle = baseAngle - sweepRange + progress * sweepRange * 2.0f;
            Vector3 tip = {
                attackerPos.x + cosf(sweepAngle) * slashR * RC::CELL,
                attackerPos.y,
                attackerPos.z + sinf(sweepAngle) * slashR * RC::CELL
            };
            Color sparkCol = {255, 255, 220, (unsigned char)(intensity * 255.0f)};
            DrawSphere(tip, 0.12f * intensity, sparkCol);
            Color sparkGlow = col;
            sparkGlow.a = (unsigned char)(intensity * 120);
            DrawSphere(tip, 0.25f * intensity, sparkGlow);
        }

        // ── Flash d'impact quand le slash touche ────────────────────────
        if (progress > 0.3f && progress < 0.6f) {
            Vector3 target = OrbitalCamera::toWorld(fx.endX + 0.5f, fx.endY + 0.5f, 0);
            target.y += 0.6f;
            float flashI = 1.0f - std::abs(progress - 0.45f) / 0.15f;
            flashI = std::max(0.0f, flashI);
            Color flashCol = {255, 255, 255, (unsigned char)(flashI * 200)};
            DrawSphere(target, 0.15f * flashI, flashCol);
        }
    }

    // ── SOIN_ZONE : particules vertes montantes ─────────────────────────
    void drawHealZone(const VisualEffect& fx, float progress, Color col) const {
        Vector3 center = OrbitalCamera::toWorld(fx.startX + 0.5f, fx.startY + 0.5f, 0);

        float fade = (progress < 0.3f) ? progress / 0.3f :
                     std::max(0.0f, 1.0f - (progress - 0.3f) / 0.7f);

        // ── Anneau au sol ───────────────────────────────────────────────
        float ringR = 1.5f * RC::CELL * (0.5f + 0.5f * progress);
        Color ringCol = col;
        ringCol.a = (unsigned char)(fade * 120);
        DrawCylinder({center.x, RC::FLOOR_Y + 0.02f, center.z},
                     ringR, ringR, 0.02f, 16, ringCol);

        // ── Particules montantes ────────────────────────────────────────
        for (int i = 0; i < 8; i++) {
            float angle = (float)i * 0.785f + progress * 3.0f;
            float r = 0.8f * RC::CELL;
            float py = center.y + progress * 3.0f + sinf(angle * 2.0f) * 0.3f;

            Vector3 p = {
                center.x + cosf(angle) * r,
                py,
                center.z + sinf(angle) * r
            };

            float pSize = 0.08f * fade;
            Color pc = col;
            pc.a = (unsigned char)(fade * 200);
            DrawSphere(p, pSize, pc);
        }

        // ── Croix de soin centrale ──────────────────────────────────────
        if (fade > 0.3f) {
            float crossY = center.y + 1.0f + progress * 1.5f;
            float cs = 0.15f * fade;
            Color crossCol = {255, 255, 255, (unsigned char)(fade * 220)};
            DrawCube({center.x, crossY, center.z}, cs*3, cs, cs*0.5f, crossCol);
            DrawCube({center.x, crossY, center.z}, cs*0.5f, cs, cs*3, crossCol);
        }
    }
};