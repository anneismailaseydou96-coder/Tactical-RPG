// ============================================================================
// GAMEAPP.H — Controleur principal — TEMPS REEL CONTINU
// ============================================================================
// Plus d'interpolation, plus de snapAvant/snapApres.
// env.update(dt) chaque frame. ESPACE = pause/play.
// ============================================================================

#pragma once
#include "logic/Environnement.h"
#include "logic/Guerrier.h"
#include "logic/Archer.h"
#include "logic/Soigneur.h"
#include "logic/ChefEquipe.h"
#include "renderer/Renderer.h"
#include "renderer/RenderConfig.h"
#include "bridge/SnapshotBuilder.h"
#include "bridge/LogCapture.h"
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <vector>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <iostream>

class GameApp {
private:
    Environnement env;
    Renderer      renderer;
    LogCapture    logCapture;

    int   tourCourant = 0;
    float tourTimer   = 0.0f;

    // ── Un seul snapshot, mis a jour chaque frame ────────────────────────
    GameSnapshot snapCourant;
    bool snapStatiqueInit = false; // Grille/arbres copies une seule fois

    // ── Floating texts ──────────────────────────────────────────────────
    std::vector<FloatingText> floatingTexts;

    // ── Detection d'evenements (degats, soins, morts) ───────────────────
    struct PVState { int id, pv; bool mort; float x, y, z; };
    std::vector<PVState> pvAvant;
    float timerDetection = 0.0f;

    // ── Tournoi ─────────────────────────────────────────────────────────
    int              roundActuel      = 1;
    int              scoreEquipe1     = 0;
    int              scoreEquipe2     = 0;
    TournamentState  tournamentState  = TournamentState::EN_COURS;
    std::string      messageTransition = "";
    static constexpr int MAX_ROUNDS   = 3;
    float bonusStatsEq1 = 1.0f;
    float bonusStatsEq2 = 1.0f;

    bool gameRunning = true;

public:
    GameApp() : env(20, 20, 5) {}

    // ════════════════════════════════════════════════════════════════════
    // INITIALISATION
    // ════════════════════════════════════════════════════════════════════
    void init() {
        srand(static_cast<unsigned>(time(nullptr)));
        genererEquipe1(bonusStatsEq1);
        genererEquipe2(bonusStatsEq2);
        env.initialiserCompteurs();
        env.spawnCollectibles(5);
        renderer.init(env.getLargeur(), env.getHauteur());
        sauvegarderPV();

        // Snapshot initial
        construireSnapshot();
    }

    // ════════════════════════════════════════════════════════════════════
    // BOUCLE PRINCIPALE — TEMPS REEL
    // ════════════════════════════════════════════════════════════════════
    void run() {
        while (!renderer.shouldClose()) {
            float dt = GetFrameTime();

            // ── Input ────────────────────────────────────────────────────
            renderer.processInput(snapCourant);

            // ESPACE = pause / play
            if (IsKeyPressed(KEY_SPACE)) gameRunning = !gameRunning;

            // ── Etats du tournoi ─────────────────────────────────────────
            if (tournamentState == TournamentState::TRANSITION_ROUND) {
                if (renderer.isEnterPressed()) lancerRoundSuivant();
                construireSnapshot();
                renderer.drawFrame(snapCourant);
                continue;
            }
            if (tournamentState == TournamentState::VICTOIRE_TOTALE ||
                tournamentState == TournamentState::DEFAITE) {
                if (renderer.isEnterPressed()) resetComplet();
                construireSnapshot();
                renderer.drawFrame(snapCourant);
                continue;
            }

            // ── Mise a jour temps reel ───────────────────────────────────
            if (gameRunning && !snapCourant.partieFinie) {
                logCapture.beginCapture(); 
                env.update(dt);
                logCapture.endCapture();

                // Compteur de tours logiques (1 tour = 1 seconde)
                tourTimer += dt;
                if (tourTimer >= 1.0f) {
                    tourCourant++;
                    tourTimer = 0.0f;
                }

                // Detection des evenements (degats, soins, morts)
                timerDetection += dt;
                if (timerDetection >= 0.15f) {
                    detecterEvenements();
                    timerDetection = 0.0f;
                }
            }

            // ── Floating texts ───────────────────────────────────────────
            for (auto& ft : floatingTexts) ft.timer -= dt * 0.8f;
            floatingTexts.erase(
                std::remove_if(floatingTexts.begin(), floatingTexts.end(),
                    [](const FloatingText& ft){ return ft.timer <= 0; }),
                floatingTexts.end());

            // ── Construire le snapshot et dessiner ────────────────────────
            construireSnapshot();
            renderer.drawFrame(snapCourant);
        }
    }

    void close() { renderer.close(); }

private:

    // ════════════════════════════════════════════════════════════════════
    // CONSTRUIRE LE SNAPSHOT — optimise : statique cache, dynamique chaque frame
    // ════════════════════════════════════════════════════════════════════
    void construireSnapshot() {
        snapCourant.tourCourant = tourCourant;
        snapCourant.gridW = env.getLargeur();
        snapCourant.gridH = env.getHauteur();
        snapCourant.gridD = env.getProfondeur();
        snapCourant.lerpT = 1.0f;
        snapCourant.toursDomEq1 = env.getToursDomination(1);
        snapCourant.toursDomEq2 = env.getToursDomination(2);
        snapCourant.logActions = logCapture.getLog();

        // ── Statique : copier une seule fois ────────────────────────────
        if (!snapStatiqueInit) {
            snapCourant.arbres.clear();
            for (const Pos3D& p : env.getArbres())
                snapCourant.arbres.push_back({p.x, p.y, p.z});

            const auto& grille = env.getGrilleTerrain();
            snapCourant.grid.resize(grille.size());
            for (size_t gy = 0; gy < grille.size(); gy++) {
                snapCourant.grid[gy].resize(grille[gy].size());
                for (size_t gx = 0; gx < grille[gy].size(); gx++)
                    snapCourant.grid[gy][gx].type = terrainToCellType(grille[gy][gx]);
            }
            snapStatiqueInit = true;
        }

        // ── Dynamique : mise a jour chaque frame ────────────────────────
        snapCourant.agents.clear();
        PrevPositions dummy;
        for (const Agent* a : env.getAllAgents())
            if (a) snapCourant.agents.push_back(snapshotAgent(a, dummy));

        snapCourant.bases.clear();
        for (const Base& b : env.getBases()) {
            BaseSnapshot bs;
            bs.id = b.getId(); bs.x = b.getX(); bs.y = b.getY(); bs.z = b.getZ();
            bs.equipe = b.getEquipe(); bs.capturee = b.estCapturee();
            bs.rayonCapture = b.getRayonCapture();
            bs.toursDeCapture = b.getToursDeCapture();
            snapCourant.bases.push_back(bs);
        }

        snapCourant.activeEffects.clear();
        for (const auto& fx : env.getEffetsActifs())
            snapCourant.activeEffects.push_back(convertEffect(fx));

        snapCourant.collectibles.clear();
        for (const auto& c : env.getCollectibles()) {
            CollectibleSnapshot cs;
            cs.id = c.id; cs.x = c.x; cs.y = c.y;
            cs.pvBonus = c.pvBonus; cs.actif = c.actif;
            snapCourant.collectibles.push_back(cs);
        }

        snapCourant.floatingTexts = floatingTexts;

        // ── Tournoi ─────────────────────────────────────────────────────
        snapCourant.roundActuel = roundActuel;
        snapCourant.scoreEquipe1 = scoreEquipe1;
        snapCourant.scoreEquipe2 = scoreEquipe2;
        snapCourant.tournamentState = tournamentState;
        snapCourant.messageTransition = messageTransition;

        if (!gameRunning && tournamentState == TournamentState::EN_COURS)
            snapCourant.messageTransition = "[PAUSE]";

        // ── Victoire par ELIMINATION UNIQUEMENT ────────────────────────
        snapCourant.partieFinie = false;
        snapCourant.equipeGagnante = -1;
        if (tourCourant >= 1) {
            bool e1 = false, e2 = false;
            for (const auto& a : snapCourant.agents) {
                if (!a.estMort) {
                    if (a.equipe == 1) e1 = true;
                    if (a.equipe == 2) e2 = true;
                }
            }
            if (!e1 && e2) { snapCourant.partieFinie = true; snapCourant.equipeGagnante = 2; }
            else if (!e2 && e1) { snapCourant.partieFinie = true; snapCourant.equipeGagnante = 1; }
        }

        if (snapCourant.partieFinie && tournamentState == TournamentState::EN_COURS
            && tourCourant >= 1) {
            gererFinDeRound(snapCourant.equipeGagnante);
        }
    }

    // ════════════════════════════════════════════════════════════════════
    // DETECTION D'EVENEMENTS — compare PV entre frames
    // ════════════════════════════════════════════════════════════════════
    void sauvegarderPV() {
        pvAvant.clear();
        for (const Agent* a : env.getAllAgents())
            if (a) pvAvant.push_back({a->getId(), a->getPv(), a->estMort(),
                                       a->getX(), a->getY(), a->getZ()});
    }

    void detecterEvenements() {
        for (const auto& avant : pvAvant) {
            Agent* apres = env.getAgentParId(avant.id);

            if (apres && !apres->estMort()) {
                if (apres->getPv() < avant.pv) {
                    int degats = avant.pv - apres->getPv();
                    renderer.notifyAttack(apres->getX(), apres->getY(), apres->getZ(), avant.id);
                    bool crit = (degats >= 30);
                    floatingTexts.push_back({apres->getX(), apres->getY(), apres->getZ(),
                                             degats, 1.2f, false, crit});
                }
                if (apres->getPv() > avant.pv) {
                    int soin = apres->getPv() - avant.pv;
                    renderer.notifyHeal(apres->getX(), apres->getY(), apres->getZ());
                    floatingTexts.push_back({apres->getX(), apres->getY(), apres->getZ(),
                                             soin, 1.2f, true, false});
                }
            }
            else if (!apres || (apres && apres->estMort())) {
                if (!avant.mort)
                    renderer.notifyDeath(avant.x, avant.y, avant.z);
            }
        }
        sauvegarderPV();
    }

    // ════════════════════════════════════════════════════════════════════
    // GENERATION DES EQUIPES
    // ════════════════════════════════════════════════════════════════════
    void appliquerBonus(Agent* a, float bonus) {
        if (!a || bonus <= 1.001f) return;
        a->setBonusAttaque(bonus);
        a->setBonusDefense((bonus - 1.0f) * 10.0f);
    }

    void genererEquipe1(float bonus) {
        Agent* agents[] = {
            new Guerrier  (1,  1,  3.0f,  6.0f, 0.0f),
            new Guerrier  (2,  1,  3.0f,  8.0f, 0.0f),
            new Guerrier  (3,  1,  3.0f, 10.0f, 0.0f),
            new Guerrier  (4,  1,  3.0f, 12.0f, 0.0f),
            new Guerrier  (5,  1,  3.0f, 14.0f, 0.0f),
            new Guerrier  (6,  1,  4.0f,  9.0f, 0.0f),
            new ChefEquipe(7,  1,  2.0f, 10.0f, 0.0f),
            new Archer    (8,  1,  1.0f,  5.0f, 0.0f),
            new Archer    (9,  1,  1.0f,  8.0f, 0.0f),
            new Archer    (10, 1,  1.0f, 11.0f, 0.0f),
            new Archer    (11, 1,  1.0f, 14.0f, 0.0f),
            new Archer    (12, 1,  1.0f, 17.0f, 0.0f),
            new Soigneur  (13, 1,  0.5f,  7.0f, 0.0f),
            new Soigneur  (14, 1,  0.5f, 10.0f, 0.0f),
            new Soigneur  (15, 1,  0.5f, 13.0f, 0.0f),
        };
        for (Agent* a : agents) {
            env.ajouterAgent(a);
            appliquerBonus(a, bonus);
        }
    }

    void genererEquipe2(float bonus) {
        int b = 100 + (roundActuel - 1) * 20;
        Agent* agents[] = {
            new Guerrier  (b+0,  2, 17.0f,  6.0f, 0.0f),
            new Guerrier  (b+1,  2, 17.0f,  8.0f, 0.0f),
            new Guerrier  (b+2,  2, 17.0f, 10.0f, 0.0f),
            new Guerrier  (b+3,  2, 17.0f, 12.0f, 0.0f),
            new Guerrier  (b+4,  2, 17.0f, 14.0f, 0.0f),
            new Guerrier  (b+5,  2, 16.0f, 11.0f, 0.0f),
            new ChefEquipe(b+6,  2, 18.0f, 10.0f, 0.0f),
            new Archer    (b+7,  2, 19.0f,  5.0f, 0.0f),
            new Archer    (b+8,  2, 19.0f,  8.0f, 0.0f),
            new Archer    (b+9,  2, 19.0f, 11.0f, 0.0f),
            new Archer    (b+10, 2, 19.0f, 14.0f, 0.0f),
            new Archer    (b+11, 2, 19.0f, 17.0f, 0.0f),
            new Soigneur  (b+12, 2, 19.5f,  7.0f, 0.0f),
            new Soigneur  (b+13, 2, 19.5f, 10.0f, 0.0f),
            new Soigneur  (b+14, 2, 19.5f, 13.0f, 0.0f),
        };
        for (Agent* a : agents) {
            env.ajouterAgent(a);
            appliquerBonus(a, bonus);
        }
    }

    // ════════════════════════════════════════════════════════════════════
    // GESTION DU TOURNOI (inchange)
    // ════════════════════════════════════════════════════════════════════
    void gererFinDeRound(int equipeGagnante) {
        if (equipeGagnante == 1) { scoreEquipe1++; bonusStatsEq1 += 0.10f; }
        else if (equipeGagnante == 2) { scoreEquipe2++; bonusStatsEq2 += 0.10f; }

        if (scoreEquipe1 >= 2) {
            tournamentState = TournamentState::VICTOIRE_TOTALE;
            messageTransition = "VICTOIRE TOTALE !";
        }
        else if (scoreEquipe2 >= 2) {
            tournamentState = TournamentState::DEFAITE;
            messageTransition = "DEFAITE...";
        }
        else if (roundActuel >= MAX_ROUNDS) {
            tournamentState = (scoreEquipe1 > scoreEquipe2)
                ? TournamentState::VICTOIRE_TOTALE : TournamentState::DEFAITE;
        }
        else {
            tournamentState = TournamentState::TRANSITION_ROUND;
            std::string bonusInfo = "";
            if (equipeGagnante == 1)
                bonusInfo = " — Eq.1 +" + std::to_string((int)((bonusStatsEq1-1.0f)*100)) + "% stats!";
            else
                bonusInfo = " — Eq.2 +" + std::to_string((int)((bonusStatsEq2-1.0f)*100)) + "% stats!";
            messageTransition = "Round " + std::to_string(roundActuel) +
                                " : Equipe " + std::to_string(equipeGagnante) +
                                " l'emporte !" + bonusInfo;
        }
        snapCourant.tournamentState = tournamentState;
        snapCourant.messageTransition = messageTransition;
    }

    void lancerRoundSuivant() {
        roundActuel++;
        tournamentState = TournamentState::EN_COURS;
        tourCourant = 0; tourTimer = 0.0f;
        floatingTexts.clear();
        gameRunning = true;
        snapStatiqueInit = false;

        env.resetPourNouveauRound();
        genererEquipe1(bonusStatsEq1);
        genererEquipe2(bonusStatsEq2);
        env.initialiserCompteurs();
        env.spawnCollectibles(5);
        logCapture.clear();
        sauvegarderPV();
        construireSnapshot();
    }

    void resetComplet() {
        roundActuel = 1;
        scoreEquipe1 = 0; scoreEquipe2 = 0;
        bonusStatsEq1 = 1.0f; bonusStatsEq2 = 1.0f;
        tournamentState = TournamentState::EN_COURS;
        tourCourant = 0; tourTimer = 0.0f;
        floatingTexts.clear();
        gameRunning = true;
        snapStatiqueInit = false;

        env.resetPourNouveauRound();
        genererEquipe1(bonusStatsEq1);
        genererEquipe2(bonusStatsEq2);
        env.initialiserCompteurs();
        env.spawnCollectibles(5);
        logCapture.clear();
        sauvegarderPV();
        construireSnapshot();
    }
};