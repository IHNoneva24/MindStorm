#include "screens.h"
#include "raylib.h"
#include "enum.h"

extern int screenW;
extern int screenH;

static Texture2D rulesBackground;
static bool rulesLoaded = false;

static bool DrawCustomButton(Rectangle rect, const char* text, Vector2 mouse, Color normal, Color hover) {
    bool isHover = CheckCollisionPointRec(mouse, rect);
    bool isDown = isHover && IsMouseButtonDown(MOUSE_LEFT_BUTTON);

    DrawRectangleRounded({ rect.x + 3, rect.y + 3, rect.width, rect.height }, 0.25f, 10, { 0, 0, 0, 120 });
    DrawRectangleRounded(rect, 0.25f, 10, isHover ? hover : normal);

    int fs = 22;
    int tw = MeasureText(text, fs);
    DrawText(text, (int)(rect.x + rect.width / 2 - tw / 2), (int)(rect.y + rect.height / 2 - fs / 2), fs, WHITE);

    return isHover && IsMouseButtonReleased(MOUSE_LEFT_BUTTON);
}
static void DrawTextBoxed(Font font, const char* text, Rectangle rec, float fontSize, float spacing, Color tint)
{
    int length = TextLength(text);

    float textOffsetY = 0;
    float textOffsetX = 0;

    float scaleFactor = fontSize / font.baseSize;

    for (int i = 0; i < length; i++)
    {
        int codepointByteCount;
        int codepoint = GetCodepoint(&text[i], &codepointByteCount);
        int index = GetGlyphIndex(font, codepoint);

        float glyphWidth = (font.glyphs[index].advanceX == 0)
            ? font.recs[index].width * scaleFactor
            : font.glyphs[index].advanceX * scaleFactor;

        if (text[i] == '\n')
        {
            textOffsetY += (font.baseSize + font.baseSize / 2) * scaleFactor;
            textOffsetX = 0;
        }
        else
        {
            if (textOffsetX + glyphWidth > rec.width)
            {
                textOffsetY += (font.baseSize + font.baseSize / 2) * scaleFactor;
                textOffsetX = 0;
            }

            DrawTextCodepoint(font, codepoint,
                { rec.x + textOffsetX, rec.y + textOffsetY },
                fontSize, tint);

            textOffsetX += glyphWidth + spacing;
        }

        i += codepointByteCount - 1;
    }
}

void DrawRules(Screen& currentScreen) {
    if (!rulesLoaded) {
        rulesBackground = LoadTexture("assets/rules-bg.png");
        rulesLoaded = true;
    }

    Vector2 mouse = GetMousePosition();

    DrawTexturePro(rulesBackground,
        { 0, 0, (float)rulesBackground.width, (float)rulesBackground.height },
        { 0, 0, (float)screenW, (float)screenH },
        { 0, 0 }, 0.0f, WHITE);

    // 1. Заглавие
    const char* title = "MIND STORM RULES";
    int titleFontSize = 40;
    int titleWidth = MeasureText(title, titleFontSize);
    int titleX = screenW / 2 - titleWidth / 2;

    DrawText(title, titleX + 2, 22, titleFontSize, BLACK); // Сянка
    DrawText(title, titleX, 20, titleFontSize, WHITE);

    // ЗЕЛЕНА ЛИНИЯ ПОД ЗАГЛАВИЕТО (като на снимката)
    DrawRectangle(titleX, 20 + titleFontSize + 5, titleWidth, 3, { 30, 110, 60, 255 });

    // 2. ТЕКСТ ВЪРХУ ДЪСКАТА (С АВТОМАТИЧНО ПРЕНАСЯНЕ)
    // x = 460 (за да почне от дъската), width = 340 (за да не излиза вдясно)
    Rectangle boardArea = { 385, 180, 340, 300 };

    const char* rulesText =
        "1. ENTER A CLASS.\n"
        "2. REVISE, COMPLETE QUIZES \n AND DO YOUR HOMEWORK.\n"
        "3. USE W, A, S, D TO WALK.\n"
        "4. ENTER A CLASS BY\n CLICKING E.\n"
        "5. SEE YOUR SCOREBORED AND HOMEWORK IN YOUR KINGDOM";

    // Използваме DrawTextEx, която поддържа '\n' и прецизно позициониране
    Font defaultFont = GetFontDefault();
    float fontSize = 20.0f; // Увеличен шрифт
    float spacing = 2.0f;

    // Рисуваме текста
    DrawTextBoxed(
        defaultFont,
        rulesText,
        boardArea,
        fontSize,
        spacing,
        RAYWHITE
    );

    // 3. Бутони
    Color CLR_GREEN = { 30, 110, 60, 230 };
    Color CLR_GREEN_H = { 50, 160, 80, 245 };
    Color CLR_RED = { 110, 38, 38, 220 };
    Color CLR_RED_H = { 160, 55, 55, 245 };

    if (DrawCustomButton({ 560, 510, 160, 45 }, "START GAME", mouse, CLR_GREEN, CLR_GREEN_H)) {
        currentScreen = GAME;
    }

    if (DrawCustomButton({ 390, 510, 160, 45 }, "BACK", mouse, CLR_GREEN, CLR_GREEN_H)) {
        currentScreen = STARTGAME;
    }
}