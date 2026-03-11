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

static char regUsername[32] = "";
static char regPassword[32] = "";
static char regConfirm[32] = "";
static int  regFocus = 0;  // 0=username, 1=password, 2=confirm
static char regErrorMsg[64] = "";
static bool regShowError = false;
static char regSuccessMsg[64] = "";
static bool regShowSuccess = false;

static Texture2D regBrain;
static Texture2D regLamp;
static bool regTexturesLoaded = false;

// ── FNV-1a hash ───────────────────────────────────────────────────────────────
static unsigned int RegFNV1a(const char* str) {
    unsigned int hash = 2166136261u;
    while (*str) {
        hash ^= (unsigned char)(*str++);
        hash *= 16777619u;
    }
    return hash;
}

// ── Save user to file ─────────────────────────────────────────────────────────
static bool UserExists(const char* username) {
    FILE* f = fopen("users.txt", "r");
    if (!f) return false;
    char line[128];
    while (fgets(line, sizeof(line), f)) {
        char storedUser[32] = "";
        unsigned int storedHash = 0;
        if (sscanf(line, "%31[^,],%u", storedUser, &storedHash) == 2) {
            if (strcmp(storedUser, username) == 0) {
                fclose(f);
                return true;
            }
        }
    }
    fclose(f);
    return false;
}

static bool SaveUser(const char* username, const char* password) {
    FILE* f = fopen("users.txt", "a");
    if (!f) return false;
    fprintf(f, "%s,%u\n", username, RegFNV1a(password));
    fclose(f);
    return true;
}

// ── Colour palette ────────────────────────────────────────────────────────────
static const Color REG_BG_LEFT = { 144, 210, 144, 255 };
static const Color REG_BTN = { 34,  95,  42, 245 };
static const Color REG_BTN_HOV = { 56, 140,  66, 255 };
static const Color REG_BTN_RED = { 110,  38,  38, 220 };
static const Color REG_BTN_REDH = { 160,  55,  55, 245 };
static const Color REG_INPUT = { 20,  50,  24, 210 };
static const Color REG_INPUT_FOC = { 68, 170,  80, 255 };
static const Color REG_INPUT_UNF = { 55,  90,  58, 180 };
static const Color REG_TITLE_SH = { 0,   0,   0, 180 };
static const Color REG_WHITE = { 255, 255, 255, 255 };
static const Color REG_LABEL = { 180, 230, 185, 255 };
static const Color REG_ERR = { 230,  70,  70, 255 };
static const Color REG_SUCCESS = { 80, 220, 100, 255 };
static const Color REG_PANEL_B = { 38,  88,  46, 255 };
static const Color REG_HINT = { 160, 200, 165, 200 };

// ── Pixel text ────────────────────────────────────────────────────────────────
static void RegDrawPixelText(const char* text, int x, int y, int fs, Color col) {
    DrawText(text, x + 3, y + 3, fs, REG_TITLE_SH);
    DrawText(text, x, y, fs, col);
}

// ── Input box ─────────────────────────────────────────────────────────────────
static void RegDrawInputBox(Rectangle rect, const char* label, char* buffer,
    int maxLen, bool focused, bool isPassword)
{
    if (focused) {
        DrawRectangleRounded({ rect.x - 3, rect.y - 3, rect.width + 6, rect.height + 6 },
            0.22f, 8, { 68, 200, 80, 60 });
    }

    Color border = focused ? REG_INPUT_FOC : REG_INPUT_UNF;
    Rectangle borderRect = { rect.x - 2, rect.y - 2, rect.width + 4, rect.height + 4 };
    DrawRectangleRounded(borderRect, 0.2f, 8, border);
    DrawRectangleRounded(rect, 0.2f, 8, REG_INPUT);

    int labelFs = 17;
    DrawText(label, (int)rect.x + 4, (int)rect.y - labelFs - 5, labelFs, REG_LABEL);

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

    int fs = 22;
    DrawText(display,
        (int)rect.x + 14,
        (int)(rect.y + rect.height / 2 - fs / 2),
        fs, REG_WHITE);

    if (focused && (int)(GetTime() * 2) % 2 == 0) {
        int curX = (int)rect.x + 14 + MeasureText(display, fs);
        DrawRectangle(curX, (int)(rect.y + rect.height / 2 - fs / 2), 2, fs, REG_WHITE);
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

// ── Button ────────────────────────────────────────────────────────────────────
static bool RegDrawButton(Rectangle rect, const char* text, Vector2 mouse,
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
    RegDrawPixelText(text,
        (int)(rect.x + rect.width / 2 - tw / 2) + (isDown ? 1 : 0),
        (int)(rect.y + rect.height / 2 - fs / 2) + (isDown ? 1 : 0),
        fs, REG_WHITE);

    return isHover && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);
}

// ── Password strength bar ─────────────────────────────────────────────────────
static void DrawStrengthBar(float x, float y, float w, int passLen) {
    int   segments = 4;
    float segW = (w - (segments - 1) * 4) / segments;
    Color colors[4] = {
        { 220,  60,  60, 255 },   // red
        { 220, 160,  40, 255 },   // orange
        { 180, 220,  40, 255 },   // yellow-green
        {  60, 200,  80, 255 },   // green
    };
    // fill based on length: <4 = 1 bar, <6 = 2, <8 = 3, >=8 = 4
    int filled = 0;
    if (passLen >= 4) filled = 1;
    if (passLen >= 6) filled = 2;
    if (passLen >= 8) filled = 3;
    if (passLen >= 12) filled = 4;

    DrawText("STRENGTH", (int)x, (int)y - 18, 14, REG_HINT);

    for (int i = 0; i < segments; i++) {
        float sx = x + i * (segW + 4);
        Color col = (i < filled) ? colors[i] : Color{ 40, 60, 40, 180 };
        DrawRectangleRounded({ sx, y, segW, 8 }, 0.5f, 4, col);
    }
}

// ── Register screen ───────────────────────────────────────────────────────────
void DrawRegister(Screen& currentScreen) {
    if (!regTexturesLoaded) {
        regBrain = LoadTexture("assets/brainy.png");
        regLamp = LoadTexture("assets/bulb.png");
        regTexturesLoaded = true;
    }

    Vector2 mouse = GetMousePosition();
    float rightCenterX = screenW * 0.75f;

    // ── 1. Left half background ──
    DrawRectangle(0, 0, screenW / 2, screenH, REG_BG_LEFT);

    // ── 2. Right half background ──
    DrawRectangle(screenW / 2, 0, screenW / 2, screenH, { 18, 35, 18, 255 });
    DrawRectangleGradientV(screenW / 2, 0, screenW / 2, screenH,
        { 30, 65, 35, 200 }, { 10, 25, 12, 220 });
    for (int y = 0; y < screenH; y += 4)
        DrawRectangle(screenW / 2, y, screenW / 2, 1, { 0, 0, 0, 18 });

    // ── 3. Brain ──
    float brainH = screenH * 0.55f;
    float brainW = brainH * ((float)regBrain.width / regBrain.height);
    float brainX = (screenW / 2.0f - brainW) / 2.0f;
    float brainY = screenH - brainH;

    Rectangle brainSrc = { 0, 0, (float)regBrain.width, (float)regBrain.height };
    Rectangle brainDst = { brainX, brainY, brainW, brainH };
    DrawTexturePro(regBrain, brainSrc, brainDst, Vector2{ 0, 0 }, 0.0f, WHITE);

    // ── 4. Lamp ──
    float lampH = brainH * 0.4f;
    float lampW = lampH * ((float)regLamp.width / regLamp.height);
    float lampX = brainX + brainW * 0.5f - lampW * 0.5f;
    float lampY = brainY - lampH * 0.85f;

    float pulse = (sinf(GetTime() * 3.0f) + 1.0f) / 2.0f;
    unsigned char brightness = (unsigned char)(180 + pulse * 75);

    Rectangle lampSrc = { 0, 0, (float)regLamp.width, (float)regLamp.height };
    Rectangle lampDst = { lampX, lampY, lampW, lampH };
    DrawTexturePro(regLamp, lampSrc, lampDst, Vector2{ 0, 0 }, 0.0f,
        Color{ brightness, brightness, brightness, 255 });

    // ── 5. Title ──
    const char* title = "SIGN UP";
    int titleFs = 48;
    int titleW = MeasureText(title, titleFs);
    RegDrawPixelText(title,
        (int)(rightCenterX - titleW / 2),
        (int)(screenH * 0.05f),
        titleFs, REG_WHITE);

    DrawRectangle((int)(screenW * 0.55f),
        (int)(screenH * 0.05f + titleFs + 8),
        (int)(screenW * 0.38f), 3, REG_PANEL_B);

    // ── 6. Input fields ──
    float bw = screenW * 0.32f;
    float bh = 46.0f;
    float bx = rightCenterX - bw / 2.0f;
    float gap = 54.0f;

    Rectangle userRect = { bx, screenH * 0.22f,          bw, bh };
    Rectangle passRect = { bx, userRect.y + bh + gap,     bw, bh };
    Rectangle confirmRect = { bx, passRect.y + bh + gap,     bw, bh };

    // click to focus
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        if (CheckCollisionPointRec(mouse, userRect))    regFocus = 0;
        else if (CheckCollisionPointRec(mouse, passRect))    regFocus = 1;
        else if (CheckCollisionPointRec(mouse, confirmRect)) regFocus = 2;
    }
    // tab cycles focus
    if (IsKeyPressed(KEY_TAB)) regFocus = (regFocus + 1) % 3;

    RegDrawInputBox(userRect, "USERNAME", regUsername, 32, regFocus == 0, false);
    RegDrawInputBox(passRect, "PASSWORD", regPassword, 32, regFocus == 1, true);
    RegDrawInputBox(confirmRect, "CONFIRM PASSWORD", regConfirm, 32, regFocus == 2, true);

    // password strength bar under password field
    int passLen = (int)strlen(regPassword);
    DrawStrengthBar(bx, passRect.y + bh + 10, bw, passLen);

    // 8 character hint
    Color hintCol = (passLen >= 8) ? REG_SUCCESS : REG_HINT;
    DrawText("Minimum 8 characters",
        (int)bx + 2,
        (int)(passRect.y + bh + 26),
        14, hintCol);

    // ── 7. SIGN UP button ──
    float btnW = bw * 0.65f;
    float btnH = 48.0f;
    Rectangle signupBtn = { rightCenterX - btnW / 2.0f, confirmRect.y + bh + 30, btnW, btnH };

    if (RegDrawButton(signupBtn, "SIGN UP", mouse, REG_BTN, REG_BTN_HOV)) {
        regShowError = false;
        regShowSuccess = false;

        if (strlen(regUsername) == 0 || strlen(regPassword) == 0 || strlen(regConfirm) == 0) {
            strcpy(regErrorMsg, "Please fill in all fields.");
            regShowError = true;
        }
        else if ((int)strlen(regPassword) < 8) {
            strcpy(regErrorMsg, "Password must be at least 8 characters.");
            regShowError = true;
        }
        else if (strcmp(regPassword, regConfirm) != 0) {
            strcpy(regErrorMsg, "Passwords do not match.");
            regShowError = true;
        }
        else if (UserExists(regUsername)) {
            strcpy(regErrorMsg, "Username already taken.");
            regShowError = true;
        }
        else if (SaveUser(regUsername, regPassword)) {
            strcpy(regSuccessMsg, "Account created! You can log in.");
            regShowSuccess = true;
            regUsername[0] = '\0';
            regPassword[0] = '\0';
            regConfirm[0] = '\0';
        }
        else {
            strcpy(regErrorMsg, "Could not save user. Try again.");
            regShowError = true;
        }
    }

    // enter on confirm field submits
    if (IsKeyPressed(KEY_ENTER)) {
        if (regFocus < 2) {
            regFocus++;
        }
    }

    // ── 8. Error / success messages ──
    if (regShowError) {
        int efw = MeasureText(regErrorMsg, 17);
        DrawText(regErrorMsg,
            (int)(rightCenterX - efw / 2),
            (int)(signupBtn.y + btnH + 10),
            17, REG_ERR);
    }
    if (regShowSuccess) {
        int sfw = MeasureText(regSuccessMsg, 17);
        DrawText(regSuccessMsg,
            (int)(rightCenterX - sfw / 2),
            (int)(signupBtn.y + btnH + 10),
            17, REG_SUCCESS);
    }

    // ── 9. BACK button ──
    float backW = bw * 0.45f;
    float msgOffset = (regShowError || regShowSuccess) ? 46 : 32;
    Rectangle backBtn = { rightCenterX - backW / 2.0f,
                          signupBtn.y + btnH + msgOffset, backW, 42 };

    if (RegDrawButton(backBtn, "BACK", mouse, REG_BTN_RED, REG_BTN_REDH)) {
        regUsername[0] = '\0';
        regPassword[0] = '\0';
        regConfirm[0] = '\0';
        regShowError = false;
        regShowSuccess = false;
        currentScreen = MAINMENU;
    }
}