// Draws every simple-mode screen with the real screen code (src/ui_simple.h) and
// writes one 128x64 PBM image per screen. Run tools/preview/run.sh.
#include <Adafruit_GFX.h>
#include <stdio.h>
#include "ui_simple.h"

static const char* dir = ".";
static void shot(const SimpleView& v, const char* name) {
    Adafruit_GFX c; drawSimple(c, v);
    char path[512]; snprintf(path, sizeof path, "%s/%s.pbm", dir, name);
    FILE* f = fopen(path, "w"); if (!f) { perror(path); exit(1); }
    fprintf(f, "P1\n128 64\n");
    for (int y = 0; y < 64; y++) { for (int x = 0; x < 128; x++) fputc(c.px[y][x] ? '1' : '0', f); fputc('\n', f); }
    fclose(f);
}
int main(int argc, char** argv) {
    if (argc > 1) dir = argv[1];
    SimpleView v;
    v.screen = SV_READY; shot(v, "01_ready_first_use");
    v.lastVerdict = 1; v.lastAgoS = 130; shot(v, "02_ready");
    v.lastVerdict = 2; v.lastAgoS = 45; v.ox = 1; shot(v, "03_ready_after_stop");
    v.ox = 0;
    v.screen = SV_WAIT; v.ble = 14; v.wifi = 9; v.leftS = 6; v.animMs = 1750; v.nBlips = 4;
    int8_t bx[] = { 8, -10, 5, -4 }, by[] = { -9, 6, 10, -13 };
    for (int i = 0; i < 4; i++) { v.blipX[i] = bx[i]; v.blipY[i] = by[i]; }
    shot(v, "04_wait");
    v.ble = 128; v.wifi = 64; v.suspect = 2; v.leftS = 10; v.animMs = 600; shot(v, "05_wait_busy_place");
    v.screen = SV_SAFE; v.ble = 14; v.wifi = 9; v.suspect = 0; v.haveNearest = true; v.nearest = -58; shot(v, "06_safe");
    v.ble = 0; v.wifi = 0; v.haveNearest = false; shot(v, "07_safe_nothing_heard");
    v.screen = SV_STOP; strcpy(v.name, "HC-08"); v.rssi = -41; v.score = 95; v.range = 2; shot(v, "08_stop");
    strcpy(v.name, "<hidden>B2:C3"); v.rssi = -63; v.score = 100; v.range = 0; shot(v, "09_stop_long_name");
    v.screen = SV_STOP_INFO; shot(v, "10_stop_instruction");
    return 0;
}
