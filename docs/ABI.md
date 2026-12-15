# ABI

This document describes the binary interface expected by the VB6 application
and the layout used by the DLL. It is the reference for `src/salaat_time.h`
and `src/wrapper.c`.

## Exports

The DLL exports exactly the same six names as the original `SalaatTime.dll`:

| Ordinal | Name | Convention | Stack cleanup |
|---:|---|---|---|
| 1 | `DllCanUnloadNow` | `__stdcall` | callee |
| 2 | `DllGetClassObject` | `__stdcall` | callee |
| 3 | `DllRegisterServer` | `__stdcall` | callee |
| 4 | `DllUnregisterServer` | `__stdcall` | callee |
| 5 | `getNorthQibla` | `__stdcall` | callee (`ret 0x04`) |
| 6 | `getPrayer` | `__stdcall` | callee (`ret 0x18`) |

The COM exports are stubs kept for interface compatibility. The DLL is
app-local and does not require `regsvr32` or a TypeLib registration.

## `getPrayer`

```c
void __stdcall getPrayer(
    SalaatPrayerOut *out,      // [out] hour, minute, second, isExtreme
    const SalaatLocation *loc, // [in]  7 fields, 0x38 bytes
    SalaatMethod *method,      // [in/out] VB6-packed, 0x74 bytes
    const SalaatDate *date,    // [in]  day, month, year
    int prayerIndex,           // [in]  1..6
    int methodIndex            // [in]  0=custom, 1..6=built-in
);
```

`prayerIndex` outside 1..6 does not write `out`, matching the original DLL.
Null pointers are ignored instead of crashing.

## Structures

### `SalaatLocation` — 0x38 bytes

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

The header uses `#pragma pack(push, 8)` so the layout is explicit on every
compiler. The ITL `Location` structure has the same layout.

### `SalaatMethod` — VB6 layout, 0x74 bytes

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
| +0x38 | `double` | `extremeLat` |
| +0x40 | `int` | `offset` |
| +0x44 | `double[6]` | `offList` |

The VB6 UDT uses 4-byte packing, hence `#pragma pack(push, 4)`. The DLL does
**not** pass this structure directly to ITL; `to_itl_method()` copies every
field into ITL's naturally aligned `Method`.

### `SalaatDate` — 0x0c bytes

`int day; int month; int year;`

### `SalaatPrayerOut` — 0x10 bytes

`int hour; int minute; int second; int isExtreme;`

`isExtreme` is 1 when the time came from an extreme-latitude method.

## Why the original DLL had an ABI bug

The original 2013 DLL was built with MSVC and expected ITL 2013's `Method`
structure **without** the leading `int method` field that current ITL has.
Its layout was:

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

The original DLL had no `extremeLat` field. Comparing it with the VB6 layout:

| Field | VB6 | Original DLL | Consequence |
|---|---:|---:|---|
| `nearestLat` | +0x2c | +0x30 | DLL reads the high half of the double plus `extreme`; the result is a denormal close to 0 |
| `extreme` | +0x34 | +0x38 | DLL reads the low half of VB6 `extremeLat`, not the user's extreme method |
| `extremeLat` | +0x38 | — | DLL writes `extreme=5` here, overwriting the double |
| `offset` | +0x40 | +0x3c | DLL reads the high half of `extremeLat`; the EXE sends 0, so offsets stay off |

This is why the original application could not change the extreme-latitude
method and why some method fields appeared to stick. The wrapper avoids the
problem entirely by converting the VB6 structure field by field.

Current ITL's `Method` has a leading `int method` and natural alignment, so
its fields up to `nearestLat` are 8 bytes later than the original DLL's, and
the added `extremeLat` field shifts `offset` and `offList` further:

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

`to_itl_method()` maps the VB6 fields to these offsets explicitly.

## Method index mapping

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

The bundled ITL table uses 18.0 for `UMM_ALQURRA`; the wrapper overrides it
with the official 18.5. The original 2013 DLL used 19.0.

## Extreme-latitude methods

| Value | Meaning |
|---:|---|
| 0 | none; Fajr/Ishaa may stay `99:99` |
| 1 | nearest latitude, all prayers |
| 2 | nearest latitude, Fajr/Ishaa |
| 3 | nearest latitude, Fajr/Ishaa if invalid |
| 4 | nearest good day, all prayers |
| 5 | nearest good day, Fajr/Ishaa if invalid (default) |
| 6–15 | other ITL algorithms |

The wrapper accepts 0..15 and preserves the user's choice. Values outside
that range fall back to 5. The real EXE sends `extremeLat=0`; the wrapper
replaces it with 55.0 when an extreme method needs a threshold.

## Qibla

`getNorthQibla` returns the signed `atan2` result in `[-180, 180]`, using the
Kaaba coordinates 21.423333 N, 39.823333 E. This is the convention of the
original DLL and of the unmodified UI:

- Cairo: `-136.214490` → UI shows `136.21° Clockwise North`
- Jakarta: `+64.848874` → UI shows `295.15° Clockwise North`

Normalizing to 0..360 or flipping the sign in the DLL would make the existing
application show the wrong direction, so the original convention is kept.

## Cache and dates

The wrapper caches all six prayers for a day. The key is:

```text
(Julian day, method index, SalaatMethod fields, SalaatLocation fields)
```

The location is compared field by field because `SalaatLocation` has padding
after `dst`. The Julian day is a `long long`; there is no `time_t`, epoch
conversion, or 32-bit seconds counter anywhere in the DLL. Dates around 2038,
2039 and 2100 are covered by the regression tests.

## Build and test

```bash
./build.sh          # 32-bit build/SalaatTime.dll
tests/run.sh        # build and run the regression probe under Wine
```

`tests/run.sh` requires MinGW-w64 (or zig) and Wine. On Windows, build
`tests/dllhost.c` with MinGW and run it directly.
