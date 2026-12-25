#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCREEN_W 256
#define SCREEN_H 192
#define GRID_AREA_H 160
#define TOOLBAR_Y 160

#define MAP_W 48
#define MAP_H 36
#define HUB_X 22
#define HUB_Y 16
#define HUB_SIZE 4

#define MAX_SHAPES 1024
#define GRAPH_BARS 22
#define TUNNEL_MAX_DIST 5
#define NUM_LEVELS 14
#define MAX_UPG_TIER 5
#define MAX_PARTS 32

#define C15(r, g, b) ((u16)(RGB15((r), (g), (b)) | BIT(15)))

enum {
    ST_TEXT = 0,
    ST_CYAN,
    ST_GREEN,
    ST_AMBER,
    ST_RED
};

typedef struct {
    // الأرضية والشبكة
    u16 bg;
    u16 grid;
    u16 majorGrid;
    u16 gridDot;
    u16 shadow;
    u16 beltShadow;
    // الأحزمة الناقلة
    u16 beltBed;
    u16 beltRail;
    u16 beltChev;
    // هيكل المباني المحايد (طابع shapez الأصلي)
    u16 bldBody;
    u16 bldTop;
    u16 bldPanel;
    u16 bldShade;
    u16 bldEdge;
    u16 bldAccent;
    u16 portArrow;
    u16 shapeOutline;
    u16 layerAO;
    // لمسات وظيفية خفيفة داخل المباني
    u16 cutterAccent;
    u16 rotCwAccent;
    u16 rot180Accent;
    u16 trashPit;
    // بقع الموارد والأصباغ
    u16 patchShapeBg;
    u16 patchShapeEdge;
    u16 patchShapeAlt;
    u16 patchRedBg;
    u16 patchRedEdge;
    u16 patchGreenBg;
    u16 patchGreenEdge;
    u16 patchBlueBg;
    u16 patchBlueEdge;
    // شريط الأدوات السفلي
    u16 toolbarBg;
    u16 toolbarLine;
    u16 btnBg;
    u16 btnHi;
    u16 btnSel;
    u16 btnBorder;
    // الشاشة العلوية والواجهات المشتركة
    u16 uiBg;
    u16 uiHeader;
    u16 uiCard;
    u16 uiCardHi;
    u16 uiBorder;
    u16 uiWell;
    u16 uiAccent;
    u16 uiGreen;
    u16 uiGreenHi;
    u16 uiAmber;
    u16 uiRed;
    u16 uiText;
    u16 uiMuted;
    u16 uiOnAccent;
    u16 prevBg;
    u16 prevLn;
    u16 prevShadow;
} Theme;

static const Theme THEMES[2] = {
    // 0: Classic Light (طابع shapez الأصلي: مباني بيضاء/رمادية باردة + أشكال مشبّعة)
    {
        C15(30, 30, 31), // bg
        C15(28, 28, 29), // grid
        C15(25, 26, 28), // majorGrid
        C15(22, 23, 25), // gridDot
        C15(25, 26, 27), // shadow
        C15(18, 19, 21), // beltShadow

        C15(24, 25, 26), // beltBed
        C15(14, 15, 18), // beltRail
        C15(19, 20, 22), // beltChev

        C15(30, 30, 31), // bldBody (#f2f4f7)
        C15(31, 31, 31), // bldTop
        C15(27, 28, 29), // bldPanel (#dce0e6)
        C15(23, 24, 26), // bldShade (#bfc5cf)
        C15(10, 11, 13), // bldEdge (#525763)
        C15(15, 16, 18), // bldAccent
        C15(11, 12, 14), // portArrow
        C15(9, 10, 12),  // shapeOutline
        C15(17, 18, 20), // layerAO

        C15(29, 14, 6),  // cutterAccent
        C15(10, 15, 27), // rotCwAccent
        C15(21, 10, 27), // rot180Accent
        C15(6, 7, 9),    // trashPit

        C15(26, 27, 29), // patchShapeBg
        C15(21, 22, 24), // patchShapeEdge
        C15(25, 26, 28), // patchShapeAlt
        C15(31, 25, 25), // patchRedBg
        C15(27, 18, 18), // patchRedEdge
        C15(25, 30, 25), // patchGreenBg
        C15(17, 25, 18), // patchGreenEdge
        C15(24, 27, 31), // patchBlueBg
        C15(18, 22, 28), // patchBlueEdge

        C15(30, 30, 31), // toolbarBg
        C15(23, 24, 26), // toolbarLine
        C15(31, 31, 31), // btnBg
        C15(28, 29, 30), // btnHi
        C15(26, 29, 31), // btnSel
        C15(22, 23, 25), // btnBorder

        C15(28, 29, 30), // uiBg
        C15(31, 31, 31), // uiHeader
        C15(31, 31, 31), // uiCard
        C15(29, 30, 31), // uiCardHi
        C15(23, 24, 26), // uiBorder
        C15(28, 29, 30), // uiWell
        C15(6, 17, 26),  // uiAccent (أزرق shapez)
        C15(9, 23, 12),  // uiGreen
        C15(13, 26, 16), // uiGreenHi
        C15(27, 17, 3),  // uiAmber
        C15(27, 9, 10),  // uiRed
        C15(5, 6, 8),    // uiText
        C15(14, 15, 17), // uiMuted
        C15(31, 31, 31), // uiOnAccent
        C15(29, 29, 30), // prevBg
        C15(27, 28, 29), // prevLn
        C15(22, 23, 25)  // prevShadow
    },
    // 1: Dark Blueprint (ثيم ليلي بنفس روح shapez)
    {
        C15(6, 7, 9),    // bg
        C15(8, 9, 12),   // grid
        C15(11, 13, 17), // majorGrid
        C15(15, 17, 22), // gridDot
        C15(2, 3, 5),    // shadow
        C15(4, 5, 7),    // beltShadow

        C15(10, 12, 16), // beltBed
        C15(5, 6, 9),    // beltRail
        C15(15, 18, 23), // beltChev

        C15(8, 9, 12),   // bldBody
        C15(11, 13, 17), // bldTop
        C15(5, 6, 9),    // bldPanel
        C15(4, 5, 7),    // bldShade
        C15(15, 17, 21), // bldEdge
        C15(18, 20, 24), // bldAccent
        C15(22, 24, 27), // portArrow
        C15(4, 5, 7),    // shapeOutline
        C15(3, 4, 6),    // layerAO

        C15(30, 15, 7),  // cutterAccent
        C15(15, 20, 31), // rotCwAccent
        C15(25, 13, 31), // rot180Accent
        C15(2, 3, 4),    // trashPit

        C15(9, 11, 14),  // patchShapeBg
        C15(14, 16, 20), // patchShapeEdge
        C15(10, 12, 16), // patchShapeAlt
        C15(15, 7, 8),   // patchRedBg
        C15(23, 10, 11), // patchRedEdge
        C15(6, 14, 9),   // patchGreenBg
        C15(10, 21, 13), // patchGreenEdge
        C15(6, 10, 18),  // patchBlueBg
        C15(10, 16, 26), // patchBlueEdge

        C15(3, 4, 6),    // toolbarBg
        C15(11, 14, 19), // toolbarLine
        C15(7, 9, 12),   // btnBg
        C15(10, 13, 18), // btnHi
        C15(9, 15, 21),  // btnSel
        C15(13, 16, 21), // btnBorder

        C15(3, 4, 6),    // uiBg
        C15(5, 7, 10),   // uiHeader
        C15(6, 8, 12),   // uiCard
        C15(9, 12, 17),  // uiCardHi
        C15(12, 15, 20), // uiBorder
        C15(3, 5, 8),    // uiWell
        C15(9, 24, 29),  // uiAccent
        C15(8, 25, 12),  // uiGreen
        C15(15, 30, 18), // uiGreenHi
        C15(30, 22, 6),  // uiAmber
        C15(30, 10, 10), // uiRed
        C15(29, 30, 31), // uiText
        C15(16, 19, 23), // uiMuted
        C15(2, 4, 6),    // uiOnAccent
        C15(7, 9, 12),   // prevBg
        C15(10, 12, 16), // prevLn
        C15(3, 4, 6)     // prevShadow
    }
};

enum { DIR_UP = 0, DIR_RIGHT = 1, DIR_DOWN = 2, DIR_LEFT = 3 };
static const int DX[4] = { 0, 1, 0, -1 };
static const int DY[4] = { -1, 0, 1, 0 };
static const char* DIR_SHORT[4] = { "UP", "RGHT", "DOWN", "LEFT" };

// قوس حركة القطع فوق المنعطف من اليسار إلى الأعلى (محلي 0..15)
static const u8 ARC_U[16] = { 1, 2, 3, 3, 4, 5, 5, 6, 6, 7, 7, 8, 8, 8, 8, 8 };
static const u8 ARC_V[16] = { 8, 8, 8, 7, 7, 6, 6, 5, 5, 4, 3, 3, 2, 2, 1, 0 };

enum {
    SHAPE_NONE = 0,
    SHAPE_CIRCLE = 1,
    SHAPE_SQUARE = 2,
    SHAPE_STAR = 3,
    SHAPE_WINDMILL = 4
};

enum {
    CID_UNCOL = 0,
    CID_RED = 1,
    CID_GREEN = 2,
    CID_YELLOW = 3,
    CID_BLUE = 4,
    CID_PURPLE = 5,
    CID_CYAN = 6,
    CID_WHITE = 7
};

enum {
    RES_NONE = 0,
    RES_CIRCLE,
    RES_SQUARE,
    RES_STAR,
    RES_WINDMILL,
    RES_RED,
    RES_GREEN,
    RES_BLUE,
    RES_HUB
};

enum {
    BLD_NONE = 0,
    BLD_BELT,
    BLD_EXTRACTOR,
    BLD_BALANCER,
    BLD_TUNNEL_IN,
    BLD_TUNNEL_OUT,
    BLD_TRASH,
    BLD_CUTTER,
    BLD_ROT_CW,
    BLD_ROT_CCW,
    BLD_ROT_180,
    BLD_PAINTER,
    BLD_MIXER,
    BLD_STACKER,
    BLD_HUB
};

static const char* BLD_NAMES[15] = {
    "EMPTY", "BELT", "EXTRACTOR", "BALANCER", "TUNNEL IN",
    "TUNNEL OUT", "TRASH", "CUTTER", "ROT CW", "ROT CCW",
    "ROT 180", "PAINTER", "MIXER", "STACKER", "HUB"
};

enum {
    TOOL_BELT = 0,
    TOOL_EXT,
    TOOL_BAL,
    TOOL_TIN,
    TOOL_TOUT,
    TOOL_TRASH,
    TOOL_ERASE,
    TOOL_CUT,
    TOOL_RCW,
    TOOL_RCCW,
    TOOL_R180,
    TOOL_PAINT,
    TOOL_MIX,
    TOOL_STACK,
    TOOL_COUNT
};

static const char* TOOL_NAMES[TOOL_COUNT] = {
    "BELT", "EXTRACT", "BALANCER", "TUN IN", "TUN OUT", "TRASH", "ERASER",
    "CUTTER", "ROT CW", "ROT CCW", "ROT 180", "PAINTER", "MIXER", "STACKER"
};

static const u8 PAGE_TOOLS[2][7] = {
    { TOOL_BELT, TOOL_EXT, TOOL_BAL, TOOL_TIN, TOOL_TOUT, TOOL_TRASH, TOOL_ERASE },
    { TOOL_CUT, TOOL_RCW, TOOL_RCCW, TOOL_R180, TOOL_PAINT, TOOL_MIX, TOOL_STACK }
};

enum { TAB_HUB = 0, TAB_MAP = 1, TAB_TECH = 2, TAB_GUIDE = 3 };

#define ITEM_NONE 0x0000
#define ITEM_PAINT_BASE 0x8000

typedef struct {
    u32 layer[4];
} ShapeDef;

typedef struct {
    u8 resource;
    u8 building;
    u8 dir;
    u8 progress;
    u8 moved;
    u8 flags;
    u16 item;
    u16 sideItem;
} Tile;

typedef struct {
    const char* code;
    int goal;
    const char* title;
} LevelSpec;

typedef struct {
    int x, y;
    int vx, vy;
    int life;
    u16 col;
} Particle;

static const LevelSpec LEVELS[NUM_LEVELS] = {
    { "CuCuCuCu",          12, "GREY CIRCLE"   },
    { "CuCu----",          15, "RIGHT HALF C"  },
    { "RuRuRuRu",          18, "GREY SQUARE"   },
    { "CrCrCrCr",          20, "RED CIRCLE"    },
    { "RbRbRbRb",          22, "BLUE SQUARE"   },
    { "CgCgCgCg",          22, "GREEN CIRCLE"  },
    { "CyCyCyCy",          25, "YELLOW CIRCLE" },
    { "CpCpCpCp",          25, "PURPLE CIRCLE" },
    { "SuSuSuSu",          25, "GREY STAR"     },
    { "ScScScSc",          28, "CYAN STAR"     },
    { "WuWuWuWu",          28, "GREY WINDMILL" },
    { "CrCrRuRu",          30, "HALF R-C / R"  },
    { "CuCuCuCu:SrSrSrSr", 35, "STAR ON CIRC"  },
    { "CbCbRbRb:SwSwSwSw", 40, "SHAPEZ 1.1!"   }
};

static const char* UPG_CODES[3][MAX_UPG_TIER - 1] = {
    { "CuCuCuCu", "RuRuRuRu", "CyCyCyCy", "CwCwCwCw" },
    { "RuRuRuRu", "CrCrCrCr", "SpSpSpSp", "WuWuWuWu" },
    { "CuCu----", "CbCbCbCb", "ScScScSc", "CgCgCgCg:WrWrWrWr" }
};
static const int UPG_GOALS[MAX_UPG_TIER - 1] = { 15, 25, 35, 45 };
static const char* UPG_NAMES[3] = { "BELTS", "MINERS", "MACHINES" };

static const u8 BELT_SPD[MAX_UPG_TIER]   = { 2, 3, 4, 5, 6 };
static const u8 EXT_DELAY[MAX_UPG_TIER]  = { 20, 14, 10, 7, 5 };
static const u8 PROC_DELAY[MAX_UPG_TIER] = { 16, 12, 9, 6, 4 };

static u16 __attribute__((aligned(4))) mainFB[SCREEN_W * SCREEN_H];
static u16 __attribute__((aligned(4))) topFB[SCREEN_W * SCREEN_H];
static u16* curFB = mainFB;
static int clipMaxY = SCREEN_H;

static u8 distLut[512];
static ShapeDef shapeTable[MAX_SHAPES];
static int shapeCount = 1;
static u16 baseShapeID[5];

static Tile grid[MAP_H][MAP_W];
static Particle parts[MAX_PARTS];

static int themeIdx = 0;
static int currentLevel = 0;
static u16 currentTarget = 0;
static int currentGoal = 12;
static int delivered = 0;
static int totalDelivered = 0;

static u16 upgTarget[3];
static int upgTier[3] = { 0, 0, 0 };
static int upgDeliv[3] = { 0, 0, 0 };

static int secDelivered = 0;
static int secTimer = 0;
static int elapsedSeconds = 0;
static u8 rateHistory[GRAPH_BARS];
static int peakRate = 1;
static int avgRate10 = 0;

static int camX = 16;
static int camY = 13;
static int zoomOut = 0;
static int panTimer = 0;

static int toolPage = 0;
static int selectedTool = TOOL_BELT;
static u8 buildDir = DIR_RIGHT;
static int topTab = TAB_HUB;
static int paused = 0;
static int clearConfirmTimer = 0;

static int lastSelX = HUB_X;
static int lastSelY = HUB_Y;
static int placeFlashX = -1, placeFlashY = -1, placeFlashTimer = 0;

static int animFrame = 0;
static int levelUpFlash = 0;
static int hubPulse = 0;
static int topDirty = 1;
static u32 rngSeed = 0x13579BDFu;

static char statusBuf[28] = "TOUCH GRID TO BUILD";
static int statusTone = ST_TEXT;

// --- مساعدات عامة ---

static inline int iabs(int v) { return (v < 0) ? -v : v; }
static inline int tileSizeNow(void) { return zoomOut ? 8 : 16; }
static inline int visColsNow(void)  { return zoomOut ? 32 : 16; }
static inline int visRowsNow(void)  { return zoomOut ? 20 : 10; }

static u32 nextRng(void) {
    rngSeed = rngSeed * 1664525u + 1013904223u;
    return rngSeed;
}

static u16 resolveTone(const Theme* th, int tone) {
    switch (tone) {
        case ST_CYAN:  return th->uiAccent;
        case ST_GREEN: return (themeIdx == 0) ? th->uiGreen : th->uiGreenHi;
        case ST_AMBER: return th->uiAmber;
        case ST_RED:   return th->uiRed;
        default:       return th->uiText;
    }
}

static void spawnBurst(int wx, int wy, int count, u16 col) {
    for (int n = 0; n < count; n++) {
        for (int i = 0; i < MAX_PARTS; i++) {
            if (parts[i].life <= 0) {
                u32 r = nextRng();
                parts[i].x = wx * 2;
                parts[i].y = wy * 2;
                parts[i].vx = (int)(r & 7) - 3;
                parts[i].vy = (int)((r >> 3) & 7) - 5;
                parts[i].life = 12 + (int)((r >> 6) & 11);
                parts[i].col = col;
                break;
            }
        }
    }
}

static void stepParticles(void) {
    for (int i = 0; i < MAX_PARTS; i++) {
        if (parts[i].life > 0) {
            parts[i].x += parts[i].vx;
            parts[i].y += parts[i].vy;
            parts[i].life--;
            if ((parts[i].life & 3) == 0 && parts[i].vy < 2) parts[i].vy++;
        }
    }
}

static void setStatus(const char* s, int tone) {
    snprintf(statusBuf, sizeof(statusBuf), "%s", s);
    statusTone = tone;
    topDirty = 1;
}

static void clampCamera(void) {
    int maxX = MAP_W - visColsNow();
    int maxY = MAP_H - visRowsNow();
    if (camX < 0) camX = 0;
    if (camX > maxX) camX = maxX;
    if (camY < 0) camY = 0;
    if (camY > maxY) camY = maxY;
}

static void centerOnHub(void) {
    camX = HUB_X + HUB_SIZE / 2 - visColsNow() / 2;
    camY = HUB_Y + HUB_SIZE / 2 - visRowsNow() / 2;
    clampCamera();
    topDirty = 1;
}

// --- نظام الأشكال متعددة الطبقات ---

static inline int isPaint(u16 id) {
    return (id & 0x8000) != 0;
}

static inline int paintColorID(u16 id) {
    return id & 7;
}

// ألوان shapez الأصلية المشرقة والواضحة فوق الخلفيتين الفاتحة والداكنة
static u16 getColorRGB(int cid) {
    switch (cid & 7) {
        case CID_RED:    return C15(31, 10, 11);
        case CID_GREEN:  return C15(11, 27, 13);
        case CID_YELLOW: return C15(31, 27, 5);
        case CID_BLUE:   return C15(10, 18, 31);
        case CID_PURPLE: return C15(26, 10, 31);
        case CID_CYAN:   return C15(8, 28, 28);
        case CID_WHITE:  return C15(31, 31, 31);
        default:         return C15(20, 21, 22);
    }
}

static char getColorChar(int cid) {
    static const char map[8] = { 'u', 'r', 'g', 'y', 'b', 'p', 'c', 'w' };
    return map[cid & 7];
}

static char getShapeChar(int st) {
    static const char map[5] = { '-', 'C', 'R', 'S', 'W' };
    return (st >= 0 && st <= 4) ? map[st] : '-';
}

static u16 getColorTextRGB(int cid) {
    if (themeIdx == 0) {
        switch (cid & 7) {
            case CID_RED:    return C15(24, 6, 7);
            case CID_GREEN:  return C15(4, 17, 7);
            case CID_YELLOW: return C15(21, 15, 1);
            case CID_BLUE:   return C15(5, 12, 24);
            case CID_PURPLE: return C15(18, 5, 22);
            case CID_CYAN:   return C15(3, 17, 19);
            case CID_WHITE:  return C15(10, 11, 13);
            default:         return C15(12, 13, 15);
        }
    }
    switch (cid & 7) {
        case CID_RED:    return C15(31, 13, 13);
        case CID_GREEN:  return C15(12, 30, 15);
        case CID_YELLOW: return C15(31, 28, 9);
        case CID_BLUE:   return C15(12, 20, 31);
        case CID_PURPLE: return C15(27, 14, 31);
        case CID_CYAN:   return C15(10, 30, 30);
        case CID_WHITE:  return C15(31, 31, 31);
        default:         return C15(22, 23, 25);
    }
}

static inline int quadShape(u32 layer, int q) {
    return (int)((layer >> (q * 8)) & 7);
}

static inline int quadColor(u32 layer, int q) {
    return (int)((layer >> (q * 8 + 3)) & 7);
}

static void normalizeShape(ShapeDef* s) {
    int w = 0;
    for (int r = 0; r < 4; r++) {
        u32 cleaned = 0;
        for (int q = 0; q < 4; q++) {
            u32 qv = (s->layer[r] >> (q * 8)) & 0xFF;
            if ((qv & 7) != 0) cleaned |= (qv & 0x3F) << (q * 8);
        }
        if (cleaned != 0) s->layer[w++] = cleaned;
    }
    while (w < 4) s->layer[w++] = 0;
}

static int shapeIsEmpty(const ShapeDef* s) {
    return (s->layer[0] | s->layer[1] | s->layer[2] | s->layer[3]) == 0;
}

static int shapeLayerCount(u16 id) {
    if (id == ITEM_NONE || isPaint(id) || id >= shapeCount) return 0;
    const ShapeDef* s = &shapeTable[id];
    int c = 0;
    for (int l = 0; l < 4; l++) if (s->layer[l] != 0) c = l + 1;
    return c;
}

static u16 internShape(ShapeDef* s) {
    normalizeShape(s);
    if (shapeIsEmpty(s)) return ITEM_NONE;
    for (int i = 1; i < shapeCount; i++) {
        if (shapeTable[i].layer[0] == s->layer[0] &&
            shapeTable[i].layer[1] == s->layer[1] &&
            shapeTable[i].layer[2] == s->layer[2] &&
            shapeTable[i].layer[3] == s->layer[3]) {
            return (u16)i;
        }
    }
    if (shapeCount >= MAX_SHAPES) return ITEM_NONE;
    shapeTable[shapeCount] = *s;
    return (u16)(shapeCount++);
}

static u16 parseShape(const char* code) {
    ShapeDef s;
    memset(&s, 0, sizeof(s));
    int layer = 0, q = 0;
    const char* p = code;
    while (*p && layer < 4) {
        if (*p == ':') { layer++; q = 0; p++; continue; }
        char sc = *p++;
        if (!*p) break;
        char cc = *p++;
        if (q < 4 && sc != '-') {
            u32 st = 0;
            if (sc == 'C') st = SHAPE_CIRCLE;
            else if (sc == 'R') st = SHAPE_SQUARE;
            else if (sc == 'S') st = SHAPE_STAR;
            else if (sc == 'W') st = SHAPE_WINDMILL;
            u32 col = 0;
            if (cc == 'r') col = CID_RED;
            else if (cc == 'g') col = CID_GREEN;
            else if (cc == 'b') col = CID_BLUE;
            else if (cc == 'y') col = CID_YELLOW;
            else if (cc == 'p') col = CID_PURPLE;
            else if (cc == 'c') col = CID_CYAN;
            else if (cc == 'w') col = CID_WHITE;
            if (st != 0) s.layer[layer] |= ((col << 3) | st) << (q * 8);
        }
        q++;
    }
    return internShape(&s);
}

static u16 opRotateCW(u16 id) {
    if (id == ITEM_NONE || isPaint(id) || id >= shapeCount) return id;
    ShapeDef out = shapeTable[id];
    for (int l = 0; l < 4; l++) {
        u32 v = out.layer[l];
        out.layer[l] = ((v << 8) & 0xFFFFFF00u) | ((v >> 24) & 0x000000FFu);
    }
    return internShape(&out);
}

static u16 opRotateCCW(u16 id) {
    if (id == ITEM_NONE || isPaint(id) || id >= shapeCount) return id;
    ShapeDef out = shapeTable[id];
    for (int l = 0; l < 4; l++) {
        u32 v = out.layer[l];
        out.layer[l] = ((v >> 8) & 0x00FFFFFFu) | ((v << 24) & 0xFF000000u);
    }
    return internShape(&out);
}

static u16 opRotate180(u16 id) {
    if (id == ITEM_NONE || isPaint(id) || id >= shapeCount) return id;
    ShapeDef out = shapeTable[id];
    for (int l = 0; l < 4; l++) {
        u32 v = out.layer[l];
        out.layer[l] = ((v << 16) & 0xFFFF0000u) | ((v >> 16) & 0x0000FFFFu);
    }
    return internShape(&out);
}

static u16 opCutHalf(u16 id, int leftHalf) {
    if (id == ITEM_NONE || isPaint(id) || id >= shapeCount) return ITEM_NONE;
    ShapeDef out = shapeTable[id];
    u32 mask = leftHalf ? 0xFFFF0000u : 0x0000FFFFu;
    for (int l = 0; l < 4; l++) out.layer[l] &= mask;
    return internShape(&out);
}

static u16 opPaint(u16 id, u16 paintItem) {
    if (id == ITEM_NONE || isPaint(id) || !isPaint(paintItem) || id >= shapeCount) return id;
    u32 col = (u32)paintColorID(paintItem);
    ShapeDef out = shapeTable[id];
    for (int l = 0; l < 4; l++) {
        u32 nl = 0;
        for (int q = 0; q < 4; q++) {
            int st = quadShape(out.layer[l], q);
            if (st != 0) nl |= ((col << 3) | (u32)st) << (q * 8);
        }
        out.layer[l] = nl;
    }
    return internShape(&out);
}

static u16 opStack(u16 baseId, u16 topId) {
    if (baseId == ITEM_NONE || isPaint(baseId) || baseId >= shapeCount) return topId;
    if (topId == ITEM_NONE || isPaint(topId) || topId >= shapeCount) return baseId;
    const ShapeDef* b = &shapeTable[baseId];
    const ShapeDef* t = &shapeTable[topId];

    int baseLayers = 0, topLayers = 0;
    for (int l = 0; l < 4; l++) {
        if (b->layer[l] != 0) baseLayers = l + 1;
        if (t->layer[l] != 0) topLayers = l + 1;
    }

    int off = baseLayers;
    while (off > 0) {
        int nextOff = off - 1;
        int collides = 0;
        for (int l = 0; l < topLayers; l++) {
            int bl = nextOff + l;
            if (bl >= 4) break;
            for (int q = 0; q < 4; q++) {
                if (quadShape(b->layer[bl], q) && quadShape(t->layer[l], q)) {
                    collides = 1;
                    break;
                }
            }
            if (collides) break;
        }
        if (collides) break;
        off = nextOff;
    }

    ShapeDef out = *b;
    for (int l = 0; l < topLayers; l++) {
        int bl = off + l;
        if (bl >= 4) break;
        for (int q = 0; q < 4; q++) {
            u32 qv = (t->layer[l] >> (q * 8)) & 0xFF;
            if ((qv & 7) != 0) {
                out.layer[bl] &= ~(0xFFu << (q * 8));
                out.layer[bl] |= qv << (q * 8);
            }
        }
    }
    return internShape(&out);
}

// ألوان الخريطة المصغرة وشارة المبنى (هادئة بأسلوب shapez للتمييز السريع)
static u16 getBuildingMapColor(u8 bld) {
    const Theme* th = &THEMES[themeIdx];
    switch (bld) {
        case BLD_BELT:       return (themeIdx == 0) ? C15(17, 18, 20) : C15(14, 16, 20);
        case BLD_EXTRACTOR:  return C15(8, 18, 24);
        case BLD_BALANCER:   return C15(12, 15, 19);
        case BLD_TUNNEL_IN:  return C15(8, 14, 24);
        case BLD_TUNNEL_OUT: return C15(19, 15, 9);
        case BLD_TRASH:      return C15(24, 9, 10);
        case BLD_CUTTER:     return C15(26, 14, 6);
        case BLD_ROT_CW:
        case BLD_ROT_CCW:
        case BLD_ROT_180:    return C15(14, 12, 23);
        case BLD_PAINTER:    return C15(23, 19, 7);
        case BLD_MIXER:      return C15(20, 11, 21);
        case BLD_STACKER:    return C15(8, 19, 12);
        case BLD_HUB:        return th->uiAccent;
        default:             return th->uiCard;
    }
}

static u8 toolToBuilding(int tool) {
    switch (tool) {
        case TOOL_BELT:  return BLD_BELT;
        case TOOL_EXT:   return BLD_EXTRACTOR;
        case TOOL_BAL:   return BLD_BALANCER;
        case TOOL_TIN:   return BLD_TUNNEL_IN;
        case TOOL_TOUT:  return BLD_TUNNEL_OUT;
        case TOOL_TRASH: return BLD_TRASH;
        case TOOL_CUT:   return BLD_CUTTER;
        case TOOL_RCW:   return BLD_ROT_CW;
        case TOOL_RCCW:  return BLD_ROT_CCW;
        case TOOL_R180:  return BLD_ROT_180;
        case TOOL_PAINT: return BLD_PAINTER;
        case TOOL_MIX:   return BLD_MIXER;
        case TOOL_STACK: return BLD_STACKER;
        default:         return BLD_NONE;
    }
}

// --- أدوات الرسم ---

static inline void putPixel(int x, int y, u16 col) {
    if (x >= 0 && x < SCREEN_W && y >= 0 && y < clipMaxY) {
        curFB[y * SCREEN_W + x] = col;
    }
}

static void fillRect(int x, int y, int w, int h, u16 col) {
    int x0 = (x < 0) ? 0 : x;
    int y0 = (y < 0) ? 0 : y;
    int x1 = (x + w > SCREEN_W) ? SCREEN_W : (x + w);
    int y1 = (y + h > clipMaxY) ? clipMaxY : (y + h);
    for (int py = y0; py < y1; py++) {
        u16* row = &curFB[py * SCREEN_W];
        for (int px = x0; px < x1; px++) row[px] = col;
    }
}

static void drawRectOutline(int x, int y, int w, int h, u16 col) {
    fillRect(x, y, w, 1, col);
    fillRect(x, y + h - 1, w, 1, col);
    fillRect(x, y, 1, h, col);
    fillRect(x + w - 1, y, 1, h, col);
}

static void drawRoundFill(int x, int y, int w, int h, u16 col) {
    if (w < 4 || h < 4) { fillRect(x, y, w, h, col); return; }
    fillRect(x + 1, y, w - 2, h, col);
    fillRect(x, y + 1, w, h - 2, col);
}

static void drawRoundBorder(int x, int y, int w, int h, u16 col) {
    if (w < 4 || h < 4) { drawRectOutline(x, y, w, h, col); return; }
    fillRect(x + 1, y, w - 2, 1, col);
    fillRect(x + 1, y + h - 1, w - 2, 1, col);
    fillRect(x, y + 1, 1, h - 2, col);
    fillRect(x + w - 1, y + 1, 1, h - 2, col);
}

static void drawCard(int x, int y, int w, int h, const Theme* th, u16 borderCol) {
    drawRoundFill(x, y, w, h, th->uiCard);
    drawRoundBorder(x, y, w, h, borderCol);
    if (w > 6 && themeIdx == 1) fillRect(x + 2, y + 1, w - 4, 1, th->uiCardHi);
}

static void drawArrow(int cx, int cy, u8 dir, int size, u16 col) {
    for (int i = -size; i <= size; i++) {
        putPixel(cx + DX[dir] * i, cy + DY[dir] * i, col);
    }
    int tx = cx + DX[dir] * size;
    int ty = cy + DY[dir] * size;
    int px = -DY[dir], py = DX[dir];
    int head = (size >= 3) ? 2 : 1;
    for (int s = 1; s <= head; s++) {
        putPixel(tx - DX[dir] * s + px * s, ty - DY[dir] * s + py * s, col);
        putPixel(tx - DX[dir] * s - px * s, ty - DY[dir] * s - py * s, col);
    }
}

static inline void rotLocal(int u, int v, u8 dir, int* rx, int* ry) {
    if (dir == DIR_UP)         { *rx = u;      *ry = v; }
    else if (dir == DIR_RIGHT) { *rx = 15 - v; *ry = u; }
    else if (dir == DIR_DOWN)  { *rx = 15 - u; *ry = 15 - v; }
    else                       { *rx = v;      *ry = 15 - u; }
}

static inline void putLocal(int px, int py, int u, int v, u8 dir, u16 col) {
    int rx, ry;
    rotLocal(u, v, dir, &rx, &ry);
    putPixel(px + rx, py + ry, col);
}

static void fillLocalRect(int px, int py, int u0, int v0, int w, int h, u8 dir, u16 col) {
    for (int v = v0; v < v0 + h; v++) {
        for (int u = u0; u < u0 + w; u++) {
            putLocal(px, py, u, v, dir, col);
        }
    }
}

static void drawLocalRoundFill(int px, int py, int u0, int v0, int w, int h, u8 dir, u16 col) {
    if (w < 4 || h < 4) { fillLocalRect(px, py, u0, v0, w, h, dir, col); return; }
    fillLocalRect(px, py, u0 + 1, v0, w - 2, h, dir, col);
    fillLocalRect(px, py, u0, v0 + 1, w, h - 2, dir, col);
}

static void drawLocalRoundBorder(int px, int py, int u0, int v0, int w, int h, u8 dir, u16 col) {
    if (w < 4 || h < 4) {
        fillLocalRect(px, py, u0, v0, w, 1, dir, col);
        fillLocalRect(px, py, u0, v0 + h - 1, w, 1, dir, col);
        fillLocalRect(px, py, u0, v0, 1, h, dir, col);
        fillLocalRect(px, py, u0 + w - 1, v0, 1, h, dir, col);
        return;
    }
    fillLocalRect(px, py, u0 + 1, v0, w - 2, 1, dir, col);
    fillLocalRect(px, py, u0 + 1, v0 + h - 1, w - 2, 1, dir, col);
    fillLocalRect(px, py, u0, v0 + 1, 1, h - 2, dir, col);
    fillLocalRect(px, py, u0 + w - 1, v0 + 1, 1, h - 2, dir, col);
}

static const u8* getGlyph(char c) {
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    static const u8 g_sp[7]  = {0x00,0x00,0x00,0x00,0x00,0x00,0x00};
    static const u8 g_exc[7] = {0x04,0x04,0x04,0x04,0x04,0x00,0x04};
    static const u8 g_pct[7] = {0x18,0x19,0x02,0x04,0x08,0x13,0x03};
    static const u8 g_lpr[7] = {0x02,0x04,0x08,0x08,0x08,0x04,0x02};
    static const u8 g_rpr[7] = {0x08,0x04,0x02,0x02,0x02,0x04,0x08};
    static const u8 g_pls[7] = {0x00,0x04,0x04,0x1F,0x04,0x04,0x00};
    static const u8 g_com[7] = {0x00,0x00,0x00,0x00,0x04,0x04,0x08};
    static const u8 g_mns[7] = {0x00,0x00,0x00,0x1F,0x00,0x00,0x00};
    static const u8 g_dot[7] = {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C};
    static const u8 g_slh[7] = {0x00,0x01,0x02,0x04,0x08,0x10,0x00};
    static const u8 g_col[7] = {0x00,0x04,0x04,0x00,0x04,0x04,0x00};
    static const u8 g_lt[7]  = {0x02,0x04,0x08,0x10,0x08,0x04,0x02};
    static const u8 g_eq[7]  = {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00};
    static const u8 g_gt[7]  = {0x08,0x04,0x02,0x01,0x02,0x04,0x08};
    static const u8 g_0[7] = {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E};
    static const u8 g_1[7] = {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E};
    static const u8 g_2[7] = {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F};
    static const u8 g_3[7] = {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E};
    static const u8 g_4[7] = {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02};
    static const u8 g_5[7] = {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E};
    static const u8 g_6[7] = {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E};
    static const u8 g_7[7] = {0x1F,0x01,0x02,0x04,0x08,0x08,0x08};
    static const u8 g_8[7] = {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E};
    static const u8 g_9[7] = {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C};
    static const u8 g_A[7] = {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11};
    static const u8 g_B[7] = {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E};
    static const u8 g_C[7] = {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E};
    static const u8 g_D[7] = {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C};
    static const u8 g_E[7] = {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F};
    static const u8 g_F[7] = {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10};
    static const u8 g_G[7] = {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F};
    static const u8 g_H[7] = {0x11,0x11,0x11,0x1F,0x11,0x11,0x11};
    static const u8 g_I[7] = {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E};
    static const u8 g_J[7] = {0x07,0x02,0x02,0x02,0x02,0x12,0x0C};
    static const u8 g_K[7] = {0x11,0x12,0x14,0x18,0x14,0x12,0x11};
    static const u8 g_L[7] = {0x10,0x10,0x10,0x10,0x10,0x10,0x1F};
    static const u8 g_M[7] = {0x11,0x1B,0x15,0x15,0x11,0x11,0x11};
    static const u8 g_N[7] = {0x11,0x11,0x19,0x15,0x13,0x11,0x11};
    static const u8 g_O[7] = {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E};
    static const u8 g_P[7] = {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10};
    static const u8 g_Q[7] = {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D};
    static const u8 g_R[7] = {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11};
    static const u8 g_S[7] = {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E};
    static const u8 g_T[7] = {0x1F,0x04,0x04,0x04,0x04,0x04,0x04};
    static const u8 g_U[7] = {0x11,0x11,0x11,0x11,0x11,0x11,0x0E};
    static const u8 g_V[7] = {0x11,0x11,0x11,0x11,0x11,0x0A,0x04};
    static const u8 g_W[7] = {0x11,0x11,0x11,0x15,0x15,0x15,0x0A};
    static const u8 g_X[7] = {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11};
    static const u8 g_Y[7] = {0x11,0x11,0x0A,0x04,0x04,0x04,0x04};
    static const u8 g_Z[7] = {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F};
    switch (c) {
        case '!': return g_exc; case '%': return g_pct; case '(': return g_lpr;
        case ')': return g_rpr; case '+': return g_pls; case ',': return g_com;
        case '-': return g_mns; case '.': return g_dot; case '/': return g_slh;
        case ':': return g_col; case '<': return g_lt;  case '=': return g_eq;
        case '>': return g_gt;
        case '0': return g_0; case '1': return g_1; case '2': return g_2;
        case '3': return g_3; case '4': return g_4; case '5': return g_5;
        case '6': return g_6; case '7': return g_7; case '8': return g_8;
        case '9': return g_9;
        case 'A': return g_A; case 'B': return g_B; case 'C': return g_C;
        case 'D': return g_D; case 'E': return g_E; case 'F': return g_F;
        case 'G': return g_G; case 'H': return g_H; case 'I': return g_I;
        case 'J': return g_J; case 'K': return g_K; case 'L': return g_L;
        case 'M': return g_M; case 'N': return g_N; case 'O': return g_O;
        case 'P': return g_P; case 'Q': return g_Q; case 'R': return g_R;
        case 'S': return g_S; case 'T': return g_T; case 'U': return g_U;
        case 'V': return g_V; case 'W': return g_W; case 'X': return g_X;
        case 'Y': return g_Y; case 'Z': return g_Z;
        default:  return g_sp;
    }
}

static void drawChar(int x, int y, char c, u16 col) {
    const u8* g = getGlyph(c);
    for (int row = 0; row < 7; row++) {
        u8 bits = g[row];
        for (int b = 0; b < 5; b++) {
            if (bits & (1 << (4 - b))) putPixel(x + b, y + row, col);
        }
    }
}

static void drawText(int x, int y, const char* s, u16 col) {
    int cx = x;
    while (*s) { drawChar(cx, y, *s++, col); cx += 6; }
}

static void drawTextCentered(int boxX, int boxW, int y, const char* s, u16 col) {
    int len = (int)strlen(s);
    int w = (len > 0) ? (len * 6 - 1) : 0;
    drawText(boxX + (boxW - w) / 2, y, s, col);
}

// --- هندسة قطرة الصبغة (Teardrop) والأرباع القياسية بدون floating-point ---

static int paintDropInside(int dx, int dy, int r) {
    if (r <= 3) return (dx * dx + dy * dy <= r * r);
    int by = r / 4;
    int rb = (r * 3 + 1) / 4;
    int adx = (dx < 0) ? -dx : dx;
    if (dy >= by) {
        int y = dy - by;
        return (dx * dx + y * y <= rb * rb - 1);
    }
    int top = -(r - r / 6);
    int h = by - top;
    if (dy < top || h <= 0) return 0;
    int u = dy - top;
    return (adx * h <= u * rb);
}

static int quadShapeInside(int st, int q, int dx, int dy, int lr, int rOut2) {
    if (st == 0) return 0;
    int rx = (dx >= 0) ? dx : (-dx - 1);
    int ry = (dy >= 0) ? dy : (-dy - 1);
    if (rx >= lr || ry >= lr) return 0;
    if (st == SHAPE_CIRCLE) return (rx * rx + ry * ry <= rOut2);
    if (st == SHAPE_SQUARE) return 1;
    if (st == SHAPE_STAR)   return (2 * ry <= lr + rx && 2 * rx <= lr + ry);
    if (st == SHAPE_WINDMILL) {
        int u, v;
        if (q == 0)      { u = -dy - 1; v = dx; }
        else if (q == 1) { u = dx;      v = dy; }
        else if (q == 2) { u = dy;      v = -dx - 1; }
        else             { u = -dx - 1; v = -dy - 1; }
        return (2 * v <= lr + u);
    }
    return 0;
}

static void drawShapeShadow(int cx, int cy, int r, u16 item, u16 scol) {
    if (item == ITEM_NONE) return;
    if (isPaint(item)) {
        for (int dy = -r; dy <= r; dy++) {
            for (int dx = -r; dx <= r; dx++) {
                if (paintDropInside(dx, dy, r)) putPixel(cx + dx, cy + dy, scol);
            }
        }
        return;
    }
    if (item >= shapeCount) return;
    const ShapeDef* s = &shapeTable[item];
    int silQ[4] = { 0, 0, 0, 0 };
    for (int q = 0; q < 4; q++) {
        for (int l = 0; l < 4; l++) {
            int st = quadShape(s->layer[l], q);
            if (st != 0) { silQ[q] = st; break; }
        }
    }
    int rOut2 = r * r - r;
    for (int dy = -r; dy < r; dy++) {
        for (int dx = -r; dx < r; dx++) {
            int q = (dx >= 0) ? ((dy < 0) ? 0 : 1) : ((dy >= 0) ? 2 : 3);
            if (quadShapeInside(silQ[q], q, dx, dy, r, rOut2)) putPixel(cx + dx, cy + dy, scol);
        }
    }
}

// رسم الأشكال وقطرات الطلاء بأسلوب shapez المسطّح وبحواف slate ناعمة
static void drawShape(int cx, int cy, int r, u16 item) {
    if (item == ITEM_NONE) return;
    const Theme* th = &THEMES[themeIdx];
    u16 outline = th->shapeOutline;

    if (isPaint(item)) {
        u16 col = getColorRGB(paintColorID(item));
        int thick = (r >= 10) ? 2 : 1;
        for (int dy = -r; dy <= r; dy++) {
            for (int dx = -r; dx <= r; dx++) {
                if (!paintDropInside(dx, dy, r)) continue;
                int edge = 0;
                if (r >= 4) {
                    if (!paintDropInside(dx - 1, dy, r) || !paintDropInside(dx + 1, dy, r) ||
                        !paintDropInside(dx, dy - 1, r) || !paintDropInside(dx, dy + 1, r)) {
                        edge = 1;
                    } else if (thick >= 2 &&
                               (!paintDropInside(dx - 2, dy, r) || !paintDropInside(dx + 2, dy, r) ||
                                !paintDropInside(dx, dy - 2, r) || !paintDropInside(dx, dy + 2, r))) {
                        edge = 1;
                    }
                }
                putPixel(cx + dx, cy + dy, edge ? outline : col);
            }
        }
        if (r >= 4) {
            int hx = cx - r / 4;
            int hy = cy + r / 12;
            putPixel(hx, hy, C15(31, 31, 31));
            if (r >= 8) {
                putPixel(hx, hy - 1, C15(31, 31, 31));
                putPixel(hx + 1, hy + 1, C15(30, 30, 31));
            }
            if (r >= 12) {
                putPixel(hx - 1, hy, C15(31, 31, 31));
                putPixel(hx - 1, hy + 1, C15(30, 30, 31));
            }
        }
        return;
    }

    if (item >= shapeCount) return;
    const ShapeDef* s = &shapeTable[item];

    if (r <= 3) {
        for (int dy = -r; dy < r; dy++) {
            for (int dx = -r; dx < r; dx++) {
                int q = (dx >= 0) ? ((dy < 0) ? 0 : 1) : ((dy >= 0) ? 2 : 3);
                for (int l = 3; l >= 0; l--) {
                    if (quadShape(s->layer[l], q)) {
                        putPixel(cx + dx, cy + dy, getColorRGB(quadColor(s->layer[l], q)));
                        break;
                    }
                }
            }
        }
        return;
    }

    for (int l = 0; l < 4; l++) {
        u32 lv = s->layer[l];
        if (lv == 0) break;

        int lr = (r * (100 - l * 22)) / 100;
        if (lr < 2) lr = 2;
        int thick = (lr >= 14) ? 2 : 1;
        int rOut2 = lr * lr - lr;
        int rIn2 = (lr - thick) * (lr - thick) - (lr - thick);

        // ظل مطابق تماماً لشكل الطبقة العلوية لإظهار التكديس بوضوح
        if (l > 0 && r >= 12) {
            for (int dy = -lr; dy < lr; dy++) {
                for (int dx = -lr; dx < lr; dx++) {
                    int q = (dx >= 0) ? ((dy < 0) ? 0 : 1) : ((dy >= 0) ? 2 : 3);
                    int st = quadShape(lv, q);
                    if (quadShapeInside(st, q, dx, dy, lr, rOut2)) {
                        putPixel(cx + dx + 1, cy + dy + 1, th->layerAO);
                    }
                }
            }
        }

        for (int dy = -lr; dy < lr; dy++) {
            for (int dx = -lr; dx < lr; dx++) {
                int q = (dx >= 0) ? ((dy < 0) ? 0 : 1) : ((dy >= 0) ? 2 : 3);
                int st = quadShape(lv, q);
                if (st == 0) continue;

                int rx = (dx >= 0) ? dx : (-dx - 1);
                int ry = (dy >= 0) ? dy : (-dy - 1);
                int inside = 0, edge = 0;

                if (st == SHAPE_CIRCLE) {
                    int d2 = rx * rx + ry * ry;
                    if (d2 <= rOut2) {
                        inside = 1;
                        if (d2 > rIn2 || rx < 1 || ry < 1) edge = 1;
                    }
                } else if (st == SHAPE_SQUARE) {
                    inside = 1;
                    if (rx >= lr - thick || ry >= lr - thick || rx < 1 || ry < 1) edge = 1;
                } else if (st == SHAPE_STAR) {
                    if (2 * ry <= lr + rx && 2 * rx <= lr + ry) {
                        inside = 1;
                        if (rx >= lr - thick || ry >= lr - thick ||
                            rx < 1 || ry < 1 ||
                            2 * ry > lr + rx - 2 * thick ||
                            2 * rx > lr + ry - 2 * thick) edge = 1;
                    }
                } else if (st == SHAPE_WINDMILL) {
                    int u, v;
                    if (q == 0)      { u = -dy - 1; v = dx; }
                    else if (q == 1) { u = dx;      v = dy; }
                    else if (q == 2) { u = dy;      v = -dx - 1; }
                    else             { u = -dx - 1; v = -dy - 1; }
                    if (2 * v <= lr + u) {
                        inside = 1;
                        if (u >= lr - thick || v >= lr - thick ||
                            u < 1 || v < 1 ||
                            2 * v > lr + u - 2 * thick) edge = 1;
                    }
                }

                if (inside) {
                    putPixel(cx + dx, cy + dy, edge ? outline : getColorRGB(quadColor(lv, q)));
                }
            }
        }
    }

    if (r >= 16) {
        drawRoundFill(cx - 2, cy - 2, 4, 4, outline);
        fillRect(cx - 1, cy - 1, 2, 2, th->bldAccent);
    }
}

static void drawLayerCodes(int cx, int startY, u16 id) {
    if (id == ITEM_NONE || isPaint(id) || id >= shapeCount) return;
    const Theme* th = &THEMES[themeIdx];
    const ShapeDef* s = &shapeTable[id];
    int n = shapeLayerCount(id);
    int stepY = (n >= 4) ? 8 : 9;
    int sx = cx - 24;
    for (int l = 0; l < n; l++) {
        int y = startY + l * stepY;
        for (int q = 0; q < 4; q++) {
            int st = quadShape(s->layer[l], q);
            int ci = quadColor(s->layer[l], q);
            u16 col = (st == 0) ? th->uiMuted : getColorTextRGB(ci);
            drawChar(sx + q * 12, y, getShapeChar(st), col);
            drawChar(sx + q * 12 + 6, y, (st == 0) ? '-' : getColorChar(ci), col);
        }
    }
}

// --- تهيئة الخريطة والمستويات والتطويرات ---

static u16 makeProceduralTarget(int lvl) {
    u32 seed = (u32)(lvl * 1103515245u + 12345u);
    int layers = (lvl % 3 == 0) ? 3 : 2;
    ShapeDef s;
    memset(&s, 0, sizeof(s));
    for (int l = 0; l < layers; l++) {
        int stA = 1 + ((seed >> (l * 3)) & 3);
        int stB = 1 + ((seed >> (l * 3 + 5)) & 3);
        int cA = 1 + ((seed >> (l * 4 + 11)) % 7);
        int cB = 1 + ((seed >> (l * 4 + 17)) % 7);
        for (int q = 0; q < 4; q++) {
            int st = (q < 2) ? stA : stB;
            int c = (q < 2) ? cA : cB;
            if (l == 2 && (q & 1)) continue;
            s.layer[l] |= (((u32)c << 3) | (u32)st) << (q * 8);
        }
    }
    return internShape(&s);
}

static void setupLevel(int lvl) {
    currentLevel = lvl;
    delivered = 0;
    if (lvl < NUM_LEVELS) {
        currentTarget = parseShape(LEVELS[lvl].code);
        currentGoal = LEVELS[lvl].goal;
    } else {
        currentTarget = makeProceduralTarget(lvl);
        currentGoal = 30 + (lvl - NUM_LEVELS) * 5;
    }
    topDirty = 1;
}

static void initUpgrades(void) {
    for (int i = 0; i < 3; i++) {
        upgTier[i] = 0;
        upgDeliv[i] = 0;
        upgTarget[i] = parseShape(UPG_CODES[i][0]);
    }
}

static void paintPatch(int cx, int cy, int w, int h, u8 res) {
    for (int dy = 0; dy < h; dy++) {
        for (int dx = 0; dx < w; dx++) {
            int x = cx + dx, y = cy + dy;
            if (x < 0 || x >= MAP_W || y < 0 || y >= MAP_H) continue;
            if (x >= HUB_X - 1 && x <= HUB_X + HUB_SIZE &&
                y >= HUB_Y - 1 && y <= HUB_Y + HUB_SIZE) continue;
            grid[y][x].resource = res;
        }
    }
}

static void initMap(void) {
    memset(grid, 0, sizeof(grid));

    for (int y = HUB_Y; y < HUB_Y + HUB_SIZE; y++) {
        for (int x = HUB_X; x < HUB_X + HUB_SIZE; x++) {
            grid[y][x].resource = RES_HUB;
            grid[y][x].building = BLD_HUB;
        }
    }

    paintPatch(17, 13, 3, 3, RES_CIRCLE);
    paintPatch(17, 20, 3, 3, RES_SQUARE);
    paintPatch(28, 13, 3, 3, RES_RED);
    paintPatch(28, 20, 3, 3, RES_GREEN);
    paintPatch(22, 10, 4, 2, RES_BLUE);
    paintPatch(22, 24, 4, 2, RES_BLUE);

    paintPatch(6,  6,  4, 4, RES_STAR);
    paintPatch(37, 24, 4, 4, RES_STAR);
    paintPatch(11, 27, 4, 3, RES_STAR);

    paintPatch(37, 5,  4, 4, RES_WINDMILL);
    paintPatch(5,  17, 4, 4, RES_WINDMILL);
    paintPatch(39, 15, 4, 4, RES_WINDMILL);

    paintPatch(32, 2,  4, 3, RES_CIRCLE);
    paintPatch(3,  29, 4, 4, RES_CIRCLE);
    paintPatch(13, 2,  4, 3, RES_SQUARE);
    paintPatch(41, 30, 4, 3, RES_SQUARE);

    paintPatch(3,  10, 3, 4, RES_RED);
    paintPatch(32, 29, 4, 3, RES_RED);
    paintPatch(12, 17, 3, 3, RES_GREEN);
    paintPatch(42, 10, 3, 3, RES_GREEN);
    paintPatch(32, 11, 3, 3, RES_BLUE);
    paintPatch(16, 28, 4, 3, RES_BLUE);
}

static void clearBuildings(void) {
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            if (grid[y][x].building != BLD_HUB) {
                grid[y][x].building = BLD_NONE;
                grid[y][x].item = ITEM_NONE;
                grid[y][x].sideItem = ITEM_NONE;
                grid[y][x].progress = 0;
                grid[y][x].flags = 0;
            }
        }
    }
    clearConfirmTimer = 0;
    setStatus("FACTORY CLEARED!", ST_CYAN);
}

// --- محاكاة المصنع ---

static int tryPush(int tx, int ty, u8 inDir, u16 item, int fromBalSide) {
    if (tx < 0 || tx >= MAP_W || ty < 0 || ty >= MAP_H) return 0;
    Tile* t = &grid[ty][tx];
    const Theme* th = &THEMES[themeIdx];

    if (t->building == BLD_HUB) {
        totalDelivered++;
        secDelivered++;
        if (item == currentTarget) {
            delivered++;
            hubPulse = 10;
            spawnBurst(tx * 16 + 8, ty * 16 + 8, 2, th->uiGreenHi);
            topDirty = 1;
            if (delivered >= currentGoal) {
                levelUpFlash = 70;
                spawnBurst((HUB_X + 2) * 16, (HUB_Y + 2) * 16, 18, th->uiAmber);
                setupLevel(currentLevel + 1);
                setStatus("LEVEL UP! NEW GOAL", ST_GREEN);
            }
        }
        for (int u = 0; u < 3; u++) {
            if (upgTier[u] < MAX_UPG_TIER - 1 && item == upgTarget[u]) {
                upgDeliv[u]++;
                topDirty = 1;
                if (upgDeliv[u] >= UPG_GOALS[upgTier[u]]) {
                    upgTier[u]++;
                    upgDeliv[u] = 0;
                    if (upgTier[u] < MAX_UPG_TIER - 1) upgTarget[u] = parseShape(UPG_CODES[u][upgTier[u]]);
                    else upgTarget[u] = ITEM_NONE;
                    char msg[24];
                    snprintf(msg, sizeof(msg), "%s TIER %d!", UPG_NAMES[u], upgTier[u] + 1);
                    spawnBurst((HUB_X + 2) * 16, (HUB_Y + 2) * 16, 10, th->uiAccent);
                    setStatus(msg, ST_CYAN);
                }
            }
        }
        return 1;
    }

    if (t->building == BLD_TRASH) return 1;
    if (t->building == BLD_NONE || t->building == BLD_EXTRACTOR || t->building == BLD_TUNNEL_OUT) return 0;
    if ((inDir ^ 2) == t->dir) return 0;

    switch (t->building) {
        case BLD_BELT:
        case BLD_TUNNEL_IN:
            if (t->item == ITEM_NONE) {
                t->item = item;
                t->progress = 0;
                t->moved = 1;
                return 1;
            }
            return 0;

        case BLD_BALANCER:
            if (fromBalSide && (t->item != ITEM_NONE || t->sideItem != ITEM_NONE)) return 0;
            if (t->item == ITEM_NONE) {
                t->item = item;
                t->moved = 1;
                if (fromBalSide) t->flags |= 8; else t->flags &= ~8;
                return 1;
            }
            if (t->sideItem == ITEM_NONE) {
                t->sideItem = item;
                t->moved = 1;
                if (fromBalSide) t->flags |= 8;
                return 1;
            }
            return 0;

        case BLD_CUTTER:
            if (!isPaint(item) && (t->flags & 1) == 0 && t->item == ITEM_NONE && t->sideItem == ITEM_NONE) {
                t->item = item;
                t->progress = 0;
                t->moved = 1;
                return 1;
            }
            return 0;

        case BLD_ROT_CW:
        case BLD_ROT_CCW:
        case BLD_ROT_180:
            if (!isPaint(item) && t->item == ITEM_NONE) {
                t->item = item;
                t->progress = 0;
                t->moved = 1;
                return 1;
            }
            return 0;

        case BLD_PAINTER:
            if (isPaint(item) && t->sideItem == ITEM_NONE) {
                t->sideItem = item;
                t->moved = 1;
                return 1;
            }
            if (!isPaint(item) && t->item == ITEM_NONE) {
                t->item = item;
                t->progress = 0;
                t->moved = 1;
                return 1;
            }
            return 0;

        case BLD_MIXER:
            if (!isPaint(item)) return 0;
            if (t->item == ITEM_NONE) {
                t->item = item;
                t->progress = 0;
                t->moved = 1;
                return 1;
            }
            if (t->sideItem == ITEM_NONE) {
                t->sideItem = item;
                t->moved = 1;
                return 1;
            }
            return 0;

        case BLD_STACKER:
            if (isPaint(item)) return 0;
            if (inDir == t->dir) {
                if (t->item == ITEM_NONE) {
                    t->item = item;
                    t->progress = 0;
                    t->moved = 1;
                    return 1;
                }
            } else {
                if (t->sideItem == ITEM_NONE) {
                    t->sideItem = item;
                    t->moved = 1;
                    return 1;
                }
            }
            return 0;
    }
    return 0;
}

static void stepSimulation(void) {
    u8 bSpd = BELT_SPD[upgTier[0]];
    u8 eDly = EXT_DELAY[upgTier[1]];
    u8 pDly = PROC_DELAY[upgTier[2]];

    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++)
            grid[y][x].moved = 0;

    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            Tile* t = &grid[y][x];
            if (t->building == BLD_NONE || t->building == BLD_HUB || t->building == BLD_TRASH) continue;
            if (t->moved) continue;
            int nx = x + DX[t->dir];
            int ny = y + DY[t->dir];

            switch (t->building) {
                case BLD_EXTRACTOR:
                    if (t->item == ITEM_NONE) {
                        t->progress++;
                        if (t->progress >= eDly) {
                            if (t->resource >= RES_CIRCLE && t->resource <= RES_WINDMILL)
                                t->item = baseShapeID[t->resource];
                            else if (t->resource == RES_RED)   t->item = ITEM_PAINT_BASE | CID_RED;
                            else if (t->resource == RES_GREEN) t->item = ITEM_PAINT_BASE | CID_GREEN;
                            else if (t->resource == RES_BLUE)  t->item = ITEM_PAINT_BASE | CID_BLUE;
                            t->progress = 0;
                        }
                    } else if (tryPush(nx, ny, t->dir, t->item, 0)) {
                        t->item = ITEM_NONE;
                        t->progress = 0;
                    }
                    break;

                case BLD_BELT:
                    if (t->item != ITEM_NONE) {
                        if (t->progress < 15)
                            t->progress = (u8)((t->progress + bSpd > 15) ? 15 : (t->progress + bSpd));
                        if (t->progress >= 15 && tryPush(nx, ny, t->dir, t->item, 0)) {
                            t->item = ITEM_NONE;
                            t->progress = 0;
                        }
                    }
                    break;

                case BLD_TUNNEL_IN:
                    if (t->item != ITEM_NONE) {
                        if (t->progress < 15)
                            t->progress = (u8)((t->progress + bSpd > 15) ? 15 : (t->progress + bSpd));
                        if (t->progress >= 15) {
                            for (int d = 1; d <= TUNNEL_MAX_DIST; d++) {
                                int tx = x + DX[t->dir] * d;
                                int ty = y + DY[t->dir] * d;
                                if (tx < 0 || tx >= MAP_W || ty < 0 || ty >= MAP_H) break;
                                Tile* o = &grid[ty][tx];
                                if (o->building == BLD_TUNNEL_OUT && o->dir == t->dir) {
                                    if (o->item == ITEM_NONE) {
                                        o->item = t->item;
                                        o->progress = 0;
                                        o->moved = 1;
                                        t->item = ITEM_NONE;
                                        t->progress = 0;
                                    }
                                    break;
                                }
                            }
                        }
                    }
                    break;

                case BLD_TUNNEL_OUT:
                    if (t->item != ITEM_NONE) {
                        if (t->progress < 15)
                            t->progress = (u8)((t->progress + bSpd > 15) ? 15 : (t->progress + bSpd));
                        if (t->progress >= 15 && tryPush(nx, ny, t->dir, t->item, 0)) {
                            t->item = ITEM_NONE;
                            t->progress = 0;
                        }
                    }
                    break;

                case BLD_BALANCER: {
                    u16 out = t->item;
                    if (out == ITEM_NONE) {
                        t->item = t->sideItem;
                        t->sideItem = ITEM_NONE;
                        out = t->item;
                    }
                    if (out != ITEM_NONE) {
                        int noSide = (t->flags & 8) != 0;
                        int rr = t->flags & 3;
                        int sent = 0;
                        int dirsToTry = noSide ? 1 : 3;
                        for (int k = 0; k < dirsToTry; k++) {
                            int slot = noSide ? 0 : ((rr + k) % 3);
                            u8 odir = t->dir;
                            int isSide = 0;
                            if (slot == 1) { odir = (t->dir + 1) & 3; isSide = 1; }
                            else if (slot == 2) { odir = (t->dir + 3) & 3; isSide = 1; }
                            if (tryPush(x + DX[odir], y + DY[odir], odir, out, isSide)) {
                                t->item = t->sideItem;
                                t->sideItem = ITEM_NONE;
                                t->flags = (u8)((slot + 1) % 3);
                                sent = 1;
                                break;
                            }
                        }
                        if (!sent && !noSide) t->flags = (u8)((t->flags & ~3) | ((rr + 1) % 3));
                    }
                    break;
                }

                case BLD_CUTTER:
                    if ((t->flags & 1) == 0 && t->item != ITEM_NONE) {
                        if (t->progress < pDly) t->progress++;
                        if (t->progress >= pDly) {
                            u16 orig = t->item;
                            t->item = opCutHalf(orig, 0);
                            t->sideItem = opCutHalf(orig, 1);
                            t->flags |= 1;
                        }
                    }
                    if (t->flags & 1) {
                        if (t->item != ITEM_NONE && tryPush(nx, ny, t->dir, t->item, 0)) t->item = ITEM_NONE;
                        if (t->sideItem != ITEM_NONE) {
                            u8 rdir = (t->dir + 1) & 3;
                            int rx = x + DX[rdir], ry = y + DY[rdir];
                            if (rx < 0 || rx >= MAP_W || ry < 0 || ry >= MAP_H || grid[ry][rx].building == BLD_NONE)
                                t->sideItem = ITEM_NONE;
                            else if (tryPush(rx, ry, rdir, t->sideItem, 0))
                                t->sideItem = ITEM_NONE;
                        }
                        if (t->item == ITEM_NONE && t->sideItem == ITEM_NONE) {
                            t->flags &= ~1;
                            t->progress = 0;
                        }
                    }
                    break;

                case BLD_ROT_CW:
                case BLD_ROT_CCW:
                case BLD_ROT_180:
                    if (t->item != ITEM_NONE) {
                        if (t->progress < pDly) t->progress++;
                        if (t->progress >= pDly) {
                            u16 out = (t->building == BLD_ROT_CW) ? opRotateCW(t->item)
                                    : (t->building == BLD_ROT_CCW) ? opRotateCCW(t->item)
                                    : opRotate180(t->item);
                            if (tryPush(nx, ny, t->dir, out, 0)) {
                                t->item = ITEM_NONE;
                                t->progress = 0;
                            }
                        }
                    }
                    break;

                case BLD_PAINTER:
                    if (t->item != ITEM_NONE && t->sideItem != ITEM_NONE) {
                        if (t->progress < pDly) t->progress++;
                        if (t->progress >= pDly) {
                            u16 out = opPaint(t->item, t->sideItem);
                            if (tryPush(nx, ny, t->dir, out, 0)) {
                                t->item = ITEM_NONE;
                                t->sideItem = ITEM_NONE;
                                t->progress = 0;
                            }
                        }
                    }
                    break;

                case BLD_MIXER:
                    if (t->item != ITEM_NONE && t->sideItem != ITEM_NONE) {
                        if (t->progress < pDly) t->progress++;
                        if (t->progress >= pDly) {
                            u16 out = (u16)(ITEM_PAINT_BASE | (paintColorID(t->item) | paintColorID(t->sideItem)));
                            if (tryPush(nx, ny, t->dir, out, 0)) {
                                t->item = ITEM_NONE;
                                t->sideItem = ITEM_NONE;
                                t->progress = 0;
                            }
                        }
                    }
                    break;

                case BLD_STACKER:
                    if (t->item != ITEM_NONE && t->sideItem != ITEM_NONE) {
                        if (t->progress < pDly) t->progress++;
                        if (t->progress >= pDly) {
                            u16 out = opStack(t->item, t->sideItem);
                            if (tryPush(nx, ny, t->dir, out, 0)) {
                                t->item = ITEM_NONE;
                                t->sideItem = ITEM_NONE;
                                t->progress = 0;
                            }
                        }
                    }
                    break;
            }
        }
    }
}

static void countStats(int* outB, int* outE, int* outM, int* outI) {
    int b = 0, e = 0, m = 0, it = 0;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            Tile* t = &grid[y][x];
            if (t->building == BLD_BELT || t->building == BLD_TUNNEL_IN ||
                t->building == BLD_TUNNEL_OUT || t->building == BLD_BALANCER) b++;
            else if (t->building == BLD_EXTRACTOR) e++;
            else if (t->building >= BLD_TRASH && t->building <= BLD_STACKER) m++;
            if (t->item != ITEM_NONE) it++;
            if (t->sideItem != ITEM_NONE) it++;
        }
    }
    *outB = b; *outE = e; *outM = m; *outI = it;
}

// --- التحقق من اتصال الأحزمة والمباني ---

static int outputsInto(int fx, int fy, int tx, int ty) {
    if (fx < 0 || fx >= MAP_W || fy < 0 || fy >= MAP_H) return 0;
    const Tile* f = &grid[fy][fx];
    u8 b = f->building;
    if (b == BLD_NONE || b == BLD_HUB || b == BLD_TRASH || b == BLD_TUNNEL_IN) return 0;
    if (fx + DX[f->dir] == tx && fy + DY[f->dir] == ty) return 1;
    if (b == BLD_CUTTER) {
        u8 rd = (f->dir + 1) & 3;
        if (fx + DX[rd] == tx && fy + DY[rd] == ty) return 1;
    }
    if (b == BLD_BALANCER) {
        u8 d1 = (f->dir + 1) & 3, d3 = (f->dir + 3) & 3;
        if ((fx + DX[d1] == tx && fy + DY[d1] == ty) ||
            (fx + DX[d3] == tx && fy + DY[d3] == ty)) return 1;
    }
    return 0;
}

static inline int sameRes(int x, int y, u8 res) {
    if (x < 0 || x >= MAP_W || y < 0 || y >= MAP_H) return 0;
    return grid[y][x].resource == res;
}

// --- الأحزمة والمباني بأسلوب shapez المسطّح النظيف ---

static int getBeltShapeKind(int mx, int my, u8 dir, int* inBack, int* inLeft, int* inRight) {
    u8 back  = dir ^ 2;
    u8 left  = (dir + 3) & 3;
    u8 right = (dir + 1) & 3;
    *inBack  = outputsInto(mx + DX[back],  my + DY[back],  mx, my);
    *inLeft  = outputsInto(mx + DX[left],  my + DY[left],  mx, my);
    *inRight = outputsInto(mx + DX[right], my + DY[right], mx, my);
    if (*inLeft && !*inBack && !*inRight) return 1;
    if (*inRight && !*inBack && !*inLeft) return 2;
    return 0;
}

static void drawBeltTile16(int px, int py, int mx, int my, u8 dir, const Theme* th, int phase) {
    int inBack = 0, inLeft = 0, inRight = 0;
    int kind = getBeltShapeKind(mx, my, dir, &inBack, &inLeft, &inRight);

    if (kind == 0) {
        for (int v = 0; v < 16; v++) {
            for (int u = 0; u < 16; u++) {
                int hasSide = ((inLeft && u <= 1 && v >= 2 && v <= 13) ||
                               (inRight && u >= 14 && v >= 2 && v <= 13));
                u16 c;
                if (u == 0 || u == 15) {
                    if (hasSide) c = th->beltBed;
                    else continue;
                } else if (u == 1 || u == 14) {
                    if (hasSide) {
                        int off = (u <= 7) ? (7 - u) : (u - 8);
                        int band = (v - off + phase + 24) % 6;
                        c = (band <= 1) ? th->beltChev : th->beltBed;
                    } else {
                        c = th->beltRail;
                    }
                } else {
                    int off = (u <= 7) ? (7 - u) : (u - 8);
                    int band = (v - off + phase + 24) % 6;
                    c = (band <= 1) ? th->beltChev : th->beltBed;
                }
                putLocal(px, py, u, v, dir, c);
            }
        }
        if (!inBack) {
            for (int u = 1; u <= 14; u++) putLocal(px, py, u, 15, dir, th->beltRail);
        }
    } else {
        int mirror = (kind == 2);
        for (int v = 0; v < 16; v++) {
            for (int u = 0; u < 16; u++) {
                int uu = mirror ? (15 - u) : u;
                int d2 = uu * uu + v * v;
                int d = (d2 < 512) ? distLut[d2] : 16;
                if (d < 1 || d > 14) continue;
                u16 c;
                if (d == 1 || d == 14) {
                    c = th->beltRail;
                } else {
                    int prog = (uu - v) + 8;
                    int off = iabs(d - 8);
                    int band = (prog + off - phase + 60) % 6;
                    c = (band <= 1) ? th->beltChev : th->beltBed;
                }
                putLocal(px, py, u, v, dir, c);
            }
        }
    }
}

static void drawSpriteBody16(int px, int py, const Theme* th) {
    drawRoundFill(px + 1, py + 1, 14, 14, th->bldBody);
    drawRoundBorder(px + 1, py + 1, 14, 14, th->bldEdge);
    fillRect(px + 3, py + 2, 10, 1, th->bldTop);
    fillRect(px + 2, py + 3, 1, 10, th->bldTop);
    fillRect(px + 3, py + 13, 10, 1, th->bldShade);
    fillRect(px + 13, py + 3, 1, 10, th->bldShade);
}

static void drawPortOut(int px, int py, u8 dir, const Theme* th, u16 tipCol) {
    fillLocalRect(px, py, 5, 0, 6, 1, dir, th->bldPanel);
    putLocal(px, py, 7, 0, dir, tipCol);
    putLocal(px, py, 8, 0, dir, tipCol);
    fillLocalRect(px, py, 6, 1, 4, 1, dir, tipCol);
}

static void drawPortIn(int px, int py, u8 dir, const Theme* th, u16 col) {
    fillLocalRect(px, py, 5, 15, 6, 1, dir, th->bldPanel);
    putLocal(px, py, 7, 13, dir, col);
    putLocal(px, py, 8, 13, dir, col);
    fillLocalRect(px, py, 6, 14, 4, 1, dir, col);
}

static void drawRotateArc16(int px, int py, int ccw, u16 col, u16 tipCol) {
    static const u8 ax[17] = { 6, 7, 8, 9, 10, 11, 11, 11, 11, 11, 10, 9, 8, 7, 6, 5, 4 };
    static const u8 ay[17] = { 3, 3, 3, 3,  4,  5,  6,  7,  8,  9, 10, 11, 11, 11, 11, 10, 9 };
    for (int i = 0; i < 17; i++) {
        int x = ccw ? (15 - ax[i]) : ax[i];
        putPixel(px + x, py + ay[i], col);
    }
    int hx = ccw ? (15 - 4) : 4;
    putPixel(px + hx, py + 8, tipCol);
    putPixel(px + hx, py + 7, tipCol);
    putPixel(px + hx - (ccw ? 1 : -1), py + 8, tipCol);
    putPixel(px + hx + (ccw ? 1 : -1), py + 8, tipCol);
}

static void drawMachineSprite16(int px, int py, u8 bld, u8 dir, u16 item, u16 sideItem, int animate, int isActiveRes) {
    const Theme* th = &THEMES[themeIdx];
    int spin = animate ? ((animFrame / 6) & 3) : 0;

    switch (bld) {
        case BLD_BELT: {
            int ph = animate ? ((animFrame / 4) % 6) : 0;
            for (int v = 2; v <= 13; v++) {
                for (int u = 1; u <= 14; u++) {
                    u16 c = (u == 1 || u == 14) ? th->beltRail
                          : (((v - ((u <= 7) ? (7 - u) : (u - 8)) + ph + 24) % 6) <= 1) ? th->beltChev : th->beltBed;
                    putLocal(px, py, u, v, dir, c);
                }
            }
            break;
        }
        case BLD_EXTRACTOR:
            drawSpriteBody16(px, py, th);
            // مسامير الزوايا الخفيفة
            putPixel(px + 3, py + 3, th->bldShade);
            putPixel(px + 12, py + 3, th->bldShade);
            putPixel(px + 3, py + 12, th->bldShade);
            putPixel(px + 12, py + 12, th->bldShade);
            // مثقاب دائري بالمنتصف
            drawRoundFill(px + 4, py + 4, 8, 8, th->bldPanel);
            drawRoundBorder(px + 4, py + 4, 8, 8, th->bldEdge);
            if (isActiveRes && (spin & 1)) {
                putPixel(px + 6, py + 6, th->uiAccent);
                putPixel(px + 9, py + 6, th->uiAccent);
                putPixel(px + 6, py + 9, th->uiAccent);
                putPixel(px + 9, py + 9, th->uiAccent);
                fillRect(px + 7, py + 7, 2, 2, th->bldEdge);
            } else {
                u16 drill = isActiveRes ? th->uiAccent : th->bldAccent;
                fillRect(px + 7, py + 5, 2, 6, drill);
                fillRect(px + 5, py + 7, 6, 2, drill);
                fillRect(px + 7, py + 7, 2, 2, th->bldTop);
            }
            drawPortOut(px, py, dir, th, th->portArrow);
            break;

        case BLD_BALANCER:
            drawSpriteBody16(px, py, th);
            fillLocalRect(px, py, 7, 3, 2, 10, dir, th->portArrow);
            fillLocalRect(px, py, 3, 7, 10, 2, dir, th->portArrow);
            // أسهم جانبية للتوزيع
            putLocal(px, py, 3, 6, dir, th->portArrow);
            putLocal(px, py, 3, 9, dir, th->portArrow);
            putLocal(px, py, 12, 6, dir, th->portArrow);
            putLocal(px, py, 12, 9, dir, th->portArrow);
            // نواة توازن خفيفة بالمنتصف
            fillLocalRect(px, py, 7, 7, 2, 2, dir, th->uiAccent);
            drawPortIn(px, py, dir, th, th->bldAccent);
            drawPortOut(px, py, dir, th, th->portArrow);
            break;

        case BLD_TUNNEL_IN: {
            drawSpriteBody16(px, py, th);
            // مسار الحزام الداخل إلى النفق من الخلف
            fillLocalRect(px, py, 3, 9, 10, 7, dir, th->beltBed);
            fillLocalRect(px, py, 2, 9, 1, 7, dir, th->beltRail);
            fillLocalRect(px, py, 13, 9, 1, 7, dir, th->beltRail);
            // سهم داخل نحو الفم
            putLocal(px, py, 7, 11, dir, th->beltChev);
            putLocal(px, py, 8, 11, dir, th->beltChev);
            fillLocalRect(px, py, 6, 12, 4, 1, dir, th->beltChev);
            // قوس/غطاء النفق العلوي مع خط تمييز أزرق للدخول
            drawLocalRoundFill(px, py, 2, 2, 12, 8, dir, th->bldEdge);
            drawLocalRoundFill(px, py, 3, 3, 10, 6, dir, th->bldPanel);
            fillLocalRect(px, py, 4, 5, 8, 1, dir, th->uiAccent);
            fillLocalRect(px, py, 3, 8, 10, 2, dir, th->trashPit);
            break;
        }

        case BLD_TUNNEL_OUT: {
            drawSpriteBody16(px, py, th);
            // مسار الحزام الخارج للأمام
            fillLocalRect(px, py, 3, 0, 10, 7, dir, th->beltBed);
            fillLocalRect(px, py, 2, 0, 1, 7, dir, th->beltRail);
            fillLocalRect(px, py, 13, 0, 1, 7, dir, th->beltRail);
            // سهم خارج من الفم
            putLocal(px, py, 7, 2, dir, th->uiAmber);
            putLocal(px, py, 8, 2, dir, th->uiAmber);
            fillLocalRect(px, py, 6, 3, 4, 1, dir, th->uiAmber);
            // قوس/غطاء النفق السفلي مع خط تمييز عنبري للخروج
            drawLocalRoundFill(px, py, 2, 6, 12, 8, dir, th->bldEdge);
            drawLocalRoundFill(px, py, 3, 7, 10, 6, dir, th->bldPanel);
            fillLocalRect(px, py, 4, 10, 8, 1, dir, th->uiAmber);
            fillLocalRect(px, py, 3, 6, 10, 2, dir, th->trashPit);
            break;
        }

        case BLD_TRASH:
            drawSpriteBody16(px, py, th);
            drawRoundFill(px + 4, py + 4, 8, 8, th->trashPit);
            drawRoundBorder(px + 4, py + 4, 8, 8, th->bldEdge);
            for (int k = -2; k <= 2; k++) {
                putPixel(px + 8 + k, py + 8 + k, th->uiRed);
                putPixel(px + 8 + k, py + 8 - k, th->uiRed);
                putPixel(px + 7 + k, py + 8 + k, th->uiRed);
                putPixel(px + 7 + k, py + 8 - k, th->uiRed);
            }
            if (animate && (spin & 1)) fillRect(px + 7, py + 7, 2, 2, C15(31, 20, 20));
            break;

        case BLD_CUTTER: {
            drawSpriteBody16(px, py, th);
            // نصفا شكل رماديان يمين ويسار خط القطع (مُدوَّران مع dir)
            drawLocalRoundFill(px, py, 3, 5, 3, 6, dir, th->bldShade);
            drawLocalRoundBorder(px, py, 3, 5, 3, 6, dir, th->bldEdge);
            drawLocalRoundFill(px, py, 10, 5, 3, 6, dir, th->bldShade);
            drawLocalRoundBorder(px, py, 10, 5, 3, 6, dir, th->bldEdge);
            // شفرة القطع العمودية بالمنتصف
            fillLocalRect(px, py, 7, 3, 2, 10, dir, th->cutterAccent);
            if (animate && (spin & 1)) fillLocalRect(px, py, 7, 5, 2, 2, dir, C15(31, 31, 28));
            else                       fillLocalRect(px, py, 7, 9, 2, 2, dir, C15(31, 31, 28));
            drawPortIn(px, py, dir, th, th->bldAccent);
            drawPortOut(px, py, dir, th, th->portArrow);
            drawPortOut(px, py, (dir + 1) & 3, th, th->cutterAccent);
            break;
        }

        case BLD_ROT_CW:
            drawSpriteBody16(px, py, th);
            drawRoundFill(px + 3, py + 3, 10, 10, th->bldPanel);
            drawRotateArc16(px, py, 0, th->bldEdge, th->rotCwAccent);
            drawPortIn(px, py, dir, th, th->bldAccent);
            drawPortOut(px, py, dir, th, th->portArrow);
            break;

        case BLD_ROT_CCW:
            drawSpriteBody16(px, py, th);
            drawRoundFill(px + 3, py + 3, 10, 10, th->bldPanel);
            drawRotateArc16(px, py, 1, th->bldEdge, th->uiAccent);
            drawPortIn(px, py, dir, th, th->bldAccent);
            drawPortOut(px, py, dir, th, th->portArrow);
            break;

        case BLD_ROT_180:
            drawSpriteBody16(px, py, th);
            drawRoundFill(px + 3, py + 3, 10, 10, th->bldPanel);
            // سهما انقلاب متعاكسان
            fillLocalRect(px, py, 5, 4, 1, 7, dir, th->bldEdge);
            putLocal(px, py, 4, 5, dir, th->rot180Accent);
            putLocal(px, py, 6, 5, dir, th->rot180Accent);
            putLocal(px, py, 5, 4, dir, th->rot180Accent);
            fillLocalRect(px, py, 10, 5, 1, 7, dir, th->bldEdge);
            putLocal(px, py, 9, 10, dir, th->rot180Accent);
            putLocal(px, py, 11, 10, dir, th->rot180Accent);
            putLocal(px, py, 10, 11, dir, th->rot180Accent);
            drawPortIn(px, py, dir, th, th->bldAccent);
            drawPortOut(px, py, dir, th, th->portArrow);
            break;

        case BLD_PAINTER: {
            drawSpriteBody16(px, py, th);
            u16 ink = (sideItem != ITEM_NONE) ? getColorRGB(paintColorID(sideItem)) : th->bldShade;
            // أسطوانة/خزّان الطلاء
            drawLocalRoundFill(px, py, 3, 5, 10, 5, dir, ink);
            drawLocalRoundBorder(px, py, 3, 5, 10, 5, dir, th->bldEdge);
            if (sideItem != ITEM_NONE) {
                fillLocalRect(px, py, 4, 6, 2, 1, dir, C15(31, 31, 31));
            } else {
                fillLocalRect(px, py, 7, 7, 2, 1, dir, th->uiRed);
            }
            // مقبض الفرشاة
            fillLocalRect(px, py, 6, 10, 4, 1, dir, th->bldShade);
            fillLocalRect(px, py, 7, 10, 2, 3, dir, th->bldEdge);
            drawPortIn(px, py, dir, th, th->bldAccent);
            drawPortOut(px, py, dir, th, th->portArrow);
            break;
        }

        case BLD_MIXER: {
            drawSpriteBody16(px, py, th);
            u16 c1 = (item != ITEM_NONE) ? getColorRGB(paintColorID(item)) : C15(31, 10, 11);
            u16 c2 = (sideItem != ITEM_NONE) ? getColorRGB(paintColorID(sideItem)) : C15(10, 18, 31);
            u16 cm = (item != ITEM_NONE && sideItem != ITEM_NONE)
                   ? getColorRGB(paintColorID(item) | paintColorID(sideItem))
                   : C15(26, 10, 31);
            // حوضا الإدخال (خلف) + قنوات + حوض المزج (أمام)
            drawLocalRoundFill(px, py, 3, 8, 4, 5, dir, c1);
            drawLocalRoundBorder(px, py, 3, 8, 4, 5, dir, th->bldEdge);
            drawLocalRoundFill(px, py, 9, 8, 4, 5, dir, c2);
            drawLocalRoundBorder(px, py, 9, 8, 4, 5, dir, th->bldEdge);
            fillLocalRect(px, py, 5, 7, 1, 1, dir, th->bldPanel);
            fillLocalRect(px, py, 10, 7, 1, 1, dir, th->bldPanel);
            drawLocalRoundFill(px, py, 5, 3, 6, 5, dir, cm);
            drawLocalRoundBorder(px, py, 5, 3, 6, 5, dir, th->bldEdge);
            putLocal(px, py, 6, 4, dir, C15(31, 31, 31));
            drawPortOut(px, py, dir, th, th->portArrow);
            break;
        }

        case BLD_STACKER: {
            drawSpriteBody16(px, py, th);
            int press = (item != ITEM_NONE && sideItem != ITEM_NONE && (spin & 1)) ? 1 : 0;
            // مربع القاعدة (سفلي/خلفي)
            drawLocalRoundFill(px, py, 3, 6, 7, 7, dir, th->bldShade);
            drawLocalRoundBorder(px, py, 3, 6, 7, 7, dir, th->bldEdge);
            // مربع الطبقة العلوية المتراكبة
            u16 topFill = (sideItem != ITEM_NONE) ? th->uiGreenHi : th->bldTop;
            drawLocalRoundFill(px, py, 6, 3 + press, 7, 7, dir, topFill);
            drawLocalRoundBorder(px, py, 6, 3 + press, 7, 7, dir, th->bldEdge);
            // دلائل المداخل (خلف = قاعدة، جانب = علوي)
            putLocal(px, py, 1, 7, dir, th->uiAmber);
            putLocal(px, py, 1, 8, dir, th->uiAmber);
            putLocal(px, py, 14, 7, dir, th->uiAmber);
            putLocal(px, py, 14, 8, dir, th->uiAmber);
            drawPortIn(px, py, dir, th, th->uiAccent);
            drawPortOut(px, py, dir, th, th->portArrow);
            break;
        }
    }
}

// --- رسم الشاشة العلوية المتناغمة مع الثيم (Classic Light & Dark Blueprint) ---

static void drawRecipeStrip(const Theme* th, int totalBlds, int liveItems) {
    drawCard(6, 141, 244, 30, th, th->uiBorder);
    fillRect(168, 146, 1, 20, th->uiBorder);

    if (currentTarget != ITEM_NONE && !isPaint(currentTarget) && currentTarget < shapeCount) {
        const ShapeDef* s = &shapeTable[currentTarget];
        int nl = shapeLayerCount(currentTarget);
        int hasS = 0, hasC = 0, hasColMask = 0, partial = 0;
        for (int l = 0; l < nl; l++) {
            for (int q = 0; q < 4; q++) {
                int st = quadShape(s->layer[l], q);
                if (st == 0) partial = 1;
                else {
                    hasS |= (1 << st);
                    int ci = quadColor(s->layer[l], q);
                    if (ci != 0) { hasC |= (1 << ci); hasColMask |= ci; }
                }
            }
        }
        drawText(11, 146, "REQ:", th->uiMuted);
        int px = 38;
        for (int st = 1; st <= 4; st++) {
            if (hasS & (1 << st)) {
                drawShape(px + 5, 149, 5, baseShapeID[st]);
                px += 13;
            }
        }
        for (int ci = 1; ci <= 7; ci++) {
            if (hasC & (1 << ci)) {
                drawShape(px + 4, 149, 4, (u16)(ITEM_PAINT_BASE | ci));
                px += 11;
            }
        }
        int needMix = (hasC & ((1 << CID_YELLOW) | (1 << CID_PURPLE) | (1 << CID_CYAN) | (1 << CID_WHITE))) != 0;
        char ops[28];
        snprintf(ops, sizeof(ops), "L:%d %s%s%s%s",
                 nl,
                 partial ? "CUT " : "",
                 (hasColMask != 0) ? "PNT " : "",
                 needMix ? "MIX " : "",
                 (nl > 1 || (hasS & (hasS - 1)) != 0 || partial) ? "STK" : "EXT");
        drawText(11, 159, ops, th->uiAmber);
    }

    char buf[24];
    snprintf(buf, sizeof(buf), "BLD:%4d", totalBlds);
    drawText(174, 146, buf, th->uiText);
    snprintf(buf, sizeof(buf), "ITM:%4d", liveItems);
    drawText(174, 159, buf, (themeIdx == 0) ? th->uiGreen : th->uiGreenHi);
}

static void drawTopHub(const Theme* th, int totalBlds, int liveItems) {
    char buf[36];

    drawCard(6, 26, 94, 110, th, (levelUpFlash > 0 && (levelUpFlash & 4)) ? th->uiGreenHi : th->uiBorder);
    if (currentLevel < NUM_LEVELS) snprintf(buf, sizeof(buf), "LVL %d/%d", currentLevel + 1, NUM_LEVELS);
    else snprintf(buf, sizeof(buf), "FREE %d", currentLevel + 1);
    drawTextCentered(6, 94, 30, buf, th->uiAccent);

    drawRoundFill(14, 40, 78, 56, th->prevBg);
    for (int gy = 48; gy < 96; gy += 12) fillRect(15, gy, 76, 1, th->prevLn);
    for (int gx = 22; gx < 92; gx += 12) fillRect(gx, 41, 1, 54, th->prevLn);
    drawRoundBorder(14, 40, 78, 56, th->uiBorder);
    drawShapeShadow(55, 70, 22, currentTarget, th->prevShadow);
    drawShape(53, 68, 22, currentTarget);

    drawLayerCodes(53, 100, currentTarget);
    const char* lvName = (currentLevel < NUM_LEVELS) ? LEVELS[currentLevel].title : "PROCEDURAL";
    drawTextCentered(6, 94, 125, lvName, th->uiText);

    drawCard(105, 26, 145, 53, th, th->uiBorder);
    drawText(111, 31, "GOAL", th->uiMuted);
    int pct = (currentGoal > 0) ? (delivered * 100) / currentGoal : 0;
    if (pct > 100) pct = 100;
    snprintf(buf, sizeof(buf), "%2d/%-2d %3d%%", delivered, currentGoal, pct);
    drawText(184, 31, buf, th->uiText);

    drawRoundFill(111, 43, 133, 12, th->uiWell);
    int barW = (currentGoal > 0) ? (delivered * 131) / currentGoal : 0;
    if (barW > 131) barW = 131;
    if (barW > 0) {
        fillRect(112, 44, barW, 10, th->uiGreen);
        fillRect(112, 44, barW, 3, th->uiGreenHi);
    }
    drawRoundBorder(111, 43, 133, 12, th->uiBorder);

    snprintf(buf, sizeof(buf), "%d.%d/S", avgRate10 / 10, avgRate10 % 10);
    drawText(111, 62, buf, th->uiAccent);
    snprintf(buf, sizeof(buf), "TOT:%d", totalDelivered);
    drawText(152, 62, buf, th->uiText);
    snprintf(buf, sizeof(buf), "%02d:%02d", elapsedSeconds / 60, elapsedSeconds % 60);
    drawText(214, 62, buf, th->uiMuted);

    drawCard(105, 84, 145, 52, th, th->uiBorder);
    drawText(111, 89, "OUTPUT/SEC", th->uiMuted);
    snprintf(buf, sizeof(buf), "PK:%d", peakRate);
    drawText(210, 89, buf, th->uiAmber);
    int maxS = (peakRate < 3) ? 3 : peakRate;
    drawRoundFill(111, 100, 133, 30, th->uiWell);
    for (int gx = 113; gx < 243; gx += 4) putPixel(gx, 115, th->uiBorder);
    fillRect(111, 129, 133, 1, th->uiBorder);
    for (int i = 0; i < GRAPH_BARS; i++) {
        int val = rateHistory[i];
        int bh = (val * 27) / maxS;
        if (val > 0 && bh < 2) bh = 2;
        if (bh > 27) bh = 27;
        int bx = 112 + i * 6;
        if (bh > 0) {
            int last = (i == GRAPH_BARS - 1);
            fillRect(bx, 129 - bh, 4, bh, last ? th->uiAccent : th->uiGreen);
            fillRect(bx, 129 - bh, 4, 2, last ? th->uiAccent : th->uiGreenHi);
        } else {
            fillRect(bx, 128, 4, 1, th->uiBorder);
        }
    }

    drawRecipeStrip(th, totalBlds, liveItems);
}

static void drawTopMap(const Theme* th, int b, int e, int m, int it) {
    char buf[28];

    drawCard(6, 26, 152, 145, th, th->uiBorder);
    drawText(12, 30, "WORLD 48X36", th->uiAccent);
    snprintf(buf, sizeof(buf), "Z:%s", zoomOut ? "OUT" : "1X");
    drawText(118, 30, buf, th->uiAmber);

    int mx0 = 10, my0 = 40;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            Tile* t = &grid[y][x];
            u16 c = th->bg;
            if (t->resource >= RES_CIRCLE && t->resource <= RES_WINDMILL)
                c = th->patchShapeEdge;
            else if (t->resource == RES_RED)   c = (themeIdx == 0) ? C15(28, 17, 17) : C15(24, 8, 8);
            else if (t->resource == RES_GREEN) c = (themeIdx == 0) ? C15(16, 26, 18) : C15(7, 22, 10);
            else if (t->resource == RES_BLUE)  c = (themeIdx == 0) ? C15(16, 21, 29) : C15(7, 13, 25);
            if (t->building != BLD_NONE) c = getBuildingMapColor(t->building);
            fillRect(mx0 + x * 3, my0 + y * 3, 3, 3, c);
            if (t->building == BLD_BELT && t->item != ITEM_NONE) {
                putPixel(mx0 + x * 3 + 1, my0 + y * 3 + 1, th->uiCard);
            }
        }
    }
    drawRectOutline(mx0 + camX * 3, my0 + camY * 3, visColsNow() * 3, visRowsNow() * 3, th->uiAmber);
    putPixel(mx0 + lastSelX * 3 + 1, my0 + lastSelY * 3 + 1, th->uiRed);
    drawText(12, 154, "X:ZOOM SEL:HUB", th->uiMuted);

    drawCard(162, 26, 88, 145, th, th->uiBorder);
    drawText(168, 31, "STATS", th->uiAccent);
    fillRect(166, 40, 80, 1, th->uiBorder);
    snprintf(buf, sizeof(buf), "BLT:%4d", b);  drawText(168, 45, buf, th->uiText);
    snprintf(buf, sizeof(buf), "EXT:%4d", e);  drawText(168, 56, buf, th->uiText);
    snprintf(buf, sizeof(buf), "MCH:%4d", m);  drawText(168, 67, buf, th->uiText);
    snprintf(buf, sizeof(buf), "ITM:%4d", it); drawText(168, 78, buf, (themeIdx == 0) ? th->uiGreen : th->uiGreenHi);

    fillRect(166, 90, 80, 1, th->uiBorder);
    snprintf(buf, sizeof(buf), "T %2d,%2d", lastSelX, lastSelY);
    drawText(168, 95, buf, th->uiAmber);

    Tile* st = &grid[lastSelY][lastSelX];
    if (st->building != BLD_NONE) {
        drawText(168, 106, BLD_NAMES[st->building], th->uiText);
        snprintf(buf, sizeof(buf), "D:%s", DIR_SHORT[st->dir]);
        drawText(168, 117, buf, th->uiMuted);
        u16 pv = (st->item != ITEM_NONE) ? st->item : st->sideItem;
        if (pv != ITEM_NONE) {
            drawRoundFill(188, 130, 36, 36, th->prevBg);
            drawRoundBorder(188, 130, 36, 36, th->uiBorder);
            drawShapeShadow(207, 149, 13, pv, th->prevShadow);
            drawShape(206, 148, 13, pv);
        }
    } else if (st->resource != RES_NONE) {
        const char* rn = "RES";
        u16 ri = ITEM_NONE;
        if (st->resource >= RES_CIRCLE && st->resource <= RES_WINDMILL) {
            ri = baseShapeID[st->resource];
            rn = (st->resource == RES_CIRCLE) ? "CIRCLE" : (st->resource == RES_SQUARE) ? "SQUARE"
               : (st->resource == RES_STAR) ? "STAR" : "WINDML";
        } else if (st->resource == RES_RED) { rn = "RED"; ri = ITEM_PAINT_BASE | CID_RED; }
        else if (st->resource == RES_GREEN) { rn = "GREEN"; ri = ITEM_PAINT_BASE | CID_GREEN; }
        else if (st->resource == RES_BLUE)  { rn = "BLUE"; ri = ITEM_PAINT_BASE | CID_BLUE; }
        drawText(168, 106, rn, th->uiText);
        drawRoundFill(188, 130, 36, 36, th->prevBg);
        drawRoundBorder(188, 130, 36, 36, th->uiBorder);
        drawShapeShadow(207, 149, 12, ri, th->prevShadow);
        drawShape(206, 148, 12, ri);
    } else {
        drawText(168, 106, "EMPTY", th->uiMuted);
    }
}

static void drawTopTech(const Theme* th) {
    char buf[36];
    const u16 cols[3] = { th->uiAccent, th->uiAmber, th->uiGreen };
    const char* desc[3] = { "BELT + TUNNEL", "MINING RATE", "ALL MACHINES" };

    for (int i = 0; i < 3; i++) {
        int cy = 27 + i * 47;
        drawCard(6, cy, 244, 42, th, th->uiBorder);
        fillRect(7, cy + 2, 4, 38, cols[i]);

        snprintf(buf, sizeof(buf), "%s  T%d/%d", UPG_NAMES[i], upgTier[i] + 1, MAX_UPG_TIER);
        drawText(16, cy + 6, buf, th->uiText);
        drawText(16, cy + 17, desc[i], th->uiMuted);

        if (upgTier[i] >= MAX_UPG_TIER - 1) {
            drawRoundFill(16, cy + 28, 172, 8, th->uiGreen);
            fillRect(17, cy + 29, 170, 2, th->uiGreenHi);
            drawText(198, cy + 18, "MAX!", (themeIdx == 0) ? th->uiGreen : th->uiGreenHi);
        } else {
            int g = UPG_GOALS[upgTier[i]];
            int d = upgDeliv[i];
            drawRoundFill(16, cy + 28, 168, 8, th->uiWell);
            int bw = (d * 166) / g;
            if (bw > 166) bw = 166;
            if (bw > 0) fillRect(17, cy + 29, bw, 6, cols[i]);
            drawRoundBorder(16, cy + 28, 168, 8, th->uiBorder);
            snprintf(buf, sizeof(buf), "%2d/%2d", d, g);
            drawText(152, cy + 17, buf, th->uiText);

            drawRoundFill(198, cy + 4, 38, 34, th->prevBg);
            drawRoundBorder(198, cy + 4, 38, 34, th->uiBorder);
            drawShapeShadow(218, cy + 22, 12, upgTarget[i], th->prevShadow);
            drawShape(217, cy + 21, 12, upgTarget[i]);
        }
    }
}

static void drawTopGuide(const Theme* th) {
    drawCard(6, 26, 244, 62, th, th->uiBorder);
    drawText(12, 31, "COLOR MIXING (MIXER):", th->uiAccent);
    const int mixes[4][3] = {
        { CID_RED, CID_GREEN, CID_YELLOW },
        { CID_RED, CID_BLUE,  CID_PURPLE },
        { CID_GREEN, CID_BLUE, CID_CYAN },
        { CID_YELLOW, CID_BLUE, CID_WHITE }
    };
    for (int i = 0; i < 4; i++) {
        int gx = 16 + (i % 2) * 118;
        int gy = 47 + (i / 2) * 19;
        drawShape(gx + 5, gy + 4, 5, (u16)(ITEM_PAINT_BASE | mixes[i][0]));
        drawChar(gx + 14, gy, '+', th->uiText);
        drawShape(gx + 26, gy + 4, 5, (u16)(ITEM_PAINT_BASE | mixes[i][1]));
        drawChar(gx + 35, gy, '=', th->uiText);
        drawShape(gx + 48, gy + 4, 5, (u16)(ITEM_PAINT_BASE | mixes[i][2]));
        const char* nm = (i == 0) ? "YLW" : (i == 1) ? "PRP" : (i == 2) ? "CYN" : "WHT";
        drawText(gx + 58, gy, nm, getColorTextRGB(mixes[i][2]));
    }

    drawCard(6, 92, 244, 38, th, th->uiBorder);
    drawText(12, 98,  "CUT: FWD=R HALF, RIGHT=L HALF", th->uiAmber);
    drawText(12, 109, "STK: BACK=BASE, SIDE=TOP LAYER", (themeIdx == 0) ? th->uiGreen : th->uiGreenHi);
    drawText(12, 119, "TUN: MAX GAP 5 | BAL: 3-WAY", th->uiAccent);

    drawCard(6, 134, 244, 37, th, th->uiBorder);
    drawText(12, 140, "DPAD:PAN  X:ZOOM  L/R:ROTATE", th->uiText);
    drawText(12, 150, "A:PAGE 1/2  B:ERASE  Y:TAB", th->uiText);
    drawText(12, 160, "START:PAUSE  PAUSE+A:LIGHT/DARK", th->uiAmber);
}

static void renderTopScreen(void) {
    const Theme* th = &THEMES[themeIdx];
    curFB = topFB;
    clipMaxY = SCREEN_H;
    fillRect(0, 0, SCREEN_W, SCREEN_H, th->uiBg);

    fillRect(0, 0, SCREEN_W, 21, th->uiHeader);
    fillRect(0, 20, SCREEN_W, 1, th->uiBorder);
    fillRect(0, 21, SCREEN_W, 1, th->uiAccent);
    drawShape(9, 10, 5, baseShapeID[SHAPE_WINDMILL]);
    drawText(18, 7, "SHAPEZ 1.1", th->uiText);
    if (paused) {
        drawRoundFill(80, 4, 16, 13, th->uiAmber);
        drawText(85, 7, "P", th->uiOnAccent);
    }

    const char* tNames[4] = { "HUB", "MAP", "TECH", "HLP" };
    for (int i = 0; i < 4; i++) {
        int tx = 100 + i * 38;
        int act = (topTab == i);
        drawRoundFill(tx, 4, 35, 14, act ? th->uiAccent : th->uiWell);
        drawRoundBorder(tx, 4, 35, 14, act ? th->uiAccent : th->uiBorder);
        drawTextCentered(tx, 35, 7, tNames[i], act ? th->uiOnAccent : th->uiMuted);
    }

    int b = 0, e = 0, m = 0, it = 0;
    countStats(&b, &e, &m, &it);

    if (topTab == TAB_HUB) drawTopHub(th, b + e + m, it);
    else if (topTab == TAB_MAP) drawTopMap(th, b, e, m, it);
    else if (topTab == TAB_TECH) drawTopTech(th);
    else drawTopGuide(th);

    fillRect(0, 176, SCREEN_W, 16, th->uiHeader);
    fillRect(0, 176, SCREEN_W, 1, th->uiBorder);
    u8 tb = toolToBuilding(selectedTool);
    drawRoundFill(5, 180, 8, 8, (selectedTool == TOOL_ERASE) ? th->uiRed : getBuildingMapColor(tb));
    drawRoundBorder(5, 180, 8, 8, th->bldEdge);
    drawText(16, 181, TOOL_NAMES[selectedTool], th->uiText);
    drawArrow(68, 184, buildDir, 3, th->uiAmber);
    drawText(75, 181, DIR_SHORT[buildDir], th->uiAmber);
    fillRect(103, 179, 1, 10, th->uiBorder);
    drawText(108, 181, statusBuf, resolveTone(th, statusTone));
}

// --- رسم ساحة المصنع بأسلوب shapez ---

static void renderGrid(void) {
    curFB = mainFB;
    clipMaxY = GRID_AREA_H;

    const Theme* th = &THEMES[themeIdx];
    int ts = tileSizeNow();
    int cols = visColsNow();
    int rows = visRowsNow();
    int beltDiv = (upgTier[0] >= 4) ? 2 : (upgTier[0] >= 2 ? 3 : 4);
    int beltPhase = paused ? 0 : ((animFrame / beltDiv) % 6);

    // 1. الأرضية الشبكية الهادئة + بقع الموارد الناعمة
    for (int vy = 0; vy < rows; vy++) {
        int my = camY + vy;
        int py = vy * ts;
        for (int vx = 0; vx < cols; vx++) {
            int mx = camX + vx;
            int px = vx * ts;
            Tile* t = &grid[my][mx];

            fillRect(px, py, ts, ts, th->bg);
            if (ts >= 16) {
                fillRect(px, py, ts, 1, (my % 4 == 0) ? th->majorGrid : th->grid);
                fillRect(px, py, 1, ts, (mx % 4 == 0) ? th->majorGrid : th->grid);
                putPixel(px, py, th->gridDot);
            } else {
                if (my % 4 == 0) fillRect(px, py, ts, 1, th->grid);
                if (mx % 4 == 0) fillRect(px, py, 1, ts, th->grid);
            }

            if (t->resource != RES_NONE && t->resource != RES_HUB) {
                u8 res = t->resource;
                u16 pBg = th->patchShapeBg;
                u16 pEd = th->patchShapeEdge;
                if (res == RES_RED)        { pBg = th->patchRedBg;   pEd = th->patchRedEdge; }
                else if (res == RES_GREEN) { pBg = th->patchGreenBg; pEd = th->patchGreenEdge; }
                else if (res == RES_BLUE)  { pBg = th->patchBlueBg;  pEd = th->patchBlueEdge; }
                else if (((mx * 3 + my * 7) & 3) == 0) pBg = th->patchShapeAlt;

                int nU = sameRes(mx, my - 1, res);
                int nD = sameRes(mx, my + 1, res);
                int nL = sameRes(mx - 1, my, res);
                int nR = sameRes(mx + 1, my, res);

                fillRect(px, py, ts, ts, pBg);
                if (!nU) fillRect(px, py, ts, 1, pEd);
                if (!nD) fillRect(px, py + ts - 1, ts, 1, pEd);
                if (!nL) fillRect(px, py, 1, ts, pEd);
                if (!nR) fillRect(px + ts - 1, py, 1, ts, pEd);
                if (!nU && !nL) { putPixel(px, py, th->bg); putPixel(px + 1, py + 1, pEd); }
                if (!nU && !nR) { putPixel(px + ts - 1, py, th->bg); putPixel(px + ts - 2, py + 1, pEd); }
                if (!nD && !nL) { putPixel(px, py + ts - 1, th->bg); putPixel(px + 1, py + ts - 2, pEd); }
                if (!nD && !nR) { putPixel(px + ts - 1, py + ts - 1, th->bg); putPixel(px + ts - 2, py + ts - 2, pEd); }

                if (res >= RES_CIRCLE && res <= RES_WINDMILL) {
                    drawShape(px + ts / 2, py + ts / 2, (ts >= 16) ? 5 : 2, baseShapeID[res]);
                } else {
                    u16 pItem = (u16)(ITEM_PAINT_BASE | (res == RES_RED ? CID_RED : res == RES_GREEN ? CID_GREEN : CID_BLUE));
                    drawShape(px + ts / 2, py + ts / 2, (ts >= 16) ? 4 : 2, pItem);
                }
            }
        }
    }

    // 2. طبقة الظلال المسطّحة للمباني
    if (ts >= 16) {
        for (int vy = 0; vy < rows; vy++) {
            int my = camY + vy;
            int py = vy * ts;
            for (int vx = 0; vx < cols; vx++) {
                int mx = camX + vx;
                int px = vx * ts;
                u8 b = grid[my][mx].building;
                if (b != BLD_NONE && b != BLD_BELT && b != BLD_HUB) {
                    drawRoundFill(px + 2, py + 2, 14, 14, th->shadow);
                }
            }
        }
    }

    // 3. الأحزمة والمباني المحايدة
    for (int vy = 0; vy < rows; vy++) {
        int my = camY + vy;
        int py = vy * ts;
        for (int vx = 0; vx < cols; vx++) {
            int mx = camX + vx;
            int px = vx * ts;
            Tile* t = &grid[my][mx];
            if (t->building == BLD_NONE || t->building == BLD_HUB) continue;

            if (ts >= 16) {
                if (t->building == BLD_BELT) {
                    drawBeltTile16(px, py, mx, my, t->dir, th, beltPhase);
                } else {
                    drawMachineSprite16(px, py, t->building, t->dir, t->item, t->sideItem,
                                        !paused, (t->resource != RES_NONE));
                }
            } else {
                if (t->building == BLD_BELT) {
                    fillRect(px + 1, py + 1, 6, 6, th->beltBed);
                    putPixel(px + 4 + DX[t->dir] * 2, py + 4 + DY[t->dir] * 2, th->beltChev);
                } else {
                    drawRoundFill(px + 1, py + 1, 6, 6, th->bldBody);
                    drawRoundBorder(px + 1, py + 1, 6, 6, th->bldEdge);
                    putPixel(px + 3, py + 3, getBuildingMapColor(t->building));
                    putPixel(px + 3 + DX[t->dir] * 2, py + 3 + DY[t->dir] * 2, th->portArrow);
                }
            }
        }
    }

    // 4. المركز الرئيسي (Hub 4×4) بطابع shapez الأبيض والرمادي النظيف
    int hx = (HUB_X - camX) * ts;
    int hy = (HUB_Y - camY) * ts;
    int hs = HUB_SIZE * ts;
    if (hx + hs > 0 && hx < SCREEN_W && hy + hs > 0 && hy < GRID_AREA_H) {
        if (ts >= 16) drawRoundFill(hx + 3, hy + 3, hs, hs, th->shadow);
        u16 hubOuter = (levelUpFlash > 0 && (levelUpFlash & 4))
                     ? ((themeIdx == 0) ? C15(23, 30, 24) : C15(8, 22, 11))
                     : th->bldBody;
        u16 hubRim = (levelUpFlash > 0 && (levelUpFlash & 4)) ? th->uiGreen
                   : (hubPulse > 0) ? th->uiAccent : th->bldEdge;
        drawRoundFill(hx, hy, hs, hs, hubOuter);
        drawRoundBorder(hx, hy, hs, hs, hubRim);
        if (ts >= 16) {
            fillRect(hx + 2, hy + 1, hs - 4, 1, th->bldTop);
            fillRect(hx + 2, hy + hs - 2, hs - 4, 1, th->bldShade);
            u16 portCol = ((animFrame / 12) & 1) ? th->uiAccent : th->portArrow;
            for (int k = 0; k < 4; k++) {
                int p = 8 + k * 16 - 2;
                fillRect(hx + p, hy + 2, 4, 2, portCol);
                fillRect(hx + p, hy + hs - 4, 4, 2, portCol);
                fillRect(hx + 2, hy + p, 2, 4, portCol);
                fillRect(hx + hs - 4, hy + p, 2, 4, portCol);
            }
            drawRoundFill(hx + 6, hy + 6, hs - 12, hs - 18, th->prevBg);
            for (int gx = hx + 14; gx < hx + hs - 6; gx += 12) fillRect(gx, hy + 7, 1, hs - 20, th->prevLn);
            for (int gy = hy + 14; gy < hy + hs - 12; gy += 12) fillRect(hx + 7, gy, hs - 14, 1, th->prevLn);
            drawRoundBorder(hx + 6, hy + 6, hs - 12, hs - 18, th->bldEdge);
            drawShapeShadow(hx + hs / 2 + 1, hy + hs / 2 - 2, 17, currentTarget, th->prevShadow);
            drawShape(hx + hs / 2, hy + hs / 2 - 3, 17, currentTarget);
            int bx = hx + 7, by = hy + hs - 9, bw = hs - 14, bh = 5;
            drawRoundFill(bx, by, bw, bh, th->uiWell);
            drawRoundBorder(bx, by, bw, bh, th->bldEdge);
            int fw = (currentGoal > 0) ? (delivered * (bw - 2)) / currentGoal : 0;
            if (fw > bw - 2) fw = bw - 2;
            if (fw > 0) {
                fillRect(bx + 1, by + 1, fw, 3, th->uiGreen);
                fillRect(bx + 1, by + 1, fw, 1, th->uiGreenHi);
            }
        } else {
            drawRoundFill(hx + 3, hy + 3, hs - 6, hs - 8, th->prevBg);
            drawRoundBorder(hx + 3, hy + 3, hs - 6, hs - 8, th->bldEdge);
            drawShape(hx + hs / 2, hy + hs / 2 - 2, 8, currentTarget);
            fillRect(hx + 3, hy + hs - 4, hs - 6, 2, th->uiWell);
            int fw = (currentGoal > 0) ? (delivered * (hs - 6)) / currentGoal : 0;
            if (fw > hs - 6) fw = hs - 6;
            if (fw > 0) fillRect(hx + 3, hy + hs - 4, fw, 2, th->uiGreen);
        }
    }

    // 5. القطع المتحركة فوق الأحزمة ومخارج الأنفاق
    for (int vy = 0; vy < rows; vy++) {
        int my = camY + vy;
        for (int vx = 0; vx < cols; vx++) {
            int mx = camX + vx;
            Tile* t = &grid[my][mx];
            if ((t->building == BLD_BELT || t->building == BLD_TUNNEL_OUT) && t->item != ITEM_NONE) {
                int ix, iy;
                int p = (t->progress > 15) ? 15 : t->progress;
                if (ts >= 16) {
                    int inB = 0, inL = 0, inR = 0;
                    int kind = (t->building == BLD_BELT) ? getBeltShapeKind(mx, my, t->dir, &inB, &inL, &inR) : 0;
                    if (kind == 1 || kind == 2) {
                        int u = (kind == 1) ? ARC_U[p] : (15 - ARC_U[p]);
                        int v = ARC_V[p];
                        int rx, ry;
                        rotLocal(u, v, t->dir, &rx, &ry);
                        ix = vx * 16 + rx;
                        iy = vy * 16 + ry;
                    } else {
                        int offset = (p * 12) / 15 - 6;
                        ix = vx * 16 + 8 + DX[t->dir] * offset;
                        iy = vy * 16 + 8 + DY[t->dir] * offset;
                    }
                    drawShapeShadow(ix + 1, iy + 1, 5, t->item, th->beltShadow);
                    drawShape(ix, iy, 5, t->item);
                } else {
                    int offset = (p * 6) / 15 - 3;
                    ix = vx * 8 + 4 + DX[t->dir] * offset;
                    iy = vy * 8 + 4 + DY[t->dir] * offset;
                    drawShape(ix, iy, 3, t->item);
                }
            }
        }
    }

    // 6. خط ربط متقطع عند تحديد مدخل أو مخرج نفق
    Tile* selT = &grid[lastSelY][lastSelX];
    if (selT->building == BLD_TUNNEL_IN || selT->building == BLD_TUNNEL_OUT) {
        int stepDir = (selT->building == BLD_TUNNEL_IN) ? selT->dir : (selT->dir ^ 2);
        u8 wantBld = (selT->building == BLD_TUNNEL_IN) ? BLD_TUNNEL_OUT : BLD_TUNNEL_IN;
        for (int d = 1; d <= TUNNEL_MAX_DIST; d++) {
            int tx = lastSelX + DX[stepDir] * d;
            int ty = lastSelY + DY[stepDir] * d;
            if (tx < 0 || tx >= MAP_W || ty < 0 || ty >= MAP_H) break;
            if (grid[ty][tx].building == wantBld && grid[ty][tx].dir == selT->dir) {
                int x0 = (lastSelX - camX) * ts + ts / 2;
                int y0 = (lastSelY - camY) * ts + ts / 2;
                int x1 = (tx - camX) * ts + ts / 2;
                int y1 = (ty - camY) * ts + ts / 2;
                int steps = iabs(x1 - x0) + iabs(y1 - y0);
                u16 lc = (selT->building == BLD_TUNNEL_IN) ? th->uiAccent : th->uiAmber;
                for (int s = 0; s <= steps; s += 3) {
                    if ((s / 3) & 1) continue;
                    int lx = (steps > 0) ? (x0 + (x1 - x0) * s / steps) : x0;
                    int ly = (steps > 0) ? (y0 + (y1 - y0) * s / steps) : y0;
                    putPixel(lx, ly, lc);
                    if (ts >= 16) putPixel(lx + 1, ly + 1, lc);
                }
                break;
            }
        }
    }

    // 7. إطار المربع النشط ووميض البناء
    if (placeFlashTimer > 0 && placeFlashX >= camX && placeFlashX < camX + cols &&
        placeFlashY >= camY && placeFlashY < camY + rows) {
        int fx = (placeFlashX - camX) * ts;
        int fy = (placeFlashY - camY) * ts;
        drawRoundBorder(fx, fy, ts, ts, th->uiAccent);
    }

    if (ts >= 16 && lastSelX >= camX && lastSelX < camX + cols &&
        lastSelY >= camY && lastSelY < camY + rows) {
        int sx = (lastSelX - camX) * ts;
        int sy = (lastSelY - camY) * ts;
        u16 cc = th->uiAccent;
        fillRect(sx, sy, 3, 1, cc); fillRect(sx, sy, 1, 3, cc);
        fillRect(sx + 13, sy, 3, 1, cc); fillRect(sx + 15, sy, 1, 3, cc);
        fillRect(sx, sy + 15, 3, 1, cc); fillRect(sx, sy + 13, 1, 3, cc);
        fillRect(sx + 13, sy + 15, 3, 1, cc); fillRect(sx + 15, sy + 13, 1, 3, cc);
    }

    // 8. المؤثرات والشرارات
    for (int i = 0; i < MAX_PARTS; i++) {
        if (parts[i].life > 0) {
            int wx = parts[i].x / 2 - camX * 16;
            int wy = parts[i].y / 2 - camY * 16;
            int sx = zoomOut ? (wx / 2) : wx;
            int sy = zoomOut ? (wy / 2) : wy;
            putPixel(sx, sy, parts[i].col);
            if (!zoomOut && parts[i].life > 10) putPixel(sx + 1, sy, parts[i].col);
        }
    }
}

static void renderToolbar(void) {
    curFB = mainFB;
    clipMaxY = SCREEN_H;
    const Theme* th = &THEMES[themeIdx];

    fillRect(0, TOOLBAR_Y, SCREEN_W, 32, th->toolbarBg);
    fillRect(0, TOOLBAR_Y, SCREEN_W, 1, th->toolbarLine);

    for (int i = 0; i < 9; i++) {
        int bx = 2 + i * 28;
        int by = TOOLBAR_Y;
        int cx = bx + 14;
        int cy = by + 16;

        int isSel = (i < 7 && PAGE_TOOLS[toolPage][i] == selectedTool);
        drawRoundFill(bx + 1, by + 3, 26, 26, isSel ? th->btnSel : th->btnBg);
        drawRoundBorder(bx + 1, by + 3, 26, 26, isSel ? th->uiAccent : th->btnBorder);
        if (!isSel) fillRect(bx + 3, by + 4, 22, 1, th->btnHi);
        else fillRect(bx + 6, by + 27, 16, 2, th->uiAccent);

        if (i == 7) {
            drawRoundBorder(cx - 8, cy - 8, 16, 16, th->bldEdge);
            drawArrow(cx, cy, buildDir, 4, th->uiAmber);
        } else if (i == 8) {
            drawChar(cx - 2, cy - 4, (toolPage == 0) ? '2' : '1', th->uiAccent);
            drawArrow(cx + (toolPage == 0 ? 7 : -7), cy, (toolPage == 0) ? DIR_RIGHT : DIR_LEFT, 2, th->uiText);
        } else {
            int tool = PAGE_TOOLS[toolPage][i];
            if (tool == TOOL_ERASE) {
                for (int k = -5; k <= 5; k++) {
                    putPixel(cx + k, cy + k, th->uiRed);
                    putPixel(cx + k, cy - k, th->uiRed);
                    if (iabs(k) < 5) {
                        putPixel(cx + k + 1, cy + k, th->uiRed);
                        putPixel(cx + k + 1, cy - k, th->uiRed);
                    }
                }
            } else {
                drawMachineSprite16(cx - 8, cy - 8, toolToBuilding(tool), buildDir,
                                    (tool == TOOL_MIX) ? (ITEM_PAINT_BASE | CID_RED) : ITEM_NONE,
                                    (tool == TOOL_MIX) ? (ITEM_PAINT_BASE | CID_BLUE) :
                                    (tool == TOOL_PAINT) ? (ITEM_PAINT_BASE | CID_RED) : ITEM_NONE,
                                    1, 1);
            }
        }
    }
}

static void copyFB(u16* dst16, const u16* src16) {
    u32* dst = (u32*)dst16;
    const u32* src = (const u32*)src16;
    for (int i = 0; i < (SCREEN_W * SCREEN_H) / 2; i++) dst[i] = src[i];
}

// --- التفاعل باللمس ---

static void placeAt(int tx, int ty, u8 dir) {
    if (tx < 0 || tx >= MAP_W || ty < 0 || ty >= MAP_H) return;
    const Theme* th = &THEMES[themeIdx];
    lastSelX = tx;
    lastSelY = ty;
    topDirty = 1;

    Tile* t = &grid[ty][tx];
    if (t->building == BLD_HUB) return;

    if (selectedTool == TOOL_ERASE) {
        if (t->building != BLD_NONE) spawnBurst(tx * 16 + 8, ty * 16 + 8, 3, th->uiRed);
        t->building = BLD_NONE;
        t->item = ITEM_NONE;
        t->sideItem = ITEM_NONE;
        t->progress = 0;
        t->flags = 0;
        placeFlashX = tx; placeFlashY = ty; placeFlashTimer = 4;
        return;
    }

    if (selectedTool == TOOL_EXT) {
        if (t->resource == RES_NONE) {
            setStatus("PUT ON RESOURCE!", ST_AMBER);
            return;
        }
        t->building = BLD_EXTRACTOR;
        t->dir = dir;
        t->item = ITEM_NONE;
        t->sideItem = ITEM_NONE;
        t->progress = 0;
        t->flags = 0;
        spawnBurst(tx * 16 + 8, ty * 16 + 8, 4, th->uiAccent);
        placeFlashX = tx; placeFlashY = ty; placeFlashTimer = 6;
        return;
    }

    u8 nb = toolToBuilding(selectedTool);
    int changed = (t->building != nb);
    if (changed) {
        t->item = ITEM_NONE;
        t->sideItem = ITEM_NONE;
        t->progress = 0;
        t->flags = 0;
        if (nb != BLD_BELT) spawnBurst(tx * 16 + 8, ty * 16 + 8, 3, th->bldEdge);
    }
    t->building = nb;
    t->dir = dir;
    placeFlashX = tx; placeFlashY = ty; placeFlashTimer = 5;
}

int main(void) {
    videoSetMode(MODE_FB0);
    vramSetBankA(VRAM_A_LCD);

    videoSetModeSub(MODE_5_2D);
    vramSetBankC(VRAM_C_SUB_BG);
    int topBg = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    bgUpdate();
    u16* topVram = bgGetGfxPtr(topBg);
    u32* tv32 = (u32*)topVram;
    for (int i = 0; i < (256 * 256) / 2; i++) tv32[i] = 0;

    lcdMainOnBottom();

    for (int i = 0; i < 512; i++) {
        int r = 0;
        while ((r + 1) * (r + 1) <= i) r++;
        if ((i - r * r) > ((r + 1) * (r + 1) - i)) r++;
        distLut[i] = (u8)r;
    }

    baseShapeID[SHAPE_CIRCLE]   = parseShape("CuCuCuCu");
    baseShapeID[SHAPE_SQUARE]   = parseShape("RuRuRuRu");
    baseShapeID[SHAPE_STAR]     = parseShape("SuSuSuSu");
    baseShapeID[SHAPE_WINDMILL] = parseShape("WuWuWuWu");

    memset(rateHistory, 0, sizeof(rateHistory));
    memset(parts, 0, sizeof(parts));
    initMap();
    initUpgrades();
    setupLevel(0);
    centerOnHub();

    int lastTx = -1, lastTy = -1;
    int dragging = 0;

    while (1) {
        scanKeys();
        u32 down = keysDown();
        u32 held = keysHeld();

        int moveStep = 0;
        if (down & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) {
            moveStep = 1;
            panTimer = 0;
        } else if (held & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) {
            panTimer++;
            if (panTimer >= 4) { moveStep = 1; panTimer = 0; }
        } else {
            panTimer = 0;
        }
        if (moveStep) {
            if (held & KEY_UP)    camY--;
            if (held & KEY_DOWN)  camY++;
            if (held & KEY_LEFT)  camX--;
            if (held & KEY_RIGHT) camX++;
            clampCamera();
            if (topTab == TAB_MAP) topDirty = 1;
        }

        if (down & KEY_R) { buildDir = (buildDir + 1) & 3; topDirty = 1; }
        if (down & KEY_L) { buildDir = (buildDir + 3) & 3; topDirty = 1; }
        if (down & KEY_A) {
            if (paused) {
                themeIdx ^= 1;
                setStatus(themeIdx == 0 ? "THEME: CLASSIC LIGHT" : "THEME: DARK BLUEPRINT", ST_CYAN);
            } else {
                toolPage ^= 1;
                selectedTool = PAGE_TOOLS[toolPage][0];
                topDirty = 1;
            }
        }
        if (down & KEY_B) {
            if (selectedTool == TOOL_ERASE) { selectedTool = TOOL_BELT; toolPage = 0; }
            else { selectedTool = TOOL_ERASE; toolPage = 0; }
            topDirty = 1;
        }
        if (down & KEY_X) {
            int cx = camX + visColsNow() / 2;
            int cy = camY + visRowsNow() / 2;
            zoomOut = !zoomOut;
            camX = cx - visColsNow() / 2;
            camY = cy - visRowsNow() / 2;
            clampCamera();
            setStatus(zoomOut ? "ZOOM: WIDE (32X20)" : "ZOOM: CLOSE (16X10)", ST_CYAN);
        }
        if (down & KEY_Y) {
            topTab = (topTab + 1) % 4;
            topDirty = 1;
        }
        if (down & KEY_START) {
            paused = !paused;
            clearConfirmTimer = 0;
            setStatus(paused ? "PAUSE A:THM 2XSEL:CLR" : "RESUMED", paused ? ST_AMBER : ST_GREEN);
        }
        if (down & KEY_SELECT) {
            if (paused) {
                if (clearConfirmTimer > 0) clearBuildings();
                else { clearConfirmTimer = 180; setStatus("SEL AGAIN TO CLEAR", ST_AMBER); }
            } else {
                centerOnHub();
                setStatus("CAMERA AT HUB", ST_CYAN);
            }
        }

        if (clearConfirmTimer > 0) {
            clearConfirmTimer--;
            if (clearConfirmTimer == 0 && paused) setStatus("PAUSE A:THM 2XSEL:CLR", ST_AMBER);
        }

        if (held & KEY_TOUCH) {
            touchPosition touch;
            touchRead(&touch);

            if (touch.py >= TOOLBAR_Y) {
                if (down & KEY_TOUCH) {
                    int btn = (touch.px - 2) / 28;
                    if (btn >= 0 && btn < 9) {
                        if (btn == 7) buildDir = (buildDir + 1) & 3;
                        else if (btn == 8) toolPage ^= 1;
                        else selectedTool = PAGE_TOOLS[toolPage][btn];
                        topDirty = 1;
                    }
                }
                dragging = 0;
                lastTx = -1;
                lastTy = -1;
            } else {
                int ts = tileSizeNow();
                int tx = camX + touch.px / ts;
                int ty = camY + touch.py / ts;

                if (!dragging) {
                    placeAt(tx, ty, buildDir);
                    dragging = 1;
                    lastTx = tx;
                    lastTy = ty;
                } else if (tx != lastTx || ty != lastTy) {
                    int ddx = tx - lastTx;
                    int ddy = ty - lastTy;
                    if (selectedTool == TOOL_BELT) {
                        if (iabs(ddx) + iabs(ddy) == 1) {
                            u8 d = (ddx == 1) ? DIR_RIGHT : (ddx == -1) ? DIR_LEFT : (ddy == 1) ? DIR_DOWN : DIR_UP;
                            buildDir = d;
                            if (lastTx >= 0 && lastTx < MAP_W && lastTy >= 0 && lastTy < MAP_H &&
                                grid[lastTy][lastTx].building == BLD_BELT) {
                                grid[lastTy][lastTx].dir = d;
                            }
                            placeAt(tx, ty, d);
                        } else if (iabs(ddx) == 1 && iabs(ddy) == 1) {
                            u8 d1 = (ddx == 1) ? DIR_RIGHT : DIR_LEFT;
                            u8 d2 = (ddy == 1) ? DIR_DOWN : DIR_UP;
                            int mx = lastTx + ddx, my = lastTy;
                            if (mx >= 0 && mx < MAP_W && my >= 0 && my < MAP_H &&
                                (grid[my][mx].building == BLD_NONE || grid[my][mx].building == BLD_BELT)) {
                                if (grid[lastTy][lastTx].building == BLD_BELT) grid[lastTy][lastTx].dir = d1;
                                buildDir = d1;
                                placeAt(mx, my, d2);
                            }
                            buildDir = d2;
                            placeAt(tx, ty, d2);
                        } else {
                            placeAt(tx, ty, buildDir);
                        }
                    } else if (selectedTool == TOOL_ERASE) {
                        placeAt(tx, ty, buildDir);
                    } else {
                        lastSelX = tx;
                        lastSelY = ty;
                        topDirty = 1;
                    }
                    lastTx = tx;
                    lastTy = ty;
                }
            }
        } else {
            dragging = 0;
            lastTx = -1;
            lastTy = -1;
        }

        animFrame++;
        if (placeFlashTimer > 0) placeFlashTimer--;
        if (hubPulse > 0) hubPulse--;
        stepParticles();

        if (!paused) {
            if ((animFrame & 1) == 0) stepSimulation();
            secTimer++;
            if (secTimer >= 60) {
                secTimer = 0;
                elapsedSeconds++;
                for (int i = 0; i < GRAPH_BARS - 1; i++) rateHistory[i] = rateHistory[i + 1];
                rateHistory[GRAPH_BARS - 1] = (secDelivered > 255) ? 255 : (u8)secDelivered;
                if (secDelivered > peakRate) peakRate = secDelivered;
                int sum5 = 0;
                for (int i = GRAPH_BARS - 5; i < GRAPH_BARS; i++) sum5 += rateHistory[i];
                avgRate10 = sum5 * 2;
                secDelivered = 0;
                topDirty = 1;
            }
        }
        if (levelUpFlash > 0) {
            levelUpFlash--;
            if ((levelUpFlash & 3) == 0) topDirty = 1;
        }
        if (topTab == TAB_MAP && (animFrame % 12 == 0)) topDirty = 1;

        renderGrid();
        renderToolbar();
        int updateTop = topDirty;
        if (updateTop) renderTopScreen();

        swiWaitForVBlank();
        copyFB(VRAM_A, mainFB);
        if (updateTop) {
            copyFB(topVram, topFB);
            topDirty = 0;
        }
    }
    return 0;
}
