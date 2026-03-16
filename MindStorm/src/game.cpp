#define _CRT_SECURE_NO_WARNINGS
#include "enum.h"
#include <math.h>
#include "screens.h"
#include "screen.h"
#include "raylib.h"

extern int screenW;
extern int screenH;

static Texture2D gmTilemap;
static Texture2D gmWater;
static Texture2D gmWaterRocks[4];
static Texture2D gmTree;
static Texture2D gmHouses[5];
static bool gmLoaded = false;

static float gmTreeTimer = 0.0f;
static int   gmTreeFrame = 0;
static float gmRockTimer = 0.0f;
static int   gmRockFrame = 0;

#define TILE  64
#define GW    16
#define GH    12

static bool  gmGrid[GH][GW];
static bool  gmGridInit = false;

struct Rock { float x, y; int variant; float scale; };
static Rock  gmRocks[12];
static bool  gmRocksInit = false;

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

static float RandF(float lo, float hi) {
    return lo + (hi - lo) * ((float)GetRandomValue(0, 10000) / 10000.0f);
}

static float IslandR(float angle, float base) {
    return base
        + base * 0.11f * sinf(angle * 3.0f + 0.5f)
        + base * 0.07f * sinf(angle * 5.0f + 1.3f)
        + base * 0.05f * cosf(angle * 4.0f + 0.8f)
        + base * 0.03f * sinf(angle * 7.0f + 2.1f);
}

static Rectangle TS(int c, int r) {
    return { (float)(c * TILE), (float)(r * TILE), (float)TILE, (float)TILE };
}

static Rectangle EdgeTile(bool wN, bool wE, bool wS, bool wW,
    bool dNE, bool dNW, bool dSE, bool dSW) {
    if (wN && wW)  return TS(0, 0);
    if (wN && wE)  return TS(2, 0);
    if (wS && wW)  return TS(0, 2);
    if (wS && wE)  return TS(2, 2);
    if (wN)        return TS(1, 0);
    if (wS)        return TS(1, 2);
    if (wW)        return TS(0, 1);
    if (wE)        return TS(2, 1);
    if (!wN && !wS && !wE && !wW) {
        if (dNE && !dNW && !dSE && !dSW) return TS(3, 0);
        if (dNW && !dNE && !dSE && !dSW) return TS(3, 1);
        if (dSW && !dNE && !dNW && !dSE) return TS(3, 2);
        if (dSE && !dNE && !dNW && !dSW) return TS(3, 3);
    }
    return TS(1, 1);
}

void DrawGame(Screen& currentScreen) {
    (void)currentScreen;

    if (!gmLoaded) {
        gmTilemap = LoadTexture("assets/terrain/Tilemap_color1.png");
        gmWater = LoadTexture("assets/terrain/Water Background color.png");
        gmTree = LoadTexture("assets/terrain/Tree1.png");
        gmWaterRocks[0] = LoadTexture("assets/terrain/Water Rocks_01.png");
        gmWaterRocks[1] = LoadTexture("assets/terrain/Water Rocks_02.png");
        gmWaterRocks[2] = LoadTexture("assets/terrain/Water Rocks_03.png");
        gmWaterRocks[3] = LoadTexture("assets/terrain/Water Rocks_04.png");
        gmHouses[0] = LoadTexture("assets/terrain/BlackHouse1.png");
        gmHouses[1] = LoadTexture("assets/terrain/RedHouse2.png");
        gmHouses[2] = LoadTexture("assets/terrain/YellowHouse3.png");
        gmHouses[3] = LoadTexture("assets/terrain/BlueHouse4.png");
        gmHouses[4] = LoadTexture("assets/terrain/PurpleHouse5.png");
        gmLoaded = true;
    }

    float cx = screenW / 2.0f;
    float cy = screenH / 2.0f;
    float base = (screenW < screenH ? screenW : screenH) * 0.40f;

    float ox = cx - GW * TILE / 2.0f;
    float oy = cy - GH * TILE / 2.0f;

    if (!gmGridInit) {
        for (int gy = 0; gy < GH; gy++)
            for (int gx = 0; gx < GW; gx++) {
                float px = ox + gx * TILE + TILE * 0.5f;
                float py = oy + gy * TILE + TILE * 0.5f;
                float dx = px - cx, dy = py - cy;
                float dist = sqrtf(dx * dx + dy * dy);
                float angle = atan2f(dy, dx);
                gmGrid[gy][gx] = dist <= IslandR(angle, base);
            }
        gmGridInit = true;
    }

    if (!gmRocksInit) {
        for (int i = 0; i < 12; i++) {
            float angle = RandF(0.0f, 2.0f * PI);
            float edge = IslandR(angle, base);
            float dist = RandF(edge + 28.0f, edge + 110.0f);
            gmRocks[i] = { cx + cosf(angle) * dist, cy + sinf(angle) * dist,
                            GetRandomValue(0,3), RandF(0.85f, 1.3f) };
        }
        gmRocksInit = true;
    }

    gmTreeTimer += GetFrameTime();
    if (gmTreeTimer >= 0.15f) { gmTreeTimer = 0.0f; gmTreeFrame = (gmTreeFrame + 1) % 8; }
    gmRockTimer += GetFrameTime();
    if (gmRockTimer >= 0.10f) { gmRockTimer = 0.0f; gmRockFrame = (gmRockFrame + 1) % 16; }

    for (int ty = 0; ty * TILE < screenH + TILE; ty++)
        for (int tx = 0; tx * TILE < screenW + TILE; tx++)
            DrawTexturePro(gmWater, { 0,0,64,64 },
                { (float)(tx * TILE),(float)(ty * TILE),64,64 }, { 0,0 }, 0.0f, WHITE);

    Rectangle solid = TS(1, 1);
    for (int gy = 0; gy < GH; gy++)
        for (int gx = 0; gx < GW; gx++)
            if (gmGrid[gy][gx])
                DrawTexturePro(gmTilemap, solid,
                    { ox + gx * TILE, oy + gy * TILE, (float)TILE, (float)TILE },
                    { 0,0 }, 0.0f, WHITE);

    for (int gy = 0; gy < GH; gy++) {
        for (int gx = 0; gx < GW; gx++) {
            if (!gmGrid[gy][gx]) continue;
            bool wN = !(gy > 0 && gmGrid[gy - 1][gx]);
            bool wS = !(gy < GH - 1 && gmGrid[gy + 1][gx]);
            bool wE = !(gx < GW - 1 && gmGrid[gy][gx + 1]);
            bool wW = !(gx > 0 && gmGrid[gy][gx - 1]);
            bool dNE = !(gy > 0 && gx < GW - 1 && gmGrid[gy - 1][gx + 1]);
            bool dNW = !(gy > 0 && gx > 0 && gmGrid[gy - 1][gx - 1]);
            bool dSE = !(gy < GH - 1 && gx < GW - 1 && gmGrid[gy + 1][gx + 1]);
            bool dSW = !(gy < GH - 1 && gx>0 && gmGrid[gy + 1][gx - 1]);
            Rectangle src = EdgeTile(wN, wE, wS, wW, dNE, dNW, dSE, dSW);
            if (src.x == solid.x && src.y == solid.y) continue;
            DrawTexturePro(gmTilemap, src,
                { ox + gx * TILE, oy + gy * TILE, (float)TILE, (float)TILE },
                { 0,0 }, 0.0f, WHITE);
        }
    }

    for (int i = 0; i < 12; i++) {
        Texture2D& rt = gmWaterRocks[gmRocks[i].variant];
        int   rfw = rt.width / 16;
        float rw = rfw * gmRocks[i].scale;
        float rh = rt.height * gmRocks[i].scale;
        DrawTexturePro(rt,
            { (float)(gmRockFrame * rfw), 0, (float)rfw, (float)rt.height },
            { gmRocks[i].x - rw / 2.0f, gmRocks[i].y - rh / 2.0f, rw, rh },
            { 0,0 }, 0.0f, WHITE);
    }

    float hW = 128 * 1.2f;
    float hH = 192 * 1.2f;
    float hR = base * 0.55f;
    for (int i = 0; i < 5; i++) {
        float angle = (float)i / 5.0f * 2.0f * PI - PI / 2.0f;
        float hx = cx + cosf(angle) * hR - hW / 2.0f;
        float hy = cy + sinf(angle) * hR - hH / 2.0f;
        DrawTexturePro(gmHouses[i], { 0,0,128,192 },
            { hx, hy, hW, hH }, { 0,0 }, 0.0f, WHITE);
    }

    int   tfw = gmTree.width / 8;
    float tScale = 0.60f;
    float tW = tfw * tScale;
    float tH = gmTree.height * tScale;
    Rectangle tSrc = { (float)(gmTreeFrame * tfw), 0, (float)tfw, (float)gmTree.height };

    for (int i = 0; i < 8; i++) {
        float angle = (float)i / 8.0f * 2.0f * PI + 0.4f;
        float edge = IslandR(angle, base);
        float inset = edge - tW * 0.6f;
        float tx = cx + cosf(angle) * inset - tW / 2.0f;
        float ty2 = cy + sinf(angle) * inset - tH / 2.0f;
        DrawTexturePro(gmTree, tSrc, { tx, ty2, tW, tH }, { 0,0 }, 0.0f, WHITE);
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        currentScreen = STARTGAME;
    }
}