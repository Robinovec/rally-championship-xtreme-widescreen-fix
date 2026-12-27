Rally Championship Xtreme widescreen fix 1.4
============================================
https://github.com/Robinovec/rally-championship-xtreme-widescreen-fix

Races in the real aspect ratio of your screen, menu in 4:3 with black bars.
No game file is modified.

TESTED WITH the Czech, English and Polish versions in Wine on macOS.
Details are in the README on the page above.

NOT TESTED YET: other language versions, Windows. In an unsupported version
a short message appears once and the game starts normally.
Please tell us on the page above (Issues) whether it works for you.

UPDATING FROM 1.2 OR OLDER: the plugin has a new name. First delete the old
RallyXtremeFixCZ.asi, RallyXtremeFixCZ.ini and RallyXtremeFixCZ.log.

INSTALLATION
1. Copy RallyXtremeWidescreenFix.asi and RallyXtremeWidescreenFix.ini into the game folder,
   next to Rally.exe. (The plugin is the same for all languages.)
2. Download the 32-bit Ultimate ASI Loader (Ultimate-ASI-Loader.zip, not x64):
   https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases
   Copy its dinput8.dll into the same folder.
3. Start the game and choose your widescreen resolution as "Screen Res"
   in its display settings.

Wine (Linux, macOS): also set the DLL override dinput8 = native,builtin.

SETTINGS are in RallyXtremeWidescreenFix.ini and are explained there.
In the English version, FOVFactor changes only one of the two cameras.
The intro video is skipped. To play it, set SkipIntro=false.

WINE, ENGLISH AND POLISH VERSIONS: the driver figures can be drawn wrong
(spiky triangles) and the race may stutter. It also happens without this fix.

IT DOES NOT WORK?
See RallyXtremeWidescreenFix.log in the game folder. If it is missing, the plugin
was not loaded: check dinput8.dll. "pattern not found" means that your
version of the game differs.

UNINSTALL: delete RallyXtremeWidescreenFix.asi, .ini, .log, and dinput8.dll
if no other mod uses it.

Based on RallyChampionshipXtremeFOVFix by AlphaYellow (MIT):
https://github.com/alphayellow1/AlphaYellowWidescreenFixes
License: MIT, see LICENSE.txt. Unofficial fan project, no game files included.
