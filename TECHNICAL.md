# Technical documentation

This document describes the binary interface of the engine, the differences
between the original 2013 `SalaatTime.dll` and this build, and the reasons for
them. It is the reference for `src/salaat_time.h`, `src/wrapper.c` and
`tests/`.

## 1. Original engine

The original `SalaatTime.dll` is a 32-bit PE file dated 2013-03-08 (94,208
bytes). Its source was not published. The analysis used decompilation, a
binary diff against the Islamic Tools and Libraries (ITL) tree and dynamic
tracing of the real `SalaatTime.exe` under Wine.

The original DLL is a lightly modified snapshot of ITL from before
2013-09-15. Three changes matter:

1. `getMethod` writes only the selected method's fields; it does not reset
   `ishaaInv`, `mathhab`, `round`, `nearestLat`, `offset` or `offList`.
2. `getAssr` has an extra `lat < 0` condition (see §4.2).
3. The ΔT correction is absent; the header of the 2013 binary predates the
   ITL commit that added it (see §4.5).

The DLL exports six names:

```text
getPrayer, getNorthQibla,
DllCanUnloadNow, DllGetClassObject, DllRegisterServer, DllUnregisterServer
```

This repository rebuilds the engine from current ITL sources and keeps that
interface. The VB6 application, the city database and the installer are not
part of this repository.

## 2. ABI

### 2.1 Exports

| Name | Convention | Stack cleanup |
|---|---|---|
| `DllCanUnloadNow` | `__stdcall` | callee |
| `DllGetClassObject` | `__stdcall` | callee |
| `DllRegisterServer` | `__stdcall` | callee |
| `DllUnregisterServer` | `__stdcall` | callee |
| `getNorthQibla` | `__stdcall` | callee (`ret 0x04`) |
| `getPrayer` | `__stdcall` | callee (`ret 0x18`) |

The four COM exports are stubs kept for interface compatibility. The DLL is
app-local and does not need `regsvr32` or a TypeLib registration.

### 2.2 `getPrayer`

```c
void __stdcall getPrayer(
    SalaatPrayerOut *out,      /* [out] hour, minute, second, isExtreme */
    const SalaatLocation *loc, /* [in]  0x38 bytes */
    SalaatMethod *method,      /* [in/out] VB6-packed, 0x74 bytes */
    const SalaatDate *date,    /* [in]  day, month, year */
    int prayerIndex,           /* [in]  1..6 */
    int methodIndex            /* [in]  0 = custom, 1..6 = built-in */
);
```

`prayerIndex` outside `1..6` does not write `out`, matching the original DLL.
Null pointers are ignored instead of crashing. `method` is normalized in
place: method-controlled fields are filled from the built-in table and the
settings owned by the application are preserved.

`getNorthQibla` takes a single `SalaatLocation *` and returns a `double`.

### 2.3 Structures

#### `SalaatLocation` — 0x38 bytes

| Offset | Type | Field |
|---:|---|---|
| +0x00 | `double` | `degreeLong` (east positive) |
| +0x08 | `double` | `degreeLat` (north positive) |
| +0x10 | `double` | `gmtDiff` (hours, fractional) |
| +0x18 | `int` | `dst` |
| +0x1c | — | padding |
| +0x20 | `double` | `seaLevel` |
| +0x28 | `double` | `pressure` (the EXE sends 1010) |
| +0x30 | `double` | `temperature` (the EXE sends 10) |

The header uses `#pragma pack(push, 8)`. ITL's `Location` has the same layout.

#### `SalaatMethod` — VB6 layout, 0x74 bytes

| Offset | Type | Field |
|---:|---|---|
| +0x00 | `double` | `fajrAng` |
| +0x08 | `double` | `ishaaAng` |
| +0x10 | `double` | `imsaakAng` |
| +0x18 | `int` | `fajrInv` |
| +0x1c | `int` | `ishaaInv` |
| +0x20 | `int` | `imsaakInv` |
| +0x24 | `int` | `round` |
| +0x28 | `int` | `mathhab` |
| +0x2c | `double` | `nearestLat` |
| +0x34 | `int` | `extreme` |
| +0x38 | `double` | `extremeLat` (the EXE sends 0) |
| +0x40 | `int` | `offset` |
| +0x44 | `double[6]` | `offList` |

The VB6 UDT uses 4-byte packing, hence `#pragma pack(push, 4)`. The DLL does
not pass this structure to ITL directly; `to_itl_method()` copies every field
into ITL's naturally aligned `Method`.

#### `SalaatDate` — 0x0c bytes

```c
int day;
int month;
int year;
```

#### `SalaatPrayerOut` — 0x10 bytes

```c
int hour;
int minute;
int second;
int isExtreme;
```

`isExtreme` is 1 when the time came from an extreme-latitude method.

### 2.4 Method index mapping

| UI index | Name | ITL enum | Fajr | Ishaa | Mathhab |
|---:|---|---|---:|---:|---:|
| 0 | Custom | — | user | user | user |
| 1 | Egypt | 8 (`EGYPT_NEW`) | 19.5 | 17.5 | user |
| 2 | Karachi Shafi | 2 (`KARACHI_SHAF`) | 18 | 18 | user |
| 3 | Karachi Hanafi | 3 (`KARACHI_HANAF`) | 18 | 18 | 2 |
| 4 | ISNA | 4 (`NORTH_AMERICA`) | 15 | 15 | user |
| 5 | MWL | 5 (`MUSLIM_LEAGUE`) | 18 | 17 | user |
| 6 | Umm Al-Qura | 6 (`UMM_ALQURRA`) | 18.5 | 90 min | user |
| 7+ | Custom | — | user | user | user |

The bundled ITL table uses 18.0° for `UMM_ALQURRA`; the wrapper overrides it
with the official 18.5°. The original 2013 DLL used 19.0°.

### 2.5 Why the original DLL had a layout problem

The original DLL was built with MSVC and expected ITL 2013's `Method`
structure **without** the leading `int method` and without `extremeLat`. Its
layout was:

| Offset | Original DLL field |
|---:|---|
| +0x00 | `fajrAng` |
| +0x08 | `ishaaAng` |
| +0x10 | `imsaakAng` |
| +0x18 | `fajrInv` |
| +0x1c | `ishaaInv` |
| +0x20 | `imsaakInv` |
| +0x24 | `round` |
| +0x28 | `mathhab` |
| +0x30 | `nearestLat` |
| +0x38 | `extreme` |
| +0x3c | `offset` |
| +0x40 | `offList[6]` |

Compared with the VB6 layout:

| Field | VB6 | Original DLL | Consequence |
|---|---:|---:|---|
| `nearestLat` | +0x2c | +0x30 | DLL reads the upper half of `nearestLat` plus `extreme`; the result is a denormal close to 0 |
| `extreme` | +0x34 | +0x38 | DLL reads the low half of `extremeLat`; `getMethod` then writes 5 there, so the user's choice is never used |
| `extremeLat` | +0x38 | — | overlaps the DLL's `extreme` field |
| `offset` | +0x40 | +0x3c | DLL reads the high half of `extremeLat`; the EXE sends 0, so offsets stay off |
| `offList` | +0x44 | +0x40 | shifted by four bytes |

Current ITL has both the leading `int method` and `extremeLat`, with natural
alignment:

| Offset | Current ITL field |
|---:|---|
| +0x00 | `int method` |
| +0x08 | `fajrAng` |
| +0x10 | `ishaaAng` |
| +0x18 | `imsaakAng` |
| +0x20 | `fajrInv` |
| +0x24 | `ishaaInv` |
| +0x28 | `imsaakInv` |
| +0x2c | `round` |
| +0x30 | `mathhab` |
| +0x38 | `nearestLat` |
| +0x40 | `extreme` |
| +0x48 | `extremeLat` |
| +0x50 | `offset` |
| +0x58 | `offList[6]` |

`to_itl_method()` maps the VB6 fields to these offsets explicitly. Static
assertions in `src/wrapper.c` check the public structure sizes and every field
offset at compile time.

### 2.6 Extreme-latitude methods

| Value | Meaning |
|---:|---|
| 0 | none; Fajr/Ishaa may stay `99:99` |
| 1 | nearest latitude, all prayers |
| 2 | nearest latitude, Fajr/Ishaa |
| 3 | nearest latitude, Fajr/Ishaa if invalid |
| 4 | nearest good day, all prayers |
| 5 | nearest good day, Fajr/Ishaa if invalid (default) |
| 6 | 1/7 night, Fajr/Ishaa always |
| 7 | 1/7 night, Fajr/Ishaa if invalid |
| 8 | 1/7 day, Fajr/Ishaa always |
| 9 | 1/7 day, Fajr/Ishaa if invalid |
| 10 | half night, Fajr/Ishaa always |
| 11 | half night, Fajr/Ishaa if invalid |
| 12 | min from Shurooq/Maghrib, Fajr/Ishaa always |
| 13 | min from Shurooq/Maghrib, if invalid |
| 14 | nearest good day if either prayer is invalid |
| 15 | angle-based if invalid |

The wrapper accepts 0..15 and preserves the user's choice. Values outside that
range fall back to 5. The real EXE sends `extremeLat=0`; the wrapper replaces
it with 55.0 when an extreme method needs a threshold, and keeps the default
nearest latitude 48.5.

### 2.7 Qibla

`getNorthQibla` returns the signed `atan2` result in `[-180, 180]`, using the
Kaaba coordinates 21.423333 N, 39.823333 E. This is the convention of the
original DLL and of the unmodified UI:

- negative value → UI shows `abs(q)` clockwise from North;
- positive value → UI shows `360 - q` clockwise from North.

Examples: Cairo `-136.214490` → `136.21° Clockwise North`; Jakarta
`+64.848874` → `295.15° Clockwise North`. Normalizing to 0..360 or flipping the
sign would make the application show the wrong direction.

## 3. Cache and dates

The wrapper caches all six prayers for one day. The key is:

```text
(Julian day, method index, normalized SalaatMethod fields, SalaatLocation fields)
```

The location is compared field by field because `SalaatLocation` has padding
after `dst`. The Julian day is a `long long` (about 2,462,000 for 2038). There
is no `time_t`, epoch conversion or 32-bit seconds counter anywhere in the
DLL.

The original DLL also cached a day, but keyed only by date and location. If the
user changed the method or angles on the same day, the cached times could be
returned unchanged. Including the method fields in the key removes that stale
result.

## 4. Behaviour differences

### 4.1 Umm Al-Qura (method 6)

| | Fajr | Ishaa |
|---|---:|---:|
| Original 2013 DLL | 19.0° | 90 min after Maghrib |
| Bundled ITL table | 18.0° | 90 min after Maghrib |
| This build | **18.5°** | 90 min after Maghrib |

18.5° is the official Umm Al-Qura value used by KACST. The override is in
`apply_method()`:

```c
if (midx == 6) m->fajrAng = 18.5;
```

### 4.2 Asr in the southern tropics

ITL 2013 had:

```c
ndec = dec;
if (lat < 0.0) ndec = -dec;
part1 = mathhab + tan(rlat - ndec);
if (part1 < 1.0) part1 = mathhab - tan(rlat - ndec);
```

The original DLL removed the sign flip and added a southern-latitude condition
to the retry:

```c
ndec = dec;
part1 = mathhab + tan(rlat - ndec);
if (part1 < 1.0 || lat < 0.0)
    part1 = mathhab - tan(rlat - ndec);
```

For every southern latitude the second branch is taken. When the sun is south
of the latitude (`dec < lat`), this produces `1 - tan(...)` instead of
`1 + tan(...)` and makes Asr too early. The error is largest near the equator
in December; latitudes south of the Tropic of Capricorn are not affected
because the sign restores itself.

Jakarta (6.21° S, 22 December 2026) is the reference case: the original DLL
returns 13:55:51, displayed as 13:56, while the correct Asr is 15:16:35,
displayed as 15:17.

Current ITL uses:

```c
part1 = mathhab + tan(fabs(rlat - dec));
```

The wrapper does not patch ITL; it compiles the bundled source, which already
contains this formula.

### 4.3 Method state

The original `getMethod` wrote only the selected method's fields. Switching
methods in one session left values from the previous method:

- 6 → 2 kept `ishaaInv = 90`, so Ishaa became Maghrib + 90 instead of 18°;
- 3 → 2 kept `mathhab = 2`, so Asr stayed Hanafi.

This build calls ITL's `getMethod`, which initializes the whole structure, then
restores the settings owned by the application:

- custom angles for method 0 and values outside 1..6;
- rounding, mathhab, extreme method, nearest latitude and extreme latitude;
- Imsaak angle/interval and per-prayer offsets.

Method-controlled fields (`fajrAng`, `ishaaAng`, `fajrInv`, `ishaaInv`) are
reset on every method selection. Method 3 is calculated with `mathhab = 2`
without overwriting the user's setting; other methods keep the user's juristic
method.

### 4.4 Extreme-latitude method

The original application could not change the extreme-latitude method: the VB6
structure is packed to 4 bytes, while the original MSVC DLL expected a
naturally aligned ITL 2013 structure without `extremeLat`. The user's value at
+0x34 was never read, and `getMethod` wrote `extreme = 5` into the overlapping
field at +0x38. In effect the DLL always used method 5 and a near-zero nearest
latitude.

This build:

- converts the VB6 structure field by field into ITL's `Method`;
- accepts the full range 0..15, where 0 means no correction;
- replaces the `extremeLat = 0` sent by the EXE with 55.0 when a threshold is
  needed;
- preserves the user's `nearestLat` and falls back to 48.5 when it is not set.

### 4.5 ΔT correction

The original DLL behaves as if `computeDeltaT()` is disabled. ITL added the
correction on 2013-09-15, after the DLL was built. This build applies it in
`getJulianDay()`:

```c
JD = JD + (computeDeltaT(date->year) / 86400.0);
```

Upstream ITL ends its ΔT table in 2017 and extrapolates later years with the
long-term Meeus parabola. For 2026 that formula gives about 103 seconds, while
USNO measured about 69.1 seconds. The bundled `computeDeltaT()` is therefore a
local patch. It uses the Espenak & Meeus polynomials before 1973 and a cubic
fit to the USNO yearly means for 1973-2025. The fit has an RMS residual of
0.45 seconds and gives 69.7 seconds for 2026.

The original DLL has no ΔT at all. The corrected value is about 70 seconds
before rounding, but refraction and the other differences also affect the
result.

### 4.6 Refraction

The original DLL used an older refraction implementation. Sunrise, sunset,
Maghrib and Ishaa can differ from current ITL by up to 14 seconds before
rounding (sunrise later, sunset earlier in the original). This is small
compared with the ΔT difference and is not separately patched.

### 4.7 Dates after 2038

Neither the original DLL nor this build uses `time_t` or an epoch counter. The
input is `int date[3]`, the Julian day is a `double` inside ITL, and the cache
key is a 64-bit integer. The regression tests cover 19/20 January 2038, 2039,
2100, leap day 2028 and year boundaries.

## 5. Build

Requirements: Linux with `i686-w64-mingw32-gcc` (MinGW-w64) or `zig`; or
Windows with MinGW-w64. A host `gcc` produces a Linux shared object, not a
Windows PE DLL.

```bash
./build.sh
```

Output: `build/SalaatTime.dll` (32-bit). The script uses `zig cc` first, then
`i686-w64-mingw32-gcc`, and links with `-Wl,--kill-at` so the exports keep the
undecorated names expected by VB6.

`TRACE=1 ./build.sh` enables `OutputDebugString` traces of the method
translation and the ITL call.

## 6. Tests

```bash
tests/run.sh
```

The probe loads the DLL and calls `getPrayer` and `getNorthQibla` with the same
VB6-packed `Method` structure that the real application sends, including
`extremeLat = 0`. Each case runs in a separate process so the day cache cannot
hide a regression.

Reference output for Makkah, method 6, 16 December 2026:

| Prayer | Time |
|---|---|
| Fajr | 05:28 |
| Shurooq | 06:49 |
| Dhuhr | 12:15 |
| Asr | 15:19 |
| Maghrib | 17:40 |
| Ishaa | 19:10 |

The 16 cases cover:

- built-in methods 4, 5 and 6, and custom angles 10°/20° and 12°/13°;
- Jakarta Asr in the southern tropics;
- Tromsø polar night with extreme method 5 and with `extreme = 0`;
- Qibla for Makkah, Cairo, New York and Jakarta;
- dates around 2038, 2039, 2100, leap day 2028, February 2027 and year
  boundaries.

## 7. Limits

This repository replaces only `SalaatTime.dll`. It does not modify the VB6
application, the city XML database, the Hijri display, the audio files or the
installer. Those are separate parts of the reconstruction.

## 8. License

The wrapper (`src/`) is GPL-3.0-or-later; see `LICENSE`. ITL (`itl/`) is
LGPL-2.1; see `itl/COPYING`. Attribution and the permission notice are in
`NOTICE`.
