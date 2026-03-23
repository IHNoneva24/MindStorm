#define _CRT_SECURE_NO_WARNINGS
#pragma warning(disable: 6053)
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
    char text[256];
    char options[4][128];
    int  correct;
    int  playerAnswer;
};

extern WrongEntry wrongAnswers[5][15];
extern int        wrongCounts[5];
extern bool       subjectTested[5];

static const char* subjectNames[NUM_SUBJECTS] = {
    "Mathematics", "Chemistry", "Geography", "Biology", "Literature"
};

static const char* GetGrade(int wrongCount) {
    int score = 15 - wrongCount;
    if (score >= 14) return "A";
    if (score >= 11) return "B";
    if (score >= 8)  return "C";
    if (score >= 5)  return "D";
    return "F";
}

static Color GetGradeColor(const char* grade) {
    if (grade[0] == 'A') return LIME;
    if (grade[0] == 'B') return BLUE;
    if (grade[0] == 'C') return YELLOW;
    if (grade[0] == 'D') return ORANGE;
    return RED;
}

static const char* subjectLessons[NUM_SUBJECTS][8] = {
    { "12x12=144, 7x8=56, 9x9=81.", "2^8=256, 3^3=27, 5^2=25.", "15% of 200=30.", "Triangle=180. Right=90.", "Hexagon=6. Pentagon=5.", "Pi=3.14. Area=sidexside.", "100/4=25, 144/12=12.", "Primes:2,3,5,7,11,13." },
    { "Gold=Au, Iron=Fe, Na=Sodium.", "Water=H2O. Salt=NaCl.", "Carbon=6 protons. O=8.", "pH:Water=7. Acid<7,Base>7.", "Air:78%N,21%O,1%Ar.", "Plants absorb CO2,release O2.", "Lightest=Hydrogen.", "Periodic table=118 elements." },
    { "France=Paris. Japan=Tokyo.", "Australia=Canberra. Brazil=Brasilia.", "Longest river=Nile.", "Largest ocean=Pacific.", "Largest continent=Asia.", "Smallest country=Vatican.", "7 continents on Earth.", "Amazon=Brazil. Eiffel=France." },
    { "Adult body=206 bones.", "Mitochondria=powerhouse.", "Blood type O=universal donor.", "Heart=4 chambers.", "Largest organ=Skin.", "Red cells carry oxygen.", "Humans=46 chromosomes.", "Pancreas=insulin. Kidneys=filter." },
    { "Shakespeare:R&J,Hamlet,Macbeth.", "Orwell=1984. Huxley=BNW.", "Homer=Iliad & Odyssey.", "Austen=Pride & Prejudice.", "Fitzgerald=Great Gatsby.", "Don Quixote=Spanish.", "Frankenstein=Shelley.", "War&Peace=Tolstoy." },
};

enum KingdomState { KS_MAIN, KS_SUBJECT_SELECT, KS_HOMEWORK, KS_REVISE, KS_REVISE_SUBJECT, KS_GRADES };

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
    char buf[512]; strncpy(buf, text, 511); buf[511] = '\0';
    char line[512] = ""; char word[128] = "";
    int lineY = y, i = 0;
    while (true) {
        char c = buf[i];
        if (c == ' ' || c == '\0') {
            char test[512]; sprintf_s(test, sizeof(test), "%s%s", line, word);
            if (MeasureText(test, fs) > maxW && strlen(line) > 0) {
                DrawText(line, x, lineY, fs, col); lineY += fs + 3;
                strncpy(line, word, 511);
            }
            else strncpy(line, test, 511);
            if (c == ' ') strncat(line, " ", 510);
            word[0] = '\0'; if (c == '\0') break;
        }
        else { int len = static_cast<int>(strlen(word)); word[len] = c; word[len + 1] = '\0'; }
        i++;
    }
    if (strlen(line) > 0) DrawText(line, x, lineY, fs, col);
}

static bool DrawKBtn(Rectangle rect, const char* text, Vector2 mouse, Color normal, Color hover) {
    bool isHover = CheckCollisionPointRec(mouse, rect);
    DrawRectangleRounded({ rect.x + 1, rect.y + 2, rect.width, rect.height }, 0.2f, 6, { 0,0,0,100 });
    DrawRectangleRounded(rect, 0.2f, 6, isHover ? hover : normal);
    int fs = 11;
    int tw = MeasureText(text, fs);
    DrawText(text, static_cast<int>(rect.x + rect.width / 2 - tw / 2), static_cast<int>(rect.y + rect.height / 2 - fs / 2), fs, WHITE);
    return isHover && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);
}

static void DrawBookScreen(float* outLX, float* outLY, float* outRX, float* outRY, float* outPW, float* outPH) {
    float cx = screenW / 2.0f; float cy = screenH / 2.0f;
    float nbW = screenW * 0.85f; float nbH = nbW * (432.0f / 578.0f);
    if (nbH > screenH * 0.85f) { nbH = screenH * 0.85f; nbW = nbH * (578.0f / 432.0f); }
    float nbX = cx - nbW / 2.0f; float nbY = cy - nbH / 2.0f;

    DrawRectangle(0, 0, screenW, screenH, { 0,0,0,150 });
    DrawTexturePro(kgBook, { 0, 0, static_cast<float>(kgBook.width), static_cast<float>(kgBook.height) }, { nbX, nbY, nbW, nbH }, { 0, 0 }, 0.0f, WHITE);

    float pad = 10.0f;
    *outLX = nbX + nbW * 0.165f + pad; *outLY = nbY + nbH * 0.230f + pad;
    *outPW = nbW * 0.310f - pad * 2;   *outPH = nbH * 0.560f - pad * 2;
    *outRX = nbX + nbW * 0.525f + pad; *outRY = nbY + nbH * 0.230f + pad;
}

void DrawKingdom(Screen& currentScreen) {
    if (!kgBgLoaded) { kgBg = LoadTexture("assets/kingdom_background.png"); kgBgLoaded = true; }
    if (!kgBookLoaded) { kgBook = LoadTexture("assets/book.png");                kgBookLoaded = true; }

    Vector2 mouse = GetMousePosition();
    DrawTexturePro(kgBg, { 0, 0, static_cast<float>(kgBg.width), static_cast<float>(kgBg.height) }, { 0, 0, static_cast<float>(screenW), static_cast<float>(screenH) }, { 0, 0 }, 0.0f, WHITE);

    if (kState == KS_MAIN) {
        float bW = 140.0f; float bH = 22.0f;
        float bX = (screenW / 2.0f) - (bW / 2.0f);
        float startY = screenH * 0.77f;

        if (DrawKBtn({ bX, startY + 36, bW, bH }, "HOMEWORK", mouse, { 100,60,20,240 }, { 140,80,30,255 }))   kState = KS_SUBJECT_SELECT;
        if (DrawKBtn({ bX, startY + 60, bW, bH }, "REVISE", mouse, { 40,80,30,240 }, { 60,110,40,255 }))   kState = KS_REVISE;
        if (DrawKBtn({ bX, startY + 84, bW, bH }, "GRADES", mouse, { 30,60,100,240 }, { 40,80,140,255 }))   kState = KS_GRADES;
        if (DrawKBtn({ bX + 326, startY + 93, bW, bH }, "BACK", mouse, { 100,60,20,240 }, { 140,80,30,255 })) currentScreen = GAME;

        if (IsKeyPressed(KEY_ESCAPE)) currentScreen = GAME;
        return;
    }

    float leftX, leftY, rightX, rightY, pageW, pageH;
    DrawBookScreen(&leftX, &leftY, &rightX, &rightY, &pageW, &pageH);
    float btnW = pageW * 0.9f;
    float btnX = leftX + (pageW - btnW) / 2.0f;

    static int permanentWrongCounts[5] = { -1,-1,-1,-1,-1 };

    if (kState == KS_GRADES) {
        DrawText("REPORT CARD", static_cast<int>(leftX + pageW / 2 - 40), static_cast<int>(leftY) + 5, 14, { 40,50,90,255 });
        for (int i = 0; i < NUM_SUBJECTS; i++) {
            float y = leftY + 45 + (i * 30);
            DrawText(subjectNames[i], static_cast<int>(leftX) + 10, static_cast<int>(y), 11, { 30,30,30,255 });

            if (subjectTested[i]) {
                if (permanentWrongCounts[i] == -1)
                    permanentWrongCounts[i] = wrongCounts[i];

                const char* g = GetGrade(permanentWrongCounts[i]);
                Color gradeCol = GetGradeColor(g);

                DrawCircle(static_cast<int>(leftX + pageW - 22), static_cast<int>(y + 7), 12, gradeCol);
                DrawCircle(static_cast<int>(leftX + pageW - 22), static_cast<int>(y + 7), 10, { static_cast<unsigned char>(gradeCol.r / 2), static_cast<unsigned char>(gradeCol.g / 2), static_cast<unsigned char>(gradeCol.b / 2), 255 });
                DrawCircle(static_cast<int>(leftX + pageW - 22), static_cast<int>(y + 7), 9, gradeCol);

                int tw = MeasureText(g, 12);
                DrawText(g, static_cast<int>(leftX + pageW - 22 - tw / 2), static_cast<int>(y + 1), 12, WHITE);
            }
            else {
                DrawCircle(static_cast<int>(leftX + pageW - 22), static_cast<int>(y + 7), 9, { 180,180,180,200 });
                DrawText("-", static_cast<int>(leftX + pageW - 25), static_cast<int>(y + 1), 12, WHITE);
            }

            DrawLine(static_cast<int>(leftX) + 5, static_cast<int>(y) + 20, static_cast<int>(leftX + pageW - 5), static_cast<int>(y) + 20, { 0,0,0,25 });
        }

        DrawText("NOTES:", static_cast<int>(rightX) + 10, static_cast<int>(rightY) + 10, 12, DARKGRAY);
        DrawWrappedText("Perform better in class quizzes to improve your final grade. Homework helps you practice!", static_cast<int>(rightX) + 10, static_cast<int>(rightY) + 40, static_cast<int>(pageW) - 20, 10, GRAY);

        if (DrawKBtn({ btnX, leftY + pageH - 25, btnW, 20 }, "BACK", mouse, { 100,40,20,220 }, { 130,50,30,255 })) kState = KS_MAIN;
        if (IsKeyPressed(KEY_ESCAPE)) kState = KS_MAIN;
    }

    if (kState == KS_SUBJECT_SELECT) {
        DrawText("CHOOSE SUBJECT", static_cast<int>(leftX + pageW / 2 - 50), static_cast<int>(leftY) + 5, 12, { 60,70,30,255 });
        for (int i = 0; i < NUM_SUBJECTS; i++) {
            Rectangle r = { btnX, leftY + 35 + i * 28, btnW, 24 };
            bool      hasW = subjectTested[i] && wrongCounts[i] > 0;
            Color     c = hasW ? Color{ 110,70,20,220 } : Color{ 150,150,150,150 };
            if (DrawKBtn(r, subjectNames[i], mouse, c, { 140,90,30,255 })) if (hasW) StartHomework(i);
        }
        if (DrawKBtn({ btnX, leftY + pageH - 25, btnW, 20 }, "BACK", mouse, { 100,40,20,220 }, { 130,50,30,255 })) kState = KS_MAIN;
    }

    if (kState == KS_HOMEWORK) {
        if (kHwDone) {
            DrawText("HOMEWORK DONE!", static_cast<int>(leftX + pageW / 2 - 50), static_cast<int>(leftY) + 30, 15, { 40,80,30,255 });
            if (DrawKBtn({ btnX, leftY + pageH - 25, btnW, 20 }, "FINISH", mouse, { 100,40,20,220 }, { 130,50,30,255 })) kState = KS_SUBJECT_SELECT;
        }
        else {
            WrongEntry& we = wrongAnswers[kSubject][kHwOrder[kHwCurrent]];

            DrawWrappedText(we.text, static_cast<int>(leftX) + 8, static_cast<int>(leftY) + 20, static_cast<int>(pageW) - 16, 12, BLACK);

            float aW = (pageW - 5) / 2, aH = pageH * 0.18f;
            for (int i = 0; i < 4; i++) {
                float bx = rightX + (i % 2) * (aW + 5);
                float by = rightY + 10 + (i / 2) * (aH + 5);
                Color bc = { 210,210,190,200 };
                if (kHwAnswered) bc = (i == we.correct) ? LIME : ((i == kHwSelected) ? RED : LIGHTGRAY);
                DrawRectangleRounded({ bx, by, aW, aH }, 0.2f, 4, bc);
                DrawWrappedText(we.options[i], static_cast<int>(bx) + 4, static_cast<int>(by) + 4, static_cast<int>(aW) - 8, 10, BLACK);
                if (!kHwAnswered && CheckCollisionPointRec(mouse, { bx,by,aW,aH }) && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
                    kHwSelected = i;
                    kHwAnswered = true;
                    kHwResults[kHwCurrent] = (i == we.correct);
                    if (i == we.correct) kHwCorrect++; else kHwWrong++;
                }
            }

            if (kHwAnswered) {
                const char* msg = "Press [ENTER] to continue";
                int mtw = MeasureText(msg, 10);
                DrawText(msg, static_cast<int>(rightX + pageW / 2 - mtw / 2), static_cast<int>(rightY + pageH - 25), 10, DARKGRAY);
            }

            if (kHwAnswered && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))) {
                kHwCurrent++;
                kHwSelected = -1;
                kHwAnswered = false;

                if (kHwCurrent >= kHwCount) {
                    kHwDone = true;

                    int        nc = 0;
                    WrongEntry tmp[15];
                    for (int i = 0; i < kHwCount; i++) {
                        if (!kHwResults[i]) {
                            tmp[nc++] = wrongAnswers[kSubject][kHwOrder[i]];
                        }
                    }

                    wrongCounts[kSubject] = nc;
                    for (int i = 0; i < nc; i++) {
                        wrongAnswers[kSubject][i] = tmp[i];
                    }
                }
            }
        }
    }

    if (kState == KS_REVISE) {
        DrawText("REVISION CENTER", static_cast<int>(leftX + pageW / 2 - 50), static_cast<int>(leftY) + 5, 13, { 40,70,30,255 });
        for (int i = 0; i < NUM_SUBJECTS; i++) {
            if (DrawKBtn({ btnX, leftY + 35 + i * 28, btnW, 24 }, subjectNames[i], mouse, { 50,80,40,220 }, { 70,110,50,255 })) {
                kSubject = i; kState = KS_REVISE_SUBJECT;
            }
        }
        if (DrawKBtn({ btnX, leftY + pageH - 25, btnW, 20 }, "BACK", mouse, { 100,40,20,220 }, { 130,50,30,255 })) kState = KS_MAIN;
    }

    if (kState == KS_REVISE_SUBJECT) {
        DrawText(subjectNames[kSubject], static_cast<int>(leftX + pageW / 2 - 30), static_cast<int>(leftY) + 5, 12, { 50,70,30,255 });
        BeginScissorMode(static_cast<int>(leftX), static_cast<int>(leftY) + 25, static_cast<int>(pageW * 2), static_cast<int>(pageH) - 60);
        for (int i = 0; i < 8; i++) {
            float px = (i < 4) ? leftX + 8 : rightX + 8;
            float py = leftY + 40 + (i % 4) * 60;
            DrawWrappedText(subjectLessons[kSubject][i], static_cast<int>(px), static_cast<int>(py), static_cast<int>(pageW) - 16, 10, { 40,50,30,255 });
        }
        EndScissorMode();
        if (DrawKBtn({ btnX, leftY + pageH - 25, btnW, 20 }, "BACK", mouse, { 100,40,20,220 }, { 130,50,30,255 })) kState = KS_REVISE;
    }
}