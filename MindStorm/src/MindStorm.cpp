#include "raylib.h"
#include "enum.h"
#include "updateScreen.h"

int main() {
    InitWindow(800, 600, "MindStorm");

    Screen currentScreen = MAINMENU;

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);

        updateScreen(currentScreen);

        EndDrawing();
    }

    CloseWindow();
}