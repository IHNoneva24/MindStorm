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

struct WrongEntry { const char* text; const char* options[4]; int correct; int playerAnswer; };
WrongEntry wrongAnswers[5][15];
int        wrongCounts[5] = { 0, 0, 0, 0, 0 };
bool       subjectTested[5] = { false, false, false, false, false };

#define NUM_SUBJECTS 5
#define MAX_WRONG    15

extern int screenW;
extern int screenH;

extern bool maths;
extern bool chemistry;
extern bool geography;
extern bool biology;
extern bool literature;

struct Question {
    const char* text;
    const char* options[4];
    int         correct;
};

// --- GRADING LOGIC FUNCTIONS ---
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

// --- QUESTIONS DATA ---
static Question mathsQ[] = {
    { "What is 12 x 12?",                          {"132", "144", "154", "124" },                     1 },
    { "What is the square root of 81?",            { "7", "8", "9", "10" },                           2 },
    { "What is 15% of 200?",                       { "25", "30", "35", "40" },                        1 },
    { "How many sides does a hexagon have?",       { "5", "6", "7", "8" },                            1 },
    { "What is 2 to the power of 8?",              {"128", "256", "512", "64" },                      1 },
    { "What is the value of Pi (2 dp)?",           { "3.12", "3.14", "3.16", "3.18" },                1 },
    { "What is 7 x 8?",                            { "54", "56", "58", "60" },                        1 },
    { "What is 100 divided by 4?",                 { "20", "25", "30", "40" },                        1 },
    { "What is the area of a 5x5 square?",         { "10", "20", "25", "30" },                        2 },
    { "What is 3 cubed?",                          { "9", "18", "27", "36" },                         2 },
    { "Sum of angles in a triangle?",              { "90", "180", "270", "360" },                     1 },
    { "What is 144 divided by 12?",                { "10", "11", "12", "13" },                        2 },
    { "What is the next prime after 7?",           { "8", "9", "10", "11" },                          3 },
    { "What is 20% of 500?",                       { "50", "75", "100", "125" },                      2 },
    { "How many degrees in a right angle?",        { "45", "60", "90", "180" },                       2 },
};

static Question chemistryQ[] = {
    { "What is the symbol for Gold?",              { "Go", "Gd", "Au", "Ag" },                        2 },
    { "What is H2O?",                              { "Oxygen", "Hydrogen", "Water", "Salt" },         2 },
    { "How many protons does Carbon have?",        { "4", "6", "8", "12" },                           1 },
    { "Atomic number of Oxygen?",                  { "6", "7", "8", "9" },                            2 },
    { "What is NaCl?",                             { "Sugar", "Salt", "Acid", "Base" },               1 },
    { "What gas do plants absorb?",                { "Oxygen", "Nitrogen", "CO2", "Argon" },          2 },
    { "What is the symbol for Iron?",              { "Ir", "In", "Fe", "Fr" },                        2 },
    { "What is the pH of pure water?",             { "5", "6", "7", "8" },                            2 },
    { "Which gas makes up most of air?",           { "Oxygen", "CO2", "Nitrogen", "Argon" },          2 },
    { "What is the symbol for Sodium?",            { "So", "Sd", "Sn", "Na" },                        3 },
    { "What is the lightest element?",             { "Helium", "Hydrogen", "Lithium", "Carbon" },     1 },
    { "Chemical formula for salt?",                { "NaOH", "NaCl", "Na2O", "NaF" },                 1 },
    { "Elements in the periodic table?",           { "108", "112", "118", "124" },                    2 },
    { "What is the symbol for Potassium?",         { "Po", "Pt", "K", "Ks" },                         2 },
    { "What is dry ice made of?",                  { "Frozen water", "Frozen CO2", "Frozen N2", "Frozen O2" }, 1 },
};

static Question geographyQ[] = {
    { "What is the capital of France?",            { "Lyon", "Paris", "Marseille", "Nice" },          1 },
    { "What is the longest river?",                { "Amazon", "Mississippi", "Nile", "Yangtze" },    2 },
    { "What is the largest continent?",            { "Africa", "Americas", "Asia", "Europe" },        2 },
    { "Most populated country?",                   { "USA", "India", "China", "Russia" },             2 },
    { "How many continents are there?",            { "5", "6", "7", "8" },                            2 },
    { "What is the capital of Japan?",             { "Osaka", "Seoul", "Beijing", "Tokyo" },          3 },
    { "What ocean is the largest?",                { "Atlantic", "Indian", "Arctic", "Pacific" },     3 },
    { "What is the capital of Australia?",         { "Sydney", "Melbourne", "Canberra", "Perth" },    2 },
    { "Which country has the Amazon?",             { "Argentina", "Colombia", "Brazil", "Peru" },     2 },
    { "What is the smallest country?",             { "Monaco", "Nauru", "Vatican", "Tuvalu" },        2 },
    { "What is the capital of Brazil?",            { "Sao Paulo", "Rio", "Brasilia", "Salvador" },    2 },
    { "What is the tallest mountain?",             { "K2", "Kangchenjunga", "Everest", "Lhotse" },    2 },
    { "What is the largest desert?",               { "Sahara", "Arabian", "Antarctic", "Gobi" },      2 },
    { "Where is the Eiffel Tower?",                { "Italy", "Spain", "France", "Belgium" },         2 },
    { "What is the capital of Canada?",            { "Toronto", "Vancouver", "Montreal", "Ottawa" },  3 },
};

static Question biologyQ[] = {
    { "Bones in the adult body?",                  { "196", "206", "216", "226" },                    1 },
    { "Powerhouse of the cell?",                   { "Nucleus", "Ribosome", "Mitochondria", "Golgi"}, 2 },
    { "Universal blood donor type?",               { "A", "B", "AB", "O" },                           3 },
    { "Chambers in the heart?",                    { "2", "3", "4", "5" },                            2 },
    { "What is the largest organ?",                { "Heart", "Brain", "Liver", "Skin" },             3 },
    { "What carries oxygen in blood?",             { "Plasma", "Platelets", "Red cells", "White cells" }, 2 },
    { "Human chromosome count?",                   { "23", "44", "46", "48" },                        2 },
    { "What is the study of plants?",              { "Zoology", "Botany", "Ecology", "Geology" },     1 },
    { "What organ produces insulin?",              { "Liver", "Kidney", "Pancreas", "Stomach" },      2 },
    { "Smallest bone in the body?",                { "Stapes", "Malleus", "Incus", "Femur" },         0 },
    { "How many teeth does an adult have?",        { "28", "30", "32", "34" },                        2 },
    { "Scientific name for humans?",               { "Homo habilis", "Homo sapiens", "Homo erectus", "Homo neanderthal" }, 1 },
    { "Time for blood to circulate?",              { "15 sec", "30 sec", "1 min", "2 min" },          2 },
    { "Fluid part of blood?",                      { "Serum", "Plasma", "Lymph", "Bile" },            1 },
    { "Which organ filters blood?",                { "Heart", "Liver", "Kidneys", "Lungs" },          2 },
};

static Question literatureQ[] = {
    { "Who wrote Romeo and Juliet?",               { "Dickens", "Shakespeare", "Austen", "Chaucer" }, 1 },
    { "Who wrote 1984?",                           { "Huxley", "Orwell", "Kafka", "Tolkien" },        1 },
    { "First Harry Potter book?",                  { "Chamber of Secrets", "Philosopher's Stone", "Prisoner of Azkaban", "Goblet of Fire" }, 1 },
    { "Who wrote The Odyssey?",                    { "Virgil", "Sophocles", "Homer", "Plato" },       2 },
    { "Who wrote Pride and Prejudice?",            { "Bronte", "Austen", "Eliot", "Shelley" },        1 },
    { "Who wrote The Great Gatsby?",               { "Hemingway", "Fitzgerald", "Faulkner", "Steinbeck" }, 1 },
    { "Language of Don Quixote?",                  { "Portuguese", "French", "Spanish", "Italian" },  2 },
    { "Who wrote Hamlet?",                         { "Marlowe", "Jonson", "Shakespeare", "Milton" },  2 },
    { "Who wrote Moby Dick?",                      { "Twain", "Melville", "Poe", "Hawthorne" },       1 },
    { "Who wrote The Divine Comedy?",              { "Petrarch", "Dante", "Boccaccio", "Virgil" },    1 },
    { "Who wrote Frankenstein?",                   { "Austen", "Shelley", "Bronte", "Stoker" },       1 },
    { "Who wrote The Canterbury Tales?",           { "Shakespeare", "Milton", "Chaucer", "Donne" },   2 },
    { "Who wrote Dracula?",                        { "Poe", "Stoker", "Shelley", "Wilde" },           1 },
    { "Who wrote War and Peace?",                  { "Dostoevsky", "Chekhov", "Tolstoy", "Pushkin" }, 2 },
    { "Who wrote The Iliad?",                      { "Virgil", "Sophocles", "Plato", "Homer" },       3 },
};

#define MAX_Q 15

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
    srand((unsigned int)time(nullptr));
    if (maths)      clsQuestions = mathsQ;
    else if (chemistry)  clsQuestions = chemistryQ;
    else if (geography)  clsQuestions = geographyQ;
    else if (biology)    clsQuestions = biologyQ;
    else if (literature) clsQuestions = literatureQ;
    else                 clsQuestions = mathsQ;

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
                line[strlen(line)] = '\0';
            }
            else {
                strcpy_s(line, sizeof(line), test);
            }
            if (c == ' ') strcat_s(line, sizeof(line), " ");
            word[0] = '\0';
            if (c == '\0') break;
        }
        else {
            int len = (int)strlen(word);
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
        { 0, 0, (float)clsBg.width, (float)clsBg.height },
        { 0, 0, (float)screenW, (float)screenH },
        { 0, 0 }, 0.0f, WHITE);

    if (clsShowScore) {
        float panW = screenW * 0.85f;
        float panH = screenH * 0.90f;
        float panX = cx - panW / 2.0f;
        float panY = cy - panH / 2.0f;

        // Background Overlay
        DrawRectangle(0, 0, screenW, screenH, { 0, 0, 0, 200 });

        // Outer Panel Styling
        DrawRectangleRounded({ panX - 4, panY - 4, panW + 8, panH + 8 }, 0.1f, 8, { 80, 140, 80, 255 }); // Border
        DrawRectangleRounded({ panX, panY, panW, panH }, 0.1f, 8, { 25, 35, 25, 245 }); // Main Glass

        // Header
        const char* title = "ACADEMIC RESULTS";
        DrawText(title, (int)(cx - MeasureText(title, 28) / 2), (int)(panY + 25), 28, { 200, 255, 200, 255 });

        // --- NEW GRADE STAMP DESIGN ---
        const char* gradeStr = GetGrade(clsCorrect);
        Color gCol = GetGradeColor(gradeStr);

        // Circular Grade Backdrop
        DrawCircleV({ panX + 120, panY + 115 }, 70, { 40, 65, 40, 255 });
        DrawCircleLines((int)(panX + 120), (int)(panY + 115), 70, gCol);
        DrawCircleLines((int)(panX + 120), (int)(panY + 115), 66, Fade(gCol, 0.3f));

        DrawText("GRADE", (int)(panX + 120 - MeasureText("GRADE", 18) / 2), (int)(panY + 65), 18, LIGHTGRAY);
        DrawText(gradeStr, (int)(panX + 120 - MeasureText(gradeStr, 70) / 2), (int)(panY + 85), 70, gCol);

        // Score Statistics Block
        char correctStr[32], wrongStr[32];
        sprintf_s(correctStr, "Correct: %d / %d", clsCorrect, MAX_Q);
        sprintf_s(wrongStr, "Errors: %d", clsWrong);

        DrawText(correctStr, (int)(panX + 220), (int)(panY + 90), 22, LIME);
        DrawText(wrongStr, (int)(panX + 220), (int)(panY + 125), 22, RED);

        // Divider
        DrawRectangle((int)(panX + 40), (int)(panY + 195), (int)(panW - 80), 2, { 100, 150, 100, 100 });

        // Scrollable Question List
        float listY = panY + 215;
        float listH = panH - 300;
        float itemH = 85.0f;
        float totalH = MAX_Q * itemH;
        float maxScroll = totalH > listH ? totalH - listH : 0;

        clsScoreScroll -= (int)(GetMouseWheelMove() * 40);
        if (clsScoreScroll < 0) clsScoreScroll = 0;
        if (clsScoreScroll > (int)maxScroll) clsScoreScroll = (int)maxScroll;

        BeginScissorMode((int)(panX + 20), (int)listY, (int)(panW - 40), (int)listH);
        for (int i = 0; i < MAX_Q; i++) {
            Question& q = clsQuestions[clsOrder[i]];
            int playerAns = clsPlayerAnswers[i];
            bool correct = (playerAns == q.correct);
            float iy = listY + i * itemH - clsScoreScroll;

            // Question Card Background
            DrawRectangleRounded({ panX + 40, iy, panW - 80, itemH - 10 }, 0.15f, 6, correct ? Color{ 35, 75, 35, 180 } : Color{ 75, 35, 35, 180 });
            DrawRectangleLinesEx({ panX + 40, iy, panW - 80, itemH - 10 }, 1, correct ? Color{ 100, 220, 100, 100 } : Color{ 220, 100, 100, 100 });

            char qNumLabel[16];
            sprintf_s(qNumLabel, "Q%d:", i + 1);
            DrawText(qNumLabel, (int)(panX + 55), (int)(iy + 15), 18, correct ? LIME : RED);

            DrawWrappedText(q.text, (int)(panX + 105), (int)(iy + 15), (int)(panW - 160), 16, WHITE);

            char resTxt[256];
            if (correct) sprintf_s(resTxt, "PASS: %s", q.options[q.correct]);
            else if (playerAns < 0) sprintf_s(resTxt, "SKIPPED! Correct: %s", q.options[q.correct]);
            else sprintf_s(resTxt, "FAIL: Your '%s' -> Correct '%s'", q.options[playerAns], q.options[q.correct]);

            DrawText(resTxt, (int)(panX + 105), (int)(iy + 53), 15, correct ? Color{ 160, 255, 160, 200 } : Color{ 255, 160, 160, 200 });
        }
        EndScissorMode();

        // Continue Button
        float btnW = 240.0f, btnH = 55.0f;
        Rectangle backBtn = { cx - btnW / 2.0f, panY + panH - 75, btnW, btnH };
        Vector2 mouse = GetMousePosition();
        bool hover = CheckCollisionPointRec(mouse, backBtn);

        DrawRectangleRounded(backBtn, 0.4f, 8, hover ? Color{ 70, 200, 90, 255 } : Color{ 50, 150, 60, 255 });
        DrawRectangleLinesEx(backBtn, 2, WHITE);

        const char* backTxt = "RETURN TO MAP";
        DrawText(backTxt, (int)(cx - MeasureText(backTxt, 22) / 2), (int)(backBtn.y + 16), 22, WHITE);

        if ((hover && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) || IsKeyPressed(KEY_ESCAPE)) {
            clsInited = false;
            currentScreen = GAME;
        }
        return;
    }

    // --- MAIN QUIZ RENDERING (KEEP EXISTING LOGIC) ---
    float bbX = screenW * 0.04f, bbY = screenH * 0.10f;
    float bbW = screenW * 0.58f, bbH = screenH * 0.38f;
    float sbX = screenW * 0.60f, sbY = screenH * 0.50f;
    float sbW = screenW * 0.32f, sbH = screenH * 0.33f;

    Question& q = clsQuestions[clsOrder[clsCurrent]];
    Vector2 mouse = GetMousePosition();

    char qNum[32];
    sprintf_s(qNum, sizeof(qNum), "Question %d / %d", clsCurrent + 1, MAX_Q);
    DrawText(qNum, (int)(bbX + bbW / 2 - MeasureText(qNum, 16) / 2), (int)(bbY + 45), 16, { 180, 230, 180, 220 });

    DrawWrappedText(q.text, (int)(bbX + 50), (int)(bbY + 70), (int)(bbW - 100), 18, { 240, 240, 200, 255 });

    if (clsAnswered) {
        const char* msg = (clsSelected == q.correct) ? "CORRECT!" : "WRONG!";
        Color msgCol = (clsSelected == q.correct) ? Color{ 100,255,100,255 } : Color{ 255,120,120,255 };
        DrawText(msg, (int)(bbX + bbW / 2 - MeasureText(msg, 32) / 2), (int)(bbY + bbH - 75), 32, msgCol);

        if (clsSelected != q.correct) {
            char cl[128];
            sprintf_s(cl, sizeof(cl), "Correct Answer: %s", q.options[q.correct]);
            DrawText(cl, (int)(bbX + bbW / 2 - MeasureText(cl, 18) / 2), (int)(bbY + bbH - 36), 18, { 180, 255, 180, 255 });
        }

        const char* nextTxt = (clsCurrent + 1 < MAX_Q) ? "Press [ENTER] for Next" : "Press [ENTER] for Results";
        DrawText(nextTxt, (int)(bbX + bbW / 2 - MeasureText(nextTxt, 16) / 2), (int)(bbY + bbH - 12), 16, { 200, 200, 160, 200 });

        // Update Global records for Kingdom Revision
        int subIdx = maths ? 0 : chemistry ? 1 : geography ? 2 : biology ? 3 : 4;
        subjectTested[subIdx] = true;
        wrongCounts[subIdx] = 0;
        for (int i = 0; i <= clsCurrent; i++) {
            if (clsPlayerAnswers[i] != clsQuestions[clsOrder[i]].correct && clsPlayerAnswers[i] != -1) {
                int wi = wrongCounts[subIdx];
                if (wi < MAX_WRONG) {
                    wrongAnswers[subIdx][wi].text = clsQuestions[clsOrder[i]].text;
                    wrongAnswers[subIdx][wi].correct = clsQuestions[clsOrder[i]].correct;
                    wrongAnswers[subIdx][wi].playerAnswer = clsPlayerAnswers[i];
                    for (int o = 0; o < 4; o++) wrongAnswers[subIdx][wi].options[o] = clsQuestions[clsOrder[i]].options[o];
                    wrongCounts[subIdx]++;
                }
            }
        }

        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            clsCurrent++;
            clsSelected = -1;
            clsAnswered = false;
            if (clsCurrent >= MAX_Q) clsShowScore = true;
        }
    }

    // Answer Buttons
    float btnW = sbW * 0.48f, btnH = sbH * 0.44f;
    float gapX = sbW * 0.04f, gapY = sbH * 0.08f;

    for (int i = 0; i < 4; i++) {
        int col = i % 2, row = i / 2;
        float bx = sbX + col * (btnW + gapX), by = sbY + row * (btnH + gapY);
        Rectangle btn = { bx, by, btnW, btnH };

        Color bgCol = { 20, 80, 30, 200 };
        if (clsAnswered) {
            if (i == q.correct)        bgCol = { 30, 160, 40, 230 };
            else if (i == clsSelected) bgCol = { 160, 30, 30, 230 };
        }
        else if (CheckCollisionPointRec(mouse, btn)) {
            bgCol = { 40, 130, 50, 230 };
            if (!clsAnswered && clsCurrent < MAX_Q && CheckCollisionPointRec(mouse, btn) && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
                clsSelected = i;
                clsAnswered = true;
                clsPlayerAnswers[clsCurrent] = i;
            }
        }

        DrawRectangleRounded({ bx - 2, by - 2, btnW + 4, btnH + 4 }, 0.2f, 6, { 60, 120, 60, 180 });
        DrawRectangleRounded(btn, 0.2f, 6, bgCol);

        int fs = 14;
        DrawWrappedText(q.options[i], (int)(bx + 10), (int)(by + btnH / 2 - fs), (int)(btnW - 20), fs,
            (clsAnswered && i == q.correct) ? Color{ 200,255,200,255 } : WHITE);
    }
}