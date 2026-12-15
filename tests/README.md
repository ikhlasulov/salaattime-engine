# Regression tests

`dllhost.c` loads `SalaatTime.dll` and calls `getPrayer` / `getNorthQibla` with
the same VB6-packed `Method` structure that the application sends. Each case
runs in a separate process so the DLL's internal day cache cannot hide a
regression.

## Run

Linux with MinGW-w64 (or zig) and Wine:

```bash
tests/run.sh
```

If Wine is not on `PATH`:

```bash
WINE=/path/to/wine WINEPREFIX=/path/to/prefix tests/run.sh
```

On Windows, build `dllhost.exe` with MinGW and run:

```text
dllhost.exe SalaatTime.dll <case>
```

## Cases

| Case | What it checks |
|---|---|
| `makkah_m6` | Method 6, 2026-12-16; the reference output |
| `tromso_winter` | Polar night; extreme method still returns Fajr/Ishaa |
| `tromso_noext` | `extreme=0` means "none": Fajr/Ishaa stay `99:99` |
| `custom_10_20` | Custom 10°/20° angles are preserved |
| `custom_12_13` | Custom 12°/13° angles are preserved |
| `jakarta_asr` | Southern-tropics Asr is 15:17, not the original 13:56 |
| `cairo_qibla` | Signed qibla convention for Cairo |
| `newyork_qibla` | Signed qibla convention for New York |
| `y2038_edge`, `y2038_after` | Dates around the 2038 boundary |
| `y2039`, `y2100` | Long-range dates |
| `leap_2028`, `nonleap_2027` | Leap-day and non-leap February |
| `yearend_2026`, `newyear_2027` | Year boundary |

The expected values are the DLL output.
