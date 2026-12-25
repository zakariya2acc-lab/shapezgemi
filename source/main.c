#include <nds.h>
#include <stdio.h>

// لون الخلفية مع خطوط شبكة تشبه لعبة shapez
u16 getBgColor(int x, int y) {
    if ((x % 16 == 0) || (y % 16 == 0)) {
        return RGB15(24, 24, 26); // لون خطوط الشبكة
    }
    return RGB15(29, 29, 31); // لون الخلفية الفاتحة
}

// مسح المربع من مكانه القديم وإعادة رسم الشبكة
void eraseSquare(int cx, int cy, int size) {
    int half = size / 2;
    for (int dy = -half; dy < half; dy++) {
        for (int dx = -half; dx < half; dx++) {
            int px = cx + dx;
            int py = cy + dy;
            if (px >= 0 && px < 256 && py >= 0 && py < 192) {
                VRAM_A[py * 256 + px] = getBgColor(px, py);
            }
        }
    }
}

// رسم المربع الملون في المكان الجديد
void drawSquare(int cx, int cy, int size, u16 color) {
    int half = size / 2;
    for (int dy = -half; dy < half; dy++) {
        for (int dx = -half; dx < half; dx++) {
            int px = cx + dx;
            int py = cy + dy;
            if (px >= 0 && px < 256 && py >= 0 && py < 192) {
                VRAM_A[py * 256 + px] = color;
            }
        }
    }
}

int main(void) {
    // تجهيز شاشة النصوص (الشاشة العلوية)
    consoleDemoInit();

    // تجهيز شاشة الرسم المباشر بالبكسل
    videoSetMode(MODE_FB0);
    vramSetBankA(VRAM_A_LCD);

    // وضع شاشة الرسم في الشاشة السفلية التي تعمل باللمس
    lcdMainOnBottom();

    // رسم الشبكة بالكامل مرة واحدة عند التشغيل
    for (int y = 0; y < 192; y++) {
        for (int x = 0; x < 256; x++) {
            VRAM_A[y * 256 + x] = getBgColor(x, y);
        }
    }

    int sqX = 128;
    int sqY = 96;
    int sqSize = 24;
    u16 sqColor = RGB15(4, 20, 26); // مربع بلون أزرق مخضر

    drawSquare(sqX, sqY, sqSize, sqColor);

    printf("\x1b[2;2Hshapez DSi - First Test!");
    printf("\x1b[4;2HTouch the bottom screen");
    printf("\x1b[5;2Hto move the square.");

    while (pmMainLoop()) {
        swiWaitForVBlank();
        scanKeys();

        if (keysHeld() & KEY_TOUCH) {
            touchPosition touch;
            touchRead(&touch);

            if (touch.px > 0 || touch.py > 0) {
                if (touch.px != sqX || touch.py != sqY) {
                    eraseSquare(sqX, sqY, sqSize);
                    sqX = touch.px;
                    sqY = touch.py;
                    drawSquare(sqX, sqY, sqSize, sqColor);
                }
            }
        }

        printf("\x1b[8;2HPosition: X=%3d  Y=%3d ", sqX, sqY);
    }

    return 0;
}