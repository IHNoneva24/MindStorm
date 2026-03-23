#define _CRT_SECURE_NO_WARNINGS
#include "enum.h"
#include <math.h>
#include "screens.h"
#include "screen.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>

extern int screenW;
extern int screenH;
extern char loggedInUser[32];

static Texture2D sgBrain;
static Texture2D sgClassroom;
static bool sgTexturesLoaded = false;

static const Color SG_BG_LEFT = { 144, 210, 144, 255 };
static const Color SG_TITLE_SH = { 0,   0,   0, 180 };
static const Color SG_WHITE = { 255, 255, 255, 255 };
static const Color SG_BTN = { 34,  95,  42, 245 };
static const Color SG_BTN_HOV = { 56, 140,  66, 255 };
static const Color SG_BTN_RED = { 110,  38,  38, 220 };
static const Color SG_BTN_REDH = { 160,  55,  55, 245 };
static const Color SG_PANEL_B = { 38,  88,  46, 255 };
static const Color SG_BUBBLE = { 250, 250, 250, 245 };
static const Color SG_BUBBLE_O = { 80, 140,  90, 255 };
static const Color SG_TEXT = { 30,  30,  30, 255 };

static void SgDrawPixelText(const char* text, int x, int y, int fs, Color col) {
    DrawText(text, x + 3, y + 3, fs, SG_TITLE_SH);
    DrawText(text, x, y, fs, col);
}

static bool SgDrawButton(Rectangle rect, const char* text, Vector2 mouse,
    Color normal, Color hov)
{
    bool isHover = CheckCollisionPointRec(mouse, rect);
    bool isDown = isHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);

    DrawRectangleRounded({ rect.x + 3, rect.y + 4, rect.width, rect.height },
        0.22f, 10, { 0, 0, 0, 120 });
    DrawRectangleRounded(rect, 0.22f, 10, isHover ? hov : normal);
    DrawRectangleRounded({ rect.x + 4, rect.y + 3, rect.width - 8, rect.height / 3.5f },
        0.3f, 6, { 255, 255, 255, 20 });

    int fs = 22;
    int tw = MeasureText(text, fs);
    SgDrawPixelText(text,
        static_cast<int>(rect.x + rect.width / 2 - tw / 2) + (isDown ? 1 : 0),
        static_cast<int>(rect.y + rect.height / 2 - fs / 2) + (isDown ? 1 : 0),
        fs, SG_WHITE);

    return isHover && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);
}

static void DrawThinkingBubble(float brainY, const char* line1, const char* line2) {
    float leftCenterX = screenW * 0.25f;

    int fs = 20;
    int padding = 16;
    int line1W = MeasureText(line1, fs);
    int line2W = MeasureText(line2, fs);
    int textW = (line1W > line2W ? line1W : line2W);
    float bubW = textW + padding * 2;
    float bubH = fs * 2 + padding * 2 + 8;
    float bubX = leftCenterX - bubW / 2.0f;
    float bubY = brainY - bubH - 70.0f;

    DrawRectangleRounded({ bubX + 4, bubY + 4, bubW, bubH }, 0.35f, 10, { 0, 0, 0, 60 });
    DrawRectangleRounded({ bubX, bubY, bubW, bubH }, 0.35f, 10, SG_BUBBLE);
    DrawRectangleRoundedLines({ bubX, bubY, bubW, bubH }, 0.35f, 10, SG_BUBBLE_O);

    DrawCircle(static_cast<int>(leftCenterX), static_cast<int>(bubY + bubH + 8), 7.0f, SG_BUBBLE);
    DrawCircleLines(static_cast<int>(leftCenterX), static_cast<int>(bubY + bubH + 8), 7.0f, SG_BUBBLE_O);
    DrawCircle(static_cast<int>(leftCenterX - 8), static_cast<int>(bubY + bubH + 20), 5.0f, SG_BUBBLE);
    DrawCircleLines(static_cast<int>(leftCenterX - 8), static_cast<int>(bubY + bubH + 20), 5.0f, SG_BUBBLE_O);
    DrawCircle(static_cast<int>(leftCenterX - 14), static_cast<int>(bubY + bubH + 30), 3.0f, SG_BUBBLE);
    DrawCircleLines(static_cast<int>(leftCenterX - 14), static_cast<int>(bubY + bubH + 30), 3.0f, SG_BUBBLE_O);

    DrawText(line1, static_cast<int>(leftCenterX - line1W / 2.0f), static_cast<int>(bubY + padding), fs, SG_TEXT);
    DrawText(line2, static_cast<int>(leftCenterX - line2W / 2.0f), static_cast<int>(bubY + padding + fs + 8), fs, SG_TEXT);
}

void DrawStartGame(Screen& currentScreen) {
    if (!sgTexturesLoaded) {
        sgBrain = LoadTexture("assets/brainy.png");
        sgClassroom = LoadTexture("assets/main-menu-background.png");
        sgTexturesLoaded = true;
    }

    Vector2 mouse = GetMousePosition();
    float rightCenterX = screenW * 0.75f;

    DrawRectangle(0, 0, screenW / 2, screenH, SG_BG_LEFT);

    Rectangle classroomSrc = { 0, 0, static_cast<float>(sgClassroom.width), static_cast<float>(sgClassroom.height) };
    Rectangle classroomDst = { static_cast<float>(screenW / 2), 0, static_cast<float>(screenW / 2), static_cast<float>(screenH) };
    DrawTexturePro(sgClassroom, classroomSrc, classroomDst, Vector2{ 0, 0 }, 0.0f, WHITE);
    DrawRectangle(screenW / 2, 0, screenW / 2, screenH, { 0, 0, 0, 60 });

    float brainH = screenH * 0.55f;
    float brainW = brainH * (static_cast<float>(sgBrain.width) / sgBrain.height);
    float brainX = (screenW / 2.0f - brainW) / 2.0f;
    float brainY = screenH - brainH;

    char line1[48] = "";
    snprintf(line1, sizeof(line1), "Hello %s,", loggedInUser);
    const char* line2 = "Welcome to MindStorm!";
    DrawThinkingBubble(brainY, line1, line2);

    Rectangle brainSrc = { 0, 0, static_cast<float>(sgBrain.width), static_cast<float>(sgBrain.height) };
    Rectangle brainDst = { brainX, brainY, brainW, brainH };
    DrawTexturePro(sgBrain, brainSrc, brainDst, Vector2{ 0, 0 }, 0.0f, WHITE);

    const char* title = "MIND STORM";
    int titleFs = 48;
    int titleW = MeasureText(title, titleFs);
    SgDrawPixelText(title,
        static_cast<int>(rightCenterX - titleW / 2),
        static_cast<int>(screenH * 0.08f),
        titleFs, SG_WHITE);

    DrawRectangle(static_cast<int>(screenW * 0.55f),
        static_cast<int>(screenH * 0.08f + titleFs + 8),
        static_cast<int>(screenW * 0.38f), 3, SG_PANEL_B);

    float btnW = screenW * 0.28f;
    float btnH = 52.0f;
    float btnX = rightCenterX - btnW / 2.0f;
    float gap = 16.0f;
    float totalH = 4 * btnH + 3 * gap;
    float startY = screenH - totalH - 30.0f;

    Rectangle startBtn = { btnX, startY,                    btnW, btnH };
    Rectangle howBtn = { btnX, startY + (btnH + gap),     btnW, btnH };
    Rectangle logoutBtn = { btnX, startY + 2 * (btnH + gap), btnW, btnH };
    Rectangle exitBtn = { btnX, startY + 3 * (btnH + gap), btnW, btnH };

    if (SgDrawButton(startBtn, "START", mouse, SG_BTN, SG_BTN_HOV))  currentScreen = GAME;
    if (SgDrawButton(howBtn, "HOW TO PLAY", mouse, SG_BTN, SG_BTN_HOV)) currentScreen = RULES;
    if (SgDrawButton(logoutBtn, "LOG OUT", mouse, SG_BTN, SG_BTN_HOV))  currentScreen = MAINMENU;
    if (SgDrawButton(exitBtn, "EXIT", mouse, SG_BTN_RED, SG_BTN_REDH)) CloseWindow();
}