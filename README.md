# Rally Championship Xtreme widescreen fix (16:9, 21:9, FOV)

**English** | [Česky](README.cs.md)

Widescreen and FOV fix for the PC game **Rally Championship Xtreme** (2001, Warthog). Races are drawn in the real aspect ratio of your screen instead of a stretched 4:3 picture, and the menu stays in 4:3 with black bars at the sides.

It is a small ASI plugin. It changes the game only in memory and does not modify any game file.

## Download

Get the latest version from [Releases](../../releases/latest):

| File | Instructions and settings in |
|---|---|
| `RallyXtremeWidescreenFix-EN.zip` | English |
| `RallyXtremeWidescreenFix-CZ.zip` | Czech |

The plugin inside is **the same file** in both. It finds the right places in the game by byte patterns, so it is not tied to one language.

## Which game version does it work with?

| Version | Status |
|---|---|
| Czech CD, original `Rally.exe`, MD5 `8fbb0c7d3314e504330d01be31c66c66` | **Tested** with plugin version 1.2 (races driven to the finish; played with a one-byte change that skips the intro; all patterns also match the unmodified file). Version 1.3 was played too. Version 1.4 starts and skips the intro, a full race with it is not confirmed yet. |
| Polish disc, `Rally.exe` MD5 `7239ffd31ee6edcc9770afc5dfe0b2b6` | **Works** in the menu, career, race and pause. All 13 patterns match. Not driven to the finish yet. |
| English disc, `Rally.exe` MD5 `f3f236c8a20a5943cbf4ee62d527468f` | **Works** in the menu, career, race and pause. 12 of 13 patterns match, the second camera is missing. That only matters for `FOVFactor`. Not driven to the finish yet. |
| Other versions | **Not tested yet**, it should work if the game code is similar |

In an unsupported version, the plugin shows a short message once and turns itself off, or works only partly. The game then starts normally.

If you have a different version, please [open an issue](../../issues) and say whether it works. Attach `RallyXtremeWidescreenFix.log` from the game folder and the MD5 of your `Rally.exe` (`certutil -hashfile Rally.exe MD5`). Remove your user name from the log if the game path contains it. Please do not upload game files.

### Tested setups

- **Tested:** 2560x1440 (1440p, 16:9) and 1600x1200 (4:3) with the Czech version, 1920x1080 (1080p, 16:9) with all three versions, 1280x720 (720p, 16:9) with the English version, all in Wine on macOS.
- **Not tested yet:** Windows 10 and Windows 11, 3840x2160 (4K), 16:10, and ultrawide 21:9 such as 2560x1080 or 3440x1440. The aspect ratio is calculated from the resolution, so there is no fixed list of supported ones. Reports are welcome.

## What it fixes

- **Race view:** correct aspect ratio, you see more at the sides and the cars are not stretched.
- **Menu:** centred 4:3 with black bars. Can be turned off.
- **Car in the menu:** correct proportions.
- **Career:** labels no longer slide over the amounts when you buy a car at high resolution.
- **Pause:** the pause box is centred.
- **Screen before a race:** a thin white line next to a panel is gone.
- **Intro video:** skipped by default, because it switches the screen to 640x480 and can minimise the game window. The game goes straight to the menu.
- **FOV:** optional field of view multiplier (`FOVFactor`).

## Installation

**Updating from version 1.2 or older?** The plugin has a new name. Delete the old `RallyXtremeFixCZ.asi`, `RallyXtremeFixCZ.ini` and `RallyXtremeFixCZ.log` from the game folder first. If the old plugin is still there, the new one does nothing.

1. Unpack `RallyXtremeWidescreenFix.asi` and `RallyXtremeWidescreenFix.ini` into the game folder, next to `Rally.exe`.
2. Download the **32-bit** [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases) (`Ultimate-ASI-Loader.zip`, not the `_x64` one) and put its `dinput8.dll` into the same folder. Tested with version 10.1.4.
3. Start the game and choose your widescreen resolution as "Screen Res" in its display settings.

**Wine on Linux or macOS:** also set the DLL override `dinput8` to `native,builtin`, either in `winecfg` or with `WINEDLLOVERRIDES="dinput8=n,b"`.

**The resolution is not offered?** It is stored in `Data\xtreme.cfg` as two 32-bit little-endian numbers: width at offset 8, height at offset 12. For 1920x1080, those are `80 07 00 00` and `38 04 00 00`. Back up the file, then change them in a hex editor. Your display must support the resolution.

**To uninstall,** delete `RallyXtremeWidescreenFix.asi`, `.ini` and `.log`, and `dinput8.dll` if no other mod uses it.

## Settings (`RallyXtremeWidescreenFix.ini`)

| Setting | Default | Meaning |
|---|---|---|
| `Enabled` | `true` | `false` turns the fix off |
| `FOVFactor` | `1.0` | `1.0` keeps the game's own field of view, `1.1` makes it 10% wider. In the English version it changes only one of the two cameras. |
| `MenuPillarbox` | `true` | `true` = 4:3 menu with black bars, `false` = stretched menu |
| `SkipIntro` | `true` | `true` = skip the intro video, `false` = play it. An `.ini` from an older version does not have this line, the video is then skipped. |

## Known limits

- In the English version, `FOVFactor` changes only one of the two cameras, because the code of the second one was not found.
- **Wine, English and Polish versions:** the driver figures can be drawn wrong (dark spiky triangles sticking out of the car) and the race may stutter. These versions use software vertex processing, which Wine does not support. It also happens without this fix. The Czech version is not affected.
- The in-race HUD is still stretched on a widescreen display.
- The pause box keeps its size in pixels, so it looks small at high resolutions.
- With `SkipIntro=false`, the intro video plays as in the original game, including the switch to 640x480.
- Network play has not been tested.

## Troubleshooting

Look at `RallyXtremeWidescreenFix.log` in the game folder.

- **No log:** the plugin was not loaded. Check that `dinput8.dll` is the 32-bit one and, in Wine, that the override is set.
- **`pattern not found`, or a message about an unsupported version:** your version of the game differs. Please open an issue. The message is shown only once, the log is written every time.

## Building from source

The source is one C file, [`src/RallyXtremeWidescreenFix.c`](src/RallyXtremeWidescreenFix.c), which needs only `kernel32`. Released builds use [llvm-mingw 20261215](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215) (UCRT):

```sh
LLVM_MINGW=/path/to/llvm-mingw ./build.sh   # builds build/RallyXtremeWidescreenFix.asi and compares checksums
./package.sh                                # creates both ZIP files in dist/
```

With that compiler, `build.sh` produces exactly the released file.

SHA-256 of version 1.4:

```
d37396521d08f9dec71ce970ac5681f42667d774472bcd54c76384043ef1a46c  RallyXtremeWidescreenFix.asi
```

Checksums of the ZIP files are in `SHA256SUMS.txt` in each release.

## Credits and license

Based on [RallyChampionshipXtremeFOVFix](https://github.com/alphayellow1/AlphaYellowWidescreenFixes/tree/main/source/fixes/RallyChampionshipXtremeFOVFix) by **AlphaYellow** (MIT). This is a rewrite in C. The original reads the camera FOV from a fixed offset that differs in the Czech version, where races did not start. This one takes the offset from the game code, and adds the menu, career and pause fixes.

[MIT License](LICENSE). This is an unofficial fan project, not connected with the makers or publishers of the game. It contains no game files, so you need your own copy.
