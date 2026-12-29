/*
 * wrapper.c — Salaat Time engine wrapper around ITL.
 *
 * This DLL replaces the original SalaatTime.dll. It provides the same binary
 * interface (getPrayer, getNorthQibla, COM stubs) and uses the Islamic Tools
 * and Libraries (ITL) engine internally. There is one build and one behavior:
 * corrected calculations with the original wire format.
 *
 * License: GPL-3.0-or-later (this file); ITL parts are LGPL-2.1.
 *
 * Based on the Islamic Tools and Libraries (ITL) by:
 *   - Thamer Mahmoud (Arabeyes) — prayer-time backend, build system
 *   - Fayez Alhargan (KACST) — Umm Al-Qura / Hijri calendar
 *   - Nadim Shaikli (Arabeyes) — Hijri calendar library
 *   - Samy Al Bahra — build system (autoconf/automake)
 *
 * Astronomical references:
 *   - Jean Meeus, "Astronomical Algorithms" (VSOP87, refraction, solar coordinates)
 *   - Bureau des Longitudes — VSOP87 planetary theory (public domain)
 *   - Nachum Dershowitz & Edward Reingold — "Calendrical Calculations" (Hijri algorithm basis)
 *   - GNU Emacs cal-islam.el — Hijri algorithm inspiration
 */

#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stddef.h>
#include <windows.h>

#include "salaat_time.h"

/* Debug trace, enabled with -DSALAAT_TRACE. */
#ifdef SALAAT_TRACE
#define DBG(...) do { char _buf[256]; snprintf(_buf, sizeof(_buf), __VA_ARGS__); OutputDebugStringA(_buf); } while (0)
#else
#define DBG(...) ((void)0)
#endif

/* ============================================================
 * ABI checks
 * ============================================================ */

_Static_assert(sizeof(SalaatLocation) == 0x38, "SalaatLocation must be 0x38 bytes");
_Static_assert(offsetof(SalaatLocation, degreeLong) == 0x00, "SalaatLocation.degreeLong must be at +0x00");
_Static_assert(offsetof(SalaatLocation, degreeLat) == 0x08, "SalaatLocation.degreeLat must be at +0x08");
_Static_assert(offsetof(SalaatLocation, gmtDiff) == 0x10, "SalaatLocation.gmtDiff must be at +0x10");
_Static_assert(offsetof(SalaatLocation, dst) == 0x18, "SalaatLocation.dst must be at +0x18");
_Static_assert(offsetof(SalaatLocation, seaLevel) == 0x20, "SalaatLocation.seaLevel must be at +0x20");
_Static_assert(offsetof(SalaatLocation, pressure) == 0x28, "SalaatLocation.pressure must be at +0x28");
_Static_assert(offsetof(SalaatLocation, temperature) == 0x30, "SalaatLocation.temperature must be at +0x30");

_Static_assert(sizeof(SalaatMethod) == 0x74, "SalaatMethod must be 0x74 bytes");
_Static_assert(offsetof(SalaatMethod, fajrAng) == 0x00, "SalaatMethod.fajrAng must be at +0x00");
_Static_assert(offsetof(SalaatMethod, ishaaAng) == 0x08, "SalaatMethod.ishaaAng must be at +0x08");
_Static_assert(offsetof(SalaatMethod, imsaakAng) == 0x10, "SalaatMethod.imsaakAng must be at +0x10");
_Static_assert(offsetof(SalaatMethod, fajrInv) == 0x18, "SalaatMethod.fajrInv must be at +0x18");
_Static_assert(offsetof(SalaatMethod, ishaaInv) == 0x1c, "SalaatMethod.ishaaInv must be at +0x1c");
_Static_assert(offsetof(SalaatMethod, imsaakInv) == 0x20, "SalaatMethod.imsaakInv must be at +0x20");
_Static_assert(offsetof(SalaatMethod, round) == 0x24, "SalaatMethod.round must be at +0x24");
_Static_assert(offsetof(SalaatMethod, mathhab) == 0x28, "SalaatMethod.mathhab must be at +0x28");
_Static_assert(offsetof(SalaatMethod, nearestLat) == 0x2c, "SalaatMethod.nearestLat must be at +0x2c");
_Static_assert(offsetof(SalaatMethod, extreme) == 0x34, "SalaatMethod.extreme must be at +0x34");
_Static_assert(offsetof(SalaatMethod, extremeLat) == 0x38, "SalaatMethod.extremeLat must be at +0x38");
_Static_assert(offsetof(SalaatMethod, offset) == 0x40, "SalaatMethod.offset must be at +0x40");
_Static_assert(offsetof(SalaatMethod, offList) == 0x44, "SalaatMethod.offList must be at +0x44");

_Static_assert(sizeof(SalaatDate) == 0x0c, "SalaatDate must be 0x0c bytes");
_Static_assert(offsetof(SalaatDate, day) == 0x00, "SalaatDate.day must be at +0x00");
_Static_assert(offsetof(SalaatDate, month) == 0x04, "SalaatDate.month must be at +0x04");
_Static_assert(offsetof(SalaatDate, year) == 0x08, "SalaatDate.year must be at +0x08");
_Static_assert(sizeof(SalaatPrayerOut) == 0x10, "SalaatPrayerOut must be 0x10 bytes");
_Static_assert(offsetof(SalaatPrayerOut, hour) == 0x00, "SalaatPrayerOut.hour must be at +0x00");
_Static_assert(offsetof(SalaatPrayerOut, minute) == 0x04, "SalaatPrayerOut.minute must be at +0x04");
_Static_assert(offsetof(SalaatPrayerOut, second) == 0x08, "SalaatPrayerOut.second must be at +0x08");
_Static_assert(offsetof(SalaatPrayerOut, isExtreme) == 0x0c, "SalaatPrayerOut.isExtreme must be at +0x0c");

/* ============================================================
 * ITL types and functions
 *
 * These mirror itl/prayertime/prayer.h. The structures are not included
 * directly to avoid name clashes with the public ABI above.
 * ============================================================ */

typedef struct {
    int day, month, year;
} Date;

typedef struct {
    double degreeLong, degreeLat, gmtDiff;
    int dst;
    double seaLevel, pressure, temperature;
} Location;

/* Must match ITL's Method exactly. Field order matters: extreme comes before
 * extremeLat, and the leading "method" field is part of the current ITL ABI. */
typedef struct {
    int method;
    double fajrAng, ishaaAng, imsaakAng;
    int fajrInv, ishaaInv, imsaakInv;
    int round, mathhab;
    double nearestLat;
    int extreme;
    double extremeLat;
    int offset;
    double offList[6];
} Method;

typedef struct {
    int hour, minute, second, isExtreme;
} Prayer;

void getMethod(int n, Method *conf);
void getPrayerTimes(const Location *loc, const Method *conf, const Date *date, Prayer *out);

/* ============================================================
 * Internal state
 * ============================================================ */

/* The original DLL cached a whole day. The wrapper keeps that optimization
 * but includes the effective method and the location in the key, so changing
 * a setting cannot return stale times for the same day. */
typedef struct {
    int valid;
    long long julian_day;
    int method_index;
    SalaatMethod method;
    SalaatLocation location;
    Prayer prayers[6];
} DayCache;

static DayCache g_day_cache;

/* ============================================================
 * Method mapping and normalization
 * ============================================================ */

/* UI method index -> ITL enum. 0 and values outside 1..6 are custom. */
static int exe_to_itl_method(int midx) {
    static const int map[7] = { 0, 8, 2, 3, 4, 5, 6 };
    if (midx >= 1 && midx <= 6) return map[midx];
    return 0;
}

/* Apply the built-in method table while preserving the settings owned by the
 * application: custom angles, rounding, mathhab, extreme method, nearest
 * latitude, offsets and Imsaak settings.
 *
 * The application fills SalaatMethod itself and passes methodIndex only as a
 * selector. Resetting the method-controlled fields here prevents values from
 * a previously selected method from sticking. */
static void apply_method(int midx, SalaatMethod *m) {
    if (midx < 1 || midx > 6) {
        /* Custom / Fajr-difference: never touch the angles supplied by the
         * application. Fill only structural defaults that are missing. */
        if (!(m->round >= 0 && m->round <= 3)) m->round = 2;
        if (m->mathhab != 1 && m->mathhab != 2) m->mathhab = 1;
        if (!(m->extreme >= 0 && m->extreme <= 15)) m->extreme = 5;
        if (!(m->nearestLat > 0.0)) m->nearestLat = 48.5;
        if (!(m->extremeLat > 0.0)) m->extremeLat = 55.0;
        return;
    }

    /* Save user-owned settings. */
    int    user_round      = (m->round >= 0 && m->round <= 3) ? m->round : 2;
    int    user_mathhab    = (m->mathhab == 2) ? 2 : 1;
    int    user_extreme    = (m->extreme >= 0 && m->extreme <= 15) ? m->extreme : 5;
    double user_nearLat    = (m->nearestLat > 0.0) ? m->nearestLat : 48.5;
    double user_extremeLat = (m->extremeLat > 0.0) ? m->extremeLat : 55.0;
    double user_imsaakAng  = (m->imsaakAng > 0.0) ? m->imsaakAng : 1.5;
    int    user_imsaakInv  = m->imsaakInv;
    int    user_offset     = m->offset;
    double user_offList[6];
    for (int i = 0; i < 6; i++) user_offList[i] = m->offList[i];

    /* Start from the ITL table, then apply the documented values. */
    Method itl_method;
    getMethod(exe_to_itl_method(midx), &itl_method);

    m->fajrAng   = itl_method.fajrAng;
    m->ishaaAng  = itl_method.ishaaAng;
    m->imsaakAng = user_imsaakAng;
    m->fajrInv   = itl_method.fajrInv;
    m->ishaaInv  = itl_method.ishaaInv;
    m->imsaakInv = user_imsaakInv;

    /* The bundled ITL table uses 18.0 for UMM_ALQURRA; the official
     * Umm Al-Qura Fajr angle is 18.5. The original 2013 DLL used 19.0. */
    if (midx == 6) m->fajrAng = 18.5;

    /* Method 3 is explicitly "Karachi, Hanafi"; other methods keep the
     * juristic method selected by the user. Keep the user's value in the
     * in/out structure so selecting method 3 cannot make it stick for a
     * later method; the Hanafi override is applied in to_itl_method(). */
    m->mathhab    = user_mathhab;
    m->round      = user_round;
    m->nearestLat = user_nearLat;
    m->extreme    = user_extreme;
    m->extremeLat = user_extremeLat;
    m->offset     = user_offset;
    for (int i = 0; i < 6; i++) m->offList[i] = user_offList[i];
}

/* Convert the VB6-packed structure to ITL's natural-alignment structure. */
static void to_itl_method(const SalaatMethod *vbp, Method *itl, int midx) {
    memset(itl, 0, sizeof(*itl));

    itl->method   = exe_to_itl_method(midx);
    itl->fajrAng  = vbp->fajrAng;
    itl->ishaaAng = vbp->ishaaAng;
    itl->imsaakAng = vbp->imsaakAng;
    itl->fajrInv  = vbp->fajrInv;
    itl->ishaaInv = vbp->ishaaInv;
    itl->imsaakInv = vbp->imsaakInv;
    itl->round    = vbp->round;
    itl->mathhab  = vbp->mathhab;
    itl->nearestLat = vbp->nearestLat;
    itl->extreme  = vbp->extreme;
    itl->extremeLat = vbp->extremeLat;
    itl->offset   = vbp->offset;
    for (int i = 0; i < 6; i++) itl->offList[i] = vbp->offList[i];

    /* Method 3 is Karachi Hanafi for calculation only. */
    if (midx == 3) itl->mathhab = 2;
}

/* ============================================================
 * Location/date conversion
 * ============================================================ */

static void copy_location(const SalaatLocation *vbp, Location *itl) {
    itl->degreeLong = vbp->degreeLong;
    itl->degreeLat = vbp->degreeLat;
    itl->gmtDiff = vbp->gmtDiff;
    itl->dst = vbp->dst;
    itl->seaLevel = vbp->seaLevel;
    itl->pressure = vbp->pressure;
    itl->temperature = vbp->temperature;
}

static void copy_date(const SalaatDate *vbp, Date *itl) {
    itl->day = vbp->day;
    itl->month = vbp->month;
    itl->year = vbp->year;
}

/* Compare fields, not raw bytes: SalaatLocation has padding after dst. */
static int location_equal(const SalaatLocation *a, const SalaatLocation *b) {
    return a->degreeLong == b->degreeLong
        && a->degreeLat == b->degreeLat
        && a->gmtDiff == b->gmtDiff
        && a->dst == b->dst
        && a->seaLevel == b->seaLevel
        && a->pressure == b->pressure
        && a->temperature == b->temperature;
}

/* ============================================================
 * Prayer computation
 * ============================================================ */

/* Julian day number, used as the cache key. 64-bit is deliberate: the value
 * for 2038 is ~2,462,000, and a fixed-width epoch must never creep into the
 * cache key. */
static long long julian_day(int day, int month, int year) {
    int a = (14 - month) / 12;
    int y = year + 4800 - a;
    int m = month + 12 * a - 3;
    return day + (153 * m + 2) / 5 + 365LL * y + y / 4 - y / 100 + y / 400 - 32045;
}

static int is_cache_valid(const SalaatLocation *loc, const SalaatMethod *method,
                          const SalaatDate *date, int methodIndex) {
    if (!g_day_cache.valid) return 0;
    if (g_day_cache.julian_day != julian_day(date->day, date->month, date->year)) return 0;
    if (g_day_cache.method_index != methodIndex) return 0;
    if (memcmp(&g_day_cache.method, method, sizeof(SalaatMethod)) != 0) return 0;
    if (!location_equal(&g_day_cache.location, loc)) return 0;
    return 1;
}

/* ============================================================
 * getPrayer — main entry point
 * ============================================================ */

SALAAT_API void SALAAT_CALL getPrayer(
    SalaatPrayerOut *out,
    const SalaatLocation *location,
    SalaatMethod *method,
    const SalaatDate *date,
    int prayerIndex,
    int methodIndex
) {
    if (!out || !location || !method || !date) return;

    /* The original DLL does not write out for an invalid prayer index. */
    if (prayerIndex < 1 || prayerIndex > 6) return;

    DBG("getPrayer: midx=%d pidx=%d lat=%.4f lon=%.4f\n",
        methodIndex, prayerIndex, location->degreeLat, location->degreeLong);

    apply_method(methodIndex, method);

    Location itl_loc;
    Method itl_method;
    Date itl_date;

    copy_location(location, &itl_loc);
    copy_date(date, &itl_date);
    to_itl_method(method, &itl_method, methodIndex);

    DBG("  ITL: method=%d fajrAng=%.2f ishaaAng=%.2f imsaakAng=%.2f "
        "fajrInv=%d ishaaInv=%d imsaakInv=%d round=%d mathhab=%d "
        "nearestLat=%.2f extreme=%d extremeLat=%.2f offset=%d\n",
        itl_method.method, itl_method.fajrAng, itl_method.ishaaAng,
        itl_method.imsaakAng, itl_method.fajrInv, itl_method.ishaaInv,
        itl_method.imsaakInv, itl_method.round, itl_method.mathhab,
        itl_method.nearestLat, itl_method.extreme, itl_method.extremeLat,
        itl_method.offset);

    Prayer prayers[6];
    if (is_cache_valid(location, method, date, methodIndex)) {
        memcpy(prayers, g_day_cache.prayers, sizeof(prayers));
    } else {
        getPrayerTimes(&itl_loc, &itl_method, &itl_date, prayers);

        g_day_cache.valid = 1;
        g_day_cache.julian_day = julian_day(date->day, date->month, date->year);
        g_day_cache.method_index = methodIndex;
        memcpy(&g_day_cache.method, method, sizeof(SalaatMethod));
        memcpy(&g_day_cache.location, location, sizeof(SalaatLocation));
        memcpy(g_day_cache.prayers, prayers, sizeof(prayers));
    }

    const Prayer *p = &prayers[prayerIndex - 1];
    out->hour = p->hour;
    out->minute = p->minute;
    out->second = p->second;
    out->isExtreme = p->isExtreme;
}

/* ============================================================
 * Qibla
 * ============================================================ */

static double compute_qibla(const Location *loc) {
    const double kaabaLat = 21.423333;
    const double kaabaLon = 39.823333;

    double latRad = loc->degreeLat * M_PI / 180.0;
    double lonRad = loc->degreeLong * M_PI / 180.0;
    double kaabaLatRad = kaabaLat * M_PI / 180.0;
    double kaabaLonRad = kaabaLon * M_PI / 180.0;
    double dLon = lonRad - kaabaLonRad;

    /* The application expects the raw signed atan2 result in [-180, 180].
     * The UI reconstructs the compass text from that sign (Cairo -136.21 ->
     * "136.21 Clockwise North", Jakarta +64.85 -> "295.15 Clockwise North").
     * Returning a normalized 0..360 angle or flipping the sign here would
     * make the existing application show the wrong direction. */
    double y = sin(dLon);
    double x = cos(latRad) * tan(kaabaLatRad) - sin(latRad) * cos(dLon);
    return atan2(y, x) * 180.0 / M_PI;
}

SALAAT_API double SALAAT_CALL getNorthQibla(const SalaatLocation *location) {
    if (!location) return 0.0;

    Location itl_loc;
    copy_location(location, &itl_loc);
    return compute_qibla(&itl_loc);
}

/* ============================================================
 * COM exports (interface compatibility only)
 * ============================================================ */

SALAAT_API HRESULT SALAAT_CALL DllCanUnloadNow(void) {
    return S_OK;
}

SALAAT_API HRESULT SALAAT_CALL DllGetClassObject(REFCLSID rclsid, REFIID riid, LPVOID *ppv) {
    (void)rclsid; (void)riid; (void)ppv;
    return E_NOTIMPL;
}

SALAAT_API HRESULT SALAAT_CALL DllRegisterServer(void) {
    return S_OK;
}

SALAAT_API HRESULT SALAAT_CALL DllUnregisterServer(void) {
    return S_OK;
}
