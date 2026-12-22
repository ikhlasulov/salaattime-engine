/*
 * dllhost.c — regression probe for SalaatTime.dll.
 *
 * Loads the DLL and calls getPrayer/getNorthQibla with the exact VB6-packed
 * Method structure that the real EXE sends:
 *
 *   +00 f64 fajrAng   +08 f64 ishaaAng   +10 f64 imsaakAng
 *   +18 i32 fajrInv   +1c i32 ishaaInv   +20 i32 imsaakInv
 *   +24 i32 round     +28 i32 mathhab    +2c f64 nearestLat
 *   +34 i32 extreme   +38 f64 extremeLat (the EXE sends 0)
 *   +40 i32 offset    +44 f64 offList[6]
 *
 * Each case should run in its own process (one case per invocation) so the
 * DLL's internal day cache cannot hide a regression.
 *
 * Usage: wine dllhost.exe <SalaatTime.dll> <case>
 *
 * The expected values are the DLL output.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <windows.h>

typedef void (__stdcall *getPrayer_t)(int *, double *, void *, int *, int, int);
typedef double (__stdcall *getNorthQibla_t)(double *);

#define INVALID (99 * 60 + 99)

static void init_method(unsigned char *m, double fajr, double ishaa,
                        int round_method, int mathhab, double nearLat,
                        int extreme, double extremeLat)
{
    memset(m, 0, 0x80);
    double d = fajr;   memcpy(m + 0x00, &d, 8);
    d = ishaa;         memcpy(m + 0x08, &d, 8);
    d = 1.5;           memcpy(m + 0x10, &d, 8);
    int i = round_method; memcpy(m + 0x24, &i, 4);
    i = mathhab;       memcpy(m + 0x28, &i, 4);
    d = nearLat;       memcpy(m + 0x2c, &d, 8);
    i = extreme;       memcpy(m + 0x34, &i, 4);
    d = extremeLat;    memcpy(m + 0x38, &d, 8);
}

struct Case {
    const char *name;
    double lon, lat, gmt;
    int day, month, year;
    int midx;
    double fajr, ishaa;
    int extreme;
    int expected[6];   /* minutes since midnight; INVALID for 99:99 */
    double qibla;
};

static const struct Case cases[] = {
    /* name              lon       lat      gmt  day mon year midx fajr ishaa ext  expected (fajr..ishaa)                 qibla */
    {"makkah_m6",      39.8233,  21.4233,  3.0, 16, 12, 2026, 6,  0.0,  0.0, 5,
        {5*60+28, 6*60+49, 12*60+15, 15*60+19, 17*60+40, 19*60+10}, -42.950680},
    {"tromso_winter",  18.9553,  69.6492,  1.0, 21, 12, 2026, 4,  0.0,  0.0, 5,
        {7*60+5, INVALID, 11*60+41, 12*60+13, INVALID, 16*60+17}, -154.283756},
    {"tromso_noext",   18.9553,  69.6492,  1.0, 21, 12, 2026, 4,  0.0,  0.0, 0,
        {INVALID, INVALID, 11*60+41, 12*60+13, INVALID, INVALID}, -154.283756},
    {"custom_10_20",   39.8233,  21.4233,  3.0, 16, 12, 2026, 0, 10.0, 20.0, 5,
        {6*60+7, 6*60+49, 12*60+15, 15*60+19, 17*60+40, 19*60+9}, -42.950680},
    {"custom_12_13",   39.8233,  21.4233,  3.0, 16, 12, 2026, 0, 12.0, 13.0, 5,
        {5*60+58, 6*60+49, 12*60+15, 15*60+19, 17*60+40, 18*60+37}, -42.950680},
    {"jakarta_asr",   106.8500,  -6.2100,  7.0, 22, 12, 2026, 4,  0.0,  0.0, 5,
        {4*60+33, 5*60+35, 11*60+50, 15*60+17, 18*60+4, 19*60+7}, 64.848874},
    {"cairo_qibla",    31.2500,  30.0500,  2.0, 15, 12, 2026, 5,  0.0,  0.0, 5,
        {5*60+17, 6*60+42, 11*60+49, 14*60+37, 16*60+56, 18*60+16}, -136.214490},
    {"newyork_qibla", -74.0060,  40.7128, -5.0, 15, 12, 2026, 5,  0.0,  0.0, 5,
        {5*60+33, 7*60+11, 11*60+50, 14*60+11, 16*60+28, 18*60+2}, -58.483046},
    /* 2038 / long-range sanity: no 32-bit time_t or epoch conversion. */
    {"y2038_edge",     39.8233,  21.4233,  3.0, 19,  1, 2038, 6,  0.0,  0.0, 5,
        {5*60+40, 6*60+59, 12*60+30, 15*60+39, 18*60+1, 19*60+31}, -42.950680},
    {"y2038_after",    39.8233,  21.4233,  3.0, 20,  1, 2038, 6,  0.0,  0.0, 5,
        {5*60+40, 6*60+59, 12*60+30, 15*60+39, 18*60+2, 19*60+32}, -42.950680},
    {"y2039",          39.8233,  21.4233,  3.0,  1,  1, 2039, 6,  0.0,  0.0, 5,
        {5*60+36, 6*60+57, 12*60+23, 15*60+28, 17*60+49, 19*60+19}, -42.950680},
    {"y2100",          39.8233,  21.4233,  3.0,  1,  3, 2100, 6,  0.0,  0.0, 5,
        {5*60+24, 6*60+39, 12*60+31, 15*60+53, 18*60+23, 19*60+53}, -42.950680},
    /* Calendar boundaries: leap day, year end/new year. */
    {"leap_2028",      39.8233,  21.4233,  3.0, 29,  2, 2028, 6,  0.0,  0.0, 5,
        {5*60+25, 6*60+40, 12*60+32, 15*60+53, 18*60+24, 19*60+54}, -42.950680},
    {"nonleap_2027",   39.8233,  21.4233,  3.0, 28,  2, 2027, 6,  0.0,  0.0, 5,
        {5*60+25, 6*60+41, 12*60+32, 15*60+53, 18*60+23, 19*60+53}, -42.950680},
    {"yearend_2026",   39.8233,  21.4233,  3.0, 31, 12, 2026, 6,  0.0,  0.0, 5,
        {5*60+36, 6*60+56, 12*60+22, 15*60+27, 17*60+48, 19*60+18}, -42.950680},
    {"newyear_2027",   39.8233,  21.4233,  3.0,  1,  1, 2027, 6,  0.0,  0.0, 5,
        {5*60+36, 6*60+57, 12*60+23, 15*60+28, 17*60+49, 19*60+19}, -42.950680},
};

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: %s <SalaatTime.dll> <case>\n", argv[0]);
        return 2;
    }

    const struct Case *c = NULL;
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
        if (strcmp(cases[i].name, argv[2]) == 0) c = &cases[i];
    if (!c) {
        fprintf(stderr, "unknown case %s\n", argv[2]);
        return 2;
    }

    HMODULE h = LoadLibraryA(argv[1]);
    if (!h) {
        printf("LoadLibrary failed %lu\n", GetLastError());
        return 1;
    }

    getPrayer_t gp = (getPrayer_t)GetProcAddress(h, "getPrayer");
    getNorthQibla_t gq = (getNorthQibla_t)GetProcAddress(h, "getNorthQibla");
    if (!gp || !gq) {
        printf("missing export\n");
        FreeLibrary(h);
        return 1;
    }

    double loc[7] = { c->lon, c->lat, c->gmt, 0.0, 0.0, 1010.0, 10.0 };
    int date[3] = { c->day, c->month, c->year };
    unsigned char m[0x80];

    /* extremeLat = 0 exactly like the real EXE (FillLocationAndMethod). */
    init_method(m, c->fajr, c->ishaa, 2, 1, 48.5, c->extreme, 0.0);

    int fail = 0;
    printf("%s", c->name);

    for (int p = 1; p <= 6; p++) {
        int out[4] = { -1, -1, -1, -1 };
        gp(out, loc, m, date, p, c->midx);

        int mins = (out[0] == 99 && out[1] == 99) ? INVALID : out[0] * 60 + out[1];
        printf(" %02d:%02d", out[0], out[1]);
        if (mins != c->expected[p - 1]) {
            if (c->expected[p - 1] == INVALID)
                printf("[expected 99:99]");
            else
                printf("[expected %02d:%02d]", c->expected[p - 1] / 60,
                       c->expected[p - 1] % 60);
            fail = 1;
        }
    }

    double q = gq(loc);
    printf(" qibla=%.6f", q);
    if (fabs(q - c->qibla) > 0.000001) {
        printf("[expected %.6f]", c->qibla);
        fail = 1;
    }

    printf(" %s\n", fail ? "FAIL" : "PASS");
    FreeLibrary(h);
    return fail;
}
