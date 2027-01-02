<p align="center">
  <img src="README/logo.png" alt="Salaat Time Engine" width="160"/>
</p>

<h1 align="center">Salaat Time Engine</h1>

<p align="center">
  Prayer-time engine for Salaat Time 3.0.<br>
  Native C DLL built on the Islamic Tools and Libraries (ITL).
</p>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPLv3-blue.svg" alt="License: GPL v3"/></a>
  <a href="itl/COPYING"><img src="https://img.shields.io/badge/ITL-LGPL--2.1-orange.svg" alt="ITL: LGPL-2.1"/></a>
  <a href="https://www.gnu.org/software/make/"><img src="https://img.shields.io/badge/build-MinGW%20%2F%20zig-007ACC" alt="Build: MinGW / zig"/></a>
  <a href="https://github.com/ikhlasulov/salaattime-engine/releases"><img src="https://img.shields.io/github/v/release/ikhlasulov/salaattime-engine?label=release" alt="Latest release"/></a>
</p>

<p align="center">
  <a href="README.md">English</a> · <a href="README.ru.md">Русский</a>
</p>

## Overview

**Salaat Time Engine** is a 32-bit Windows DLL that calculates prayer times for
**Salaat Time 3.0**. It is a drop-in replacement for the original
`SalaatTime.dll`: the same six exports, the same VB6 structures and the same
`__stdcall` interface, so the unmodified application loads it without changes.

The engine is built from the Islamic Tools and Libraries (ITL) sources bundled
in `itl/`. The wrapper in `src/` translates the application's packed VB6
`Method` structure field by field, keeps the signed Qibla convention the UI
expects and caches one day of results.

The repository contains the engine DLL sources, the city database
(`SalaatTime.xml`) and an archival copy of the original `SalaatTime.exe`
binary with replacement `audio/` files (see
[Original binary archive](#original-binary-archive)). The installer is a
separate part of the reconstruction. A portable build of the application is
provided in the `Salaat Time/` folder; its VB6/ActiveX components must be
registered once in COM (see [Portable build](#portable-build)).

## Features

- **Original interface**: `getPrayer`, `getNorthQibla` and four COM stubs, all
  32-bit `__stdcall`.
- **Calculation methods**: Custom, Egyptian, Karachi Shafi, Karachi Hanafi,
  ISNA, MWL and Umm al-Qura, with Shafi/Hanafi Asr.
- **Umm al-Qura**: official 18.5° Fajr angle and 90 minutes for Ishaa after
  Maghrib.
- **Custom angles**: user-supplied Fajr and Ishaa angles are preserved, and
  method changes do not leave values from the previous method behind.
- **High latitudes**: ITL extreme-latitude methods 0..15, with `0` meaning no
  correction.
- **Qibla**: the signed angle expected by the unmodified UI, so the compass
  shows the correct direction.
- **Astronomy**: VSOP87-based ITL engine with ΔT correction.
- **Long dates**: no `time_t` or 32-bit epoch, so dates after 2038 work.
- **App-local**: no `regsvr32`, no TypeLib and no administrator rights.

## Compatibility

**Salaat Time Engine 3.1.6** replaces the original 2013 `SalaatTime.dll` and
exports the same six names:

```text
getPrayer, getNorthQibla,
DllCanUnloadNow, DllGetClassObject, DllRegisterServer, DllUnregisterServer
```

`getPrayer` is `__stdcall` with six arguments; `getNorthQibla` is `__stdcall`
with one. `SalaatLocation`, `SalaatMethod`, `SalaatDate` and
`SalaatPrayerOut` keep the VB6 layout. Offsets, the method mapping and the
behaviour differences from the 2013 binary are documented in
[TECHNICAL.md](TECHNICAL.md).

## Original binary archive

For preservation, the repository keeps the unmodified original
`SalaatTime.exe` from Salaat Time 3.0 together with the city database
`SalaatTime.xml` and an alternative `audio/` folder of higher-quality athan
and recitation WAV files. They are placed side by side at the repository root:

```text
SalaatTime.exe
SalaatTime.xml
audio/
  Athan Al-Nufais.wav
  Al-Ikhlas Mishary.wav
  Bismi Allah Mishary.wav
```

The original application and its bundled assets belong to their respective
rights holder (see [NOTICE](NOTICE)). The `audio/` files are alternative audio
provided by the repository author. The archived binary is not covered by the
GPL license of this repository.

SHA-256 checksums of the archived and data files:

```text
9080bfe996d4f1f9fc7b0be2e3189ce6a0810456278d431c70843c94062be7a5  SalaatTime.exe
7129988920488259fb845330a44059071d8d0fc82ee5ae03893c834d6686e51b  SalaatTime.xml
cd1ca1973c94f597f609e9962f80eb3b9b6c53624fdf797cbaaa9cf32ebff689  audio/Athan Al-Nufais.wav
33a433e10a99480736f7c85110187cafaaabf8c1cd002b7ea0734b92531ad593  audio/Al-Ikhlas Mishary.wav
fe57dfb7158a0517a1735f560a86ed2f87bc041c6c2bce035063d1db604259f6  audio/Bismi Allah Mishary.wav
```

## Installation

### Portable build

The repository includes a portable build in the `Salaat Time/` folder. It
contains `SalaatTime.exe`, `SalaatTime.xml`, the latest `SalaatTime.dll`, the
required VB6/OLE runtime and OCX files, and the alternative `audio/` folder
with athan and recitation WAV files.

The files do not have to be copied into Windows system folders, but the
VB6/ActiveX components (`MSCOMCTL.OCX`, `MSCOMCT2.OCX`, `tabctl32.ocx`,
`MSSTDFMT.DLL` and `SalaatTime.dll`) must be registered in COM, otherwise the
application cannot start on a clean Windows installation or in a fresh Wine
prefix:

- **Windows:** right-click `Register.bat` and choose
  *Run as administrator*, then run `SalaatTime.exe`. Run `Register.bat` again
  if the folder is moved.
- **Wine:** run `WINE=/path/to/wine ./salaat-time-wine.sh` (or
  `./salaat-time-wine.sh` if `wine` is in `PATH`). The script registers the
  components in the current `WINEPREFIX` and starts `SalaatTime.exe`.

The original installer does the same registration and additionally copies
the runtime/OCX files into `SysWOW64`/`System32` and creates uninstall entries.

### Updating an existing installation

Download `SalaatTime.dll` from
[Releases](https://github.com/ikhlasulov/salaattime-engine/releases) and copy
it next to `SalaatTime.exe`:

```text
C:\Program Files (x86)\Salaat Time\SalaatTime.dll
```

Windows loads an app-local DLL before a system copy. No registration is
needed: the application loads the DLL with `LoadLibrary`.

The city database is stored in `SalaatTime.xml` at the repository root; copy
it next to `SalaatTime.exe` as well if it is not already present in the
installation folder.

The original installer also placed a copy in `C:\Windows\SysWOW64` (64-bit
Windows) or `C:\Windows\System32` (32-bit Windows). That copy is optional; the
app-local DLL takes precedence, and the old system copy can be removed.

## Updating

Replace `SalaatTime.dll` with the new release and restart Salaat Time. The DLL
does not store configuration, so replacing the file does not change
application settings.

## Building from source

Requirements: Linux with `i686-w64-mingw32-gcc` (MinGW-w64) or `zig`; or
Windows with MinGW-w64. A host `gcc` cannot produce a Windows PE DLL.

```bash
git clone https://github.com/ikhlasulov/salaattime-engine.git
cd salaattime-engine
./build.sh
```

Output: `build/SalaatTime.dll` (32-bit). The script selects `zig cc` first,
then `i686-w64-mingw32-gcc`. For an `OutputDebugString` trace, run
`TRACE=1 ./build.sh`.

Tests on Linux with Wine:

```bash
tests/run.sh
```

The probe covers 16 cases: built-in methods, custom angles, polar latitudes,
Qibla and dates around 2038 and 2100. On Windows, build `tests/dllhost.c` with
MinGW and run `dllhost.exe SalaatTime.dll <case>`.

## Project structure

```text
src/          public ABI and the ITL wrapper
itl/          bundled ITL sources (revision in itl/COMMIT.txt)
tests/        regression probe and runner
TECHNICAL.md  ABI, behaviour differences and build notes
build.sh      32-bit build script
SalaatTime.exe  archived original Salaat Time 3.0 binary
SalaatTime.xml  city database
Salaat Time/  portable build (application, database, runtime, engine DLL and launchers)
audio/        alternative athan and recitation WAV files
```

## Credits

Salaat Time Engine is a community reconstruction published with permission of
the original rights holder. It is not an official release and is not
affiliated with or endorsed by the original authors.

- **Prayer engine**: [Islamic Tools and Libraries (ITL)](itl/) by Arabeyes /
  Thamer Mahmoud (LGPL-2.1-or-later).
- **Umm Al-Qura and Hijri code**: Fayez Alhargan (KACST).
- **Hijri library**: Nadim Shaikli.
- **Build system**: Samy Al Bahra.
- **Astronomy**: VSOP87 and Jean Meeus, *Astronomical Algorithms*.
- **Hijri basis**: Nachum Dershowitz and Edward Reingold, *Calendrical
  Calculations*; GNU Emacs `cal-islam.el`.

The original Salaat Time application and its assets belong to their
respective rights holder. See [NOTICE](NOTICE).

## License

Copyright (C) 2026 Ikhlasulov.

The wrapper (`src/`) is free software under the **GNU General Public License,
version 3 or later**; see [LICENSE](LICENSE). ITL (`itl/`) is distributed
under the **GNU Lesser General Public License, version 2.1**; see
[itl/COPYING](itl/COPYING).

## Author

**Ikhlasulov** — [github.com/ikhlasulov](https://github.com/ikhlasulov)

Contributions, bug reports and translations are welcome.
