#include "raylib.h"
#include "enum.h"
#include "screen.h"

int main() {
    InitWindow(800, 600, "MindStorm");

    InitScreens(800, 600);

    Screen currentScreen = MAINMENU;
    Image icon = LoadImage("assets/icon.png");
    SetWindowIcon(icon);
    SetExitKey(0);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(BLACK);

        updateScreen(currentScreen);
        EndDrawing();
    }

    UnloadImage(icon);
    CloseWindow();
}
