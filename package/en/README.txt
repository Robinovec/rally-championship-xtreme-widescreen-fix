Rally Championship Xtreme widescreen fix 1.2
============================================
https://github.com/Robinovec/rally-championship-xtreme-widescreen-fix

Races in the real aspect ratio of your screen, menu in 4:3 with black bars.
No game file is modified.

TESTED WITH: Czech CD version, original Rally.exe with
MD5 8fbb0c7d3314e504330d01be31c66c66, at 2560x1440 in Wine on macOS.

NOT TESTED YET: the English version, other language versions, Windows.
Please tell us on the page above (Issues) whether it works for you.

INSTALLATION
1. Copy RallyXtremeFixCZ.asi and RallyXtremeFixCZ.ini into the game folder,
   next to Rally.exe. (The plugin is the same for all languages.)
2. Download the 32-bit Ultimate ASI Loader (Ultimate-ASI-Loader.zip, not x64):
   https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases
   Copy its dinput8.dll into the same folder.
3. Start the game and choose your widescreen resolution as "Screen Res"
   in its display settings.

Wine (Linux, macOS): also set the DLL override dinput8 = native,builtin.

SETTINGS are in RallyXtremeFixCZ.ini and are explained there.
FOVFactor values other than 1.0 have not been tested in a race.

IT DOES NOT WORK?
See RallyXtremeFixCZ.log in the game folder. If it is missing, the plugin
was not loaded: check dinput8.dll. "pattern not found" means that your
version of the game differs.

UNINSTALL: delete RallyXtremeFixCZ.asi, .ini, .log, and dinput8.dll
if no other mod uses it.

Based on RallyChampionshipXtremeFOVFix by AlphaYellow (MIT):
https://github.com/alphayellow1/AlphaYellowWidescreenFixes
License: MIT, see LICENSE.txt. Unofficial fan project, no game files included.
