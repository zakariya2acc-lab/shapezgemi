#include <nds.h>
#include <stdio.h>
#include <string.h>

#define SCREEN_W 256
#define SCREEN_H 192
#define TILE_SIZE 16
#define GRID_W 16
#define GRID_H 10
#define TOOLBAR_Y (GRID_H * TILE_SIZE)

// الاتجاهات
enum {
    DIR_UP = 0,
    DIR_RIGHT = 1,
    DIR_DOWN = 2,
    DIR_LEFT = 3
};

static const int DX[4] = { 0, 1, 0, -1 };
static const int DY[4] = { -1, 0, 1, 0 };
static const char* DIR_NAMES[4] = { "UP   ", "RIGHT", "DOWN ", "LEFT " };

// أنواع الموارد على الخريطة
enum {
    RES_NONE = 0,
    RES_CIRCLE,
    RES_SQUARE,
    RES_RED,
    RES_BLUE,
    RES_HUB
};

// أنواع المباني
enum {
    BLD_NONE = 0,
    BLD_BELT,
    BLD_EXTRACTOR,
    BLD_CUTTER,
    BLD_ROTATOR,
    BLD_PAINTER,
    BLD_STACKER,
    BLD_HUB
};

// أدوات الشريط السفلي (8 أزرار)
enum {
    TOOL_BELT = 0,
    TOOL_EXTRACTOR,
    TOOL_CUTTER,
    TOOL_ROTATOR,
    TOOL_PAINTER,
    TOOL_STACKER,
    TOOL_ROT_DIR,
    TOOL_ERASE
};

static const char* TOOL_NAMES[8] = {
    "Belt (Drag)",
    "Extractor  ",
    "Cutter     ",
    "Rotator 90 ",
    "Painter    ",
    "Stacker    ",
    "Rotate Dir ",
    "Eraser     "
};

// ترميز الأشكال (16 بت: 4 أرباع × 4 بتات [لون2 | شكل2])
// شكل: 0=فارغ، 1=دائرة، 2=مربع
// لون: 0=رمادي، 1=أحمر، 2=أزرق، 3=بنفسجي
#define ITEM_NONE       0x0000
#define ITEM_PAINT_RED  0xFF01
#define ITEM_PAINT_BLUE 0xFF02

typedef struct {
    u8 resource;
    u8 building;
    u8 dir;
    u16 item;
    u16 sideItem;
    u8 progress;
    u8 moved;
} Tile;

typedef struct {
    u16 target;
    int goal;
    const char* name;
    const char* tip;
} LevelDef;

#define NUM_LEVELS 8
static const LevelDef LEVELS[NUM_LEVELS] = {
    { 0x1111, 10, "Grey Circle",       "Extractor on Circle -> Belt -> Hub" },
    { 0x2222, 15, "Grey Square",       "Mine Squares from bottom-left"      },
    { 0x0011, 15, "Right Half Circle", "Send Circle into Cutter -> Hub"     },
    { 0x1100, 15, "Left Half Circle",  "Cutter -> 2x Rotator -> Hub"        },
    { 0x5555, 20, "Red Circle",        "Painter: Circle + Red Paint"        },
    { 0x00AA, 20, "Right Blue Square", "Square -> Cutter -> Blue Painter"   },
    { 0xAA55, 25, "BlueSq + RedCirc",  "Stacker: Back + Side half shapes"   },
    { 0x5AA5, 30, "TopRed / BotBlue",  "Rotate halves then merge in Stacker"}
};

static u16 framebuffer[SCREEN_W * SCREEN_H];
static Tile grid[GRID_H][GRID_W];

static int currentLevel = 0;
static u16 currentTarget = 0x1111;
static int currentGoal = 10;
static int delivered = 0;
static int selectedTool = TOOL_BELT;
static u8 buildDir = DIR_RIGHT;
static int animFrame = 0;
static int levelUpFlash = 0;
static int uiDirty = 1;
static const char* statusMsg = "Touch grid to build!";

// --- عمليات الأشكال ---

static inline int isPaint(u16 item) {
    return (item & 0xFF00) == 0xFF00;
}

static u16 rotateShapeCW(u16 s) {
    return ((s << 4) & 0xFFF0) | ((s >> 12) & 0x000F);
}

static u16 cutShapeRight(u16 s) {
    return s & 0x00FF;
}

static u16 paintShape(u16 s, u16 paint) {
    u16 col = (paint == ITEM_PAINT_RED) ? 1 : 2;
    u16 out = 0;
    for (int q = 0; q < 4; q++) {
        u16 nib = (s >> (q * 4)) & 0xF;
        u16 shapeType = nib & 3;
        if (shapeType != 0) {
            out |= ((col << 2) | shapeType) << (q * 4);
        }
    }
    return out;
}

static u16 mergeShapes(u16 base, u16 add) {
    u16 out = 0;
    for (int q = 0; q < 4; q++) {
        u16 nb = (base >> (q * 4)) & 0xF;
        u16 na = (add >> (q * 4)) & 0xF;
        if ((nb & 3) != 0) {
            out |= nb << (q * 4);
        } else {
            out |= na << (q * 4);
        }
    }
    return out;
}

static u16 getShapeColorRGB(int colorIdx) {
    switch (colorIdx) {
        case 1:  return RGB15(30, 6, 6);   // أحمر
        case 2:  return RGB15(6, 14, 31);  // أزرق
        case 3:  return RGB15(23, 7, 29);  // بنفسجي
        default: return RGB15(18, 19, 21); // رمادي
    }
}

// --- أدوات الرسم السريع ---

static inline void putPixel(int x, int y, u16 col) {
    if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H) {
        framebuffer[y * SCREEN_W + x] = col;
    }
}

static void fillRect(int x, int y, int w, int h, u16 col) {
    int x0 = (x < 0) ? 0 : x;
    int y0 = (y < 0) ? 0 : y;
    int x1 = (x + w > SCREEN_W) ? SCREEN_W : (x + w);
    int y1 = (y + h > SCREEN_H) ? SCREEN_H : (y + h);
    for (int py = y0; py < y1; py++) {
        u16* row = &framebuffer[py * SCREEN_W];
        for (int px = x0; px < x1; px++) {
            row[px] = col;
        }
    }
}

static void drawRectOutline(int x, int y, int w, int h, u16 col) {
    fillRect(x, y, w, 1, col);
    fillRect(x, y + h - 1, w, 1, col);
    fillRect(x, y, 1, h, col);
    fillRect(x + w - 1, y, 1, h, col);
}

static void drawArrow(int cx, int cy, u8 dir, int size, u16 col) {
    for (int i = -size; i <= size; i++) {
        putPixel(cx + DX[dir] * i, cy + DY[dir] * i, col);
    }
    int tx = cx + DX[dir] * size;
    int ty = cy + DY[dir] * size;
    int px = -DY[dir];
    int py = DX[dir];
    for (int s = 1; s <= 2; s++) {
        putPixel(tx - DX[dir] * s + px * s, ty - DY[dir] * s + py * s, col);
        putPixel(tx - DX[dir] * s - px * s, ty - DY[dir] * s - py * s, col);
    }
}

static void drawShape(int cx, int cy, int r, u16 item) {
    if (item == ITEM_NONE) return;

    // رسم قطرة لون
    if (isPaint(item)) {
        u16 col = (item == ITEM_PAINT_RED) ? RGB15(30, 5, 5) : RGB15(5, 13, 31);
        u16 dark = RGB15(6, 6, 8);
        int r2 = r * r;
        int inner = (r - 1) * (r - 1);
        for (int dy = -r; dy <= r; dy++) {
            for (int dx = -r; dx <= r; dx++) {
                int d2 = dx * dx + dy * dy;
                if (d2 <= r2) {
                    putPixel(cx + dx, cy + dy, (d2 >= inner) ? dark : col);
                }
            }
        }
        putPixel(cx - 1, cy - 1, RGB15(31, 31, 31));
        return;
    }

    // رسم شكل هندسي من 4 أرباع
    u16 outline = RGB15(5, 5, 7);
    int rOuter2 = (r - 1) * (r - 1) + (r - 1);
    int rInner2 = (r - 2) * (r - 2) + (r - 2);

    for (int dy = -r; dy < r; dy++) {
        for (int dx = -r; dx < r; dx++) {
            int q;
            if (dx >= 0 && dy < 0) q = 0;      // أعلى يمين
            else if (dx >= 0 && dy >= 0) q = 1; // أسفل يمين
            else if (dx < 0 && dy >= 0) q = 2;  // أسفل يسار
            else q = 3;                         // أعلى يسار

            u16 nib = (item >> (q * 4)) & 0xF;
            u16 shapeType = nib & 3;
            if (shapeType == 0) continue;

            int rx = (dx >= 0) ? dx : (-dx - 1);
            int ry = (dy >= 0) ? dy : (-dy - 1);
            u16 col = getShapeColorRGB((nib >> 2) & 3);

            if (shapeType == 1) { // دائرة
                int d2 = rx * rx + ry * ry;
                if (d2 <= rOuter2) {
                    if (d2 > rInner2 || dx == 0 || dy == 0) {
                        putPixel(cx + dx, cy + dy, outline);
                    } else {
                        putPixel(cx + dx, cy + dy, col);
                    }
                }
            } else if (shapeType == 2) { // مربع
                if (rx == r - 1 || ry == r - 1 || dx == 0 || dy == 0) {
                    putPixel(cx + dx, cy + dy, outline);
                } else {
                    putPixel(cx + dx, cy + dy, col);
                }
            }
        }
    }
}

// --- تهيئة الخريطة والمستويات ---

static void setupLevel(int lvl) {
    currentLevel = lvl;
    delivered = 0;
    if (lvl < NUM_LEVELS) {
        currentTarget = LEVELS[lvl].target;
        currentGoal = LEVELS[lvl].goal;
    } else {
        // طور لا نهائي بعد المستوى 8
        u16 halfA = ((lvl % 2) == 0) ? 0x0055 : 0x00AA;
        u16 halfB = (((lvl / 2) % 2) == 0) ? 0x2200 : 0x5500;
        currentTarget = halfA | halfB;
        if (lvl % 3 == 0) currentTarget = rotateShapeCW(currentTarget);
        currentGoal = 25 + (lvl - NUM_LEVELS) * 5;
    }
    uiDirty = 1;
}

static void initMap(void) {
    memset(grid, 0, sizeof(grid));

    // المركز (Hub) بحجم 2×2 في الوسط
    for (int y = 4; y <= 5; y++) {
        for (int x = 7; x <= 8; x++) {
            grid[y][x].resource = RES_HUB;
            grid[y][x].building = BLD_HUB;
        }
    }

    // موارد الدوائر (أعلى يسار)
    for (int y = 1; y <= 2; y++)
        for (int x = 1; x <= 2; x++)
            grid[y][x].resource = RES_CIRCLE;

    // موارد المربعات (أسفل يسار)
    for (int y = 7; y <= 8; y++)
        for (int x = 1; x <= 2; x++)
            grid[y][x].resource = RES_SQUARE;

    // مورد اللون الأحمر (أعلى يمين)
    for (int y = 1; y <= 2; y++)
        for (int x = 13; x <= 14; x++)
            grid[y][x].resource = RES_RED;

    // مورد اللون الأزرق (أسفل يمين)
    for (int y = 7; y <= 8; y++)
        for (int x = 13; x <= 14; x++)
            grid[y][x].resource = RES_BLUE;
}

static void clearBuildings(void) {
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            if (grid[y][x].building != BLD_HUB) {
                grid[y][x].building = BLD_NONE;
                grid[y][x].item = ITEM_NONE;
                grid[y][x].sideItem = ITEM_NONE;
                grid[y][x].progress = 0;
            }
        }
    }
    statusMsg = "Factory cleared!";
    uiDirty = 1;
}

// --- محاكاة المصنع ---

static int tryPush(int tx, int ty, u8 inDir, u16 item) {
    if (tx < 0 || tx >= GRID_W || ty < 0 || ty >= GRID_H) return 0;
    Tile* t = &grid[ty][tx];

    if (t->building == BLD_HUB) {
        if (item == currentTarget) {
            delivered++;
            uiDirty = 1;
            if (delivered >= currentGoal) {
                levelUpFlash = 60;
                setupLevel(currentLevel + 1);
                statusMsg = "LEVEL UP! New target!";
            }
        }
        return 1;
    }

    if (t->building == BLD_NONE || t->building == BLD_EXTRACTOR) return 0;

    // منع الدفع عكس اتجاه خروج الآلة أو الحزام
    if ((inDir ^ 2) == t->dir) return 0;

    switch (t->building) {
        case BLD_BELT:
            if (t->item == ITEM_NONE) {
                t->item = item;
                t->progress = 0;
                t->moved = 1;
                return 1;
            }
            return 0;

        case BLD_CUTTER:
        case BLD_ROTATOR:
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
    for (int y = 0; y < GRID_H; y++)
        for (int x = 0; x < GRID_W; x++)
            grid[y][x].moved = 0;

    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            Tile* t = &grid[y][x];
            if (t->moved) continue;
            int nx = x + DX[t->dir];
            int ny = y + DY[t->dir];

            switch (t->building) {
                case BLD_EXTRACTOR:
                    if (t->item == ITEM_NONE) {
                        t->progress++;
                        if (t->progress >= 24) {
                            if (t->resource == RES_CIRCLE) t->item = 0x1111;
                            else if (t->resource == RES_SQUARE) t->item = 0x2222;
                            else if (t->resource == RES_RED) t->item = ITEM_PAINT_RED;
                            else if (t->resource == RES_BLUE) t->item = ITEM_PAINT_BLUE;
                            t->progress = 0;
                        }
                    } else {
                        if (tryPush(nx, ny, t->dir, t->item)) {
                            t->item = ITEM_NONE;
                            t->progress = 0;
                        }
                    }
                    break;

                case BLD_BELT:
                    if (t->item != ITEM_NONE) {
                        if (t->progress < 15) {
                            t->progress += 2;
                            if (t->progress > 15) t->progress = 15;
                        }
                        if (t->progress >= 15) {
                            if (tryPush(nx, ny, t->dir, t->item)) {
                                t->item = ITEM_NONE;
                                t->progress = 0;
                            }
                        }
                    }
                    break;

                case BLD_CUTTER:
                    if (t->item != ITEM_NONE) {
                        if (t->progress < 15) t->progress++;
                        if (t->progress >= 15) {
                            u16 out = cutShapeRight(t->item);
                            if (out == ITEM_NONE) {
                                t->item = ITEM_NONE;
                                t->progress = 0;
                            } else if (tryPush(nx, ny, t->dir, out)) {
                                t->item = ITEM_NONE;
                                t->progress = 0;
                            }
                        }
                    }
                    break;

                case BLD_ROTATOR:
                    if (t->item != ITEM_NONE) {
                        if (t->progress < 15) t->progress++;
                        if (t->progress >= 15) {
                            u16 out = rotateShapeCW(t->item);
                            if (tryPush(nx, ny, t->dir, out)) {
                                t->item = ITEM_NONE;
                                t->progress = 0;
                            }
                        }
                    }
                    break;

                case BLD_PAINTER:
                    if (t->item != ITEM_NONE && t->sideItem != ITEM_NONE) {
                        if (t->progress < 15) t->progress++;
                        if (t->progress >= 15) {
                            u16 out = paintShape(t->item, t->sideItem);
                            if (tryPush(nx, ny, t->dir, out)) {
                                t->item = ITEM_NONE;
                                t->sideItem = ITEM_NONE;
                                t->progress = 0;
                            }
                        }
                    }
                    break;

                case BLD_STACKER:
                    if (t->item != ITEM_NONE && t->sideItem != ITEM_NONE) {
                        if (t->progress < 15) t->progress++;
                        if (t->progress >= 15) {
                            u16 out = mergeShapes(t->item, t->sideItem);
                            if (tryPush(nx, ny, t->dir, out)) {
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

// --- الرسم الكامل للشاشة السفلية ---

static void renderGrid(void) {
    u16 bgCol = RGB15(29, 29, 31);
    u16 gridLine = RGB15(25, 25, 27);

    // 1. خلفية الشبكة والموارد والمباني
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            int px = x * TILE_SIZE;
            int py = y * TILE_SIZE;
            Tile* t = &grid[y][x];

            fillRect(px, py, TILE_SIZE, TILE_SIZE, bgCol);
            fillRect(px, py, TILE_SIZE, 1, gridLine);
            fillRect(px, py, 1, TILE_SIZE, gridLine);

            // رسم الموارد على الأرض
            if (t->resource == RES_CIRCLE) {
                fillRect(px + 1, py + 1, 14, 14, RGB15(26, 27, 29));
                drawShape(px + 8, py + 8, 5, 0x1111);
            } else if (t->resource == RES_SQUARE) {
                fillRect(px + 1, py + 1, 14, 14, RGB15(26, 27, 29));
                drawShape(px + 8, py + 8, 5, 0x2222);
            } else if (t->resource == RES_RED) {
                fillRect(px + 1, py + 1, 14, 14, RGB15(31, 25, 25));
                drawShape(px + 8, py + 8, 4, ITEM_PAINT_RED);
            } else if (t->resource == RES_BLUE) {
                fillRect(px + 1, py + 1, 14, 14, RGB15(24, 27, 31));
                drawShape(px + 8, py + 8, 4, ITEM_PAINT_BLUE);
            }

            // رسم المباني
            switch (t->building) {
                case BLD_BELT: {
                    fillRect(px + 2, py + 2, 12, 12, RGB15(21, 21, 23));
                    drawRectOutline(px + 2, py + 2, 12, 12, RGB15(15, 15, 17));
                    int shift = ((animFrame / 4) % 4) - 1;
                    drawArrow(px + 8 + DX[t->dir] * shift, py + 8 + DY[t->dir] * shift,
                              t->dir, 3, RGB15(28, 28, 30));
                    break;
                }
                case BLD_EXTRACTOR:
                    fillRect(px + 1, py + 1, 14, 14, RGB15(4, 18, 22));
                    drawRectOutline(px + 1, py + 1, 14, 14, RGB15(2, 10, 13));
                    drawArrow(px + 8, py + 8, t->dir, 4, RGB15(31, 31, 31));
                    break;

                case BLD_CUTTER:
                    fillRect(px + 1, py + 1, 14, 14, RGB15(28, 14, 3));
                    drawRectOutline(px + 1, py + 1, 14, 14, RGB15(16, 7, 1));
                    fillRect(px + 7, py + 2, 2, 12, RGB15(31, 28, 10));
                    drawArrow(px + 8, py + 8, t->dir, 4, RGB15(31, 31, 31));
                    break;

                case BLD_ROTATOR:
                    fillRect(px + 1, py + 1, 14, 14, RGB15(16, 8, 26));
                    drawRectOutline(px + 1, py + 1, 14, 14, RGB15(9, 4, 16));
                    drawArrow(px + 8, py + 8, t->dir, 4, RGB15(31, 26, 31));
                    break;

                case BLD_PAINTER:
                    fillRect(px + 1, py + 1, 14, 14, RGB15(25, 21, 4));
                    drawRectOutline(px + 1, py + 1, 14, 14, RGB15(14, 11, 2));
                    drawArrow(px + 8, py + 8, t->dir, 4, RGB15(31, 31, 31));
                    if (t->sideItem != ITEM_NONE) {
                        u16 pcol = (t->sideItem == ITEM_PAINT_RED) ? RGB15(31, 4, 4) : RGB15(4, 12, 31);
                        fillRect(px + 3, py + 3, 4, 4, pcol);
                    }
                    break;

                case BLD_STACKER:
                    fillRect(px + 1, py + 1, 14, 14, RGB15(5, 20, 9));
                    drawRectOutline(px + 1, py + 1, 14, 14, RGB15(2, 11, 4));
                    drawArrow(px + 8, py + 8, t->dir, 4, RGB15(31, 31, 31));
                    if (t->sideItem != ITEM_NONE) {
                        fillRect(px + 3, py + 3, 4, 4, RGB15(31, 31, 12));
                    }
                    break;
            }
        }
    }

    // 2. رسم المركز (Hub 32×32 في الوسط) مع الشكل المطلوب وشريط التقدم
    int hx = 7 * TILE_SIZE;
    int hy = 4 * TILE_SIZE;
    u16 hubBg = (levelUpFlash > 0 && (levelUpFlash & 4)) ? RGB15(8, 28, 12) : RGB15(7, 8, 11);
    fillRect(hx, hy, 32, 32, hubBg);
    drawRectOutline(hx, hy, 32, 32, RGB15(22, 24, 28));
    drawRectOutline(hx + 1, hy + 1, 30, 30, RGB15(14, 16, 20));
    drawShape(hx + 16, hy + 14, 9, currentTarget);

    // شريط تقدم أخضر أسفل المركز
    fillRect(hx + 3, hy + 26, 26, 4, RGB15(3, 4, 5));
    int barW = (delivered * 26) / currentGoal;
    if (barW > 26) barW = 26;
    if (barW > 0) fillRect(hx + 3, hy + 26, barW, 4, RGB15(6, 28, 10));

    // 3. رسم الأشكال المتحركة فوق الأحزمة
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            Tile* t = &grid[y][x];
            if (t->building == BLD_BELT && t->item != ITEM_NONE) {
                int offset = ((int)t->progress * 12) / 15 - 6;
                int ix = x * TILE_SIZE + 8 + DX[t->dir] * offset;
                int iy = y * TILE_SIZE + 8 + DY[t->dir] * offset;
                drawShape(ix, iy, 5, t->item);
            }
        }
    }
}

static void renderToolbar(void) {
    fillRect(0, TOOLBAR_Y, SCREEN_W, 32, RGB15(5, 6, 8));
    fillRect(0, TOOLBAR_Y, SCREEN_W, 1, RGB15(18, 20, 24));

    for (int i = 0; i < 8; i++) {
        int bx = i * 32;
        int by = TOOLBAR_Y;
        int isSel = (i == selectedTool);

        fillRect(bx + 2, by + 3, 28, 26, isSel ? RGB15(11, 14, 18) : RGB15(8, 9, 12));
        drawRectOutline(bx + 2, by + 3, 28, 26, isSel ? RGB15(6, 28, 31) : RGB15(14, 15, 18));

        int cx = bx + 16;
        int cy = by + 16;

        switch (i) {
            case TOOL_BELT:
                fillRect(cx - 8, cy - 6, 16, 12, RGB15(20, 20, 22));
                drawArrow(cx, cy, buildDir, 5, RGB15(31, 31, 31));
                break;
            case TOOL_EXTRACTOR:
                fillRect(cx - 7, cy - 7, 14, 14, RGB15(4, 18, 22));
                drawArrow(cx, cy, buildDir, 4, RGB15(31, 31, 31));
                break;
            case TOOL_CUTTER:
                fillRect(cx - 7, cy - 7, 14, 14, RGB15(28, 14, 3));
                fillRect(cx - 1, cy - 6, 2, 12, RGB15(31, 29, 10));
                break;
            case TOOL_ROTATOR:
                fillRect(cx - 7, cy - 7, 14, 14, RGB15(16, 8, 26));
                drawRectOutline(cx - 4, cy - 4, 8, 8, RGB15(31, 25, 31));
                putPixel(cx + 4, cy, RGB15(31, 31, 10));
                break;
            case TOOL_PAINTER:
                fillRect(cx - 7, cy - 7, 14, 14, RGB15(25, 21, 4));
                drawShape(cx, cy, 4, ITEM_PAINT_RED);
                break;
            case TOOL_STACKER:
                fillRect(cx - 7, cy - 7, 14, 14, RGB15(5, 20, 9));
                fillRect(cx - 4, cy - 1, 8, 2, RGB15(31, 31, 31));
                fillRect(cx - 1, cy - 4, 2, 8, RGB15(31, 31, 31));
                break;
            case TOOL_ROT_DIR:
                drawRectOutline(cx - 8, cy - 8, 16, 16, RGB15(22, 22, 26));
                drawArrow(cx, cy, buildDir, 5, RGB15(31, 28, 6));
                break;
            case TOOL_ERASE:
                for (int k = -5; k <= 5; k++) {
                    putPixel(cx + k, cy + k, RGB15(31, 8, 8));
                    putPixel(cx + k, cy - k, RGB15(31, 8, 8));
                    putPixel(cx + k + 1, cy + k, RGB15(31, 8, 8));
                    putPixel(cx + k + 1, cy - k, RGB15(31, 8, 8));
                }
                break;
        }
    }
}

static void presentFrame(void) {
    u32* dst = (u32*)VRAM_A;
    const u32* src = (const u32*)framebuffer;
    for (int i = 0; i < (SCREEN_W * SCREEN_H) / 2; i++) {
        dst[i] = src[i];
    }
}

// --- تحديث شاشة المعلومات العلوية ---

static void updateTopScreen(void) {
    consoleClear();
    printf("\x1b[1;1H=== shapez DSi (Lite) ===");

    if (currentLevel < NUM_LEVELS) {
        printf("\x1b[3;1HLevel %d/%d: %s", currentLevel + 1, NUM_LEVELS, LEVELS[currentLevel].name);
    } else {
        printf("\x1b[3;1HFreeplay Level %d!", currentLevel + 1);
    }

    // شريط التقدم النصي
    int filled = (delivered * 16) / currentGoal;
    if (filled > 16) filled = 16;
    char bar[17];
    for (int i = 0; i < 16; i++) bar[i] = (i < filled) ? '#' : '-';
    bar[16] = '\0';

    printf("\x1b[5;1HGoal: %3d / %3d [%s]", delivered, currentGoal, bar);

    if (currentLevel < NUM_LEVELS) {
        printf("\x1b[7;1HTip:");
        printf("\x1b[8;1H%s", LEVELS[currentLevel].tip);
    } else {
        printf("\x1b[7;1HCheck the Hub for target shape!");
    }

    printf("\x1b[11;1HTool : %s", TOOL_NAMES[selectedTool]);
    printf("\x1b[12;1HDir  : %s", DIR_NAMES[buildDir]);
    printf("\x1b[14;1HMsg  : %s", statusMsg);

    printf("\x1b[17;1H[Controls]");
    printf("\x1b[18;1HTouch: Build / Drag Belts");
    printf("\x1b[19;1HR/L/A: Rotate   B: Eraser");
    printf("\x1b[20;1HD-Pad: Set Dir  X: Belt");
    printf("\x1b[21;1HSELECT: Clear Factory");

    uiDirty = 0;
}

// --- التفاعل والبناء باللمس ---

static void placeAt(int tx, int ty, u8 dir) {
    if (tx < 0 || tx >= GRID_W || ty < 0 || ty >= GRID_H) return;
    Tile* t = &grid[ty][tx];
    if (t->building == BLD_HUB) return;

    if (selectedTool == TOOL_ERASE) {
        t->building = BLD_NONE;
        t->item = ITEM_NONE;
        t->sideItem = ITEM_NONE;
        t->progress = 0;
        return;
    }

    if (selectedTool == TOOL_EXTRACTOR) {
        if (t->resource == RES_NONE) {
            statusMsg = "Put Extractor on resource!";
            uiDirty = 1;
            return;
        }
        t->building = BLD_EXTRACTOR;
        t->dir = dir;
        t->item = ITEM_NONE;
        t->progress = 0;
        return;
    }

    u8 newBld = BLD_BELT;
    if (selectedTool == TOOL_CUTTER) newBld = BLD_CUTTER;
    else if (selectedTool == TOOL_ROTATOR) newBld = BLD_ROTATOR;
    else if (selectedTool == TOOL_PAINTER) newBld = BLD_PAINTER;
    else if (selectedTool == TOOL_STACKER) newBld = BLD_STACKER;

    if (t->building != newBld) {
        t->item = ITEM_NONE;
        t->sideItem = ITEM_NONE;
        t->progress = 0;
    }
    t->building = newBld;
    t->dir = dir;
}

int main(void) {
    consoleDemoInit();
    videoSetMode(MODE_FB0);
    vramSetBankA(VRAM_A_LCD);
    lcdMainOnBottom();

    initMap();
    setupLevel(0);

    int lastTx = -1, lastTy = -1;
    int draggingGrid = 0;

    while (pmMainLoop()) {
        scanKeys();
        u32 down = keysDown();
        u32 held = keysHeld();

        // أزرار التحكم السريع
        if (down & (KEY_R | KEY_A)) {
            buildDir = (buildDir + 1) & 3;
            uiDirty = 1;
        }
        if (down & KEY_L) {
            buildDir = (buildDir + 3) & 3;
            uiDirty = 1;
        }
        if (down & KEY_UP)    { buildDir = DIR_UP;    uiDirty = 1; }
        if (down & KEY_RIGHT) { buildDir = DIR_RIGHT; uiDirty = 1; }
        if (down & KEY_DOWN)  { buildDir = DIR_DOWN;  uiDirty = 1; }
        if (down & KEY_LEFT)  { buildDir = DIR_LEFT;  uiDirty = 1; }
        if (down & KEY_B)     { selectedTool = TOOL_ERASE; uiDirty = 1; }
        if (down & KEY_X)     { selectedTool = TOOL_BELT;  uiDirty = 1; }
        if (down & KEY_SELECT) { clearBuildings(); }

        // لمس الشاشة السفلية
        if (held & KEY_TOUCH) {
            touchPosition touch;
            touchRead(&touch);

            if (touch.py >= TOOLBAR_Y) {
                if (down & KEY_TOUCH) {
                    int btn = touch.px / 32;
                    if (btn >= 0 && btn < 8) {
                        if (btn == TOOL_ROT_DIR) {
                            buildDir = (buildDir + 1) & 3;
                        } else {
                            selectedTool = btn;
                        }
                        uiDirty = 1;
                    }
                }
                draggingGrid = 0;
                lastTx = -1;
                lastTy = -1;
            } else {
                int tx = touch.px / TILE_SIZE;
                int ty = touch.py / TILE_SIZE;

                if (!draggingGrid) {
                    placeAt(tx, ty, buildDir);
                    draggingGrid = 1;
                    lastTx = tx;
                    lastTy = ty;
                } else if (tx != lastTx || ty != lastTy) {
                    if (selectedTool == TOOL_BELT) {
                        int ddx = tx - lastTx;
                        int ddy = ty - lastTy;
                        u8 dragDir = buildDir;
                        if (ddx == 1 && ddy == 0) dragDir = DIR_RIGHT;
                        else if (ddx == -1 && ddy == 0) dragDir = DIR_LEFT;
                        else if (ddx == 0 && ddy == 1) dragDir = DIR_DOWN;
                        else if (ddx == 0 && ddy == -1) dragDir = DIR_UP;

                        buildDir = dragDir;
                        if (lastTx >= 0 && lastTy >= 0 &&
                            grid[lastTy][lastTx].building == BLD_BELT) {
                            grid[lastTy][lastTx].dir = dragDir;
                        }
                        placeAt(tx, ty, dragDir);
                        uiDirty = 1;
                    } else if (selectedTool == TOOL_ERASE) {
                        placeAt(tx, ty, buildDir);
                    }
                    lastTx = tx;
                    lastTy = ty;
                }
            }
        } else {
            draggingGrid = 0;
            lastTx = -1;
            lastTy = -1;
        }

        // تحديث المحاكاة كل إطارين لسرعة مريحة (30 خطوة/ثانية)
        animFrame++;
        if ((animFrame & 1) == 0) {
            stepSimulation();
        }
        if (levelUpFlash > 0) levelUpFlash--;

        // رسم الإطار
        renderGrid();
        renderToolbar();

        swiWaitForVBlank();
        presentFrame();

        if (uiDirty) {
            updateTopScreen();
        }
    }

    return 0;
}