#include "screens.h"
#include "raylib.h"
#include "enum.h"

extern int screenW;
extern int screenH;

static Texture2D lamp;
static Texture2D brain;
static Texture2D classroom;
static Font pixelFont;
static bool texturesLoaded = false;

static void DrawButton(Rectangle rect, const char* text, Vector2 mouse) {
    bool hover = CheckCollisionPointRec(mouse, rect);

    Color normalColor = Color{ 30, 110, 60, 230 };
    Color hoverColor = Color{ 50, 160, 80, 245 };
    Color bg = hover ? hoverColor : normalColor;

    Rectangle shadowRect = rect;
    shadowRect.x += 3;
    shadowRect.y += 3;
    DrawRectangleRounded(shadowRect, 0.25f, 10, Color{ 0, 0, 0, 120 });

    DrawRectangleRounded(rect, 0.25f, 10, bg);

    int fontSize = 26;
    int tw = MeasureText(text, fontSize);
    int tx = (int)(rect.x + rect.width / 2 - tw / 2);
    int ty = (int)(rect.y + rect.height / 2 - fontSize / 2);

    DrawText(text, tx + 2, ty + 2, fontSize, Color{ 0, 0, 0, 140 });
    DrawText(text, tx, ty, fontSize, RAYWHITE);
}

void DrawMainMenu(Screen& currentScreen) {
    if (!texturesLoaded) {
        brain = LoadTexture("assets/brainy.png");
        classroom = LoadTexture("assets/main-menu-background.png");
        pixelFont = LoadFont("assets/pixel-font.ttf");
        lamp = LoadTexture("assets/bulb.png");
        texturesLoaded = true;
    }

    Vector2 mouse = GetMousePosition();

    DrawRectangle(0, 0, screenW, screenH, BLACK);
    DrawRectangle(0, 0, screenW / 2, screenH, Color{ 144, 210, 144, 255 });

    Rectangle classroomSrc = { 0, 0, (float)classroom.width, (float)classroom.height };
    Rectangle classroomDst = { (float)(screenW / 2), 0, (float)(screenW / 2), (float)screenH };
    DrawTexturePro(classroom, classroomSrc, classroomDst, Vector2{ 0, 0 }, 0.0f, WHITE);

    float brainH = screenH * 0.55f;
    float brainW = brainH * ((float)brain.width / brain.height);
    float brainX = (screenW / 2.0f - brainW) / 2.0f;
    float brainY = screenH - brainH;

    Rectangle brainSrc = { 0, 0, (float)brain.width, (float)brain.height };
    Rectangle brainDst = { brainX, brainY, brainW, brainH };
    DrawTexturePro(brain, brainSrc, brainDst, Vector2{ 0, 0 }, 0.0f, WHITE);

    float lampH = brainH * 0.65f;
    float lampW = lampH * ((float)lamp.width / lamp.height);
    float lampX = (screenW / 2.0f - lampW) / 2.0f;
    float lampY = brainY - lampH * 0.85f;

    Rectangle lampSrc = { 0, 0, (float)lamp.width, (float)lamp.height };
    Rectangle lampDst = { lampX, lampY, lampW, lampH };
    DrawTexturePro(lamp, lampSrc, lampDst, Vector2{ 0, 0 }, 0.0f, WHITE);

    const char* title = "MIND STORM";
    float titleSize = (float)(screenH * 0.11f);
    float spacing = -2.0f;
    Vector2 size = MeasureTextEx(pixelFont, title, titleSize, spacing);
    Vector2 pos = { screenW / 2.0f - size.x / 2.0f, screenH * 0.04f };

    DrawTextEx(pixelFont, title, Vector2{ pos.x - 2, pos.y }, titleSize, spacing, Color{ 80, 255, 180, 100 });
    DrawTextEx(pixelFont, title, Vector2{ pos.x + 2, pos.y }, titleSize, spacing, Color{ 80, 255, 180, 100 });
    DrawTextEx(pixelFont, title, Vector2{ pos.x,     pos.y - 2 }, titleSize, spacing, Color{ 80, 255, 180, 100 });
    DrawTextEx(pixelFont, title, Vector2{ pos.x,     pos.y + 2 }, titleSize, spacing, Color{ 80, 255, 180, 100 });
    DrawTextEx(pixelFont, title, Vector2{ pos.x + 3, pos.y + 3 }, titleSize, spacing, Color{ 0, 0, 0, 150 });
    DrawTextEx(pixelFont, title, pos, titleSize, spacing, WHITE);

    float buttonWidth = screenW * 0.35f;
    float buttonHeight = screenH * 0.09f;
    float centerRightX = screenW * 0.75f - buttonWidth / 2.0f;

    Rectangle loginBtn = { centerRightX, screenH * 0.38f, buttonWidth, buttonHeight };
    Rectangle signupBtn = { centerRightX, screenH * 0.38f + buttonHeight + 20.0f, buttonWidth, buttonHeight };
    Rectangle exitBtn = { screenW - buttonWidth * 0.6f - 10.0f, screenH - buttonHeight - 10.0f, buttonWidth * 0.6f, buttonHeight };

    DrawButton(loginBtn, "LOG IN", mouse);
    DrawButton(signupBtn, "SIGN UP", mouse);
    DrawButton(exitBtn, "EXIT", mouse);

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        if (CheckCollisionPointRec(mouse, loginBtn))  currentScreen = LOGIN;
        if (CheckCollisionPointRec(mouse, signupBtn)) currentScreen = REGISTER;
        if (CheckCollisionPointRec(mouse, exitBtn))   CloseWindow();
    }
}

void DrawGame(Screen& currentScreen) { (void)currentScreen; }
void DrawLogin(Screen& currentScreen) { (void)currentScreen; }
void DrawRegister(Screen& currentScreen) { (void)currentScreen; }
void DrawClassroom(Screen& currentScreen) { (void)currentScreen; }