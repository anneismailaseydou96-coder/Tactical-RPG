// ============================================================================
// PARTICLESYSTEM3D.H — Particules 3D pour attaque, soin, mort
// ============================================================================
// Types de particules :
//   ATTAQUE : 25 etincelles orange + 5 flashs blancs
//   SOIN    : 18 bulles vertes montantes + croix verte
//   MORT    : 40 particules d'explosion + 12 volutes de fumee
// INCHANGE — aucune reference aux constantes supprimees.
// ============================================================================
#pragma once
#include "raylib.h"
#include "raymath.h"
#include "RenderConfig.h"
#include "CameraController.h"
#include <vector>
#include <cmath>
#include <cstdlib>
#include <algorithm>

struct Particle3D {
    Vector3 pos, vel;
    float life, maxLife, size;
    Color color;
    bool isTrail;
};

class ParticleSystem3D {
    std::vector<Particle3D> particles;
    static float rnd11() { return (float)(rand()%200-100)/100.f; }
    static float rnd01() { return (float)rand()/RAND_MAX; }
public:
    void spawnAttack(float lx, float ly, float lz) {
        Vector3 o = OrbitalCamera::toWorld(lx+.5f,ly+.5f,lz); o.y+=.6f;
        for (int i=0;i<25;i++) {
            float th=rnd01()*6.283f, ph=rnd01()*3.14f, sp=RC::PART_SPD*(.5f+rnd01());
            particles.push_back({o, {sinf(ph)*cosf(th)*sp, cosf(ph)*sp*.7f+2.f, sinf(ph)*sinf(th)*sp},
                .3f+.5f*rnd01(), .3f+.5f*rnd01(), .06f+.08f*rnd01(),
                {255,(unsigned char)(120+rand()%100),(unsigned char)(20+rand()%40),255}, false});
        }
        for (int i=0;i<5;i++) {
            particles.push_back({{o.x+rnd11()*.1f,o.y+rnd01()*.2f,o.z+rnd11()*.1f},
                {rnd11()*1.5f,3.f+rnd01()*2.f,rnd11()*1.5f}, .15f+.1f*rnd01(), .15f+.1f*rnd01(),
                .12f, {255,255,220,255}, false});
        }
    }
    void spawnHeal(float lx, float ly, float lz) {
        Vector3 o = OrbitalCamera::toWorld(lx+.5f,ly+.5f,lz);
        for (int i=0;i<18;i++) {
            particles.push_back({{o.x+rnd11()*.3f,o.y+rnd01()*.6f,o.z+rnd11()*.3f},
                {rnd11()*.4f,2.f+rnd01()*2.5f,rnd11()*.4f}, .6f+.5f*rnd01(), .6f+.5f*rnd01(),
                .05f+.06f*rnd01(), {(unsigned char)(30+rand()%30),(unsigned char)(200+rand()%55),
                (unsigned char)(60+rand()%40),255}, true});
        }
    }
    void spawnDeath(float lx, float ly, float lz) {
        Vector3 o = OrbitalCamera::toWorld(lx+.5f,ly+.5f,lz); o.y+=.4f;
        for (int i=0;i<40;i++) {
            float th=rnd01()*6.283f, ph=rnd01()*3.14f, sp=RC::PART_SPD*1.8f*rnd01();
            particles.push_back({o, {sinf(ph)*cosf(th)*sp, fabsf(cosf(ph))*sp+1.f, sinf(ph)*sinf(th)*sp},
                .5f+.8f*rnd01(), .5f+.8f*rnd01(), .08f+.12f*rnd01(),
                {(unsigned char)(150+rand()%100),(unsigned char)(20+rand()%50),(unsigned char)(10+rand()%30),255}, false});
        }
        for (int i=0;i<12;i++) {
            particles.push_back({{o.x+rnd11()*.3f,o.y,o.z+rnd11()*.3f},
                {rnd11()*.8f,1.5f+rnd01()*2.f,rnd11()*.8f}, 1.f+.5f*rnd01(), 1.f+.5f*rnd01(),
                .15f+.1f*rnd01(), {50,40,35,200}, true});
        }
    }
    void update(float dt) {
        for (auto& p : particles) {
            p.pos.x+=p.vel.x*dt; p.pos.y+=p.vel.y*dt; p.pos.z+=p.vel.z*dt;
            if (!p.isTrail) p.vel.y -= 6.f*dt; else p.vel.y *= (1.f-dt*1.5f);
            p.life -= dt;
        }
        particles.erase(std::remove_if(particles.begin(),particles.end(),
            [](const Particle3D& p){return p.life<=0;}), particles.end());
    }
    void draw() const {
        for (const auto& p : particles) {
            float a=p.life/p.maxLife; Color c=p.color; c.a=(unsigned char)(a*c.a);
            float sz=p.size*(.3f+a*.7f);
            if (sz>.01f) DrawSphere(p.pos, sz, c);
        }
    }
};
