// ui_simple.h - simple-mode screens for the 128x64 OLED ("split dashboard" layout).
//
// Left panel:  icon + state word.   Right panel: four label/value rows.
// This file only needs Adafruit_GFX, so tools/preview can compile it on a PC
// and write the screens to image files. main.cpp fills a SimpleView and calls
// drawSimple(); it does not draw simple-mode pixels itself.
#pragma once
#include <Adafruit_GFX.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "LibSansBold13.h"
#include "LibSansBold14.h"

enum : uint8_t { SV_READY, SV_WAIT, SV_SAFE, SV_STOP, SV_STOP_INFO };

struct SimpleView {
    uint8_t  screen = SV_READY;
    int8_t   ox = 0;              // burn-in shift, -1/0/+1 px
    // READY
    uint8_t  lastVerdict = 0;     // 0 = no check yet, 1 = SAFE, 2 = STOP
    uint32_t lastAgoS = 0;        // seconds since that check
    // WAIT and SAFE
    uint16_t ble = 0, wifi = 0, suspect = 0;
    uint8_t  leftS = 0;           // seconds left in the check window
    uint32_t animMs = 0;          // drives the radar sweep
    bool     haveNearest = false;
    int      nearest = 0;         // strongest signal heard in this check, dBm
    uint8_t  nBlips = 0;          // radar dots, offsets from the radar centre
    int8_t   blipX[6] = {0}, blipY[6] = {0};
    // STOP
    char     name[16] = "";       // what triggered the stop
    int      rssi = 0, score = 0;
    uint8_t  range = 0;           // 0 = far, 1 = near, 2 = close
};

namespace sui {
static Adafruit_GFX* G;
static uint16_t FG, BG;
static int OX;
static const int ICX = 25, ICY = 24;          // icon centre
static const int PX0 = 58, PX1 = 126;       // right panel text edges

static inline void smallText(int x, int y, const char* s) {
    G->setFont(nullptr); G->setTextSize(1); G->setTextColor(FG);
    G->setCursor(x + OX, y); G->print(s);
}
static inline void fontText(const GFXfont* f, int x, int baseline, const char* s, int align) {   // align: 0 centre on x, 1 right edge at x
    int16_t x1, y1; uint16_t w, h;
    G->setFont(f); G->setTextSize(1); G->setTextColor(FG);
    G->getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
    int cx = align ? x - (int)w - x1 + 1 : x - (int)w / 2 - x1;
    G->setCursor(cx + OX, baseline); G->print(s);
    G->setFont(nullptr);
}
static inline void row(int i, const char* label, const char* value) {
    int y = 4 + i * 15;
    smallText(PX0, y + 3, label);
    fontText(&LibSansBold13, PX1, y + 11, value, 1);
    if (i < 3) G->drawFastHLine(PX0 + OX, y + 13, PX1 - PX0 + 1, FG);
}
static inline void frame(const char* word) {
    G->drawFastVLine(52 + OX, 4, 56, FG);
    fontText(&LibSansBold14, ICX, 60, word, 0);
}
static inline void radarRings() {
    G->drawCircle(ICX + OX, ICY, 19, FG);
    G->drawCircle(ICX + OX, ICY, 11, FG);
}
static inline void num(char* b, size_t n, long v) { snprintf(b, n, "%ld", v); }

static inline void drawReady(const SimpleView& v) {
    radarRings(); G->fillCircle(ICX + OX, ICY, 2, FG);
    frame("READY");
    char ago[12] = "--";
    if (v.lastVerdict) {
        uint32_t s = v.lastAgoS;
        if (s < 60) snprintf(ago, sizeof ago, "%lu s", (unsigned long)s);
        else if (s < 3600) snprintf(ago, sizeof ago, "%lu min", (unsigned long)(s / 60));
        else if (s < 86400) snprintf(ago, sizeof ago, "%lu h", (unsigned long)(s / 3600));
        else snprintf(ago, sizeof ago, "%lu d", (unsigned long)(s / 86400));
    }
    row(0, "Last", v.lastVerdict == 1 ? "SAFE" : v.lastVerdict == 2 ? "STOP" : "--");
    row(1, "Ago", ago);
    // prompt: "Press OK to" / "start scan", with OK drawn as a key cap
    smallText(60, 38, "Press    to");
    G->fillRect(95 + OX, 36, 15, 11, FG);
    G->setTextColor(BG); G->setCursor(97 + OX, 38); G->print("OK");
    smallText(63, 50, "start scan");
}
static inline void drawWait(const SimpleView& v) {
    radarRings();
    float a = (v.animMs % 2000) * (6.2831853f / 2000.0f);
    for (int k = 0; k < 24; k++) {                         // 40 degree sweep wedge
        float t = a - k * 0.03f;
        G->drawLine(ICX + OX, ICY, ICX + OX + (int)lroundf(19 * cosf(t)), ICY + (int)lroundf(19 * sinf(t)), FG);
    }
    for (int i = 0; i < v.nBlips && i < 6; i++) G->fillRect(ICX + OX + v.blipX[i] - 1, ICY + v.blipY[i] - 1, 3, 3, FG);
    frame("WAIT");
    char b[12];
    num(b, sizeof b, v.ble);     row(0, "BLE", b);
    num(b, sizeof b, v.wifi);    row(1, "WiFi", b);
    num(b, sizeof b, v.suspect); row(2, "Suspect", b);
    snprintf(b, sizeof b, "%u s", (unsigned)v.leftS); row(3, "Left", b);
}
static inline void drawSafe(const SimpleView& v) {
    G->fillCircle(ICX + OX, ICY, 19, FG); G->fillCircle(ICX + OX, ICY, 16, BG);
    for (int o = -1; o <= 2; o++) {                        // check mark, 4 px thick
        G->drawLine(ICX + OX - 9, ICY + 1 + o, ICX + OX - 3, ICY + 7 + o, FG);
        G->drawLine(ICX + OX - 3, ICY + 7 + o, ICX + OX + 9, ICY - 5 + o, FG);
    }
    frame("SAFE");
    char b[12];
    num(b, sizeof b, v.ble);     row(0, "BLE", b);
    num(b, sizeof b, v.wifi);    row(1, "WiFi", b);
    num(b, sizeof b, v.suspect); row(2, "Suspect", b);
    if (v.haveNearest) num(b, sizeof b, v.nearest); else strcpy(b, "--");
    row(3, "Nearest", b);
}
static inline void stopSign() {
    int x = ICX + OX;
    G->fillRect(x - 8, ICY - 19, 17, 39, FG); G->fillRect(x - 19, ICY - 8, 39, 17, FG);
    G->fillTriangle(x + 8, ICY - 19, x + 19, ICY - 8, x + 8, ICY - 8, FG);
    G->fillTriangle(x - 8, ICY - 19, x - 19, ICY - 8, x - 8, ICY - 8, FG);
    G->fillTriangle(x + 8, ICY + 19, x + 19, ICY + 8, x + 8, ICY + 8, FG);
    G->fillTriangle(x - 8, ICY + 19, x - 19, ICY + 8, x - 8, ICY + 8, FG);
    G->fillRect(x - 2, ICY - 12, 5, 15, BG); G->fillRect(x - 2, ICY + 7, 5, 5, BG);
}
static inline void drawStop(const SimpleView& v) {
    stopSign();
    frame("STOP");
    // row 0: the name. Short names get the big font, long names the small font.
    int16_t x1, y1; uint16_t w, h;
    G->setFont(&LibSansBold13); G->getTextBounds(v.name, 0, 0, &x1, &y1, &w, &h); G->setFont(nullptr);
    if (v.name[0] && (int)w <= PX1 - PX0 + 1) fontText(&LibSansBold13, PX1, 15, v.name, 1);
    else { char n[12]; snprintf(n, sizeof n, "%s", v.name[0] ? v.name : "unknown"); smallText(PX0, 7, n); }
    G->drawFastHLine(PX0 + OX, 17, PX1 - PX0 + 1, FG);
    char b[12];
    num(b, sizeof b, v.rssi);  row(1, "Signal", b);
    num(b, sizeof b, v.score); row(2, "Score", b);
    row(3, "Range", v.range == 2 ? "close" : v.range == 1 ? "near" : "far");
}
static inline void drawStopInfo(const SimpleView&) {
    fontText(&LibSansBold14, 64, 13, "Potential skimmer", 0);
    fontText(&LibSansBold14, 64, 28, "detected.", 0);
    G->drawFastHLine(8 + OX, 33, 112, FG);
    fontText(&LibSansBold14, 64, 47, "Do not use this", 0);
    fontText(&LibSansBold14, 64, 61, "card reader.", 0);
}
}  // namespace sui

// Draw one simple-mode screen. The caller clears nothing and calls display() after.
static inline void drawSimple(Adafruit_GFX& g, const SimpleView& v, uint16_t white = 1, uint16_t black = 0) {
    bool inv = v.screen == SV_STOP || v.screen == SV_STOP_INFO;   // bright screen means stop
    sui::G = &g; sui::OX = v.ox;
    sui::FG = inv ? black : white; sui::BG = inv ? white : black;
    g.setTextWrap(false);
    g.fillScreen(sui::BG);
    switch (v.screen) {
        case SV_READY:     sui::drawReady(v); break;
        case SV_WAIT:      sui::drawWait(v); break;
        case SV_SAFE:      sui::drawSafe(v); break;
        case SV_STOP:      sui::drawStop(v); break;
        default:           sui::drawStopInfo(v); break;
    }
    g.setFont(nullptr); g.setTextSize(1); g.setTextColor(white);
}
