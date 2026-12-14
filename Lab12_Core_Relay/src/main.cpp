// Core Relay - raylib interface (Tasks 7, 8, 9).
// All game rules live in relay_core.cpp. This file only draws and reads input.

#include "raylib.h"
#include "relay_core.hpp"

#include <cstdio>
#include <string>
#include <vector>

using namespace std;

enum Mode { PLANNING, RUNNING, PAUSED, ENDED };

const int W = 1200, H = 780;
const int OX = 50, OY = 110;          // board origin
const int BOARD_MAX = 600;
const Color robotColor[3] = {ORANGE, Color{60, 140, 230, 255}, Color{220, 40, 70, 255}};
const char* robotLetter[3] = {"E", "S", "R"};

// ---------------- game state for the window ----------------
Level level;
Plans plans;              // editable plans
Plans replayPlan;         // winning plan of a generated level
bool haveReplay = false;
Sim sim;
Mode mode = PLANNING;
float timer = 0;
int selected = -1;        // selected robot
int tileSize = 100;
string message = "";
string mapName = "";
string seedText = "545589";
bool seedFocus = false;

int boardRows() { return rowsOf(level); }
int boardCols() { return colsOf(level); }

void echo(const string& s) {   // events also go to stdout, so the console run can be compared
    printf("%s\n", s.c_str());
    fflush(stdout);
}

void resetSim() {
    startRun(sim, level, plans, false);   // fresh state, tick 0, empty history
    timer = 0;
}

void loadLevel(const Level& lv, const string& name) {
    level = lv;
    plans = Plans();                      // switching levels clears the old plans
    selected = -1;
    mode = PLANNING;
    mapName = name;
    tileSize = min(BOARD_MAX / boardCols(), BOARD_MAX / boardRows());
    if (tileSize > 110) tileSize = 110;
    resetSim();
}

// Runs one tick and echoes the new events
void doTick() {
    int before = sim.events.size();
    stepTick(sim);
    for (int i = before; i < (int)sim.events.size(); i++) echo(sim.events[i]);
    if (sim.result != ReplayResult::Running) mode = ENDED;
}

// Start a run from the planning state: copy plans into queues
void beginRun() {
    startRun(sim, level, plans, false);
    timer = 0;
    echo("---- run started on " + mapName + " ----");
}

Rectangle tileRect(Cell c) {
    return Rectangle{(float)(OX + c.col * tileSize), (float)(OY + c.row * tileSize), (float)tileSize, (float)tileSize};
}

Vector2 tileCenter(Cell c) {
    return Vector2{OX + c.col * tileSize + tileSize / 2.0f, OY + c.row * tileSize + tileSize / 2.0f};
}

// current robot positions (start positions while planning)
Cell robotPos(int r) {
    return sim.pos[r];
}

bool button(Rectangle r, const char* text, bool enabled = true, bool lit = false) {
    Vector2 m = GetMousePosition();
    bool hover = CheckCollisionPointRec(m, r);
    Color bg = lit ? Color{150, 210, 150, 255} : (hover && enabled ? Color{200, 220, 240, 255} : Color{230, 230, 230, 255});
    if (!enabled) bg = Color{240, 240, 240, 255};
    DrawRectangleRec(bg.a ? r : r, bg);
    DrawRectangleLinesEx(r, 2, enabled ? DARKGRAY : LIGHTGRAY);
    int tw = MeasureText(text, 18);
    DrawText(text, r.x + (r.width - tw) / 2, r.y + (r.height - 18) / 2, 18, enabled ? BLACK : GRAY);
    return enabled && hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void textAt(const string& s, int x, int y, int size, Color c) { DrawText(s.c_str(), x, y, size, c); }

// ---------------- Task 8: mouse planning ----------------
void handleBoardClick() {
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;
    Vector2 m = GetMousePosition();
    // only clicks inside the board count
    if (m.x < OX || m.y < OY || m.x >= OX + boardCols() * tileSize || m.y >= OY + boardRows() * tileSize) return;
    int col = (int)(m.x - OX) / tileSize;   // horizontal -> column
    int row = (int)(m.y - OY) / tileSize;   // vertical -> row
    Cell c = {row, col};

    // clicking a robot selects it. clicking the selected robot's own tile
    // again is a destination (lets the Engineer plan a route back home)
    for (int r = 0; r < 3; r++)
        if (robotPos(r) == c && r != selected) {
            selected = r;
            message = string(robotName[r]) + " selected";
            return;
        }

    if (selected == -1) {
        message = cellName(c) + ": click a robot first";
        return;
    }
    if (mode != PLANNING) {
        message = "Press Reset to edit plans";
        return;
    }
    string why = appendRoute(level, plans, selected, c);
    if (why == "") message = string(robotName[selected]) + " route to " + cellName(c) + " added";
    else message = "Rejected: " + why + " (plan unchanged)";
    resetSim();   // keeps the board at tick 0 with the new plan
}

// ---------------- Task 7: drawing ----------------
void drawBoard() {
    // column letters and row numbers
    for (int c = 0; c < boardCols(); c++)
        textAt(string(1, char('A' + c)), OX + c * tileSize + tileSize / 2 - 6, OY - 26, 20, DARKGRAY);
    for (int r = 0; r < boardRows(); r++)
        textAt(to_string(r + 1), OX - 26, OY + r * tileSize + tileSize / 2 - 10, 20, DARKGRAY);

    int fs = tileSize / 6;
    for (int r = 0; r < boardRows(); r++)
        for (int c = 0; c < boardCols(); c++) {
            Cell x = {r, c};
            Rectangle t = tileRect(x);
            if (isWall(level, x)) {
                DrawRectangleRec(t, Color{55, 60, 70, 255});
                continue;
            }
            DrawRectangleRec(t, Color{232, 234, 238, 255});
            if (x == level.plate) {
                DrawRectangle(t.x + 10, t.y + 10, t.width - 20, t.height - 20, Color{250, 220, 120, 255});
                textAt("PLATE", t.x + 12, t.y + t.height - fs - 12, fs, BROWN);
            }
            if (x == level.switchTile) {
                DrawRectangle(t.x + 10, t.y + 10, t.width - 20, t.height - 20, Color{200, 170, 240, 255});
                textAt("SWITCH", t.x + 12, t.y + t.height - fs - 12, fs, DARKPURPLE);
            }
            if (x == level.exit) {
                DrawRectangle(t.x + 6, t.y + 6, t.width - 12, t.height - 12, Color{170, 230, 170, 255});
                textAt("EXIT", t.x + 10, t.y + 8, fs, DARKGREEN);
            }
            if (x == level.cartParking) textAt("PARK", t.x + 10, t.y + 8, fs, GRAY);
            if (x == level.core && !sim.hasCore) {
                DrawPoly(tileCenter(x), 4, tileSize / 5.0f, 45, ORANGE);
                textAt("CORE", t.x + 10, t.y + 8, fs, Color{190, 100, 0, 255});
            }
            if (x == level.gate) {
                if (sim.gateOpen) {
                    DrawRectangleLinesEx(t, 4, GREEN);
                    textAt("GATE OPEN", t.x + 6, t.y + t.height - fs - 6, fs, DARKGREEN);
                } else {
                    for (int k = 1; k <= 4; k++)
                        DrawRectangle(t.x + k * t.width / 5 - 3, t.y + 4, 6, t.height - 8, BROWN);
                    textAt("GATE SHUT", t.x + 6, t.y + t.height - fs - 6, fs, MAROON);
                }
            }
            DrawRectangleLinesEx(t, 1, Color{190, 195, 200, 255});
        }

    // planned routes (from the editable plans)
    for (int r = 0; r < 3; r++) {
        Vector2 prev = tileCenter(startOf(level, r));
        float off = (r - 1) * 6.0f;
        for (const Command& c : planOf(plans, r)) {
            if (!c) continue;
            Vector2 p = tileCenter(*c);
            DrawLineEx(Vector2{prev.x + off, prev.y + off}, Vector2{p.x + off, p.y + off}, 3, Fade(robotColor[r], 0.6f));
            DrawCircleV(Vector2{p.x + off, p.y + off}, 5, robotColor[r]);
            prev = p;
        }
    }

    // cart
    Rectangle ct = tileRect(sim.cart);
    Color cartCol = sim.cartFrozen ? Color{90, 160, 220, 255} : Color{120, 120, 120, 255};
    DrawRectangle(ct.x + tileSize * 0.15f, ct.y + tileSize * 0.3f, tileSize * 0.7f, tileSize * 0.4f, cartCol);
    textAt(sim.cartFrozen ? "FROZEN" : "MOVING", ct.x + tileSize * 0.18f, ct.y + tileSize * 0.42f, fs, WHITE);

    // blocked destinations
    for (int r = 0; r < 3; r++)
        if (sim.blocked[r] && inside(level, sim.blockedCell[r])) {
            Rectangle b = tileRect(sim.blockedCell[r]);
            DrawRectangleLinesEx(b, 5, RED);
            DrawLineEx(Vector2{b.x + 8, b.y + 8}, Vector2{b.x + b.width - 8, b.y + b.height - 8}, 4, Fade(RED, 0.7f));
            DrawLineEx(Vector2{b.x + b.width - 8, b.y + 8}, Vector2{b.x + 8, b.y + b.height - 8}, 4, Fade(RED, 0.7f));
        }

    // robots
    for (int r = 0; r < 3; r++) {
        Vector2 p = tileCenter(robotPos(r));
        float rad = tileSize * 0.3f;
        if (r == selected) DrawCircleV(p, rad + 7, GOLD);
        DrawCircleV(p, rad, robotColor[r]);
        DrawCircleLines(p.x, p.y, rad, BLACK);
        int tw = MeasureText(robotLetter[r], tileSize / 3);
        textAt(robotLetter[r], p.x - tw / 2, p.y - tileSize / 6, tileSize / 3, WHITE);
        if (r == RUNNER && sim.hasCore) {
            DrawPoly(Vector2{p.x + rad * 0.8f, p.y - rad * 0.8f}, 4, tileSize / 9.0f, 45, ORANGE);
            DrawPolyLines(Vector2{p.x + rad * 0.8f, p.y - rad * 0.8f}, 4, tileSize / 9.0f, 45, BLACK);
        }
    }
}

string modeText() {
    if (mode == PLANNING) return "PLANNING";
    if (mode == RUNNING) return "RUNNING";
    if (mode == PAUSED) return "PAUSED";
    return "ENDED";
}

string nextCommand(int r) {
    if (mode == PLANNING) {
        if (planOf(plans, r).empty()) return "-";
        return commandText(planOf(plans, r)[0]);
    }
    if (sim.q[r].empty()) return "-";
    return commandText(sim.q[r].front());
}

void drawPanel() {
    int x = 720;
    textAt("CORE RELAY", OX, 24, 34, DARKGRAY);
    textAt("Map: " + mapName, OX + 250, 34, 20, GRAY);

    // status line
    string outcome = resultText(sim.result);
    Color oc = sim.result == ReplayResult::Delivered ? DARKGREEN : (sim.result == ReplayResult::Failed ? RED : DARKGRAY);
    textAt("Tick " + to_string(sim.tick) + " / " + to_string(tickLimit), x, 236, 26, BLACK);
    textAt(modeText(), x + 170, 240, 20, DARKBLUE);
    textAt(outcome, x + 300, 240, 20, oc);

    string gate = string("Gate: ") + (sim.gateOpen ? "OPEN" : "CLOSED");
    string cart = string("Cart: ") + (sim.cartFrozen ? "frozen at " : "moving, at ") + cellName(sim.cart);
    string core = string("Core: ") + (sim.hasCore ? "carried by Runner" : "at " + cellName(level.core));
    textAt(gate, x, 276, 18, sim.gateOpen ? DARKGREEN : MAROON);
    textAt(cart, x + 140, 276, 18, DARKGRAY);
    textAt(core, x, 300, 18, DARKGRAY);

    // one command row per robot
    textAt("Plans (next command in brackets)", x, 336, 18, BLACK);
    for (int r = 0; r < 3; r++) {
        int y = 362 + r * 46;
        if (r == selected) DrawRectangle(x - 6, y - 4, 470, 42, Fade(GOLD, 0.35f));
        DrawCircle(x + 8, y + 9, 8, robotColor[r]);
        textAt(string(robotName[r]) + "  [" + nextCommand(r) + "]", x + 24, y, 18, BLACK);
        string pt = planText(plans, r);
        if (pt.size() > 52) pt = pt.substr(0, 49) + "...";
        textAt(pt, x + 24, y + 20, 15, DARKGRAY);
    }

    // blocked explanation
    int y = 506;
    for (int r = 0; r < 3; r++)
        if (sim.blocked[r]) {
            textAt(string(robotName[r]) + ": " + cellName(sim.blockedCell[r]) + " blocked by " + sim.blockedWhy[r], x, y, 18, RED);
            y += 22;
        }

    // recent events
    textAt("Recent events", x, 560, 18, BLACK);
    int n = sim.events.size();
    int from = n - 8 < 0 ? 0 : n - 8;
    for (int i = from; i < n; i++) {
        string e = sim.events[i];
        if (e.size() > 58) e = e.substr(0, 55) + "...";
        Color c = e.find("blocked") != string::npos ? RED : (e.find("WIN") != string::npos ? DARKGREEN : DARKGRAY);
        textAt(e, x, 584 + (i - from) * 22, 15, c);
    }

    textAt(message, OX, H - 34, 20, DARKBLUE);
}

int main() {
    InitWindow(W, H, "Core Relay");
    SetTargetFPS(60);
    loadLevel(trainingLevel(), "training");

    while (!WindowShouldClose()) {
        int x = 720;
        BeginDrawing();
        ClearBackground(RAYWHITE);

        // ---- level controls ----
        if (button(Rectangle{(float)x, 24, 110, 40}, "Fixed map")) {
            loadLevel(trainingLevel(), "training");
            haveReplay = false;
            message = "Fixed training map loaded";
        }
        Rectangle seedBox = {(float)x + 120, 24, 120, 40};
        DrawRectangleRec(seedBox, seedFocus ? Color{255, 250, 220, 255} : WHITE);
        DrawRectangleLinesEx(seedBox, 2, seedFocus ? GOLD : DARKGRAY);
        textAt(seedText, seedBox.x + 8, seedBox.y + 10, 20, BLACK);
        textAt("seed", seedBox.x + 4, seedBox.y + 42, 14, GRAY);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) seedFocus = CheckCollisionPointRec(GetMousePosition(), seedBox);
        if (seedFocus) {
            int ch = GetCharPressed();
            while (ch > 0) {
                if (ch >= '0' && ch <= '9' && seedText.size() < 9) seedText += (char)ch;
                ch = GetCharPressed();
            }
            if (IsKeyPressed(KEY_BACKSPACE) && !seedText.empty()) seedText.pop_back();
        }
        if (button(Rectangle{(float)x + 250, 24, 110, 40}, "Generate") && !seedText.empty()) {
            unsigned seed = stoul(seedText);
            GenResult g = generateLevel(seed);
            if (g.ok) {
                loadLevel(g.level, "seed " + seedText + ", attempt " + to_string(g.attempt));
                replayPlan = g.plans;
                haveReplay = true;
                message = "Seed " + seedText + " accepted on attempt " + to_string(g.attempt);
                echo(message);
            } else {
                haveReplay = false;
                message = "Generation failed after 100 attempts - fixed map still available";
                echo(message);
            }
        }
        if (button(Rectangle{(float)x + 370, 24, 100, 40}, "Replay plan", haveReplay && mode == PLANNING)) {
            plans = replayPlan;
            resetSim();
            message = "Winning replay plan loaded";
        }

        // ---- playback controls (Task 9) ----
        if (button(Rectangle{(float)x, 90, 110, 44}, "Run", mode != ENDED, mode == RUNNING)) {
            if (mode == PLANNING) beginRun();
            mode = RUNNING;
        }
        if (button(Rectangle{(float)x + 120, 90, 110, 44}, "Pause", mode == RUNNING, mode == PAUSED)) mode = PAUSED;
        if (button(Rectangle{(float)x + 240, 90, 110, 44}, "Step", mode == PLANNING || mode == PAUSED)) {
            if (mode == PLANNING) beginRun();
            mode = PAUSED;
            doTick();
        }
        if (button(Rectangle{(float)x + 360, 90, 110, 44}, "Reset")) {
            mode = PLANNING;
            resetSim();
            message = "Reset: tick 0, plans kept";
            echo("---- reset ----");
        }

        // ---- plan editing ----
        bool canEdit = mode == PLANNING && selected != -1;
        if (button(Rectangle{(float)x, 150, 110, 40}, "Wait", canEdit)) {
            appendWait(plans, selected);
            message = string(robotName[selected]) + " wait added";
            resetSim();
        }
        if (button(Rectangle{(float)x + 120, 150, 110, 40}, "Clear plan", canEdit)) {
            planOf(plans, selected).clear();
            message = string(robotName[selected]) + " plan cleared";
            resetSim();
        }

        handleBoardClick();

        // ---- timed playback: one tick per 0.5 s of running time ----
        if (mode == RUNNING) {
            timer += GetFrameTime();
            while (timer >= 0.5f && mode == RUNNING) {
                timer -= 0.5f;
                doTick();
            }
        }

        drawBoard();
        drawPanel();
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
