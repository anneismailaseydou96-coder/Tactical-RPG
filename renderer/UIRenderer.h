// ============================================================================
// UIRENDERER.H — Dashboard horizontal en bas de l'ecran
// ============================================================================
// MODIFIE : Remplace le panneau lateral droit par un dashboard en bas.
//           Affiche : Tournoi (round/score), Equipes, Agent selectionne,
//                     Journal, Controles.
//           Ecran de fin pour VICTOIRE_TOTALE et DEFAITE.
// ============================================================================

#pragma once
#include "raylib.h"
#include "RenderConfig.h"
#include "GameState.h"
#include <string>
#include <cstdio>
#include <algorithm>

class UIRenderer
{
public:
    void draw(const GameSnapshot &snap, int selectedId,
              bool autoPlay) const
    {

        int sw = RC::screenW();
        int sh = RC::screenH();
        int dh = RC::dashboardH();
        int dy = RC::dashboardY();

        // ── Fond opaque du dashboard ────────────────────────────────────
        DrawRectangle(0, dy, sw, dh, RC::DASH_BG);
        DrawRectangle(0, dy, sw, 2, RC::DASH_BORDER);

        // ── Layout en colonnes ──────────────────────────────────────────
        // Col 1: Tournoi + Round     (~20%)
        // Col 2: Equipes + Bases     (~25%)
        // Col 3: Agent selectionne   (~25%)
        // Col 4: Journal + Controles (~30%)
        int pad = 16;
        int colW1 = sw * 12 / 100; 
        int colW2 = sw * 18 / 100; 
        int colW3 = sw * 20 / 100;
        int colW4 = sw - colW1 - colW2 - colW3;

        int x1 = pad;
        int x2 = colW1 + pad;
        int x3 = colW1 + colW2 + pad;
        int x4 = colW1 + colW2 + colW3 + pad;

        int topY = dy + 10;

        // ════════════════════════════════════════════════════════════════
        // COLONNE 1 : Tournoi
        // ════════════════════════════════════════════════════════════════
        drawColumn1_Tournament(snap, x1, topY, colW1 - pad * 2, autoPlay);

        // Separateur vertical
        DrawRectangle(colW1, dy + 8, 1, dh - 16, RC::DASH_BORDER);

        // ════════════════════════════════════════════════════════════════
        // COLONNE 2 : Equipes + Bases
        // ════════════════════════════════════════════════════════════════
        drawColumn2_Teams(snap, x2, topY, colW2 - pad * 2);

        DrawRectangle(colW1 + colW2, dy + 8, 1, dh - 16, RC::DASH_BORDER);

        // ════════════════════════════════════════════════════════════════
        // COLONNE 3 : Agent selectionne
        // ════════════════════════════════════════════════════════════════
        drawColumn3_Agent(snap, selectedId, x3, topY, colW3 - pad * 2);

        DrawRectangle(colW1 + colW2 + colW3, dy + 8, 1, dh - 16, RC::DASH_BORDER);

        // ════════════════════════════════════════════════════════════════
        // COLONNE 4 : Journal + Controles
        // ════════════════════════════════════════════════════════════════
        drawColumn4_Log(snap, x4, topY, colW4 - pad * 2, dh - 20);

        // ── FPS ─────────────────────────────────────────────────────────
        DrawFPS(4, sh - 20);

        // ── Ecran de fin (overlay) ──────────────────────────────────────
        if (snap.tournamentState == TournamentState::VICTOIRE_TOTALE ||
            snap.tournamentState == TournamentState::DEFAITE)
        {
            drawEndScreen(snap);
        }
        // ── Transition entre rounds ─────────────────────────────────────
        else if (snap.tournamentState == TournamentState::TRANSITION_ROUND)
        {
            drawTransitionScreen(snap);
        }
    }

private:
    // ── Colonne 1 : Tournoi ─────────────────────────────────────────────
    void drawColumn1_Tournament(const GameSnapshot &snap, int x, int y,
                                int w, bool autoPlay) const
    {
        DrawText("TOURNOI", x, y, 12, RC::DASH_HOT);
        y += 18;

        char buf[64];
        snprintf(buf, sizeof(buf), "Round %d / 3", snap.roundActuel);
        DrawText(buf, x, y, 16, RC::DASH_TITLE);
        y += 22;

        // Score du tournoi
        snprintf(buf, sizeof(buf), "Eq.1: %d  |  Eq.2: %d", snap.scoreEquipe1, snap.scoreEquipe2);
        DrawText(buf, x, y, 12, RC::DASH_NORMAL);
        y += 18;

        // Indicateurs de rounds (cercles)
        for (int r = 0; r < 3; r++)
        {
            int cx = x + 10 + r * 30;
            int cy = y + 10;
            Color rc;
            if (r < snap.scoreEquipe1)
                rc = RC::DASH_T1; // Gagne par eq1
            else if (r < snap.scoreEquipe2)
                rc = RC::DASH_T2; // Gagne par eq2 (simplifie)
            else if (r + 1 == snap.roundActuel)
                rc = RC::DASH_HOT; // Round en cours
            else
                rc = {50, 50, 55, 255}; // Pas encore joue
            DrawCircle(cx, cy, 8, rc);
            DrawCircleLines(cx, cy, 8, RC::DASH_BORDER);
        }
        y += 28;

        DrawLine(x, y, x + w, y, RC::DASH_BORDER);
        y += 8;

        // Tour courant
        snprintf(buf, sizeof(buf), "Tour : %d", snap.tourCourant);
        DrawText(buf, x, y, 13, RC::DASH_NORMAL);
        y += 18;

        if (snap.partieFinie && snap.tournamentState == TournamentState::EN_COURS)
        {
            snprintf(buf, sizeof(buf), "Victoire Eq. %d!", snap.equipeGagnante);
            DrawText(buf, x, y, 13, RC::DASH_HOT);
            y += 18;
        }

        // Mode auto
        if (autoPlay)
        {
            DrawText("[AUTO]", x, y, 11, RC::DASH_HOT);
        }
    }

    // ── Colonne 2 : Equipes + Bases ─────────────────────────────────────
    void drawColumn2_Teams(const GameSnapshot &snap, int x, int y,
                           int w) const
    {
        DrawText("EQUIPES", x, y, 11, RC::DASH_DIM);
        y += 16;

        for (int eq = 1; eq <= 2; eq++)
        {
            int alive = 0, pvCur = 0, pvMax = 0;
            for (const auto &a : snap.agents)
            {
                if (a.equipe == eq && !a.estMort)
                {
                    alive++;
                    pvCur += a.pv;
                    pvMax += a.pvMax;
                }
            }
            Color tc = (eq == 1) ? RC::DASH_T1 : RC::DASH_T2;
            char buf[64];
            snprintf(buf, sizeof(buf), "Eq.%d : %d agents", eq, alive);
            DrawText(buf, x, y, 12, tc);
            y += 14;
            if (pvMax > 0)
            {
                float r = (float)pvCur / pvMax;
                int barW = std::min(w, 180);
                DrawRectangle(x, y, barW, 7, {35, 35, 35, 200});
                Color hc = r > .6f ? RC::HP_GREEN : r > .3f ? RC::HP_ORANGE
                                                            : RC::HP_RED;
                DrawRectangle(x, y, (int)(barW * r), 7, hc);
            }
            y += 12;
        }

        DrawLine(x, y + 2, x + w, y + 2, RC::DASH_BORDER);
        y += 10;

        // Bases
        DrawText("BASES", x, y, 10, RC::DASH_DIM);
        y += 14;
        for (const auto &b : snap.bases)
        {
            Color bc;
            std::string owner;
            if (b.equipe == 0)
            {
                bc = RC::DASH_NORMAL;
                owner = "Neutre";
            }
            else if (b.equipe == 1)
            {
                bc = RC::DASH_T1;
                owner = "Eq.1";
            }
            else
            {
                bc = RC::DASH_T2;
                owner = "Eq.2";
            }
            char buf[48];
            snprintf(buf, sizeof(buf), "B%d:%s", b.id, owner.c_str());
            DrawText(buf, x, y, 10, bc);
            y += 12;
        }

        // Domination
        if (snap.toursDomEq1 > 0 || snap.toursDomEq2 > 0)
        {
            y += 2;
            char buf[48];
            if (snap.toursDomEq1 > 0)
            {
                snprintf(buf, sizeof(buf), "Dom Eq1: %d/5", snap.toursDomEq1);
                DrawText(buf, x, y, 10, RC::DASH_T1);
                y += 12;
            }
            if (snap.toursDomEq2 > 0)
            {
                snprintf(buf, sizeof(buf), "Dom Eq2: %d/5", snap.toursDomEq2);
                DrawText(buf, x, y, 10, RC::DASH_T2);
                y += 12;
            }
        }
    }

    // ── Colonne 3 : Agent selectionne ───────────────────────────────────
    void drawColumn3_Agent(const GameSnapshot &snap, int selectedId,
                           int x, int y, int w) const
    {
        DrawText("AGENT", x, y, 11, RC::DASH_DIM);
        y += 16;

        const AgentSnapshot *sel = nullptr;
        for (const auto &a : snap.agents)
            if (a.id == selectedId)
            {
                sel = &a;
                break;
            }

        if (!sel)
        {
            DrawText("(cliquer sur un agent)", x, y, 11, RC::DASH_DIM);
            return;
        }

        Color tc = (sel->equipe == 1) ? RC::DASH_T1 : RC::DASH_T2;
        std::string name = roleStr(sel->role) + " #" + std::to_string(sel->id) + " [Eq." + std::to_string(sel->equipe) + "]";
        DrawText(name.c_str(), x, y, 13, tc);
        y += 16;

        char buf[80];
        snprintf(buf, sizeof(buf), "Pos: (%.1f, %.1f)", sel->x, sel->y);
        DrawText(buf, x, y, 10, RC::DASH_NORMAL);
        y += 13;

        // Barre de PV
        float pvR = sel->pvMax > 0 ? (float)sel->pv / sel->pvMax : 0;
        Color hc = pvR > .6f ? RC::HP_GREEN : pvR > .3f ? RC::HP_ORANGE
                                                        : RC::HP_RED;
        snprintf(buf, sizeof(buf), "PV: %d/%d", sel->pv, sel->pvMax);
        DrawText(buf, x, y, 11, hc);
        y += 14;

        int barW = std::min(w, 160);
        DrawRectangle(x, y, barW, 6, {35, 35, 35, 200});
        DrawRectangle(x, y, (int)(barW * pvR), 6, hc);
        y += 12;

        // Traits de personnalite (barres compactes)
        drawTrait(x, y, "TEM", sel->temerite, {255, 180, 60, 255}, w);
        y += 12;
        drawTrait(x, y, "ALT", sel->altruisme, {60, 220, 200, 255}, w);
        y += 12;
        drawTrait(x, y, "STR", sel->strategie, {150, 100, 255, 255}, w);
        y += 12;
        drawTrait(x, y, "AGR", sel->agressivite, {255, 80, 80, 255}, w);
        y += 12;

        if (!sel->actionCourante.empty())
            {
                DrawText("Action:", x, y, 10, RC::DASH_DIM);
                y += 12;
                DrawText(sel->actionCourante.c_str(), x, y, 10, RC::DASH_HOT);
                y += 12;
            }
        if (!sel->ordreRecu.empty())
            {
                DrawText("Ordre:", x, y, 10, RC::DASH_DIM);
                y += 12;
                DrawText(sel->ordreRecu.c_str(), x, y, 10, RC::DASH_T1);
                y += 12;
            }

        // Cooldown et special
        if (sel->cooldownRestant > 0)
        {
            snprintf(buf, sizeof(buf), "CD ATK: %d", sel->cooldownRestant);
            DrawText(buf, x, y, 10, {255, 180, 60, 200});
            y += 12;
        }
        if (sel->specialPret)
        {
            DrawText("Special PRET!", x, y, 10, RC::DASH_HOT);
        }
    }

    // ── Colonne 4 : Journal + Controles ─────────────────────────────────
    void drawColumn4_Log(const GameSnapshot &snap, int x, int y,
                     int w, int h) const
    {
        // Séparer les logs par catégorie
        std::vector<std::string> logsMap, logsEq1, logsEq2;
        for (const auto& line : snap.logActions)
            {
                if (line.find("[MAP]") != std::string::npos)      logsMap.push_back(line);
                else if (line.find("[EQ1]") != std::string::npos) logsEq1.push_back(line);
                else if (line.find("[EQ2]") != std::string::npos) logsEq2.push_back(line);
            }

        int sectionH = (h - 80) / 3;
        int maxLines = sectionH / 11;

        // ── Section MAP ─────────────────────────────────────────────
        DrawText("MAP", x, y, 10, RC::DASH_DIM);
        y += 12;
        DrawLine(x, y, x + w, y, RC::DASH_BORDER);
        y += 4;
        int n = (int)logsMap.size();
        int start = n > maxLines ? n - maxLines : 0;
        for (int i = n - 1; i >= start; i--)
            {
                std::string line = logsMap[i];
                line = line.substr(line.find("]") + 1); // retire le tag
                int maxChars = w / 6;
                if ((int)line.size() > maxChars) line = line.substr(0, maxChars - 3) + "...";
                DrawText(line.c_str(), x, y, 9, {150, 220, 150, 200});
                y += 11;
            }
        y += 6;

        // ── Section EQ1 ─────────────────────────────────────────────
        DrawText("EQ. 1", x, y, 10, RC::DASH_T1);
        y += 12;
        DrawLine(x, y, x + w, y, RC::DASH_BORDER);
        y += 4;
        n = (int)logsEq1.size();
        start = n > maxLines ? n - maxLines : 0;
        for (int i = n - 1; i >= start; i--)
            {
                std::string line = logsEq1[i];
                // retire tout jusqu'au 2e ]
                size_t pos = line.find("]", line.find("]") + 1);
                if (pos != std::string::npos) line = line.substr(pos + 1);
                int maxChars = w / 6;
                if ((int)line.size() > maxChars) line = line.substr(0, maxChars - 3) + "...";
                DrawText(line.c_str(), x, y, 9, RC::DASH_T1);
                y += 11;
            }
        y += 6;

        // ── Section EQ2 ─────────────────────────────────────────────
        DrawText("EQ. 2", x, y, 10, RC::DASH_T2);
        y += 12;
        DrawLine(x, y, x + w, y, RC::DASH_BORDER);
        y += 4;
        n = (int)logsEq2.size();
        start = n > maxLines ? n - maxLines : 0;
        for (int i = n - 1; i >= start; i--)
            {
                std::string line = logsEq2[i];
                size_t pos = line.find("]", line.find("]") + 1);
                if (pos != std::string::npos) line = line.substr(pos + 1);
                int maxChars = w / 6;
                if ((int)line.size() > maxChars) line = line.substr(0, maxChars - 3) + "...";
                DrawText(line.c_str(), x, y, 9, RC::DASH_T2);
                y += 11;
            }
    }

    // ── Ecran de fin (overlay sur tout l'ecran) ─────────────────────────
    void drawEndScreen(const GameSnapshot &snap) const
    {
        int sw = RC::screenW();
        int sh = RC::screenH();

        // Overlay semi-transparent
        DrawRectangle(0, 0, sw, sh, {0, 0, 0, 180});

        bool victory = (snap.tournamentState == TournamentState::VICTOIRE_TOTALE);
        const char *title = victory ? "VICTOIRE TOTALE !" : "DEFAITE...";
        Color titleCol = victory ? RC::VICTORY_GOLD : RC::DEFEAT_RED;

        int fontSize = sw / 20;
        if (fontSize < 30)
            fontSize = 30;
        if (fontSize > 80)
            fontSize = 80;

        int tw = MeasureText(title, fontSize);
        DrawText(title, (sw - tw) / 2, sh / 3, fontSize, titleCol);

        // Score final
        char buf[64];
        snprintf(buf, sizeof(buf), "Score : Equipe 1 [%d] - [%d] Equipe 2",
                 snap.scoreEquipe1, snap.scoreEquipe2);
        int stw = MeasureText(buf, fontSize / 3);
        DrawText(buf, (sw - stw) / 2, sh / 3 + fontSize + 20, fontSize / 3, RC::DASH_NORMAL);

        // Indication pour relancer
        const char *restart = "Appuyez sur [ENTREE] pour relancer";
        int rtw = MeasureText(restart, 18);
        float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 3.0f);
        Color rc = RC::DASH_NORMAL;
        rc.a = (unsigned char)(pulse * 255);
        DrawText(restart, (sw - rtw) / 2, sh * 2 / 3, 18, rc);
    }

    // ── Ecran de transition entre rounds ────────────────────────────────
    void drawTransitionScreen(const GameSnapshot &snap) const
    {
        int sw = RC::screenW();
        int sh = RC::screenH();

        DrawRectangle(0, 0, sw, sh, {0, 0, 0, 150});

        int fontSize = sw / 25;
        if (fontSize < 24)
            fontSize = 24;
        if (fontSize > 60)
            fontSize = 60;

        // Message de transition
        std::string msg = snap.messageTransition;
        if (msg.empty())
            msg = "Preparation du round suivant...";
        int tw = MeasureText(msg.c_str(), fontSize);
        DrawText(msg.c_str(), (sw - tw) / 2, sh / 3, fontSize, RC::VICTORY_GOLD);

        // Score actuel
        char buf[64];
        snprintf(buf, sizeof(buf), "Equipe 1 [%d] - [%d] Equipe 2",
                 snap.scoreEquipe1, snap.scoreEquipe2);
        int stw = MeasureText(buf, fontSize / 2);
        DrawText(buf, (sw - stw) / 2, sh / 3 + fontSize + 15, fontSize / 2, RC::DASH_NORMAL);

        const char *cont = "Appuyez sur [ENTREE] pour continuer";
        int ctw = MeasureText(cont, 16);
        float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 3.0f);
        Color cc = RC::ROUND_TEXT;
        cc.a = (unsigned char)(pulse * 255);
        DrawText(cont, (sw - ctw) / 2, sh * 2 / 3, 16, cc);
    }

    // ── Utilitaires ─────────────────────────────────────────────────────
    static std::string roleStr(AgentRole r)
    {
        switch (r)
        {
        case AgentRole::GUERRIER:
            return "Guerrier";
        case AgentRole::ARCHER:
            return "Archer";
        case AgentRole::SOIGNEUR:
            return "Soigneur";
        case AgentRole::CHEF:
            return "Chef";
        }
        return "?";
    }

    void drawTrait(int x, int y, const char *label, float val, Color c, int maxW) const
    {
        DrawText(label, x, y, 9, RC::DASH_DIM);
        int barX = x + 30;
        int barW = std::min(maxW - 65, 90);
        DrawRectangle(barX, y + 1, barW, 7, {35, 35, 35, 200});
        DrawRectangle(barX, y + 1, (int)(barW * val), 7, c);
        char buf[8];
        snprintf(buf, sizeof(buf), "%d%%", (int)(val * 100));
        DrawText(buf, barX + barW + 4, y, 9, RC::DASH_DIM);
    }
};
