Salaat Time 3.0 portable build
==============================

The files in this folder are enough to run Salaat Time, but the VB6/ActiveX
components (MSCOMCTL.OCX, MSCOMCT2.OCX, tabctl32.ocx, MSSTDFMT.DLL and
SalaatTime.dll) must be registered in COM. They do NOT have to be copied to
Windows system folders; registration points COM to this folder.

The audio/ subfolder contains alternative athan and recitation WAV files from
the repository. The original installer does not include it.

Windows
-------
1. Right-click Register.bat and choose "Run as administrator".
2. Run SalaatTime.exe.

If you move this folder to another path, run Register.bat again.

Wine (Linux/macOS)
------------------
Run the launcher; it registers the components in the current Wine prefix
($WINEPREFIX or ~/.wine) and starts the application:

    ./salaat-time-wine.sh

If wine is not in PATH, set WINE to its full path:

    WINE=/path/to/wine ./salaat-time-wine.sh

Manual Wine equivalent:

    wine regsvr32 /s MSCOMCTL.OCX
    wine regsvr32 /s MSCOMCT2.OCX
    wine regsvr32 /s tabctl32.ocx
    wine regsvr32 /s MSSTDFMT.DLL
    wine regsvr32 /s SalaatTime.dll
    wine SalaatTime.exe

The original SalaatTimeSetup.exe does the same thing, but additionally copies
these files into SysWOW64/System32 and writes uninstall/registry entries.
