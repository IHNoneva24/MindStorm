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

char loggedInUser[32] = "";

static char usernameInput[32] = "";
static char passwordInput[32] = "";
static bool focusUsername = true;
static char errorMsg[64] = "";
static bool showError = false;

static Texture2D loginBrain;
static Texture2D loginLamp;
static Texture2D loginClassroom;
static bool loginTexturesLoaded = false;

static unsigned int FNV1a(const char* str) {
    unsigned int hash = 2166136261u;
    while (*str) {
        hash ^= (unsigned char)(*str++);
        hash *= 16777619u;
    }
    return hash;
}

static bool CheckCredentials(const char* username, const char* password) {
    FILE* f = fopen("users.txt", "r");
    if (!f) return false;

    unsigned int inputHash = FNV1a(password);
    char line[128];

    while (fgets(line, sizeof(line), f)) {
        char storedUser[32] = "";
        unsigned int storedHash = 0;
        if (sscanf(line, "%31[^,],%u", storedUser, &storedHash) == 2) {
            if (strcmp(storedUser, username) == 0 && storedHash == inputHash) {
                fclose(f);
                return true;
            }
        }
    }
    fclose(f);
    return false;
}

static const Color CLR_BG_LEFT = { 144, 210, 144, 255 };
static const Color CLR_BTN = { 34,  95,  42, 245 };
static const Color CLR_BTN_HOV = { 56, 140,  66, 255 };
static const Color CLR_BTN_RED = { 110,  38,  38, 220 };
static const Color CLR_BTN_REDH = { 160,  55,  55, 245 };
static const Color CLR_INPUT = { 20,  50,  24, 210 };
static const Color CLR_INPUT_FOC = { 68, 170,  80, 255 };
static const Color CLR_INPUT_UNF = { 55,  90,  58, 180 };
static const Color CLR_TITLE_SH = { 0,   0,   0, 180 };
static const Color CLR_WHITE = { 255, 255, 255, 255 };
static const Color CLR_LABEL = { 180, 230, 185, 255 };
static const Color CLR_ERR = { 230,  70,  70, 255 };
static const Color CLR_PANEL_B = { 38,  88,  46, 255 };

static void DrawPixelText(const char* text, int x, int y, int fs, Color col) {
    DrawText(text, x + 3, y + 3, fs, CLR_TITLE_SH);
    DrawText(text, x, y, fs, col);
}

static void DrawInputBox(Rectangle rect, const char* label, char* buffer,
    int maxLen, bool focused, bool isPassword)
{
    if (focused) {
        DrawRectangleRounded({ rect.x - 3, rect.y - 3, rect.width + 6, rect.height + 6 },
            0.22f, 8, { 68, 200, 80, 60 });
    }

    Color border = focused ? CLR_INPUT_FOC : CLR_INPUT_UNF;
    Rectangle borderRect = { rect.x - 2, rect.y - 2, rect.width + 4, rect.height + 4 };
    DrawRectangleRounded(borderRect, 0.2f, 8, border);
    DrawRectangleRounded(rect, 0.2f, 8, CLR_INPUT);

    int labelFs = 19;
    DrawText(label, (int)rect.x + 4, (int)rect.y - labelFs - 6, labelFs, CLR_LABEL);

    char display[33] = "";
    int  len = (int)strlen(buffer);
    if (isPassword) {
        for (int i = 0; i < len && i < 32; i++) display[i] = '*';
        display[len] = '\0';
    }
    else {
        strncpy(display, buffer, 32);
        display[32] = '\0';
    }

    int fs = 24;
    DrawText(display,
        (int)rect.x + 14,
        (int)(rect.y + rect.height / 2 - fs / 2),
        fs, CLR_WHITE);

    if (focused && (int)(GetTime() * 2) % 2 == 0) {
        int curX = (int)rect.x + 14 + MeasureText(display, fs);
        DrawRectangle(curX, (int)(rect.y + rect.height / 2 - fs / 2), 2, fs, CLR_WHITE);
    }

    if (focused) {
        int ch = GetCharPressed();
        while (ch != 0) {
            if (ch >= 32 && ch <= 126 && len < maxLen - 1) {
                buffer[len++] = (char)ch;
                buffer[len] = '\0';
            }
            ch = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) && len > 0)
            buffer[--len] = '\0';
    }
}

static bool DrawLoginButton(Rectangle rect, const char* text, Vector2 mouse,
    Color normal, Color hov)
{
    bool isHover = CheckCollisionPointRec(mouse, rect);
    bool isDown = isHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);

    DrawRectangleRounded({ rect.x + 3, rect.y + 4, rect.width, rect.height },
        0.22f, 10, { 0, 0, 0, 120 });
    DrawRectangleRounded(rect, 0.22f, 10, isHover ? hov : normal);
    DrawRectangleRounded({ rect.x + 4, rect.y + 3, rect.width - 8, rect.height / 3.5f },
        0.3f, 6, { 255, 255, 255, 20 });

    int fs = 24;
    int tw = MeasureText(text, fs);
    DrawPixelText(text,
        (int)(rect.x + rect.width / 2 - tw / 2) + (isDown ? 1 : 0),
        (int)(rect.y + rect.height / 2 - fs / 2) + (isDown ? 1 : 0),
        fs, CLR_WHITE);

    return isHover && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);
}

void DrawLogin(Screen& currentScreen) {
    if (!loginTexturesLoaded) {
        loginBrain = LoadTexture("assets/brainy.png");
        loginLamp = LoadTexture("assets/bulb.png");
        loginClassroom = LoadTexture("assets/main-menu-background.png");
        loginTexturesLoaded = true;
    }

    Vector2 mouse = GetMousePosition();
    float rightCenterX = screenW * 0.75f;

    DrawRectangle(0, 0, screenW / 2, screenH, CLR_BG_LEFT);

    Rectangle classroomSrc = { 0, 0, (float)loginClassroom.width, (float)loginClassroom.height };
    Rectangle classroomDst = { (float)(screenW / 2), 0, (float)(screenW / 2), (float)screenH };
    DrawTexturePro(loginClassroom, classroomSrc, classroomDst, Vector2{ 0, 0 }, 0.0f, WHITE);
    DrawRectangle(screenW / 2, 0, screenW / 2, screenH, { 0, 0, 0, 100 });

    float brainH = screenH * 0.55f;
    float brainW = brainH * ((float)loginBrain.width / loginBrain.height);
    float brainX = (screenW / 2.0f - brainW) / 2.0f;
    float brainY = screenH - brainH;

    Rectangle brainSrc = { 0, 0, (float)loginBrain.width, (float)loginBrain.height };
    Rectangle brainDst = { brainX, brainY, brainW, brainH };
    DrawTexturePro(loginBrain, brainSrc, brainDst, Vector2{ 0, 0 }, 0.0f, WHITE);

    float lampH = brainH * 0.65f;
    float lampW = lampH * ((float)loginLamp.width / loginLamp.height);
    float lampX = brainX + brainW * 0.5f - lampW * 0.5f;
    float lampY = brainY - lampH * 0.85f;

    float pulse = (sinf(GetTime() * 3.0f) + 1.0f) / 2.0f;
    unsigned char brightness = (unsigned char)(180 + pulse * 75);

    Rectangle lampSrc = { 0, 0, (float)loginLamp.width, (float)loginLamp.height };
    Rectangle lampDst = { lampX, lampY, lampW, lampH };
    DrawTexturePro(loginLamp, lampSrc, lampDst, Vector2{ 0, 0 }, 0.0f,
        Color{ brightness, brightness, brightness, 255 });

    const char* title = "LOG IN";
    int titleFs = 48;
    int titleW = MeasureText(title, titleFs);
    DrawPixelText(title,
        (int)(rightCenterX - titleW / 2),
        (int)(screenH * 0.08f),
        titleFs, CLR_WHITE);

    DrawRectangle((int)(screenW * 0.55f),
        (int)(screenH * 0.08f + titleFs + 10),
        (int)(screenW * 0.38f), 3, CLR_PANEL_B);

    float bw = screenW * 0.32f;
    float bh = 52.0f;
    float bx = rightCenterX - bw / 2.0f;

    Rectangle userRect = { bx, screenH * 0.28f, bw, bh };
    Rectangle passRect = { bx, userRect.y + bh + 62, bw, bh };

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        if (CheckCollisionPointRec(mouse, userRect))      focusUsername = true;
        else if (CheckCollisionPointRec(mouse, passRect)) focusUsername = false;
    }
    if (IsKeyPressed(KEY_TAB)) focusUsername = !focusUsername;

    DrawInputBox(userRect, "USERNAME", usernameInput, 32, focusUsername, false);
    DrawInputBox(passRect, "PASSWORD", passwordInput, 32, !focusUsername, true);

    float btnW = bw * 0.6f;
    float btnH = 52.0f;
    Rectangle loginBtn = { rightCenterX - btnW / 2.0f, passRect.y + bh + 42, btnW, btnH };

    if (DrawLoginButton(loginBtn, "LOG IN", mouse, CLR_BTN, CLR_BTN_HOV)) {
        if (strlen(usernameInput) == 0 || strlen(passwordInput) == 0) {
            strcpy(errorMsg, "Please fill in all fields.");
            showError = true;
        }
        else if (CheckCredentials(usernameInput, passwordInput)) {
            strcpy(loggedInUser, usernameInput);
            usernameInput[0] = '\0';
            passwordInput[0] = '\0';
            showError = false;
            currentScreen = STARTGAME;
        }
        else {
            strcpy(errorMsg, "Invalid username or password.");
            showError = true;
        }
    }

    if (IsKeyPressed(KEY_ENTER) && !focusUsername) {
        if (strlen(usernameInput) == 0 || strlen(passwordInput) == 0) {
            strcpy(errorMsg, "Please fill in all fields.");
            showError = true;
        }
        else if (CheckCredentials(usernameInput, passwordInput)) {
            strcpy(loggedInUser, usernameInput);
            usernameInput[0] = '\0';
            passwordInput[0] = '\0';
            showError = false;
            currentScreen = STARTGAME;
        }
        else {
            strcpy(errorMsg, "Invalid username or password.");
            showError = true;
        }
    }
    else if (IsKeyPressed(KEY_ENTER) && focusUsername) {
        focusUsername = false;
    }

    if (showError) {
        int efw = MeasureText(errorMsg, 18);
        DrawText(errorMsg,
            (int)(rightCenterX - efw / 2),
            (int)(loginBtn.y + btnH + 12),
            18, CLR_ERR);
    }

    float backW = bw * 0.45f;
    Rectangle backBtn = { rightCenterX - backW / 2.0f,
                          loginBtn.y + btnH + (showError ? 50 : 38), backW, 44 };

    if (DrawLoginButton(backBtn, "BACK", mouse, CLR_BTN_RED, CLR_BTN_REDH)) {
        usernameInput[0] = '\0';
        passwordInput[0] = '\0';
        showError = false;
        currentScreen = MAINMENU;
    }
}

void DrawClassroom(Screen& currentScreen) { (void)currentScreen; }