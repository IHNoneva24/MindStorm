#include "raylib.h"

int main() {
    InitWindow(800, 600, "MindStorm");

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("Hello", 10, 10, 10, BLACK);
        EndDrawing();
    }

    CloseWindow();
}