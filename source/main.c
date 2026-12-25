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

#define C15(r, g, b) ((u16)(RGB15((r), (g), (b)) | BIT(15)))

// ألوان الواجهة
#define COL_BG      C15(3, 4, 6)
#define COL_HEADER  C15(5, 7, 11)
#define COL_CARD    C15(6, 8, 12)
#define COL_BORDER  C15(12, 15, 20)
#define COL_CYAN    C15(6, 26, 30)
#define COL_GREEN   C15(7, 27, 12)
#define COL_AMBER   C15(30, 22, 6)
#define COL_RED     C15(30, 9, 9)
#define COL_TEXT    C15(30, 31, 31)
#define COL_MUTED   C15(17, 19, 23)
#define COL_PREV_BG C15(27, 28, 30)
#define COL_PREV_LN C15(23, 24, 27)

enum { DIR_UP = 0, DIR_RIGHT = 1, DIR_DOWN = 2, DIR_LEFT = 3 };
static const int DX[4] = { 0, 1, 0, -1 };
static const int DY[4] = { -1, 0, 1, 0 };
static const char* DIR_SHORT[4] = { "UP", "RGHT", "DOWN", "LEFT" };

// أنواع الأشكال (3 بت)
enum {
    SHAPE_NONE = 0,
    SHAPE_CIRCLE = 1,
    SHAPE_SQUARE = 2,
    SHAPE_STAR = 3,
    SHAPE_WINDMILL = 4
};

// ألوان 3 بت RGB (الخلط يتم بعملية OR مباشرة!)
enum {
    CID_UNCOL = 0,  // 000
    CID_RED = 1,    // 001
    CID_GREEN = 2,  // 010
    CID_YELLOW = 3, // 011 (R+G)
    CID_BLUE = 4,   // 100
    CID_PURPLE = 5, // 101 (R+B)
    CID_CYAN = 6,   // 110 (G+B)
    CID_WHITE = 7   // 111 (R+G+B)
};

// موارد الخريطة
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

// المباني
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

// الأدوات (9 أزرار في صفحتين)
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

// تمثيل القطع: 0=فارغ، 1..1023=ShapeID، 0x8000|col=قطرة لون
#define ITEM_NONE 0x0000
#define ITEM_PAINT_BASE 0x8000

typedef struct {
    u32 layer[4]; // 4 أرباع × 8 بت: (color<<3) | shape
} ShapeDef;

typedef struct {
    u8 resource;
    u8 building;
    u8 dir;
    u8 progress;
    u8 moved;
    u8 flags;     // للـ Balancer: rr(0..1), noSide(3) / للـ Cutter: splitWait(0)
    u16 item;
    u16 sideItem;
} Tile;

typedef struct {
    const char* code;
    int goal;
    const char* title;
} LevelSpec;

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
    { "CbCbRbRb:SwSwSwSw", 40, "SHAPEZ 1.0!"   }
};

static const char* UPG_CODES[3][MAX_UPG_TIER - 1] = {
    { "CuCuCuCu", "RuRuRuRu", "CyCyCyCy", "CwCwCwCw" }, // Belts
    { "RuRuRuRu", "CrCrCrCr", "SpSpSpSp", "WuWuWuWu" }, // Miners
    { "CuCu----", "CbCbCbCb", "ScScScSc", "CgCgCgCg:WrWrWrWr" } // Machines
};
static const int UPG_GOALS[MAX_UPG_TIER - 1] = { 15, 25, 35, 45 };
static const char* UPG_NAMES[3] = { "BELTS", "MINERS", "MACHINES" };

// سرعات التطويرات (كل خطوة محاكاة = إطارين = 30 Tick/ثانية)
static const u8 BELT_SPD[MAX_UPG_TIER] = { 2, 3, 4, 5, 6 };
static const u8 EXT_DELAY[MAX_UPG_TIER] = { 20, 14, 10, 7, 5 };
static const u8 PROC_DELAY[MAX_UPG_TIER] = { 16, 12, 9, 6, 4 };

static u16 __attribute__((aligned(4))) mainFB[SCREEN_W * SCREEN_H];
static u16 __attribute__((aligned(4))) topFB[SCREEN_W * SCREEN_H];
static u16* curFB = mainFB;
static int clipMaxY = SCREEN_H;

static ShapeDef shapeTable[MAX_SHAPES];
static int shapeCount = 1; // 0 محجوز للفارغ
static u16 baseShapeID[5]; // C, R, S, W جاهزة للـ Extractor

static Tile grid[MAP_H][MAP_W];

// حالة اللعب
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

// الكاميرا والتحكم
static int camX = 16;
static int camY = 13;
static int zoomOut = 0; // 0 => 16px (16x10), 1 => 8px (32x20)
static int panTimer = 0;

static int toolPage = 0;
static int selectedTool = TOOL_BELT;
static u8 buildDir = DIR_RIGHT;
static int topTab = TAB_HUB;
static int paused = 0;
static int clearConfirmTimer = 0;

static int lastSelX = HUB_X;
static int lastSelY = HUB_Y;

static int animFrame = 0;
static int levelUpFlash = 0;
static int topDirty = 1;

static char statusBuf[24] = "TOUCH GRID TO BUILD";
static u16 statusCol = COL_TEXT;

// --- مساعدات عامة ---

static inline int iabs(int v) { return (v < 0) ? -v : v; }

static inline int tileSizeNow(void) { return zoomOut ? 8 : 16; }
static inline int visColsNow(void)  { return zoomOut ? 32 : 16; }
static inline int visRowsNow(void)  { return zoomOut ? 20 : 10; }

static void setStatus(const char* s, u16 col) {
    snprintf(statusBuf, sizeof(statusBuf), "%s", s);
    statusCol = col;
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

// --- نظام الأشكال متعددة الطبقات (Interning) ---

static inline int isPaint(u16 id) {
    return (id & 0x8000) != 0;
}

static inline int paintColorID(u16 id) {
    return id & 7;
}

static u16 getColorRGB(int cid) {
    switch (cid & 7) {
        case CID_RED:    return C15(30, 6, 6);
        case CID_GREEN:  return C15(6, 25, 9);
        case CID_YELLOW: return C15(30, 27, 5);
        case CID_BLUE:   return C15(6, 13, 31);
        case CID_PURPLE: return C15(24, 6, 29);
        case CID_CYAN:   return C15(6, 27, 29);
        case CID_WHITE:  return C15(30, 30, 31);
        default:         return C15(18, 19, 21);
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
    switch (cid & 7) {
        case CID_RED:    return C15(31, 12, 12);
        case CID_GREEN:  return C15(10, 30, 14);
        case CID_YELLOW: return C15(31, 29, 10);
        case CID_BLUE:   return C15(11, 19, 31);
        case CID_PURPLE: return C15(27, 13, 31);
        case CID_CYAN:   return C15(10, 30, 31);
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
    u32 mask = leftHalf ? 0xFFFF0000u : 0x0000FFFFu; // ق=2,3 يسار | ق=0,1 يمين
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

static u16 getBuildingColor(u8 bld) {
    switch (bld) {
        case BLD_BELT:       return C15(20, 20, 23);
        case BLD_EXTRACTOR:  return C15(4, 18, 22);
        case BLD_BALANCER:   return C15(10, 16, 25);
        case BLD_TUNNEL_IN:  return C15(7, 13, 27);
        case BLD_TUNNEL_OUT: return C15(10, 20, 30);
        case BLD_TRASH:      return C15(24, 6, 7);
        case BLD_CUTTER:     return C15(28, 14, 3);
        case BLD_ROT_CW:     return C15(16, 8, 26);
        case BLD_ROT_CCW:    return C15(12, 7, 22);
        case BLD_ROT_180:    return C15(21, 9, 27);
        case BLD_PAINTER:    return C15(25, 21, 4);
        case BLD_MIXER:      return C15(22, 11, 20);
        case BLD_STACKER:    return C15(5, 20, 9);
        case BLD_HUB:        return COL_CYAN;
        default:             return COL_CARD;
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

// --- أدوات الرسم والخط المدمج ---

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

static void drawCard(int x, int y, int w, int h, u16 bg, u16 border) {
    fillRect(x, y, w, h, bg);
    drawRectOutline(x, y, w, h, border);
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

// رسم الأشكال الأربعة حتى 4 طبقات متراكبة!
static void drawShape(int cx, int cy, int r, u16 item) {
    if (item == ITEM_NONE) return;

    if (isPaint(item)) {
        u16 col = getColorRGB(paintColorID(item));
        u16 dark = C15(4, 4, 6);
        int thick = (r >= 10) ? 2 : 1;
        int r2 = r * r;
        int inner = (r - thick) * (r - thick);
        for (int dy = -r; dy <= r; dy++) {
            for (int dx = -r; dx <= r; dx++) {
                int d2 = dx * dx + dy * dy;
                if (d2 <= r2) putPixel(cx + dx, cy + dy, (d2 >= inner && r >= 4) ? dark : col);
            }
        }
        if (r >= 4) putPixel(cx - 1, cy - 1, C15(31, 31, 31));
        return;
    }

    if (item >= shapeCount) return;
    const ShapeDef* s = &shapeTable[item];
    u16 outline = C15(4, 4, 6);

    if (r <= 3) {
        // رسم فائق السرعة عند التصغير (Zoom Out)
        for (int dy = -r; dy < r; dy++) {
            for (int dx = -r; dx < r; dx++) {
                int q = (dx >= 0) ? ((dy < 0) ? 0 : 1) : ((dy >= 0) ? 2 : 3);
                u16 col = C15(10, 10, 12);
                int hit = 0;
                for (int l = 3; l >= 0; l--) {
                    if (quadShape(s->layer[l], q)) {
                        col = getColorRGB(quadColor(s->layer[l], q));
                        hit = 1;
                        break;
                    }
                }
                if (hit) putPixel(cx + dx, cy + dy, col);
            }
        }
        return;
    }

    // رسم طبقة بطبقة (0..3) مع تصغير متدرج لكل طبقة علوية
    for (int l = 0; l < 4; l++) {
        u32 lv = s->layer[l];
        if (lv == 0) break;

        int lr = (r * (100 - l * 22)) / 100;
        if (lr < 2) lr = 2;
        int thick = (lr >= 14) ? 2 : 1;
        int seam = (r >= 16) ? 1 : 1;
        int rOut2 = lr * lr - lr;
        int rIn2 = (lr - thick) * (lr - thick) - (lr - thick);

        for (int dy = -lr; dy < lr; dy++) {
            for (int dx = -lr; dx < lr; dx++) {
                int q;
                if (dx >= 0 && dy < 0) q = 0;      // أعلى يمين
                else if (dx >= 0 && dy >= 0) q = 1; // أسفل يمين
                else if (dx < 0 && dy >= 0) q = 2;  // أسفل يسار
                else q = 3;                         // أعلى يسار

                int st = quadShape(lv, q);
                if (st == 0) continue;

                int rx = (dx >= 0) ? dx : (-dx - 1);
                int ry = (dy >= 0) ? dy : (-dy - 1);
                int inside = 0, edge = 0;

                if (st == SHAPE_CIRCLE) {
                    int d2 = rx * rx + ry * ry;
                    if (d2 <= rOut2) {
                        inside = 1;
                        if (d2 > rIn2 || rx < seam || ry < seam) edge = 1;
                    }
                } else if (st == SHAPE_SQUARE) {
                    inside = 1;
                    if (rx >= lr - thick || ry >= lr - thick || rx < seam || ry < seam) edge = 1;
                } else if (st == SHAPE_STAR) {
                    if (2 * ry <= lr + rx && 2 * rx <= lr + ry) {
                        inside = 1;
                        if (rx >= lr - thick || ry >= lr - thick ||
                            rx < seam || ry < seam ||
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
                            u < seam || v < seam ||
                            2 * v > lr + u - 2 * thick) edge = 1;
                    }
                }

                if (inside) {
                    u16 col = getColorRGB(quadColor(lv, q));
                    putPixel(cx + dx, cy + dy, edge ? outline : col);
                }
            }
        }
    }

    if (r >= 16) {
        // نقطة مركز داكنة مثل shapez الأصلية
        fillRect(cx - 2, cy - 2, 4, 4, outline);
    }
}

// رسم كود الطبقات ملوّناً تحت المعاينة
static void drawLayerCodes(int cx, int startY, u16 id) {
    if (id == ITEM_NONE || isPaint(id) || id >= shapeCount) return;
    const ShapeDef* s = &shapeTable[id];
    int n = shapeLayerCount(id);
    int stepY = (n >= 4) ? 8 : 9;
    int sx = cx - 24; // 8 أحرف × 6px = 48px
    for (int l = 0; l < n; l++) {
        int y = startY + l * stepY;
        for (int q = 0; q < 4; q++) {
            int st = quadShape(s->layer[l], q);
            int ci = quadColor(s->layer[l], q);
            char a = getShapeChar(st);
            char b = (st == 0) ? '-' : getColorChar(ci);
            u16 col = (st == 0) ? COL_MUTED : getColorTextRGB(ci);
            drawChar(sx + q * 12, y, a, col);
            drawChar(sx + q * 12 + 6, y, b, col);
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

    // المركز 4×4
    for (int y = HUB_Y; y < HUB_Y + HUB_SIZE; y++) {
        for (int x = HUB_X; x < HUB_X + HUB_SIZE; x++) {
            grid[y][x].resource = RES_HUB;
            grid[y][x].building = BLD_HUB;
        }
    }

    // موارد قريبة تظهر مباشرة عند بداية اللعبة
    paintPatch(17, 13, 3, 3, RES_CIRCLE);
    paintPatch(17, 20, 3, 3, RES_SQUARE);
    paintPatch(28, 13, 3, 3, RES_RED);
    paintPatch(28, 20, 3, 3, RES_GREEN);
    paintPatch(22, 10, 4, 2, RES_BLUE);
    paintPatch(22, 24, 4, 2, RES_BLUE);

    // موارد النجوم والمراوح والأحجام الكبيرة في أرجاء الخريطة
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
    setStatus("FACTORY CLEARED!", COL_CYAN);
}

// --- محاكاة المصنع ---

static int tryPush(int tx, int ty, u8 inDir, u16 item, int fromBalSide) {
    if (tx < 0 || tx >= MAP_W || ty < 0 || ty >= MAP_H) return 0;
    Tile* t = &grid[ty][tx];

    if (t->building == BLD_HUB) {
        totalDelivered++;
        secDelivered++;
        if (item == currentTarget) {
            delivered++;
            topDirty = 1;
            if (delivered >= currentGoal) {
                levelUpFlash = 60;
                setupLevel(currentLevel + 1);
                setStatus("LEVEL UP! NEW GOAL", COL_GREEN);
            }
        }
        // احتساب التطويرات بالتوازي مثل shapez الأصلية
        for (int u = 0; u < 3; u++) {
            if (upgTier[u] < MAX_UPG_TIER - 1 && item == upgTarget[u]) {
                upgDeliv[u]++;
                topDirty = 1;
                if (upgDeliv[u] >= UPG_GOALS[upgTier[u]]) {
                    upgTier[u]++;
                    upgDeliv[u] = 0;
                    if (upgTier[u] < MAX_UPG_TIER - 1) {
                        upgTarget[u] = parseShape(UPG_CODES[u][upgTier[u]]);
                    } else {
                        upgTarget[u] = ITEM_NONE;
                    }
                    char msg[24];
                    snprintf(msg, sizeof(msg), "%s TIER %d!", UPG_NAMES[u], upgTier[u] + 1);
                    setStatus(msg, COL_CYAN);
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
                if (fromBalSide) t->flags |= 8;
                else t->flags &= ~8;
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
                            if (t->resource >= RES_CIRCLE && t->resource <= RES_WINDMILL) {
                                t->item = baseShapeID[t->resource];
                            } else if (t->resource == RES_RED) {
                                t->item = ITEM_PAINT_BASE | CID_RED;
                            } else if (t->resource == RES_GREEN) {
                                t->item = ITEM_PAINT_BASE | CID_GREEN;
                            } else if (t->resource == RES_BLUE) {
                                t->item = ITEM_PAINT_BASE | CID_BLUE;
                            }
                            t->progress = 0;
                        }
                    } else if (tryPush(nx, ny, t->dir, t->item, 0)) {
                        t->item = ITEM_NONE;
                        t->progress = 0;
                    }
                    break;

                case BLD_BELT:
                    if (t->item != ITEM_NONE) {
                        if (t->progress < 15) {
                            t->progress = (u8)((t->progress + bSpd > 15) ? 15 : (t->progress + bSpd));
                        }
                        if (t->progress >= 15 && tryPush(nx, ny, t->dir, t->item, 0)) {
                            t->item = ITEM_NONE;
                            t->progress = 0;
                        }
                    }
                    break;

                case BLD_TUNNEL_IN:
                    if (t->item != ITEM_NONE) {
                        if (t->progress < 15) {
                            t->progress = (u8)((t->progress + bSpd > 15) ? 15 : (t->progress + bSpd));
                        }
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
                        if (t->progress < 15) {
                            t->progress = (u8)((t->progress + bSpd > 15) ? 15 : (t->progress + bSpd));
                        }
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
                                t->flags = (u8)((slot + 1) % 3); // يصفّر noSide عند الإخراج
                                sent = 1;
                                break;
                            }
                        }
                        if (!sent && !noSide) {
                            t->flags = (u8)((t->flags & ~3) | ((rr + 1) % 3));
                        }
                    }
                    break;
                }

                case BLD_CUTTER:
                    if ((t->flags & 1) == 0) {
                        if (t->item != ITEM_NONE) {
                            if (t->progress < pDly) t->progress++;
                            if (t->progress >= pDly) {
                                u16 rh = opCutHalf(t->item, 0);
                                u16 lh = opCutHalf(t->item, 1);
                                t->item = rh;
                                t->sideItem = lh;
                                t->flags |= 1;
                            }
                        }
                    }
                    if (t->flags & 1) {
                        if (t->item != ITEM_NONE && tryPush(nx, ny, t->dir, t->item, 0)) {
                            t->item = ITEM_NONE;
                        }
                        if (t->sideItem != ITEM_NONE) {
                            u8 rdir = (t->dir + 1) & 3;
                            int rx = x + DX[rdir], ry = y + DY[rdir];
                            if (rx < 0 || rx >= MAP_W || ry < 0 || ry >= MAP_H ||
                                grid[ry][rx].building == BLD_NONE) {
                                t->sideItem = ITEM_NONE; // تخلّص تلقائي إذا الجهة الجانبية فارغة
                            } else if (tryPush(rx, ry, rdir, t->sideItem, 0)) {
                                t->sideItem = ITEM_NONE;
                            }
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
                            int mixed = paintColorID(t->item) | paintColorID(t->sideItem);
                            u16 out = (u16)(ITEM_PAINT_BASE | mixed);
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

// --- رسم الشاشة العلوية الرسومية (4 تبويبات) ---

static void drawRecipeStrip(int totalBlds, int liveItems) {
    drawCard(6, 141, 244, 30, COL_CARD, COL_BORDER);
    fillRect(168, 145, 1, 22, COL_BORDER);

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
        drawText(11, 145, "REQ:", COL_MUTED);
        int px = 38;
        for (int st = 1; st <= 4; st++) {
            if (hasS & (1 << st)) {
                drawShape(px + 5, 148, 5, baseShapeID[st]);
                px += 13;
            }
        }
        for (int ci = 1; ci <= 7; ci++) {
            if (hasC & (1 << ci)) {
                drawShape(px + 4, 148, 4, (u16)(ITEM_PAINT_BASE | ci));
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
        drawText(11, 158, ops, COL_AMBER);
    }

    char buf[24];
    snprintf(buf, sizeof(buf), "BLD:%4d", totalBlds);
    drawText(174, 146, buf, COL_TEXT);
    snprintf(buf, sizeof(buf), "ITM:%4d", liveItems);
    drawText(174, 158, buf, COL_GREEN);
}

static void drawTopHub(int totalBlds, int liveItems) {
    char buf[36];

    drawCard(6, 26, 94, 110, COL_CARD, (levelUpFlash > 0 && (levelUpFlash & 4)) ? COL_GREEN : COL_BORDER);
    if (currentLevel < NUM_LEVELS) snprintf(buf, sizeof(buf), "LVL %d/%d", currentLevel + 1, NUM_LEVELS);
    else snprintf(buf, sizeof(buf), "FREE %d", currentLevel + 1);
    drawTextCentered(6, 94, 30, buf, COL_CYAN);

    fillRect(14, 40, 78, 56, COL_PREV_BG);
    for (int gy = 40; gy < 96; gy += 14) fillRect(14, gy, 78, 1, COL_PREV_LN);
    for (int gx = 14; gx < 92; gx += 14) fillRect(gx, 40, 1, 56, COL_PREV_LN);
    drawRectOutline(14, 40, 78, 56, COL_BORDER);
    drawShape(53, 68, 22, currentTarget);

    drawLayerCodes(53, 100, currentTarget);
    const char* lvName = (currentLevel < NUM_LEVELS) ? LEVELS[currentLevel].title : "PROCEDURAL";
    drawTextCentered(6, 94, 125, lvName, COL_TEXT);

    // بطاقة الهدف والتقدم
    drawCard(105, 26, 145, 53, COL_CARD, COL_BORDER);
    drawText(111, 31, "GOAL", COL_MUTED);
    int pct = (currentGoal > 0) ? (delivered * 100) / currentGoal : 0;
    if (pct > 100) pct = 100;
    snprintf(buf, sizeof(buf), "%2d/%-2d %3d%%", delivered, currentGoal, pct);
    drawText(184, 31, buf, COL_TEXT);

    fillRect(111, 43, 133, 12, C15(3, 4, 6));
    int barW = (currentGoal > 0) ? (delivered * 131) / currentGoal : 0;
    if (barW > 131) barW = 131;
    if (barW > 0) fillRect(112, 44, barW, 10, COL_GREEN);
    drawRectOutline(111, 43, 133, 12, COL_BORDER);

    snprintf(buf, sizeof(buf), "%d.%d/S", avgRate10 / 10, avgRate10 % 10);
    drawText(111, 62, buf, COL_CYAN);
    snprintf(buf, sizeof(buf), "TOT:%d", totalDelivered);
    drawText(152, 62, buf, COL_TEXT);
    snprintf(buf, sizeof(buf), "%02d:%02d", elapsedSeconds / 60, elapsedSeconds % 60);
    drawText(214, 62, buf, COL_MUTED);

    // رسم بياني حي
    drawCard(105, 84, 145, 52, COL_CARD, COL_BORDER);
    drawText(111, 89, "OUTPUT/SEC", COL_MUTED);
    snprintf(buf, sizeof(buf), "PK:%d", peakRate);
    drawText(210, 89, buf, COL_AMBER);
    int maxS = (peakRate < 3) ? 3 : peakRate;
    fillRect(111, 100, 133, 30, C15(4, 5, 8));
    fillRect(111, 115, 133, 1, C15(8, 10, 14));
    fillRect(111, 129, 133, 1, COL_BORDER);
    for (int i = 0; i < GRAPH_BARS; i++) {
        int val = rateHistory[i];
        int bh = (val * 27) / maxS;
        if (val > 0 && bh < 2) bh = 2;
        if (bh > 27) bh = 27;
        int bx = 112 + i * 6;
        if (bh > 0) fillRect(bx, 129 - bh, 4, bh, (i == GRAPH_BARS - 1) ? COL_CYAN : COL_GREEN);
        else fillRect(bx, 128, 4, 1, C15(10, 12, 16));
    }

    drawRecipeStrip(totalBlds, liveItems);
}

static void drawTopMap(int b, int e, int m, int it) {
    char buf[28];

    // خريطة حية 48x36 (3x3 بكسل لكل مربع = 144x108)
    drawCard(6, 26, 152, 145, COL_CARD, COL_BORDER);
    drawText(12, 30, "WORLD 48X36", COL_CYAN);
    snprintf(buf, sizeof(buf), "Z:%s", zoomOut ? "OUT" : "1X");
    drawText(118, 30, buf, COL_AMBER);

    int mx0 = 10, my0 = 40;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            Tile* t = &grid[y][x];
            u16 c = C15(7, 9, 12);
            if (t->resource >= RES_CIRCLE && t->resource <= RES_WINDMILL) c = C15(13, 14, 17);
            else if (t->resource == RES_RED) c = C15(19, 6, 6);
            else if (t->resource == RES_GREEN) c = C15(6, 17, 7);
            else if (t->resource == RES_BLUE) c = C15(6, 10, 20);
            if (t->building != BLD_NONE) c = getBuildingColor(t->building);
            fillRect(mx0 + x * 3, my0 + y * 3, 3, 3, c);
            if (t->building == BLD_BELT && t->item != ITEM_NONE) {
                putPixel(mx0 + x * 3 + 1, my0 + y * 3 + 1, COL_TEXT);
            }
        }
    }
    // إطار الكاميرا الحالي على الخريطة المصغرة
    drawRectOutline(mx0 + camX * 3, my0 + camY * 3, visColsNow() * 3, visRowsNow() * 3, COL_AMBER);
    // نقطة المربع المحدد
    putPixel(mx0 + lastSelX * 3 + 1, my0 + lastSelY * 3 + 1, COL_RED);
    drawText(12, 154, "X:ZOOM SEL:HUB", COL_MUTED);

    // لوحة الإحصائيات والفاحص
    drawCard(162, 26, 88, 145, COL_CARD, COL_BORDER);
    drawText(168, 31, "STATS", COL_CYAN);
    fillRect(166, 40, 80, 1, COL_BORDER);
    snprintf(buf, sizeof(buf), "BLT:%4d", b); drawText(168, 45, buf, COL_TEXT);
    snprintf(buf, sizeof(buf), "EXT:%4d", e); drawText(168, 56, buf, COL_TEXT);
    snprintf(buf, sizeof(buf), "MCH:%4d", m); drawText(168, 67, buf, COL_TEXT);
    snprintf(buf, sizeof(buf), "ITM:%4d", it); drawText(168, 78, buf, COL_GREEN);

    fillRect(166, 90, 80, 1, COL_BORDER);
    snprintf(buf, sizeof(buf), "T %2d,%2d", lastSelX, lastSelY);
    drawText(168, 95, buf, COL_AMBER);

    Tile* st = &grid[lastSelY][lastSelX];
    if (st->building != BLD_NONE) {
        drawText(168, 106, BLD_NAMES[st->building], COL_TEXT);
        snprintf(buf, sizeof(buf), "D:%s", DIR_SHORT[st->dir]);
        drawText(168, 117, buf, COL_MUTED);
        u16 pv = (st->item != ITEM_NONE) ? st->item : st->sideItem;
        if (pv != ITEM_NONE) {
            fillRect(188, 130, 36, 36, COL_PREV_BG);
            drawRectOutline(188, 130, 36, 36, COL_BORDER);
            drawShape(206, 148, 14, pv);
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
        else if (st->resource == RES_BLUE) { rn = "BLUE"; ri = ITEM_PAINT_BASE | CID_BLUE; }
        drawText(168, 106, rn, COL_TEXT);
        fillRect(188, 130, 36, 36, COL_PREV_BG);
        drawRectOutline(188, 130, 36, 36, COL_BORDER);
        drawShape(206, 148, 13, ri);
    } else {
        drawText(168, 106, "EMPTY", COL_MUTED);
    }
}

static void drawTopTech(void) {
    char buf[36];
    const u16 cols[3] = { COL_CYAN, C15(4, 24, 26), COL_GREEN };
    const char* desc[3] = { "SPEED + TUNNEL", "MINING RATE", "ALL MACHINES" };

    for (int i = 0; i < 3; i++) {
        int cy = 27 + i * 47;
        drawCard(6, cy, 244, 42, COL_CARD, COL_BORDER);
        fillRect(6, cy, 4, 42, cols[i]);

        snprintf(buf, sizeof(buf), "%s  T%d/%d", UPG_NAMES[i], upgTier[i] + 1, MAX_UPG_TIER);
        drawText(16, cy + 6, buf, COL_TEXT);
        drawText(16, cy + 17, desc[i], COL_MUTED);

        if (upgTier[i] >= MAX_UPG_TIER - 1) {
            fillRect(16, cy + 28, 172, 8, COL_GREEN);
            drawText(198, cy + 18, "MAX!", COL_GREEN);
        } else {
            int g = UPG_GOALS[upgTier[i]];
            int d = upgDeliv[i];
            fillRect(16, cy + 28, 168, 8, C15(3, 4, 6));
            int bw = (d * 166) / g;
            if (bw > 166) bw = 166;
            if (bw > 0) fillRect(17, cy + 29, bw, 6, cols[i]);
            drawRectOutline(16, cy + 28, 168, 8, COL_BORDER);
            snprintf(buf, sizeof(buf), "%2d/%2d", d, g);
            drawText(152, cy + 17, buf, COL_TEXT);

            fillRect(198, cy + 4, 38, 34, COL_PREV_BG);
            drawRectOutline(198, cy + 4, 38, 34, COL_BORDER);
            drawShape(217, cy + 21, 13, upgTarget[i]);
        }
    }
}

static void drawTopGuide(void) {
    drawCard(6, 26, 244, 66, COL_CARD, COL_BORDER);
    drawText(12, 31, "COLOR MIXING (MIXER):", COL_CYAN);
    const int mixes[4][3] = {
        { CID_RED, CID_GREEN, CID_YELLOW },
        { CID_RED, CID_BLUE,  CID_PURPLE },
        { CID_GREEN, CID_BLUE, CID_CYAN },
        { CID_YELLOW, CID_BLUE, CID_WHITE }
    };
    for (int i = 0; i < 4; i++) {
        int gx = 16 + (i % 2) * 118;
        int gy = 48 + (i / 2) * 20;
        drawShape(gx + 5, gy + 4, 5, (u16)(ITEM_PAINT_BASE | mixes[i][0]));
        drawChar(gx + 14, gy, '+', COL_TEXT);
        drawShape(gx + 26, gy + 4, 5, (u16)(ITEM_PAINT_BASE | mixes[i][1]));
        drawChar(gx + 35, gy, '=', COL_TEXT);
        drawShape(gx + 48, gy + 4, 5, (u16)(ITEM_PAINT_BASE | mixes[i][2]));
        const char* nm = (i == 0) ? "YLW" : (i == 1) ? "PRP" : (i == 2) ? "CYN" : "WHT";
        drawText(gx + 58, gy, nm, getColorTextRGB(mixes[i][2]));
    }

    drawCard(6, 96, 244, 38, COL_CARD, COL_BORDER);
    drawText(12, 102, "CUT: FWD=R HALF, RIGHT=L HALF", COL_AMBER);
    drawText(12, 113, "STK: BACK=BASE, SIDE=TOP LAYER", COL_GREEN);
    drawText(12, 123, "TUN: MAX GAP 5 | BAL: 3-WAY", COL_CYAN);

    drawCard(6, 138, 244, 33, COL_CARD, COL_BORDER);
    drawText(12, 144, "DPAD:PAN  X:ZOOM  L/R:ROTATE", COL_TEXT);
    drawText(12, 155, "A:PAGE 1/2  B:ERASE/BELT  Y:TAB", COL_TEXT);
}

static void renderTopScreen(void) {
    curFB = topFB;
    clipMaxY = SCREEN_H;
    fillRect(0, 0, SCREEN_W, SCREEN_H, COL_BG);

    fillRect(0, 0, SCREEN_W, 21, COL_HEADER);
    fillRect(0, 21, SCREEN_W, 1, COL_CYAN);
    drawShape(9, 10, 5, baseShapeID[SHAPE_WINDMILL]);
    drawText(18, 7, "SHAPEZ 1.0", COL_TEXT);
    if (paused) {
        fillRect(80, 4, 16, 13, COL_AMBER);
        drawText(83, 7, "P", C15(2, 4, 6));
    }

    const char* tNames[4] = { "HUB", "MAP", "TECH", "HLP" };
    for (int i = 0; i < 4; i++) {
        int tx = 100 + i * 38;
        int act = (topTab == i);
        fillRect(tx, 4, 35, 14, act ? COL_CYAN : C15(9, 12, 17));
        drawRectOutline(tx, 4, 35, 14, act ? COL_TEXT : COL_BORDER);
        drawTextCentered(tx, 35, 7, tNames[i], act ? C15(2, 4, 6) : COL_MUTED);
    }

    int b = 0, e = 0, m = 0, it = 0;
    countStats(&b, &e, &m, &it);

    if (topTab == TAB_HUB) drawTopHub(b + e + m, it);
    else if (topTab == TAB_MAP) drawTopMap(b, e, m, it);
    else if (topTab == TAB_TECH) drawTopTech();
    else drawTopGuide();

    // شريط الحالة السفلي
    fillRect(0, 176, SCREEN_W, 16, COL_HEADER);
    fillRect(0, 176, SCREEN_W, 1, COL_BORDER);
    u8 tb = toolToBuilding(selectedTool);
    fillRect(5, 181, 7, 7, (selectedTool == TOOL_ERASE) ? COL_RED : getBuildingColor(tb));
    drawText(15, 181, TOOL_NAMES[selectedTool], COL_TEXT);
    drawArrow(68, 184, buildDir, 3, COL_AMBER);
    drawText(75, 181, DIR_SHORT[buildDir], COL_AMBER);
    fillRect(103, 179, 1, 10, COL_BORDER);
    drawText(108, 181, statusBuf, statusCol);
}

// --- رسم الشاشة السفلية (ساحة المصنع + شريط الأدوات) ---

static void renderGrid(void) {
    curFB = mainFB;
    clipMaxY = GRID_AREA_H;

    int ts = tileSizeNow();
    int cols = visColsNow();
    int rows = visRowsNow();
    u16 bgCol = C15(29, 29, 31);
    u16 gridLn = C15(25, 25, 27);
    u16 majorLn = C15(22, 22, 24);
    int bShift = paused ? 0 : (((animFrame / (6 - (upgTier[0] > 3 ? 3 : upgTier[0]))) % 4) - 1);

    for (int vy = 0; vy < rows; vy++) {
        int my = camY + vy;
        int py = vy * ts;
        for (int vx = 0; vx < cols; vx++) {
            int mx = camX + vx;
            int px = vx * ts;
            Tile* t = &grid[my][mx];

            fillRect(px, py, ts, ts, bgCol);
            fillRect(px, py, ts, 1, (my % 8 == 0) ? majorLn : gridLn);
            fillRect(px, py, 1, ts, (mx % 8 == 0) ? majorLn : gridLn);

            if (t->resource >= RES_CIRCLE && t->resource <= RES_WINDMILL) {
                fillRect(px + 1, py + 1, ts - 2, ts - 2, C15(26, 27, 29));
                drawShape(px + ts / 2, py + ts / 2, (ts >= 16) ? 5 : 3, baseShapeID[t->resource]);
            } else if (t->resource == RES_RED) {
                fillRect(px + 1, py + 1, ts - 2, ts - 2, C15(31, 25, 25));
                drawShape(px + ts / 2, py + ts / 2, (ts >= 16) ? 4 : 2, ITEM_PAINT_BASE | CID_RED);
            } else if (t->resource == RES_GREEN) {
                fillRect(px + 1, py + 1, ts - 2, ts - 2, C15(24, 30, 25));
                drawShape(px + ts / 2, py + ts / 2, (ts >= 16) ? 4 : 2, ITEM_PAINT_BASE | CID_GREEN);
            } else if (t->resource == RES_BLUE) {
                fillRect(px + 1, py + 1, ts - 2, ts - 2, C15(24, 27, 31));
                drawShape(px + ts / 2, py + ts / 2, (ts >= 16) ? 4 : 2, ITEM_PAINT_BASE | CID_BLUE);
            }

            if (t->building == BLD_NONE || t->building == BLD_HUB) continue;

            u16 bc = getBuildingColor(t->building);
            if (t->building == BLD_BELT) {
                if (ts >= 16) {
                    fillRect(px + 2, py + 2, 12, 12, bc);
                    drawRectOutline(px + 2, py + 2, 12, 12, C15(15, 15, 17));
                    drawArrow(px + 8 + DX[t->dir] * bShift, py + 8 + DY[t->dir] * bShift,
                              t->dir, 3, C15(29, 29, 31));
                } else {
                    fillRect(px + 1, py + 1, 6, 6, bc);
                    putPixel(px + 4 + DX[t->dir] * 2, py + 4 + DY[t->dir] * 2, C15(31, 31, 31));
                }
            } else {
                fillRect(px + 1, py + 1, ts - 2, ts - 2, bc);
                if (ts >= 16) {
                    drawRectOutline(px + 1, py + 1, 14, 14, C15(5, 6, 8));
                    int cx = px + 8, cy = py + 8;
                    switch (t->building) {
                        case BLD_BALANCER:
                            drawArrow(cx, cy, t->dir, 4, C15(31, 31, 31));
                            drawArrow(cx, cy, (t->dir + 1) & 3, 2, COL_CYAN);
                            drawArrow(cx, cy, (t->dir + 3) & 3, 2, COL_CYAN);
                            break;
                        case BLD_TUNNEL_IN:
                            fillRect(px + 3, py + 3, 10, 10, C15(3, 6, 14));
                            drawArrow(cx, cy, t->dir, 3, COL_CYAN);
                            break;
                        case BLD_TUNNEL_OUT:
                            fillRect(px + 3, py + 3, 10, 10, C15(4, 10, 18));
                            drawArrow(cx, cy, t->dir, 3, COL_AMBER);
                            break;
                        case BLD_TRASH:
                            for (int k = -4; k <= 4; k++) {
                                putPixel(cx + k, cy + k, C15(31, 28, 28));
                                putPixel(cx + k, cy - k, C15(31, 28, 28));
                            }
                            break;
                        case BLD_CUTTER:
                            fillRect(px + 7, py + 2, 2, 12, C15(31, 29, 10));
                            drawArrow(cx, cy, t->dir, 4, COL_TEXT);
                            putPixel(cx + DX[(t->dir + 1) & 3] * 6, cy + DY[(t->dir + 1) & 3] * 6, COL_AMBER);
                            break;
                        case BLD_ROT_CW:
                            drawArrow(cx, cy, t->dir, 4, C15(31, 26, 31));
                            putPixel(px + 12, py + 4, COL_AMBER);
                            break;
                        case BLD_ROT_CCW:
                            drawArrow(cx, cy, t->dir, 4, C15(24, 24, 31));
                            putPixel(px + 4, py + 4, COL_CYAN);
                            break;
                        case BLD_ROT_180:
                            drawArrow(cx, cy, t->dir, 4, COL_TEXT);
                            drawArrow(cx, cy, (t->dir ^ 2), 2, COL_AMBER);
                            break;
                        case BLD_PAINTER:
                            drawArrow(cx, cy, t->dir, 4, COL_TEXT);
                            if (t->sideItem != ITEM_NONE) {
                                fillRect(px + 3, py + 3, 4, 4, getColorRGB(paintColorID(t->sideItem)));
                            }
                            break;
                        case BLD_MIXER:
                            drawArrow(cx, cy, t->dir, 4, COL_TEXT);
                            if (t->item != ITEM_NONE) fillRect(px + 3, py + 3, 3, 3, getColorRGB(paintColorID(t->item)));
                            if (t->sideItem != ITEM_NONE) fillRect(px + 10, py + 3, 3, 3, getColorRGB(paintColorID(t->sideItem)));
                            break;
                        case BLD_STACKER:
                            drawArrow(cx, cy, t->dir, 4, COL_TEXT);
                            // علامة الجهة الخلفية (الطبقة السفلية Base)
                            putPixel(cx - DX[t->dir] * 6, cy - DY[t->dir] * 6, COL_AMBER);
                            if (t->sideItem != ITEM_NONE) fillRect(px + 3, py + 3, 4, 4, C15(31, 31, 14));
                            break;
                        default:
                            drawArrow(cx, cy, t->dir, 4, COL_TEXT);
                            break;
                    }
                }
            }
        }
    }

    // رسم المركز 4×4
    int hx = (HUB_X - camX) * ts;
    int hy = (HUB_Y - camY) * ts;
    int hs = HUB_SIZE * ts;
    if (hx + hs > 0 && hx < SCREEN_W && hy + hs > 0 && hy < GRID_AREA_H) {
        u16 hubBg = (levelUpFlash > 0 && (levelUpFlash & 4)) ? C15(8, 28, 12) : C15(7, 8, 11);
        fillRect(hx, hy, hs, hs, hubBg);
        drawRectOutline(hx, hy, hs, hs, C15(22, 24, 28));
        if (ts >= 16) drawRectOutline(hx + 2, hy + 2, hs - 4, hs - 4, C15(14, 16, 20));
        drawShape(hx + hs / 2, hy + hs / 2 - (ts / 4), (ts >= 16) ? 18 : 9, currentTarget);
        int bx = hx + 4, by = hy + hs - (ts >= 16 ? 10 : 6), bw = hs - 8, bh = (ts >= 16) ? 6 : 3;
        fillRect(bx, by, bw, bh, C15(3, 4, 5));
        int fw = (currentGoal > 0) ? (delivered * bw) / currentGoal : 0;
        if (fw > bw) fw = bw;
        if (fw > 0) fillRect(bx, by, fw, bh, COL_GREEN);
    }

    // رسم القطع المتحركة فوق الأحزمة ومخارج الأنفاق
    for (int vy = 0; vy < rows; vy++) {
        int my = camY + vy;
        for (int vx = 0; vx < cols; vx++) {
            int mx = camX + vx;
            Tile* t = &grid[my][mx];
            if ((t->building == BLD_BELT || t->building == BLD_TUNNEL_OUT) && t->item != ITEM_NONE) {
                int span = (ts >= 16) ? 12 : 6;
                int offset = ((int)t->progress * span) / 15 - (span / 2);
                int ix = vx * ts + ts / 2 + DX[t->dir] * offset;
                int iy = vy * ts + ts / 2 + DY[t->dir] * offset;
                drawShape(ix, iy, (ts >= 16) ? 5 : 3, t->item);
            }
        }
    }
}

static void renderToolbar(void) {
    curFB = mainFB;
    clipMaxY = SCREEN_H;
    fillRect(0, TOOLBAR_Y, SCREEN_W, 32, C15(5, 6, 8));
    fillRect(0, TOOLBAR_Y, SCREEN_W, 1, C15(18, 20, 24));

    // 9 أزرار بعرض 28 بكسل (2..254)
    for (int i = 0; i < 9; i++) {
        int bx = 2 + i * 28;
        int by = TOOLBAR_Y;
        int cx = bx + 14;
        int cy = by + 16;

        int isSel = (i < 7 && PAGE_TOOLS[toolPage][i] == selectedTool);
        fillRect(bx + 1, by + 3, 26, 26, isSel ? C15(11, 14, 18) : C15(8, 9, 12));
        drawRectOutline(bx + 1, by + 3, 26, 26, isSel ? COL_CYAN : C15(14, 15, 18));

        if (i == 7) {
            // زر تدوير الاتجاه
            drawRectOutline(cx - 7, cy - 7, 14, 14, C15(20, 21, 25));
            drawArrow(cx, cy, buildDir, 4, COL_AMBER);
        } else if (i == 8) {
            // زر تبديل صفحة الأدوات 1/2
            drawChar(cx - 2, cy - 3, (toolPage == 0) ? '2' : '1', COL_CYAN);
            drawArrow(cx + (toolPage == 0 ? 7 : -7), cy, (toolPage == 0) ? DIR_RIGHT : DIR_LEFT, 2, COL_TEXT);
        } else {
            int tool = PAGE_TOOLS[toolPage][i];
            if (tool == TOOL_ERASE) {
                for (int k = -5; k <= 5; k++) {
                    putPixel(cx + k, cy + k, C15(31, 8, 8));
                    putPixel(cx + k, cy - k, C15(31, 8, 8));
                }
            } else {
                u8 bld = toolToBuilding(tool);
                fillRect(cx - 7, cy - 7, 14, 14, getBuildingColor(bld));
                if (tool == TOOL_TRASH) {
                    for (int k = -4; k <= 4; k++) {
                        putPixel(cx + k, cy + k, COL_TEXT);
                        putPixel(cx + k, cy - k, COL_TEXT);
                    }
                } else if (tool == TOOL_CUT) {
                    fillRect(cx - 1, cy - 6, 2, 12, C15(31, 29, 10));
                } else if (tool == TOOL_PAINT) {
                    drawShape(cx, cy, 4, ITEM_PAINT_BASE | CID_RED);
                } else if (tool == TOOL_MIX) {
                    drawShape(cx - 3, cy, 3, ITEM_PAINT_BASE | CID_RED);
                    drawShape(cx + 3, cy, 3, ITEM_PAINT_BASE | CID_BLUE);
                } else if (tool == TOOL_STACK) {
                    fillRect(cx - 4, cy - 1, 8, 2, COL_TEXT);
                    fillRect(cx - 1, cy - 4, 2, 8, COL_TEXT);
                } else if (tool == TOOL_BAL) {
                    drawArrow(cx, cy, DIR_UP, 4, COL_TEXT);
                    drawArrow(cx, cy, DIR_RIGHT, 2, COL_CYAN);
                    drawArrow(cx, cy, DIR_LEFT, 2, COL_CYAN);
                } else if (tool == TOOL_TIN) {
                    drawArrow(cx, cy, buildDir, 3, COL_CYAN);
                } else if (tool == TOOL_TOUT) {
                    drawArrow(cx, cy, buildDir, 3, COL_AMBER);
                } else if (tool == TOOL_RCW) {
                    drawArrow(cx, cy, DIR_RIGHT, 4, COL_TEXT);
                    putPixel(cx + 4, cy - 4, COL_AMBER);
                } else if (tool == TOOL_RCCW) {
                    drawArrow(cx, cy, DIR_LEFT, 4, COL_TEXT);
                    putPixel(cx - 4, cy - 4, COL_CYAN);
                } else if (tool == TOOL_R180) {
                    drawArrow(cx, cy, DIR_RIGHT, 4, COL_TEXT);
                    drawArrow(cx, cy, DIR_LEFT, 2, COL_AMBER);
                } else {
                    drawArrow(cx, cy, buildDir, 4, COL_TEXT);
                }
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
    lastSelX = tx;
    lastSelY = ty;
    topDirty = 1;

    Tile* t = &grid[ty][tx];
    if (t->building == BLD_HUB) return;

    if (selectedTool == TOOL_ERASE) {
        t->building = BLD_NONE;
        t->item = ITEM_NONE;
        t->sideItem = ITEM_NONE;
        t->progress = 0;
        t->flags = 0;
        return;
    }

    if (selectedTool == TOOL_EXT) {
        if (t->resource == RES_NONE) {
            setStatus("PUT ON RESOURCE!", COL_AMBER);
            return;
        }
        t->building = BLD_EXTRACTOR;
        t->dir = dir;
        t->item = ITEM_NONE;
        t->sideItem = ITEM_NONE;
        t->progress = 0;
        t->flags = 0;
        return;
    }

    u8 nb = toolToBuilding(selectedTool);
    if (t->building != nb) {
        t->item = ITEM_NONE;
        t->sideItem = ITEM_NONE;
        t->progress = 0;
        t->flags = 0;
    }
    t->building = nb;
    t->dir = dir;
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

    // تهيئة الأشكال الأساسية الأربعة
    baseShapeID[SHAPE_CIRCLE]   = parseShape("CuCuCuCu");
    baseShapeID[SHAPE_SQUARE]   = parseShape("RuRuRuRu");
    baseShapeID[SHAPE_STAR]     = parseShape("SuSuSuSu");
    baseShapeID[SHAPE_WINDMILL] = parseShape("WuWuWuWu");

    memset(rateHistory, 0, sizeof(rateHistory));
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

        // تحريك الكاميرا بـ D-Pad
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
        if (down & KEY_A) { toolPage ^= 1; selectedTool = PAGE_TOOLS[toolPage][0]; topDirty = 1; }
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
            setStatus(zoomOut ? "ZOOM: WIDE (32X20)" : "ZOOM: CLOSE (16X10)", COL_CYAN);
        }
        if (down & KEY_Y) {
            topTab = (topTab + 1) % 4;
            topDirty = 1;
        }
        if (down & KEY_START) {
            paused = !paused;
            clearConfirmTimer = 0;
            setStatus(paused ? "PAUSED (2X SEL:CLR)" : "RESUMED", paused ? COL_AMBER : COL_GREEN);
        }
        if (down & KEY_SELECT) {
            if (paused) {
                if (clearConfirmTimer > 0) clearBuildings();
                else { clearConfirmTimer = 180; setStatus("SEL AGAIN TO CLEAR", COL_AMBER); }
            } else {
                centerOnHub();
                setStatus("CAMERA AT HUB", COL_CYAN);
            }
        }

        if (clearConfirmTimer > 0) {
            clearConfirmTimer--;
            if (clearConfirmTimer == 0 && paused) setStatus("PAUSED (2X SEL:CLR)", COL_AMBER);
        }

        // اللمس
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