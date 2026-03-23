#define _CRT_SECURE_NO_WARNINGS
#include "enum.h"
#include <math.h>
#include "screens.h"
#include "screen.h"
#include "raylib.h"

extern int screenW;
extern int screenH;

static const char* assetPaths[] = {
    "assets/terrain/Tilemap_color1.png",
    "assets/terrain/Water Background color.png",
    "assets/terrain/Tree1.png",
    "assets/terrain/Water Rocks_01.png",
    "assets/terrain/Water Rocks_02.png",
    "assets/terrain/Water Rocks_03.png",
    "assets/terrain/Water Rocks_04.png",
    "assets/terrain/house1.png",
    "assets/terrain/house2.png",
    "assets/terrain/house3.png",
    "assets/terrain/house4.png",
    "assets/terrain/house5.png",
    "assets/terrain/Castle.png",
    "assets/character.png",
};

static Texture2D textures[14];
static bool gmLoaded = false;

static float gmTreeTimer = 0.0f;
static int   gmTreeFrame = 0;
static float gmRockTimer = 0.0f;
static int   gmRockFrame = 0;

#define _   0
#define C   1
#define N   2
#define S   3
#define W   4
#define E   5
#define NW  6
#define NE  7
#define SW  8
#define SE  9
#define IN  10
#define IW  11
#define IS  12
#define IE  13
#define R1  14
#define R2  15
#define R3  16
#define R4  17
#define T   18
#define H1  19
#define H2  20
#define H3  21
#define H4  22
#define H5  23
#define K   24

#define MAP_W 15
#define MAP_H 10

static const int map[MAP_H][MAP_W] = {
    { R2, _,  _,  _,  _,  _,  _,  _,  _,  _,  _,  _,  _,  R1, _  },
    { _,  _,  _,  _,  _,  NW, N,  N,  N,  NE, _,  _,  _,  _,  _  },
    { _,  _,  _,  _,  NW, C,  C,  H2, C,  C,  NE, _,  _,  _,  _  },
    { _,  R3, _,  NW, C,  H1, C,  C,  C,  H3, C,  NE, _,  _,  _  },
    { _,  _,  _,  W,  C,  C,  C,  C,  C,  C,  C,  E,  _,  _,  R4 },
    { _,  _,  _,  W,  H5, C,  C,  C,  C,  C,  H4, E,  _,  _,  _  },
    { _,  _,  _,  SW, C,  C,  C,  K,  C,  C,  C,  SE, _,  R2, _  },
    { _,  _,  _,  _,  SW, C,  C,  C,  C,  C,  SE, _,  _,  _,  _  },
    { _,  R1, _,  _,  _,  SW, S,  S,  S,  SE, _,  _,  _,  _,  _  },
    { _,  _,  _,  _,  _,  _,  _,  _,  _,  _,  _,  _,  R3, _,  _  },
};

#define FRAME_W     129
#define FRAME_H     121
#define FRAME_COUNT 4

#define DIR_DOWN  0
#define DIR_UP    1
#define DIR_RIGHT 2
#define DIR_LEFT  3

static float playerX = 0.0f;
static float playerY = 0.0f;
static bool  playerInit = false;
static int   playerDir = DIR_DOWN;
static int   playerFrame = 0;
static float playerTimer = 0.0f;
static bool  playerMoving = false;
static float playerSpeed = 160.0f;
static float playerScale = 0.6f;

bool biology = false;
bool maths = false;
bool chemistry = false;
bool literature = false;
bool geography = false;

static Rectangle TileToSrc(int id) {
    switch (id) {
    case C:  return { 64,  64,  64, 64 };
    case N:  return { 64,  0,   64, 64 };
    case S:  return { 64,  128, 64, 64 };
    case W:  return { 0,   64,  64, 64 };
    case E:  return { 128, 64,  64, 64 };
    case NW: return { 0,   0,   64, 64 };
    case NE: return { 128, 0,   64, 64 };
    case SW: return { 0,   128, 64, 64 };
    case SE: return { 128, 128, 64, 64 };
    case IN: return { 192, 0,   64, 64 };
    case IW: return { 192, 64,  64, 64 };
    case IS: return { 192, 128, 64, 64 };
    case IE: return { 192, 192, 64, 64 };
    default: return { 0, 0, 0, 0 };
    }
}

static int NearWhichHouse(float px, float py, float pW, float pH,
    float offX, float offY, int tileSize) {
    float probeTop = py - pH * 0.5f;
    float probeBottom = py + pH * 0.7f;
    float probeLeft = px - pW * 0.5f;
    float probeRight = px + pW * 0.5f;
    float probeMidY = py + pH * 0.1f;
    float probeMidX = px;

    float probes[8][2] = {
        { probeLeft,  probeMidY   },
        { probeRight, probeMidY   },
        { probeMidX,  probeTop    },
        { probeMidX,  probeBottom },
        { probeLeft,  probeTop    },
        { probeRight, probeTop    },
        { probeLeft,  probeBottom },
        { probeRight, probeBottom },
    };

    for (int i = 0; i < 8; i++) {
        int gx = static_cast<int>((probes[i][0] - offX) / tileSize);
        int gy = static_cast<int>((probes[i][1] - offY) / tileSize);
        if (gx < 0 || gy < 0 || gx >= MAP_W || gy >= MAP_H) continue;
        int id = map[gy][gx];
        if (id >= H1 && id <= K) return id;
    }
    return 0;
}

static bool IsOnIsland(float px, float py, float offX, float offY, int tileSize) {
    int gx = static_cast<int>((px - offX) / tileSize);
    int gy = static_cast<int>((py - offY) / tileSize);
    if (gx < 0 || gy < 0 || gx >= MAP_W || gy >= MAP_H) return false;
    int id = map[gy][gx];
    return id != _ && id < R1;
}

static bool IsStructureTile(float px, float py, float offX, float offY, int tileSize) {
    int gx = static_cast<int>((px - offX) / tileSize);
    int gy = static_cast<int>((py - offY) / tileSize);
    if (gx < 0 || gy < 0 || gx >= MAP_W || gy >= MAP_H) return false;
    int id = map[gy][gx];
    return id == K || (id >= H1 && id <= H5) || id == T;
}

static void DrawEPrompt(float px, float py, float pH) {
    float pulse = (sinf(GetTime() * 4.0f) + 1.0f) / 2.0f;
    float boxSize = 32.0f;
    float bx = px - boxSize / 2.0f;
    float by = py - pH / 2.0f - boxSize - 12.0f;

    DrawRectangleRounded({ bx - 2, by - 2, boxSize + 4, boxSize + 4 },
        0.3f, 6, { 255, 255, static_cast<unsigned char>(200 + pulse * 55), 255 });
    DrawRectangleRounded({ bx, by, boxSize, boxSize }, 0.3f, 6, { 0, 0, 0, 200 });

    int fs = 22;
    int tw = MeasureText("E", fs);
    DrawText("E", static_cast<int>(bx + boxSize / 2 - tw / 2) + 1,
        static_cast<int>(by + boxSize / 2 - fs / 2) + 1, fs, { 0, 0, 0, 150 });
    DrawText("E", static_cast<int>(bx + boxSize / 2 - tw / 2),
        static_cast<int>(by + boxSize / 2 - fs / 2), fs, WHITE);
}

void DrawGame(Screen& currentScreen) {
    (void)currentScreen;

    if (!gmLoaded) {
        int n = sizeof(assetPaths) / sizeof(assetPaths[0]);
        for (int i = 0; i < n; i++)
            textures[i] = LoadTexture(assetPaths[i]);

        Image charImg = LoadImage("assets/character.png");
        ImageColorReplace(&charImg, BLACK, { 0, 0, 0, 0 });
        textures[13] = LoadTextureFromImage(charImg);
        UnloadImage(charImg);

        gmLoaded = true;
    }

    Texture2D& TM = textures[0];
    Texture2D& Wa = textures[1];
    Texture2D& Tr = textures[2];
    Texture2D* Ro = &textures[3];
    Texture2D* Ho = &textures[7];
    Texture2D& Ki = textures[12];
    Texture2D& Ch = textures[13];

    float cx = screenW / 2.0f;
    float cy = screenH / 2.0f;
    int   tileSize = 64;
    float offX = cx - MAP_W * tileSize / 2.0f;
    float offY = cy - MAP_H * tileSize / 2.0f;

    if (!playerInit) {
        playerX = cx;
        playerY = cy;
        playerInit = true;
    }

    gmTreeTimer += GetFrameTime();
    if (gmTreeTimer >= 0.15f) { gmTreeTimer = 0.0f; gmTreeFrame = (gmTreeFrame + 1) % 8; }
    gmRockTimer += GetFrameTime();
    if (gmRockTimer >= 0.1f) { gmRockTimer = 0.0f; gmRockFrame = (gmRockFrame + 1) % 16; }

    float dt = GetFrameTime();
    float newX = playerX;
    float newY = playerY;
    playerMoving = false;

    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) { newY -= playerSpeed * dt; playerDir = DIR_UP;    playerMoving = true; }
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) { newY += playerSpeed * dt; playerDir = DIR_DOWN;  playerMoving = true; }
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) { newX -= playerSpeed * dt; playerDir = DIR_LEFT;  playerMoving = true; }
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) { newX += playerSpeed * dt; playerDir = DIR_RIGHT; playerMoving = true; }

    float pW = FRAME_W * playerScale;
    float pH = FRAME_H * playerScale;

    float probeTop = newY - pH * 0.3f;
    float probeBottom = newY + pH * 0.5f;
    float probeLeft = newX - pW * 0.3f;
    float probeRight = newX + pW * 0.3f;
    float probeMidY = newY + pH * 0.1f;
    float probeMidX = newX;

    bool alreadyStuck = IsStructureTile(playerX, playerY + pH * 0.1f, offX, offY, tileSize);

    bool canMoveX =
        alreadyStuck ||
        (IsOnIsland(probeLeft, probeMidY, offX, offY, tileSize) &&
            IsOnIsland(probeLeft, probeTop, offX, offY, tileSize) &&
            IsOnIsland(probeLeft, probeBottom, offX, offY, tileSize) &&
            IsOnIsland(probeRight, probeMidY, offX, offY, tileSize) &&
            IsOnIsland(probeRight, probeTop, offX, offY, tileSize) &&
            IsOnIsland(probeRight, probeBottom, offX, offY, tileSize) &&
            !IsStructureTile(probeLeft, probeMidY, offX, offY, tileSize) &&
            !IsStructureTile(probeLeft, probeTop, offX, offY, tileSize) &&
            !IsStructureTile(probeLeft, probeBottom, offX, offY, tileSize) &&
            !IsStructureTile(probeRight, probeMidY, offX, offY, tileSize) &&
            !IsStructureTile(probeRight, probeTop, offX, offY, tileSize) &&
            !IsStructureTile(probeRight, probeBottom, offX, offY, tileSize));

    bool canMoveY =
        alreadyStuck ||
        (IsOnIsland(probeMidX, probeTop, offX, offY, tileSize) &&
            IsOnIsland(probeLeft, probeTop, offX, offY, tileSize) &&
            IsOnIsland(probeRight, probeTop, offX, offY, tileSize) &&
            IsOnIsland(probeMidX, probeBottom, offX, offY, tileSize) &&
            IsOnIsland(probeLeft, probeBottom, offX, offY, tileSize) &&
            IsOnIsland(probeRight, probeBottom, offX, offY, tileSize) &&
            !IsStructureTile(probeMidX, probeTop, offX, offY, tileSize) &&
            !IsStructureTile(probeLeft, probeTop, offX, offY, tileSize) &&
            !IsStructureTile(probeRight, probeTop, offX, offY, tileSize) &&
            !IsStructureTile(probeMidX, probeBottom, offX, offY, tileSize) &&
            !IsStructureTile(probeLeft, probeBottom, offX, offY, tileSize) &&
            !IsStructureTile(probeRight, probeBottom, offX, offY, tileSize));

    if (canMoveX) playerX = newX;
    if (canMoveY) playerY = newY;

    if (playerMoving) {
        playerTimer += dt;
        if (playerTimer >= 0.12f) { playerTimer = 0.0f; playerFrame = (playerFrame + 1) % FRAME_COUNT; }
    }
    else {
        playerFrame = 0;
    }

    int nearHouse = NearWhichHouse(playerX, playerY, pW, pH, offX, offY, tileSize);

    maths = (nearHouse == H3);
    chemistry = (nearHouse == H5);
    geography = (nearHouse == H1);
    biology = (nearHouse == H2);
    literature = (nearHouse == H4);

    if (nearHouse != 0 && IsKeyPressed(KEY_E)) {
        if (nearHouse == K)
            currentScreen = KINGDOM;
        else
            currentScreen = CLASSROOM;
    }

    float treeScale = 0.7f;
    int   tfw = Tr.width / 8;
    float tW = tfw * treeScale;
    float tH = Tr.height * treeScale;
    Rectangle tSrc = { static_cast<float>(gmTreeFrame * tfw), 0, static_cast<float>(tfw), static_cast<float>(Tr.height) };

    float houseW = 128.0f;
    float houseH = 128.0f;
    float kingdomW = Ki.width * 0.6f;
    float kingdomH = Ki.height * 0.6f;

    for (int ty = 0; ty * tileSize < screenH + tileSize; ty++)
        for (int tx = 0; tx * tileSize < screenW + tileSize; tx++)
            DrawTexturePro(Wa, { 0, 0, 64, 64 },
                { static_cast<float>(tx * tileSize), static_cast<float>(ty * tileSize), 64, 64 },
                { 0, 0 }, 0.0f, WHITE);

    for (int gy = 0; gy < MAP_H; gy++)
        for (int gx = 0; gx < MAP_W; gx++) {
            int id = map[gy][gx];
            if (id == _) continue;
            float dx = offX + gx * tileSize;
            float dy = offY + gy * tileSize;
            if (id == T || (id >= H1 && id <= H5) || id == K)
                DrawTexturePro(TM, { 64, 64, 64, 64 },
                    { dx, dy, static_cast<float>(tileSize), static_cast<float>(tileSize) },
                    { 0, 0 }, 0.0f, WHITE);
            else if (id < R1)
                DrawTexturePro(TM, TileToSrc(id),
                    { dx, dy, static_cast<float>(tileSize), static_cast<float>(tileSize) },
                    { 0, 0 }, 0.0f, WHITE);
        }

    Rectangle charSrc = {
        static_cast<float>(playerFrame * FRAME_W),
        static_cast<float>(playerDir * FRAME_H),
        static_cast<float>(FRAME_W),
        static_cast<float>(FRAME_H)
    };
    Rectangle charDst = {
        playerX - pW / 2.0f,
        playerY - pH / 2.0f,
        pW, pH
    };
    DrawTexturePro(Ch, charSrc, charDst, { 0, 0 }, 0.0f, WHITE);

    for (int gy = 0; gy < MAP_H; gy++) {
        for (int gx = 0; gx < MAP_W; gx++) {
            int id = map[gy][gx];
            if (id == _) continue;
            float dx = offX + gx * tileSize;
            float dy = offY + gy * tileSize;

            if (id >= R1 && id <= R4) {
                Texture2D& rt = Ro[id - R1];
                int   rfw = rt.width / 16;
                float rw = static_cast<float>(rfw);
                float rh = static_cast<float>(rt.height);
                Rectangle src = { static_cast<float>(gmRockFrame * rfw), 0, rw, rh };
                Rectangle dst = { dx + tileSize / 2.0f - rw / 2.0f,
                                  dy + tileSize / 2.0f - rh / 2.0f, rw, rh };
                DrawTexturePro(rt, src, dst, { 0, 0 }, 0.0f, WHITE);
            }
            else if (id == T) {
                Rectangle dst = { dx + tileSize / 2.0f - tW / 2.0f,
                                  dy + tileSize - tH, tW, tH };
                DrawTexturePro(Tr, tSrc, dst, { 0, 0 }, 0.0f, WHITE);
            }
            else if (id >= H1 && id <= H5) {
                int hi = id - H1;
                Rectangle dst = { dx + tileSize / 2.0f - houseW / 2.0f,
                                  dy + tileSize - houseH, houseW, houseH };
                DrawTexturePro(Ho[hi], { 0, 0, static_cast<float>(Ho[hi].width), static_cast<float>(Ho[hi].height) }, dst, { 0, 0 }, 0.0f, WHITE);
            }
            else if (id == K) {
                Rectangle dst = { dx + tileSize / 2.0f - kingdomW / 2.0f,
                                  dy + tileSize / 2.0f - kingdomH / 2.0f,
                                  kingdomW, kingdomH };
                DrawTexturePro(Ki, { 0, 0, static_cast<float>(Ki.width), static_cast<float>(Ki.height) },
                    dst, { 0, 0 }, 0.0f, WHITE);
            }
        }
    }

    if (nearHouse != 0) DrawEPrompt(playerX, playerY, pH);

    if (IsKeyDown(KEY_ESCAPE)) currentScreen = STARTGAME;
}