#define _CRT_SECURE_NO_WARNINGS
#pragma warning(disable: 6053)
#pragma warning(disable: 6386)
#include "enum.h"
#include "screens.h"
#include "screen.h"
#include "raylib.h"
#include <stdio.h>
#include <cstdio>
#include <string.h>
#include <stdlib.h>
#include <time.h>

struct WrongEntry {
    char  text[256];
    char  options[4][128];
    int   correct;
    int   playerAnswer;
};
WrongEntry wrongAnswers[5][15];
int        wrongCounts[5] = { 0, 0, 0, 0, 0 };
bool       subjectTested[5] = { false, false, false, false, false };
int        testCorrectCounts[5] = { 0, 0, 0, 0, 0 };

#define NUM_SUBJECTS 5
#define MAX_WRONG    15

extern int  screenW;
extern int  screenH;

extern bool maths;
extern bool chemistry;
extern bool geography;
extern bool biology;
extern bool literature;

struct Question {
    char* text;
    char* options[4];
    int   correct;
};

#define MAX_Q 15

static Question loadedQuestions[NUM_SUBJECTS][MAX_Q];
static bool     questionsLoaded[NUM_SUBJECTS] = { false,false,false,false,false };

static const char* subjectFiles[NUM_SUBJECTS] = {
    "questions_maths.txt",
    "questions_chemistry.txt",
    "questions_geography.txt",
    "questions_biology.txt",
    "questions_literature.txt"
};

static bool ReadLine(FILE* f, char* buf, int bufSize) {
    while (true) {
        if (!fgets(buf, bufSize, f)) return false;
        int len = static_cast<int>(strlen(buf));
        while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) buf[--len] = '\0';
        if (len > 0) return true;
    }
}

static void FreeSubjectQuestions(int subIdx) {
    for (int i = 0; i < MAX_Q; i++) {
        free(loadedQuestions[subIdx][i].text);
        loadedQuestions[subIdx][i].text = nullptr;
        for (int o = 0; o < 4; o++) {
            free(loadedQuestions[subIdx][i].options[o]);
            loadedQuestions[subIdx][i].options[o] = nullptr;
        }
    }
    questionsLoaded[subIdx] = false;
}

static bool LoadSubjectQuestions(int subIdx) {
    if (questionsLoaded[subIdx]) return true;

    FreeSubjectQuestions(subIdx);

    FILE* f = fopen(subjectFiles[subIdx], "r");
    if (!f) return false;

    char buf[512];
    for (int q = 0; q < MAX_Q; q++) {
        if (!ReadLine(f, buf, sizeof(buf))) break;
        loadedQuestions[subIdx][q].text = _strdup(buf);

        for (int o = 0; o < 4; o++) {
            if (!ReadLine(f, buf, sizeof(buf))) buf[0] = '\0';
            loadedQuestions[subIdx][q].options[o] = _strdup(buf);
        }

        if (!ReadLine(f, buf, sizeof(buf))) buf[0] = '0';
        loadedQuestions[subIdx][q].correct = atoi(buf);
    }

    fclose(f);
    questionsLoaded[subIdx] = true;
    return true;
}

static const char* GetGrade(int correct) {
    if (correct >= 14) return "A";
    if (correct >= 11) return "B";
    if (correct >= 8)  return "C";
    if (correct >= 5)  return "D";
    return "F";
}

static Color GetGradeColor(const char* grade) {
    if (grade[0] == 'A') return LIME;
    if (grade[0] == 'B') return SKYBLUE;
    if (grade[0] == 'C') return YELLOW;
    if (grade[0] == 'D') return ORANGE;
    return RED;
}

static Question* clsQuestions = nullptr;
static int       clsOrder[MAX_Q];
static int       clsPlayerAnswers[MAX_Q + 1];
static int       clsCurrent = 0;
static int       clsCorrect = 0;
static int       clsWrong = 0;
static int       clsSelected = -1;
static bool      clsAnswered = false;
static bool      clsShowScore = false;
static bool      clsInited = false;
static int       clsScoreScroll = 0;

static Texture2D clsBg;
static bool      clsBgLoaded = false;

static void ShuffleOrder() {
    for (int i = 0; i < MAX_Q; i++) clsOrder[i] = i;
    for (int i = MAX_Q - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = clsOrder[i]; clsOrder[i] = clsOrder[j]; clsOrder[j] = tmp;
    }
}

static void InitClassroom() {
    srand(static_cast<unsigned int>(time(nullptr)));

    int subIdx = maths ? 0 :
        chemistry ? 1 :
        geography ? 2 :
        biology ? 3 : 4;

    if (!LoadSubjectQuestions(subIdx)) {
        LoadSubjectQuestions(0);
        subIdx = 0;
    }

    clsQuestions = loadedQuestions[subIdx];

    ShuffleOrder();
    clsCurrent = 0;
    clsCorrect = 0;
    clsWrong = 0;
    clsSelected = -1;
    clsAnswered = false;
    clsShowScore = false;
    clsScoreScroll = 0;
    clsInited = true;
    for (int i = 0; i < MAX_Q; i++) clsPlayerAnswers[i] = -1;
}

static void DrawWrappedText(const char* text, int x, int y, int maxW, int fs, Color col) {
    char buf[512];
    strcpy_s(buf, sizeof(buf), text);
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
                strcpy_s(line, sizeof(line), word);
            }
            else {
                strcpy_s(line, sizeof(line), test);
            }
            if (c == ' ') strcat_s(line, sizeof(line), " ");
            word[0] = '\0';
            if (c == '\0') break;
        }
        else {
            int len = static_cast<int>(strlen(word));
            word[len] = c;
            word[len + 1] = '\0';
        }
        i++;
    }
    if (strlen(line) > 0) DrawText(line, x, lineY, fs, col);
}

void DrawClassroom(Screen& currentScreen) {
    if (!clsBgLoaded) {
        clsBg = LoadTexture("assets/classroom-background.png");
        clsBgLoaded = true;
    }
    if (!clsInited) InitClassroom();

    float cx = screenW / 2.0f;
    float cy = screenH / 2.0f;

    DrawTexturePro(clsBg,
        { 0, 0, static_cast<float>(clsBg.width), static_cast<float>(clsBg.height) },
        { 0, 0, static_cast<float>(screenW), static_cast<float>(screenH) },
        { 0, 0 }, 0.0f, WHITE);

    if (clsShowScore) {
        float panW = screenW * 0.85f;
        float panH = screenH * 0.90f;
        float panX = cx - panW / 2.0f;
        float panY = cy - panH / 2.0f;

        DrawRectangle(0, 0, screenW, screenH, { 0, 0, 0, 200 });
        DrawRectangleRounded({ panX - 4, panY - 4, panW + 8, panH + 8 }, 0.1f, 8, { 80, 140, 80, 255 });
        DrawRectangleRounded({ panX, panY, panW, panH }, 0.1f, 8, { 25, 35, 25, 245 });

        const char* title = "ACADEMIC RESULTS";
        DrawText(title, static_cast<int>(cx - MeasureText(title, 28) / 2), static_cast<int>(panY + 25), 28, { 200, 255, 200, 255 });

        const char* gradeStr = GetGrade(clsCorrect);
        Color gCol = GetGradeColor(gradeStr);

        DrawCircleV({ panX + 120, panY + 115 }, 70, { 40, 65, 40, 255 });
        DrawCircleLines(static_cast<int>(panX + 120), static_cast<int>(panY + 115), 70, gCol);
        DrawCircleLines(static_cast<int>(panX + 120), static_cast<int>(panY + 115), 66, Fade(gCol, 0.3f));
        DrawText("GRADE", static_cast<int>(panX + 120 - MeasureText("GRADE", 18) / 2), static_cast<int>(panY + 65), 18, LIGHTGRAY);
        DrawText(gradeStr, static_cast<int>(panX + 120 - MeasureText(gradeStr, 70) / 2), static_cast<int>(panY + 85), 70, gCol);

        char correctStr[32], wrongStr[32];
        sprintf_s(correctStr, "Correct: %d / %d", clsCorrect, MAX_Q);
        sprintf_s(wrongStr, "Errors: %d", clsWrong);
        DrawText(correctStr, static_cast<int>(panX + 220), static_cast<int>(panY + 90), 22, LIME);
        DrawText(wrongStr, static_cast<int>(panX + 220), static_cast<int>(panY + 125), 22, RED);

        DrawRectangle(static_cast<int>(panX + 40), static_cast<int>(panY + 195), static_cast<int>(panW - 80), 2, { 100, 150, 100, 100 });

        float listY = panY + 215;
        float listH = panH - 300;
        float itemH = 85.0f;
        float totalH = MAX_Q * itemH;
        float maxScroll = totalH > listH ? totalH - listH : 0;

        clsScoreScroll -= static_cast<int>(GetMouseWheelMove() * 40);
        if (clsScoreScroll < 0) clsScoreScroll = 0;
        if (clsScoreScroll > static_cast<int>(maxScroll)) clsScoreScroll = static_cast<int>(maxScroll);

        BeginScissorMode(static_cast<int>(panX + 20), static_cast<int>(listY), static_cast<int>(panW - 40), static_cast<int>(listH));
        for (int i = 0; i < MAX_Q; i++) {
            Question& q = clsQuestions[clsOrder[i]];
            int       playerAns = clsPlayerAnswers[i];
            bool      correct = (playerAns == q.correct);
            float     iy = listY + i * itemH - clsScoreScroll;

            DrawRectangleRounded({ panX + 40, iy, panW - 80, itemH - 10 }, 0.15f, 6,
                correct ? Color{ 35,75,35,180 } : Color{ 75,35,35,180 });
            DrawRectangleLinesEx({ panX + 40, iy, panW - 80, itemH - 10 }, 1,
                correct ? Color{ 100,220,100,100 } : Color{ 220,100,100,100 });

            char qNumLabel[16];
            sprintf_s(qNumLabel, "Q%d:", i + 1);
            DrawText(qNumLabel, static_cast<int>(panX + 55), static_cast<int>(iy + 15), 18, correct ? LIME : RED);
            DrawWrappedText(q.text, static_cast<int>(panX + 105), static_cast<int>(iy + 15), static_cast<int>(panW - 160), 16, WHITE);

            char resTxt[256];
            if (correct)
                sprintf_s(resTxt, "PASS: %s", q.options[q.correct]);
            else if (playerAns < 0)
                sprintf_s(resTxt, "SKIPPED! Correct: %s", q.options[q.correct]);
            else
                sprintf_s(resTxt, "FAIL: Your '%s' -> Correct '%s'", q.options[playerAns], q.options[q.correct]);

            DrawText(resTxt, static_cast<int>(panX + 105), static_cast<int>(iy + 53), 15,
                correct ? Color{ 160,255,160,200 } : Color{ 255,160,160,200 });
        }
        EndScissorMode();

        float btnW = 240.0f, btnH = 55.0f;
        Rectangle backBtn = { cx - btnW / 2.0f, panY + panH - 75, btnW, btnH };
        Vector2   mouse = GetMousePosition();
        bool      hover = CheckCollisionPointRec(mouse, backBtn);

        DrawRectangleRounded(backBtn, 0.4f, 8, hover ? Color{ 70,200,90,255 } : Color{ 50,150,60,255 });
        DrawRectangleLinesEx(backBtn, 2, WHITE);
        const char* backTxt = "RETURN TO MAP";
        DrawText(backTxt, static_cast<int>(cx - MeasureText(backTxt, 22) / 2), static_cast<int>(backBtn.y + 16), 22, WHITE);

        if ((hover && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) || IsKeyPressed(KEY_ESCAPE)) {
            clsInited = false;
            currentScreen = GAME;
        }
        return;
    }

    float bbX = screenW * 0.04f, bbY = screenH * 0.10f;
    float bbW = screenW * 0.58f, bbH = screenH * 0.38f;
    float sbX = screenW * 0.60f, sbY = screenH * 0.50f;
    float sbW = screenW * 0.32f, sbH = screenH * 0.33f;

    Question& q = clsQuestions[clsOrder[clsCurrent]];
    Vector2   mouse = GetMousePosition();

    char qNum[32];
    sprintf_s(qNum, sizeof(qNum), "Question %d / %d", clsCurrent + 1, MAX_Q);
    DrawText(qNum, static_cast<int>(bbX + bbW / 2 - MeasureText(qNum, 16) / 2), static_cast<int>(bbY + 45), 16, { 180, 230, 180, 220 });
    DrawWrappedText(q.text, static_cast<int>(bbX + 50), static_cast<int>(bbY + 70), static_cast<int>(bbW - 100), 18, { 240, 240, 200, 255 });

    if (clsAnswered) {
        const char* msg = (clsSelected == q.correct) ? "CORRECT!" : "WRONG!";
        Color       msgCol = (clsSelected == q.correct) ? Color{ 100,255,100,255 } : Color{ 255,120,120,255 };
        DrawText(msg, static_cast<int>(bbX + bbW / 2 - MeasureText(msg, 32) / 2), static_cast<int>(bbY + bbH - 75), 32, msgCol);

        if (clsSelected != q.correct) {
            char cl[128];
            sprintf_s(cl, sizeof(cl), "Correct Answer: %s", q.options[q.correct]);
            DrawText(cl, static_cast<int>(bbX + bbW / 2 - MeasureText(cl, 18) / 2), static_cast<int>(bbY + bbH - 36), 18, { 180,255,180,255 });
        }

        const char* nextTxt = (clsCurrent + 1 < MAX_Q) ? "Press [ENTER] for Next" : "Press [ENTER] for Results";
        DrawText(nextTxt, static_cast<int>(bbX + bbW / 2 - MeasureText(nextTxt, 16) / 2), static_cast<int>(bbY + bbH - 12), 16, { 200,200,160,200 });

        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            clsCurrent++;
            clsSelected = -1;
            clsAnswered = false;

            if (clsCurrent >= MAX_Q) {
                clsShowScore = true;

                int subIdx = maths ? 0 : chemistry ? 1 : geography ? 2 : biology ? 3 : 4;
                subjectTested[subIdx] = true;
                testCorrectCounts[subIdx] = clsCorrect;

                wrongCounts[subIdx] = 0;
                for (int i = 0; i < MAX_Q; i++) {
                    if (clsPlayerAnswers[i] != clsQuestions[clsOrder[i]].correct &&
                        clsPlayerAnswers[i] != -1)
                    {
                        int wi = wrongCounts[subIdx];
                        if (wi < MAX_WRONG) {
                            Question& src = clsQuestions[clsOrder[i]];

                            strncpy_s(wrongAnswers[subIdx][wi].text,
                                sizeof(wrongAnswers[subIdx][wi].text),
                                src.text, _TRUNCATE);

                            wrongAnswers[subIdx][wi].correct = src.correct;
                            wrongAnswers[subIdx][wi].playerAnswer = clsPlayerAnswers[i];

                            for (int o = 0; o < 4; o++) {
                                strncpy_s(wrongAnswers[subIdx][wi].options[o],
                                    sizeof(wrongAnswers[subIdx][wi].options[o]),
                                    src.options[o], _TRUNCATE);
                            }
                            wrongCounts[subIdx]++;
                        }
                    }
                }
            }
        }
    }

    float btnW = sbW * 0.48f, btnH = sbH * 0.44f;
    float gapX = sbW * 0.04f, gapY = sbH * 0.08f;

    for (int i = 0; i < 4; i++) {
        int   col = i % 2, row = i / 2;
        float bx = sbX + col * (btnW + gapX);
        float by = sbY + row * (btnH + gapY);
        Rectangle btn = { bx, by, btnW, btnH };

        Color bgCol = { 20, 80, 30, 200 };
        if (clsAnswered) {
            if (i == q.correct)        bgCol = { 30, 160, 40, 230 };
            else if (i == clsSelected) bgCol = { 160, 30, 30, 230 };
        }
        else if (CheckCollisionPointRec(mouse, btn)) {
            bgCol = { 40, 130, 50, 230 };
        }

        DrawRectangleRounded({ bx - 2, by - 2, btnW + 4, btnH + 4 }, 0.2f, 6, { 60,120,60,180 });
        DrawRectangleRounded(btn, 0.2f, 6, bgCol);

        int fs = 14;
        DrawWrappedText(q.options[i], static_cast<int>(bx + 10), static_cast<int>(by + btnH / 2 - fs),
            static_cast<int>(btnW - 20), fs,
            (clsAnswered && i == q.correct) ? Color{ 200,255,200,255 } : WHITE);

        if (!clsAnswered && clsCurrent < MAX_Q &&
            CheckCollisionPointRec(mouse, btn) &&
            IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            clsSelected = i;
            clsAnswered = true;
            clsPlayerAnswers[clsCurrent] = i;
            if (i == q.correct) clsCorrect++;
            else                clsWrong++;
        }
    }
}