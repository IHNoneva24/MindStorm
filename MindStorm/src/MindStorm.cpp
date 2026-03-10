#include "raylib.h"
#include "enum.h"
#include "screen.h"

int main() {
    InitWindow(800, 600, "MindStorm");

    InitScreens(800, 600);

    Screen currentScreen = MAINMENU;

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(BLACK);

        updateScreen(currentScreen);

        EndDrawing();
    }

    CloseWindow();
}
