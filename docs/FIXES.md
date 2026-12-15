# What this build changes

This page describes the differences between the original 2013
`SalaatTime.dll` and this rebuild. The original DLL is a lightly modified
snapshot of ITL from before 2013-09-15 (the file timestamp is 2013-03-08).
This repository uses a current ITL source snapshot and a wrapper that keeps
the original VB6 interface.

## 1. Umm Al-Qura Fajr angle (method 6)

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

## 2. Asr in the southern tropics

The original DLL's `getAssr` has an extra `lat < 0` branch and does not use
`fabs`:

```c
/* Original DLL */
part1 = mathhab + tan(lat_rad - dec);
if (part1 < 1.0 || lat < 0.0)
    part1 = mathhab - tan(lat_rad - dec);
```

For every southern latitude the second branch is taken. When the sun is south
of the latitude (`dec < lat`), this produces `1 - tan(...)` instead of
`1 + tan(...)` and makes Asr too early. Jakarta on 2026-12-22 is the reference
case: the original returns 13:56 (13:55:51 before rounding), the correct time is
15:17.

Current ITL uses the correct formula:

```c
/* This build (ITL) */
part1 = mathhab + tan(fabs(lat_rad - dec));
```

The wrapper does not patch ITL; it compiles the bundled ITL source, which
already has the fix.

## 3. Method state and custom angles

The original DLL's `getMethod` writes only the selected method's fields and
`extreme = 5`; it does not reset `ishaaInv`, `mathhab`, `round`,
`nearestLat`, `offset` or `offList`. Switching methods in one session
therefore leaves values from the previous method:

- 6 → 2 keeps `ishaaInv = 90` (Ishaa becomes Maghrib + 90 instead of 18°);
- 3 → 2 keeps `mathhab = 2` (Asr stays Hanafi).

This build calls ITL's `getMethod`, which initializes the whole structure,
then restores the settings owned by the application:

- custom angles for methods 0 and 7+;
- rounding, mathhab, extreme method, nearest latitude, extreme latitude;
- Imsaak angle/interval and per-prayer offsets.

Method-controlled fields (`fajrAng`, `ishaaAng`, `fajrInv`, `ishaaInv`) are
reset on every method selection. Method 3 always sets `mathhab = 2`; other
methods keep the user's juristic method.

## 4. Extreme-latitude method and the struct layout

The original application could not change the extreme-latitude method. The
VB6 structure is packed to 4 bytes, while the original MSVC DLL expected a
naturally aligned ITL 2013 structure without `extremeLat`. The DLL read
`extreme` from VB6's `extremeLat` and wrote `extreme = 5` over that double.
See `docs/ABI.md` for the full offset table.

This build:

- uses `#pragma pack(4)` for `SalaatMethod` and converts it field by field
  into ITL's `Method`;
- accepts the full ITL range `0..15`; `0` means "no extreme correction" and
  can leave Fajr/Ishaa as `99:99`;
- replaces the `extremeLat = 0` sent by the EXE with the ITL default 55.0
  when an extreme method needs a threshold;
- preserves the user's `nearestLat`.

## 5. ΔT correction

The original DLL behaves as if `computeDeltaT()` is disabled. ITL added the
ΔT correction on 2013-09-15, after the DLL was built. This build uses the
bundled ITL source, which applies:

```c
JD = JD + (computeDeltaT(date->year) / 86400.0);
```

For 2026 the ITL formula yields about 103 seconds. After the application's
minute rounding this is the difference between the original and this build
(usually 1–2 minutes).

## 6. Day cache

The original DLL cached a whole day using the Julian day and location. If the
user changed the method or angles on the same day, the cached times could be
returned unchanged. This build includes the method index, the effective
method fields and the location in the cache key.

## 7. Dates after 2038

Neither the original DLL nor this build uses `time_t` or an epoch counter.
The input is `int date[3]`, the Julian day is a `double` inside ITL, and the
cache key is a `long long` (about 2,462,000 for 2038). There is no 32-bit
seconds counter to overflow. The regression tests cover 19/20 January 2038,
2039 and 2100.

## 8. Qibla sign (not a bug)

`getNorthQibla` returns the signed `atan2` result in `[-180, 180]`, using the
Kaaba coordinates 21.423333 N, 39.823333 E. The original UI decodes this sign:

- negative → `abs(q)` clockwise from North;
- positive → `360 - q` clockwise from North.

Cairo returns `-136.214490` (UI: `136.21° Clockwise North`); Jakarta returns
`+64.848874` (UI: `295.15° Clockwise North`). The sign is preserved because
the unmodified EXE depends on it. Normalizing to 0..360 or flipping the sign
in the DLL would break the UI.

## 9. What is not changed

This repository replaces only `SalaatTime.dll`. It does not modify the VB6
application, the city XML database, the Hijri display, the audio files or the
installer. Those are separate parts of the reconstruction.
