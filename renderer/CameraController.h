// ============================================================================
// CAMERACONTROLLER.H — Camera orbitale avec drag, pan, zoom
// ============================================================================
// MODIFIE : La camera ne repond qu'aux clics dans la zone viewport (haut).
// L'aspect ratio est calcule dynamiquement.
// ============================================================================

#pragma once
#include "raylib.h"
#include "raymath.h"
#include "RenderConfig.h"
#include <cmath>

class OrbitalCamera {
public:
    Camera3D cam;
private:
    float pitch, yaw, distance;
    Vector3 target;
    Vector2 lastMouse;
    bool draggingOrbit, draggingPan;
public:
    OrbitalCamera() : pitch(RC::CAM_PITCH_INIT), yaw(RC::CAM_YAW_INIT),
        distance(RC::CAM_DIST_INIT), target({0,0,0}),
        draggingOrbit(false), draggingPan(false) {
        cam.up = {0,1,0}; cam.fovy = RC::CAM_FOV;
        cam.projection = CAMERA_PERSPECTIVE; update();
    }

    void centerOn(int gW, int gH) {
        target = {(gW*RC::CELL)/2.f, 0, (gH*RC::CELL)/2.f}; update();
    }

    void process() {
        Vector2 m = GetMousePosition();
        int vpH = RC::viewportH();

        // Orbit : clic gauche dans la zone viewport uniquement
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && m.y < vpH)
            { draggingOrbit=true; lastMouse=m; }
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) draggingOrbit=false;
        if (draggingOrbit) {
            yaw -= (m.x-lastMouse.x)*RC::CAM_ORBIT_SPD;
            pitch += (m.y-lastMouse.y)*RC::CAM_ORBIT_SPD;
            pitch = Clamp(pitch, 8.f, 89.f); lastMouse = m;
        }

        // Pan : clic droit dans la zone viewport uniquement
        if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON) && m.y < vpH)
            { draggingPan=true; lastMouse=m; }
        if (IsMouseButtonReleased(MOUSE_RIGHT_BUTTON)) draggingPan=false;
        if (draggingPan) {
            float dx=m.x-lastMouse.x, dy=m.y-lastMouse.y;
            float yr = yaw*DEG2RAD;
            Vector3 r={cosf(yr),0,-sinf(yr)}, f={sinf(yr),0,cosf(yr)};
            target.x -= r.x*dx*RC::CAM_PAN_SPD; target.z -= r.z*dx*RC::CAM_PAN_SPD;
            target.x += f.x*dy*RC::CAM_PAN_SPD; target.z += f.z*dy*RC::CAM_PAN_SPD;
            lastMouse = m;
        }

        // Zoom : molette uniquement si souris dans la zone viewport
        if (m.y < vpH) {
            float w = GetMouseWheelMove();
            distance -= w*RC::CAM_ZOOM_SPD;
            distance = Clamp(distance, RC::CAM_ZOOM_MIN, RC::CAM_ZOOM_MAX);
        }

        if (IsKeyPressed(KEY_R)) {
            pitch=RC::CAM_PITCH_INIT; yaw=RC::CAM_YAW_INIT;
            distance=RC::CAM_DIST_INIT;
        }
        update();
    }

    static Vector3 toWorld(float lx, float ly, float lz) {
        return { lx*RC::CELL, RC::FLOOR_Y+RC::SLAB_H+lz*RC::Z_SCALE, ly*RC::CELL };
    }

private:
    void update() {
        float pr=pitch*DEG2RAD, yr=yaw*DEG2RAD;
        cam.position = { target.x+distance*cosf(pr)*sinf(yr),
                         target.y+distance*sinf(pr),
                         target.z+distance*cosf(pr)*cosf(yr) };
        cam.target = target;
    }
};
