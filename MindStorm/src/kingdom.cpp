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

enum KingdomState { KS_MAIN, KS_SUBJECT_SELECT, KS_HOMEWORK, KS_REVISE };

static KingdomState kState        = KS_MAIN;
static int          kSubject      = -1;
static int          kHwCurrent    = 0;
static int          kHwSelected   = -1;
static bool         kHwAnswered   = false;
static int          kHwCorrect    = 0;
static int          kHwWrong      = 0;
static bool         kHwDone       = false;
static int          kHwOrder[MAX_WRONG];
static int          kHwCount      = 0;

static Texture2D kgBg;
static bool      kgBgLoaded = false;

static void ShuffleHw(int count) {
    for (int i = 0; i < count; i++) kHwOrder[i] = i;
    for (int i = count - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = kHwOrder[i]; kHwOrder[i] = kHwOrder[j]; kHwOrder[j] = tmp;
    }
}

static void StartHomework(int subIdx) {
    kSubject    = subIdx;
    kHwCount    = wrongCounts[subIdx];
    kHwCurrent  = 0;
    kHwSelected = -1;
    kHwAnswered = false;
    kHwCorrect  = 0;
    kHwWrong    = 0;
    kHwDone     = false;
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
                lineY += fs + 4;
                strncpy(line, word, 511);
            } else strncpy(line, test, 511);
            if (c == ' ') strncat(line, " ", 510);
            word[0] = '\0';
            if (c == '\0') break;
        } else { int len = (int)strlen(word); word[len] = c; word[len+1] = '\0'; }
        i++;
    }
    if (strlen(line) > 0) DrawText(line, x, lineY, fs, col);
}

static bool DrawKingdomBtn(Rectangle rect, const char* text, Vector2 mouse,
    Color normal, Color hover) {
    bool isHover = CheckCollisionPointRec(mouse, rect);
    bool isDown  = isHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);
    DrawRectangleRounded({ rect.x+3, rect.y+4, rect.width, rect.height }, 0.25f, 8, { 0,0,0,100 });
    DrawRectangleRounded(rect, 0.25f, 8, isHover ? hover : normal);
    DrawRectangleRounded({ rect.x+4, rect.y+3, rect.width-8, rect.height/3.5f }, 0.3f, 6, { 255,255,255,20 });
    int fs = 20, tw = MeasureText(text, fs);
    int tx = (int)(rect.x + rect.width/2 - tw/2) + (isDown ? 1 : 0);
    int ty = (int)(rect.y + rect.height/2 - fs/2) + (isDown ? 1 : 0);
    DrawText(text, tx+2, ty+2, fs, { 0,0,0,120 });
    DrawText(text, tx, ty, fs, WHITE);
    return isHover && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);
}

static void DrawBookBackground(float x, float y, float w, float h) {
    DrawRectangleRounded({ x-4, y-4, w+8, h+8 }, 0.08f, 8, { 80, 55, 20, 255 });
    DrawRectangleRounded({ x, y, w, h }, 0.08f, 8, { 245, 225, 170, 255 });
    DrawRectangle((int)(x + w/2 - 3), (int)(y + 10), 6, (int)(h - 20), { 160, 120, 60, 180 });
    DrawRectangleRoundedLines({ x+4, y+4, w/2-8, h-8 }, 0.05f, 4, { 180, 140, 70, 120 });
    DrawRectangleRoundedLines({ x + w/2+4, y+4, w/2-8, h-8 }, 0.05f, 4, { 180, 140, 70, 120 });
}

void DrawKingdom(Screen& currentScreen) {
    if (!kgBgLoaded) {
        kgBg = LoadTexture("assets/kingdom-background.png");
        kgBgLoaded = true;
    }

    float cx = screenW / 2.0f;
    float cy = screenH / 2.0f;
    Vector2 mouse = GetMousePosition();

    DrawTexturePro(kgBg,
        { 0, 0, (float)kgBg.width, (float)kgBg.height },
        { 0, 0, (float)screenW, (float)screenH },
        { 0, 0 }, 0.0f, WHITE);

    // ── Main screen ───────────────────────────────────────────────────────────
    if (kState == KS_MAIN) {
        // Scroll area at bottom center matches the golden scroll in the image
        float scrollX = screenW * 0.22f;
        float scrollY = screenH * 0.74f;
        float scrollW = screenW * 0.56f;
        float scrollH = screenH * 0.20f;

        float btnW = scrollW * 0.40f;
        float btnH = scrollH * 0.45f;
        float btnY = scrollY + scrollH / 2 - btnH / 2;

        Rectangle hwBtn  = { scrollX + scrollW * 0.04f, btnY, btnW, btnH };
        Rectangle revBtn = { scrollX + scrollW * 0.56f, btnY, btnW, btnH };

        if (DrawKingdomBtn(hwBtn,  "HOMEWORK", mouse, { 120, 80, 20, 230 }, { 160, 110, 30, 255 }))
            kState = KS_SUBJECT_SELECT;
        if (DrawKingdomBtn(revBtn, "REVISE",   mouse, { 60, 100, 40, 230 }, { 80, 140, 50, 255 }))
            kState = KS_REVISE;

        if (IsKeyDown(KEY_ESCAPE))
            currentScreen = STARTGAME;
        return;
    }

    // ── Subject select ────────────────────────────────────────────────────────
    if (kState == KS_SUBJECT_SELECT) {
        DrawRectangle(0, 0, screenW, screenH, { 0, 0, 0, 140 });

        float panW = screenW * 0.55f;
        float panH = screenH * 0.75f;
        float panX = cx - panW / 2.0f;
        float panY = cy - panH / 2.0f;

        DrawRectangleRounded({ panX-2, panY-2, panW+4, panH+4 }, 0.12f, 8, { 140, 100, 30, 255 });
        DrawRectangleRounded({ panX, panY, panW, panH }, 0.12f, 8, { 245, 225, 170, 255 });
        DrawRectangle((int)(panX + panW/2 - 3), (int)(panY + 10), 6, (int)(panH - 20), { 160, 120, 60, 160 });

        const char* title = "Select Subject";
        DrawText(title, (int)(cx - MeasureText(title, 26) / 2), (int)(panY + 18), 26, { 80, 50, 10, 255 });

        float btnW = panW * 0.70f;
        float btnH = 48.0f;
        float startY = panY + 70;
        float gap    = 16.0f;

        for (int i = 0; i < NUM_SUBJECTS; i++) {
            Rectangle btn = { cx - btnW/2, startY + i * (btnH + gap), btnW, btnH };

            bool tested  = subjectTested[i];
            bool hasWrong = tested && wrongCounts[i] > 0;

            Color normal = hasWrong  ? Color{ 120, 80, 20, 220 } :
                           tested    ? Color{ 60, 100, 40, 180 } :
                                       Color{ 100, 100, 100, 160 };
            Color hov    = hasWrong  ? Color{ 160, 110, 30, 255 } :
                           tested    ? Color{ 80, 130, 50, 220 } :
                                       Color{ 120, 120, 120, 180 };

            bool clicked = DrawKingdomBtn(btn, subjectNames[i], mouse, normal, hov);

            char status[32] = "";
            if (!tested)         sprintf_s(status, sizeof(status), "Not taken yet");
            else if (!hasWrong)  sprintf_s(status, sizeof(status), "No wrong answers!");
            else                 sprintf_s(status, sizeof(status), "%d wrong", wrongCounts[i]);

            Color statusCol = !tested    ? Color{ 140,140,140,200 } :
                              !hasWrong  ? Color{ 60,160,60,220 } :
                                           Color{ 200,80,60,220 };
            DrawText(status, (int)(btn.x + btn.width + 10), (int)(btn.y + btn.height/2 - 9), 18, statusCol);

            if (clicked) {
                if (!tested) {
                    // do nothing
                } else if (!hasWrong) {
                    // do nothing
                } else {
                    StartHomework(i);
                }
            }
        }

        Rectangle backBtn = { cx - 80, panY + panH - 56, 160, 42 };
        if (DrawKingdomBtn(backBtn, "BACK", mouse, { 100, 60, 20, 200 }, { 140, 90, 30, 240 }))
            kState = KS_MAIN;

        if (IsKeyPressed(KEY_ESCAPE)) kState = KS_MAIN;
        return;
    }

    // ── Homework screen ───────────────────────────────────────────────────────
    if (kState == KS_HOMEWORK) {
        float bookW = screenW * 0.90f;
        float bookH = screenH * 0.88f;
        float bookX = cx - bookW / 2.0f;
        float bookY = cy - bookH / 2.0f;

        DrawRectangle(0, 0, screenW, screenH, { 0, 0, 0, 160 });
        DrawBookBackground(bookX, bookY, bookW, bookH);

        float pageW = bookW / 2.0f - 20;
        float leftX = bookX + 14;
        float rightX = bookX + bookW / 2.0f + 6;

        if (kHwDone) {
            const char* done = "Homework Complete!";
            DrawText(done, (int)(cx - MeasureText(done, 30) / 2), (int)(bookY + 40), 30, { 80, 50, 10, 255 });

            char sc[64];
            sprintf_s(sc, sizeof(sc), "Correct: %d   Still wrong: %d", kHwCorrect, kHwWrong);
            DrawText(sc, (int)(cx - MeasureText(sc, 20) / 2), (int)(bookY + 90), 20,
                kHwWrong == 0 ? Color{60,160,60,255} : Color{180,80,40,255});

            if (kHwWrong == 0) {
                const char* msg = "Great job! All correct!";
                DrawText(msg, (int)(cx - MeasureText(msg, 22) / 2), (int)(bookY + 130), 22, { 60,140,60,255 });
            }

            Rectangle backBtn = { cx - 90, bookY + bookH - 60, 180, 44 };
            if (DrawKingdomBtn(backBtn, "BACK", mouse, { 120,80,20,220 }, { 160,110,30,255 }))
                kState = KS_SUBJECT_SELECT;
            return;
        }

        WrongEntry& we = wrongAnswers[kSubject][kHwOrder[kHwCurrent]];

        char qNum[48];
        sprintf_s(qNum, sizeof(qNum), "Homework Q%d / %d  -  %s",
            kHwCurrent + 1, kHwCount, subjectNames[kSubject]);
        DrawText(qNum, (int)(bookX + 14), (int)(bookY + 14), 16, { 100, 65, 15, 220 });

        DrawWrappedText(we.text, (int)(leftX + 10), (int)(bookY + 50),
            (int)(pageW - 20), 20, { 60, 35, 8, 255 });

        if (!kHwAnswered) {
            DrawText("Your previous answer was wrong.", (int)(leftX + 10),
                (int)(bookY + bookH/2 - 30), 14, { 160, 60, 40, 200 });
            DrawText("Try again:", (int)(leftX + 10), (int)(bookY + bookH/2 - 10), 16, { 80, 50, 10, 220 });
        }

        float btnW = pageW * 0.46f;
        float btnH = bookH * 0.16f;
        float gapX = pageW * 0.06f;
        float gapY = bookH * 0.04f;
        float startY = bookY + bookH * 0.44f;

        for (int i = 0; i < 4; i++) {
            int col = i % 2;
            int row = i / 2;
            float bx = rightX + col * (btnW + gapX);
            float by = startY + row * (btnH + gapY);
            Rectangle btn = { bx, by, btnW, btnH };

            Color bgCol = { 200, 170, 100, 200 };
            if (kHwAnswered) {
                if (i == we.correct)         bgCol = { 60, 160, 60, 230 };
                else if (i == kHwSelected)   bgCol = { 180, 60, 40, 230 };
            } else if (CheckCollisionPointRec(mouse, btn)) {
                bgCol = { 220, 190, 120, 230 };
            }

            DrawRectangleRounded({ bx-2, by-2, btnW+4, btnH+4 }, 0.2f, 6, { 140, 100, 30, 180 });
            DrawRectangleRounded(btn, 0.2f, 6, bgCol);
            DrawWrappedText(we.options[i], (int)(bx + 10), (int)(by + btnH/2 - 14),
                (int)(btnW - 20), 14,
                (kHwAnswered && i == we.correct) ? Color{255,255,255,255} : Color{60,35,8,255});

            if (!kHwAnswered && CheckCollisionPointRec(mouse, btn) && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
                kHwSelected = i;
                kHwAnswered = true;
                if (i == we.correct) kHwCorrect++;
                else                 kHwWrong++;
            }
        }

        if (kHwAnswered) {
            const char* msg = (kHwSelected == we.correct) ? "Correct!" : "Wrong again!";
            Color msgCol    = (kHwSelected == we.correct) ? Color{60,160,60,255} : Color{180,60,40,255};
            DrawText(msg, (int)(leftX + 10), (int)(bookY + bookH - 90), 24, msgCol);

            if (kHwSelected != we.correct) {
                char cl[128];
                sprintf_s(cl, sizeof(cl), "Correct: %s", we.options[we.correct]);
                DrawText(cl, (int)(leftX + 10), (int)(bookY + bookH - 60), 16, { 60,140,60,255 });
            }

            const char* nextTxt = (kHwCurrent + 1 < kHwCount) ? "ENTER - Next" : "ENTER - Finish";
            DrawText(nextTxt, (int)(leftX + 10), (int)(bookY + bookH - 32), 15, { 100,65,15,200 });

            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                kHwCurrent++;
                kHwSelected = -1;
                kHwAnswered = false;
                if (kHwCurrent >= kHwCount) kHwDone = true;
            }
        }

        char scoreBar[48];
        sprintf_s(scoreBar, sizeof(scoreBar), "Correct: %d  Wrong: %d", kHwCorrect, kHwWrong);
        DrawText(scoreBar, (int)(bookX + 14), (int)(bookY + bookH - 20), 14, { 100,65,15,180 });

        if (IsKeyPressed(KEY_ESCAPE)) kState = KS_SUBJECT_SELECT;
        return;
    }

    // ── Revise screen ─────────────────────────────────────────────────────────
    if (kState == KS_REVISE) {
        float bookW = screenW * 0.90f;
        float bookH = screenH * 0.88f;
        float bookX = cx - bookW / 2.0f;
        float bookY = cy - bookH / 2.0f;

        DrawRectangle(0, 0, screenW, screenH, { 0, 0, 0, 160 });
        DrawBookBackground(bookX, bookY, bookW, bookH);

        float pageW = bookW / 2.0f - 20;
        float leftX = bookX + 14;
        float rightX = bookX + bookW / 2.0f + 6;

        const char* title = "Revision Summary";
        DrawText(title, (int)(cx - MeasureText(title, 26) / 2), (int)(bookY + 16), 26, { 80, 50, 10, 255 });

        DrawRectangle((int)(leftX), (int)(bookY + 54), (int)(pageW), 2, { 160, 120, 60, 160 });
        DrawRectangle((int)(rightX), (int)(bookY + 54), (int)(pageW), 2, { 160, 120, 60, 160 });

        float leftY  = bookY + 66;
        float rightY = bookY + 66;

        for (int i = 0; i < NUM_SUBJECTS; i++) {
            float* colY = (i < 3) ? &leftY : &rightY;
            float   colX = (i < 3) ? leftX : rightX;

            Color nameCol = !subjectTested[i]  ? Color{140,140,140,200} :
                            wrongCounts[i] == 0 ? Color{60,160,60,255} :
                                                  Color{180,80,40,255};

            DrawText(subjectNames[i], (int)(colX + 8), (int)(*colY), 18, nameCol);
            *colY += 26;

            if (!subjectTested[i]) {
                DrawText("Not tested yet", (int)(colX + 16), (int)(*colY), 14, { 140,140,140,180 });
                *colY += 22;
            } else if (wrongCounts[i] == 0) {
                DrawText("All correct!", (int)(colX + 16), (int)(*colY), 14, { 60,160,60,220 });
                *colY += 22;
            } else {
                char wline[64];
                sprintf_s(wline, sizeof(wline), "%d wrong answers", wrongCounts[i]);
                DrawText(wline, (int)(colX + 16), (int)(*colY), 14, { 180,80,40,220 });
                *colY += 22;

                for (int w = 0; w < wrongCounts[i]; w++) {
                    DrawWrappedText(wrongAnswers[i][w].text, (int)(colX + 24),
                        (int)(*colY), (int)(pageW - 34), 12, { 80,50,10,200 });
                    *colY += 20;
                    char ans[128];
                    sprintf_s(ans, sizeof(ans), "Correct: %s", wrongAnswers[i][w].options[wrongAnswers[i][w].correct]);
                    DrawText(ans, (int)(colX + 28), (int)(*colY), 12, { 60,140,60,200 });
                    *colY += 20;
                }
            }
            *colY += 10;
        }

        Rectangle backBtn = { cx - 90, bookY + bookH - 56, 180, 44 };
        if (DrawKingdomBtn(backBtn, "BACK", mouse, { 120,80,20,220 }, { 160,110,30,255 }))
            kState = KS_MAIN;

        if (IsKeyPressed(KEY_ESCAPE)) kState = KS_MAIN;
        return;
    }
}
