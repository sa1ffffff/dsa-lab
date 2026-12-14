// Raylib warm-up: 5x5 practice grid, tile selection, Step / Run / Pause.

#include "raylib.h"

#include <cstdio>

const int ROWS = 5, COLS = 5;
const int TILE = 80;
const int OX = 60, OY = 110;   // board origin

bool clicked(Rectangle r) {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), r);
}

void button(Rectangle r, const char* text, bool on) {
    DrawRectangleRec(r, on ? SKYBLUE : LIGHTGRAY);
    DrawRectangleLinesEx(r, 2, DARKGRAY);
    DrawText(text, r.x + 14, r.y + 12, 20, BLACK);
}

int main() {
    InitWindow(760, 560, "Core Relay - raylib warm-up");
    SetTargetFPS(60);

    int tick = 0;
    int selRow = -1, selCol = -1;
    bool running = false;
    float timer = 0;

    Rectangle stepBtn = {520, 110, 160, 46};
    Rectangle runBtn = {520, 170, 160, 46};
    Rectangle pauseBtn = {520, 230, 160, 46};

    while (!WindowShouldClose()) {
        // ----- input -----
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 m = GetMousePosition();
            // only inside the board: subtract origin, divide by tile, round down
            if (m.x >= OX && m.x < OX + COLS * TILE && m.y >= OY && m.y < OY + ROWS * TILE) {
                selCol = (int)(m.x - OX) / TILE;
                selRow = (int)(m.y - OY) / TILE;
                printf("click (%.0f,%.0f) -> row %d col %d\n", m.x, m.y, selRow, selCol);
            } else {
                printf("click (%.0f,%.0f) outside board, selection stays row %d col %d\n", m.x, m.y, selRow, selCol);
            }
            fflush(stdout);
        }
        if (clicked(stepBtn) && !running) {
            tick++;
            printf("Step -> tick %d\n", tick);
            fflush(stdout);
        }
        if (clicked(runBtn) && !running) {
            running = true;
            printf("Run at tick %d\n", tick);
            fflush(stdout);
        }
        if (clicked(pauseBtn) && running) {
            running = false;
            printf("Pause at tick %d\n", tick);
            fflush(stdout);
        }

        // ----- update -----
        if (running) {
            timer += GetFrameTime();
            while (timer >= 0.5f) {
                tick++;
                timer -= 0.5f;
            }
        }

        // ----- draw -----
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText(TextFormat("Tick %d", tick), OX, 40, 36, DARKGRAY);
        DrawText(running ? "RUNNING" : "PAUSED", OX + 200, 50, 24, running ? DARKGREEN : MAROON);
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++) {
                Color col = ((r + c) % 2 == 0) ? Color{225, 230, 235, 255} : Color{205, 212, 220, 255};
                if (r == selRow && c == selCol) col = GOLD;
                DrawRectangle(OX + c * TILE, OY + r * TILE, TILE - 2, TILE - 2, col);
            }
        if (selRow != -1)
            DrawText(TextFormat("Selected: row %d, col %d", selRow, selCol), OX, OY + ROWS * TILE + 16, 22, DARKGRAY);
        button(stepBtn, "Step", false);
        button(runBtn, "Run", running);
        button(pauseBtn, "Pause", !running);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
