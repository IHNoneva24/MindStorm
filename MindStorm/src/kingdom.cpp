#define _CRT_SECURE_NO_WARNINGS
#include "enum.h"
#include "screens.h"
#include "screen.h"
#include "raylib.h"
#include <stdio.h>
#include <cstdio>
#include <string.h>
#include <stdlib.h>
#include <time.h>

extern int screenW;
extern int screenH;

#define NUM_SUBJECTS 5
#define MAX_WRONG    15

struct WrongEntry {
    const char* text;
    const char* options[4];
    int correct;
    int playerAnswer;
};

extern WrongEntry wrongAnswers[5][15];
extern int        wrongCounts[5];
extern bool       subjectTested[5];

static const char* subjectNames[NUM_SUBJECTS] = {
    "Mathematics", "Chemistry", "Geography", "Biology", "Literature"
};

static const char* subjectLessons[NUM_SUBJECTS][8] = {
    { "12x12=144, 7x8=56, 9x9=81.", "2^8=256, 3^3=27, 5^2=25.", "15% of 200=30.", "Triangle=180. Right=90.", "Hexagon=6. Pentagon=5.", "Pi=3.14. Area=sidexside.", "100/4=25, 144/12=12.", "Primes:2,3,5,7,11,13." },
    { "Gold=Au, Iron=Fe, Na=Sodium.", "Water=H2O. Salt=NaCl.", "Carbon=6 protons. O=8.", "pH:Water=7. Acid<7,Base>7.", "Air:78%N,21%O,1%Ar.", "Plants absorb CO2,release O2.", "Lightest=Hydrogen.", "Periodic table=118 elements." },
    { "France=Paris. Japan=Tokyo.", "Australia=Canberra. Brazil=Brasilia.", "Longest river=Nile.", "Largest ocean=Pacific.", "Largest continent=Asia.", "Smallest country=Vatican.", "7 continents on Earth.", "Amazon=Brazil. Eiffel=France." },
    { "Adult body=206 bones.", "Mitochondria=powerhouse.", "Blood type O=universal donor.", "Heart=4 chambers.", "Largest organ=Skin.", "Red cells carry oxygen.", "Humans=46 chromosomes.", "Pancreas=insulin. Kidneys=filter." },
    { "Shakespeare:R&J,Hamlet,Macbeth.", "Orwell=1984. Huxley=BNW.", "Homer=Iliad & Odyssey.", "Austen=Pride & Prejudice.", "Fitzgerald=Great Gatsby.", "Don Quixote=Spanish.", "Frankenstein=Shelley.", "War&Peace=Tolstoy." },
};

enum KingdomState { KS_MAIN, KS_SUBJECT_SELECT, KS_HOMEWORK, KS_REVISE, KS_REVISE_SUBJECT };

static KingdomState kState = KS_MAIN;
static int          kSubject = -1;
static int          kHwCurrent = 0;
static int          kHwSelected = -1;
static bool         kHwAnswered = false;
static int          kHwCorrect = 0;
static int          kHwWrong = 0;
static bool         kHwDone = false;
static int          kHwOrder[MAX_WRONG];
static bool         kHwResults[MAX_WRONG];
static int          kHwCount = 0;
static int          kRevScroll = 0;

static Texture2D kgBg;
static Texture2D kgBook;
static bool      kgBgLoaded = false;
static bool      kgBookLoaded = false;

static void ShuffleHw(int count) {
    for (int i = 0; i < count; i++) kHwOrder[i] = i;
    for (int i = count - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = kHwOrder[i]; kHwOrder[i] = kHwOrder[j]; kHwOrder[j] = tmp;
    }
}

static void StartHomework(int subIdx) {
    kSubject = subIdx;
    kHwCount = wrongCounts[subIdx];
    kHwCurrent = 0;
    kHwSelected = -1;
    kHwAnswered = false;
    kHwCorrect = 0;
    kHwWrong = 0;
    kHwDone = false;
    for (int i = 0; i < MAX_WRONG; i++) kHwResults[i] = false;
    ShuffleHw(kHwCount);
    kState = KS_HOMEWORK;
}

static void DrawWrappedText(const char* text, int x, int y, int maxW, int fs, Color col) {
    char buf[512];
    strncpy(buf, text, 511); buf[511] = '\0';
    char line[512] = "";
    char word[128] = "";
    int  lineY = y, i = 0;
    while (true) {
        char c = buf[i];
        if (c == ' ' || c == '\0') {
            char test[512];
            sprintf_s(test, sizeof(test), "%s%s", line, word);
            if (MeasureText(test, fs) > maxW && strlen(line) > 0) {
                DrawText(line, x, lineY, fs, col);
                lineY += fs + 3;
                strncpy(line, word, 511);
            }
            else strncpy(line, test, 511);
            if (c == ' ') strncat(line, " ", 510);
            word[0] = '\0';
            if (c == '\0') break;
        }
        else { int len = (int)strlen(word); word[len] = c; word[len + 1] = '\0'; }
        i++;
    }
    if (strlen(line) > 0) DrawText(line, x, lineY, fs, col);
}

static bool DrawKBtn(Rectangle rect, const char* text, Vector2 mouse,
    Color normal, Color hover) {
    bool isHover = CheckCollisionPointRec(mouse, rect);
    bool isDown = isHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    DrawRectangleRounded({ rect.x + 2, rect.y + 3, rect.width, rect.height }, 0.25f, 6, { 0,0,0,80 });
    DrawRectangleRounded(rect, 0.25f, 6, isHover ? hover : normal);
    int fs = 13, tw = MeasureText(text, fs);
    int tx = (int)(rect.x + rect.width / 2 - tw / 2) + (isDown ? 1 : 0);
    int ty = (int)(rect.y + rect.height / 2 - fs / 2) + (isDown ? 1 : 0);
    DrawText(text, tx + 1, ty + 1, fs, { 0,0,0,100 });
    DrawText(text, tx, ty, fs, WHITE);
    return isHover && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);
}

static void DrawBookScreen(float* outLX, float* outLY, float* outRX, float* outRY,
    float* outPW, float* outPH) {
    float cx = screenW / 2.0f;
    float cy = screenH / 2.0f;
    float nbW = screenW * 0.80f;
    float nbH = nbW * (432.0f / 578.0f);
    if (nbH > screenH * 0.85f) { nbH = screenH * 0.85f; nbW = nbH * (578.0f / 432.0f); }
    float nbX = cx - nbW / 2.0f;
    float nbY = cy - nbH / 2.0f;

    DrawRectangle(0, 0, screenW, screenH, { 0,0,0,160 });
    DrawTexturePro(kgBook,
        { 0, 0, (float)kgBook.width, (float)kgBook.height },
        { nbX, nbY, nbW, nbH },
        { 0, 0 }, 0.0f, WHITE);

    float pad = 8.0f;
    *outLX = nbX + nbW * 0.165f + pad;
    *outLY = nbY + nbH * 0.230f + pad;
    *outPW = nbW * 0.310f - pad * 2;
    *outPH = nbH * 0.560f - pad * 2;
    *outRX = nbX + nbW * 0.525f + pad;
    *outRY = nbY + nbH * 0.230f + pad;
}

void DrawKingdom(Screen& currentScreen) {
    if (!kgBgLoaded) {
        kgBg = LoadTexture("assets/kingdom-background.png");
        kgBgLoaded = true;
    }
    if (!kgBookLoaded) {
        kgBook = LoadTexture("assets/book.png");
        kgBookLoaded = true;
    }

    Vector2 mouse = GetMousePosition();

    DrawTexturePro(kgBg,
        { 0, 0, (float)kgBg.width, (float)kgBg.height },
        { 0, 0, (float)screenW, (float)screenH },
        { 0, 0 }, 0.0f, WHITE);

    if (kState == KS_MAIN) {
        float sX = screenW * 0.220f;
        float sY = screenH * 0.823f;
        float sW = screenW * 0.541f;
        float sH = screenH * 0.145f;

        float btnW = sW * 0.42f;
        float btnH = sH * 0.55f;
        float btnY = sY + sH / 2.0f - btnH / 2.0f;

        Rectangle hwBtn = { sX + sW * 0.03f,        btnY, btnW, btnH };
        Rectangle revBtn = { sX + sW - btnW - sW * 0.03f, btnY, btnW, btnH };

        if (DrawKBtn(hwBtn, "HOMEWORK", mouse, { 120,80,20,230 }, { 160,110,30,255 }))
            kState = KS_SUBJECT_SELECT;
        if (DrawKBtn(revBtn, "REVISE", mouse, { 60,100,40,230 }, { 80,140,50,255 }))
            kState = KS_REVISE;

        if (IsKeyDown(KEY_ESCAPE)) currentScreen = STARTGAME;
        return;
    }

    float leftX, leftY, rightX, rightY, pageW, pageH;
    DrawBookScreen(&leftX, &leftY, &rightX, &rightY, &pageW, &pageH);

    float btnW = pageW * 0.88f;
    float btnBX = leftX + (pageW - btnW) / 2.0f;

    if (kState == KS_SUBJECT_SELECT) {
        const char* title = "Homework";
        DrawText(title, (int)(leftX + pageW / 2 - MeasureText(title, 14) / 2),
            (int)(leftY + 2), 14, { 60,80,40,255 });

        float btnH = 24.0f;
        float gap = 3.5f;
        float startY = leftY + 20;

        const char* globalStatus = nullptr;
        Color       globalStatusCol = { 120,120,120,200 };

        for (int i = 0; i < NUM_SUBJECTS; i++) {
            Rectangle btn = { btnBX, startY + i * (btnH + gap), btnW, btnH };
            bool tested = subjectTested[i];
            bool hasWrong = tested && wrongCounts[i] > 0;

            Color normal = hasWrong ? Color{ 120,80,20,220 } :
                tested ? Color{ 80,120,60,180 } :
                Color{ 140,140,140,160 };
            Color hov = hasWrong ? Color{ 160,110,30,255 } :
                tested ? Color{ 100,150,70,220 } :
                Color{ 160,160,160,180 };

            if (DrawKBtn(btn, subjectNames[i], mouse, normal, hov))
                if (hasWrong) StartHomework(i);

            if (!globalStatus) {
                if (!tested) { globalStatus = "Do a quiz first to unlock homework."; globalStatusCol = { 100,100,100,200 }; }
                else if (!hasWrong) { globalStatus = "No wrong answers - nothing to do!";   globalStatusCol = { 60,130,60,220 }; }
            }
        }

        if (globalStatus)
            DrawWrappedText(globalStatus, (int)btnBX,
                (int)(leftY + pageH - 58), (int)btnW, 10, globalStatusCol);

        Rectangle backBtn = { btnBX, leftY + pageH - 34, btnW, 22 };
        if (DrawKBtn(backBtn, "BACK", mouse, { 120,80,20,200 }, { 160,110,30,240 }))
            kState = KS_MAIN;

        if (IsKeyPressed(KEY_ESCAPE)) kState = KS_MAIN;
        return;
    }

    if (kState == KS_HOMEWORK) {
        if (kHwDone) {
            const char* done = "Homework Done!";
            DrawText(done, (int)(leftX + pageW / 2 - MeasureText(done, 15) / 2),
                (int)(leftY + 8), 15, { 60,80,40,255 });
            char sc[64];
            sprintf_s(sc, sizeof(sc), "Correct: %d   Wrong: %d", kHwCorrect, kHwWrong);
            DrawText(sc, (int)(leftX + pageW / 2 - MeasureText(sc, 12) / 2),
                (int)(leftY + 30), 12,
                kHwWrong == 0 ? Color{ 60,140,60,255 } : Color{ 180,80,40,255 });
            const char* msg2 = kHwWrong == 0 ? "All correct!" : "Still some wrong - keep practicing!";
            DrawWrappedText(msg2, (int)(leftX + 6), (int)(leftY + 52), (int)(pageW - 12), 11,
                kHwWrong == 0 ? Color{ 60,140,60,255 } : Color{ 150,80,40,220 });

            Rectangle backBtn = { btnBX, leftY + pageH - 34, btnW, 22 };
            if (DrawKBtn(backBtn, "BACK", mouse, { 120,80,20,200 }, { 160,110,30,240 }))
                kState = KS_SUBJECT_SELECT;
            return;
        }

        WrongEntry& we = wrongAnswers[kSubject][kHwOrder[kHwCurrent]];

        
    }
}