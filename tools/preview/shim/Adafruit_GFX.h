// PC stand-in for Adafruit_GFX, for tools/preview only. It has the small part of the
// API that src/ui_simple.h uses and follows the same line, circle and text rules, so
// the preview images match the OLED closely (triangle edges can differ by one pixel).
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#define PROGMEM
#include "glcdfont_data.h"      // classic 5x7 font table, made by run.sh from the GFX library copy in .pio

struct GFXglyph { uint16_t bitmapOffset; uint8_t width, height, xAdvance; int8_t xOffset, yOffset; };
struct GFXfont { uint8_t* bitmap; GFXglyph* glyph; uint16_t first, last; uint8_t yAdvance; };

class Adafruit_GFX {
public:
    static const int W = 128, H = 64;
    uint8_t px[H][W];
    int16_t cx = 0, cy = 0; uint16_t tc = 1; const GFXfont* font = nullptr;
    Adafruit_GFX() { memset(px, 0, sizeof px); }
    void drawPixel(int x, int y, uint16_t c) { if (x >= 0 && x < W && y >= 0 && y < H) px[y][x] = c ? 1 : 0; }
    void fillScreen(uint16_t c) { memset(px, c ? 1 : 0, sizeof px); }
    void fillRect(int x, int y, int w, int h, uint16_t c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) drawPixel(x + i, y + j, c); }
    void drawFastHLine(int x, int y, int w, uint16_t c) { fillRect(x, y, w, 1, c); }
    void drawFastVLine(int x, int y, int h, uint16_t c) { fillRect(x, y, 1, h, c); }
    void drawLine(int x0, int y0, int x1, int y1, uint16_t c) {
        bool steep = abs(y1 - y0) > abs(x1 - x0);
        if (steep) { int t = x0; x0 = y0; y0 = t; t = x1; x1 = y1; y1 = t; }
        if (x0 > x1) { int t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; }
        int dx = x1 - x0, dy = abs(y1 - y0), err = dx / 2, ys = y0 < y1 ? 1 : -1;
        for (; x0 <= x1; x0++) {
            if (steep) drawPixel(y0, x0, c); else drawPixel(x0, y0, c);
            err -= dy; if (err < 0) { y0 += ys; err += dx; }
        }
    }
    void drawCircle(int x0, int y0, int r, uint16_t c) {
        int f = 1 - r, dx = 1, dy = -2 * r, x = 0, y = r;
        drawPixel(x0, y0 + r, c); drawPixel(x0, y0 - r, c); drawPixel(x0 + r, y0, c); drawPixel(x0 - r, y0, c);
        while (x < y) {
            if (f >= 0) { y--; dy += 2; f += dy; }
            x++; dx += 2; f += dx;
            drawPixel(x0 + x, y0 + y, c); drawPixel(x0 - x, y0 + y, c); drawPixel(x0 + x, y0 - y, c); drawPixel(x0 - x, y0 - y, c);
            drawPixel(x0 + y, y0 + x, c); drawPixel(x0 - y, y0 + x, c); drawPixel(x0 + y, y0 - x, c); drawPixel(x0 - y, y0 - x, c);
        }
    }
    void fillCircle(int x0, int y0, int r, uint16_t c) {
        drawFastVLine(x0, y0 - r, 2 * r + 1, c);
        int f = 1 - r, dx = 1, dy = -2 * r, x = 0, y = r;
        while (x < y) {
            if (f >= 0) { y--; dy += 2; f += dy; }
            x++; dx += 2; f += dx;
            drawFastVLine(x0 + x, y0 - y, 2 * y + 1, c); drawFastVLine(x0 - x, y0 - y, 2 * y + 1, c);
            drawFastVLine(x0 + y, y0 - x, 2 * x + 1, c); drawFastVLine(x0 - y, y0 - x, 2 * x + 1, c);
        }
    }
    void fillTriangle(int ax, int ay, int bx, int by, int qx, int qy, uint16_t c) {
        int x0 = ax < bx ? (ax < qx ? ax : qx) : (bx < qx ? bx : qx), x1 = ax > bx ? (ax > qx ? ax : qx) : (bx > qx ? bx : qx);
        int y0 = ay < by ? (ay < qy ? ay : qy) : (by < qy ? by : qy), y1 = ay > by ? (ay > qy ? ay : qy) : (by > qy ? by : qy);
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            long e0 = (long)(bx - ax) * (y - ay) - (long)(by - ay) * (x - ax);
            long e1 = (long)(qx - bx) * (y - by) - (long)(qy - by) * (x - bx);
            long e2 = (long)(ax - qx) * (y - qy) - (long)(ay - qy) * (x - qx);
            if ((e0 >= 0 && e1 >= 0 && e2 >= 0) || (e0 <= 0 && e1 <= 0 && e2 <= 0)) drawPixel(x, y, c);
        }
    }
    void setFont(const GFXfont* f) { font = f; }
    void setTextSize(int) {}
    void setTextWrap(bool) {}
    void setTextColor(uint16_t c) { tc = c; }
    void setCursor(int x, int y) { cx = x; cy = y; }
    void print(const char* s) {
        for (; *s; s++) {
            uint8_t ch = (uint8_t)*s;
            if (!font) {
                for (int i = 0; i < 5; i++) for (int j = 0; j < 8; j++) if (glcd_font[ch * 5 + i] & (1 << j)) drawPixel(cx + i, cy + j, tc);
                cx += 6;
            } else if (ch >= font->first && ch <= font->last) {
                const GFXglyph& g = font->glyph[ch - font->first];
                int bit = 0;
                for (int yy = 0; yy < g.height; yy++) for (int xx = 0; xx < g.width; xx++, bit++)
                    if (font->bitmap[g.bitmapOffset + bit / 8] & (0x80 >> (bit & 7))) drawPixel(cx + g.xOffset + xx, cy + g.yOffset + yy, tc);
                cx += g.xAdvance;
            }
        }
    }
    void getTextBounds(const char* s, int16_t x, int16_t y, int16_t* x1, int16_t* y1, uint16_t* w, uint16_t* h) {
        int minx = 32767, miny = 32767, maxx = -32768, maxy = -32768;
        for (; *s; s++) {
            uint8_t ch = (uint8_t)*s;
            if (!font) { if (x < minx) minx = x; if (y < miny) miny = y; if (x + 5 > maxx) maxx = x + 5; if (y + 7 > maxy) maxy = y + 7; x += 6; }
            else if (ch >= font->first && ch <= font->last) {
                const GFXglyph& g = font->glyph[ch - font->first];
                if (g.width && g.height) {
                    int ax = x + g.xOffset, ay = y + g.yOffset;
                    if (ax < minx) minx = ax; if (ay < miny) miny = ay;
                    if (ax + g.width - 1 > maxx) maxx = ax + g.width - 1; if (ay + g.height - 1 > maxy) maxy = ay + g.height - 1;
                }
                x += g.xAdvance;
            }
        }
        if (maxx < minx) { *x1 = x; *y1 = y; *w = 0; *h = 0; return; }
        *x1 = minx; *y1 = miny; *w = maxx - minx + 1; *h = maxy - miny + 1;
    }
};
