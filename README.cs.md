# Rally Championship Xtreme: širokoúhlý fix (široký obraz 16:9, 21:9, FOV)

[English](README.md) | **Česky**

Oprava širokého obrazu pro PC hru **Rally Championship Xtreme** (2001, Warthog), vyzkoušená na **české verzi** z CD. Závod se kreslí ve skutečném poměru stran monitoru místo roztaženého obrazu 4:3 a menu zůstává ve 4:3 s černými okraji po stranách.

Je to malý ASI plugin. Hru mění jen v paměti, žádný její soubor neupravuje.

## Stažení

Poslední verze je v [Releases](../../releases/latest):

| Soubor | Návod a nastavení |
|---|---|
| `RallyXtremeWidescreenFix-CZ.zip` | česky |
| `RallyXtremeWidescreenFix-EN.zip` | anglicky |

Plugin uvnitř je v obou **stejný soubor**. Správná místa ve hře hledá podle vzorů bajtů, takže není vázaný na jeden jazyk. „CZ“ v názvu `RallyXtremeFixCZ.asi` jen říká, kde vznikl.

## Se kterou verzí hry funguje?

| Verze | Stav |
|---|---|
| České CD, původní `Rally.exe`, MD5 `8fbb0c7d3314e504330d01be31c66c66` | **Vyzkoušeno** (včetně dojetí závodu do cíle; hráno s úpravou jednoho bajtu, která přeskočí intro; všechny vzory sedí i na neupravený soubor) |
| Polský disk, `Rally.exe` MD5 `7239ffd31ee6edcc9770afc5dfe0b2b6` | **Funguje** menu, kariéra, závod i pauza. Sedí všech 12 vzorů. Dojetí do cíle zatím nevyzkoušeno. |
| Anglický disk, `Rally.exe` MD5 `f3f236c8a20a5943cbf4ee62d527468f` | **Funguje** menu, kariéra, závod i pauza. Sedí 11 z 12 vzorů, chybí druhá kamera. Vadí to jen u `FOVFactor`. Dojetí do cíle zatím nevyzkoušeno. |
| Jiné verze | **Zatím nevyzkoušeno**, fungovat by měl, pokud je kód hry podobný |

Máte jinou verzi? [Napište prosím do Issues](../../issues), jestli fix funguje. Přiložte `RallyXtremeFixCZ.log` ze složky hry a MD5 svého `Rally.exe` (`certutil -hashfile Rally.exe MD5`). Pokud je v cestě ke hře vaše uživatelské jméno, z logu ho smažte. Soubory hry prosím nenahrávejte.

### Vyzkoušené sestavy

- **Vyzkoušeno:** 2560x1440 (1440p, 16:9) a 1600x1200 (4:3) s českou verzí, 1920x1080 (1080p, Full HD, 16:9) s anglickou a polskou verzí, vše ve Wine na macOS.
- **Zatím nevyzkoušeno:** Windows 10 a Windows 11, 3840x2160 (4K), 16:10 a ultraširoké 21:9, třeba 2560x1080 nebo 3440x1440. Poměr stran se počítá z rozlišení, takže žádný pevný seznam podporovaných není. Budeme rádi za zkušenosti.

## Co opravuje

- **Pohled v závodě:** správný poměr stran, po stranách je vidět víc a auta nejsou roztažená.
- **Menu:** 4:3 uprostřed s černými okraji. Jde vypnout.
- **Auto v menu:** správné proporce.
- **Kariéra:** při nákupu auta ve vysokém rozlišení už popisky nenajíždějí na částky.
- **Pauza:** okno pauzy je uprostřed.
- **Obrazovka před závodem:** zmizela tenká bílá čára vedle panelu.
- **FOV:** volitelný násobek zorného úhlu (`FOVFactor`), zatím nefunguje, viz [Známá omezení](#známá-omezení).

## Instalace

1. Rozbalte `RallyXtremeFixCZ.asi` a `RallyXtremeFixCZ.ini` do složky hry vedle `Rally.exe`.
2. Stáhněte **32bitový** [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases) (`Ultimate-ASI-Loader.zip`, ne `_x64`) a jeho `dinput8.dll` dejte do stejné složky. Vyzkoušeno s verzí 10.1.4.
3. Spusťte hru a v nastavení obrazu vyberte širokoúhlé rozlišení svého monitoru (položka „Screen Res“).

**Wine na Linuxu nebo macOS:** navíc nastavte pro knihovnu `dinput8` hodnotu `native,builtin`, buď ve `winecfg`, nebo pomocí `WINEDLLOVERRIDES="dinput8=n,b"`.

**Hra rozlišení nenabízí?** Je uložené v `Data\xtreme.cfg` jako dvě 32bitová čísla (little-endian): šířka na pozici 8, výška na pozici 12. Pro 1920x1080 je to `80 07 00 00` a `38 04 00 00`. Soubor si zazálohujte a čísla přepište v hex editoru. Monitor musí rozlišení podporovat.

**Odinstalace:** smažte `RallyXtremeFixCZ.asi`, `.ini` a `.log`, a pokud `dinput8.dll` nepoužívá jiný mod, tak i ten.

## Nastavení (`RallyXtremeFixCZ.ini`)

| Položka | Výchozí | Význam |
|---|---|---|
| `Enabled` | `true` | `false` fix vypne |
| `FOVFactor` | `1.0` | `1.0` nechá původní zorný úhel hry, `1.1` ho má rozšířit o 10 %. **Ve verzi 1.2 nechte `1.0`**, jiné hodnoty hru shodí. |
| `MenuPillarbox` | `true` | `true` = menu 4:3 s černými okraji, `false` = roztažené menu |

## Známá omezení

- **`FOVFactor` jiný než `1.0` hru shodí** při načítání závodu (zjištěno s `1.3` v anglické a polské verzi). Je to chyba pluginu, která se týká všech verzí hry.
- Ukazatele v závodě (HUD) jsou na širokém obraze pořád roztažené.
- Okno pauzy má pevnou velikost v pixelech, takže je ve vysokém rozlišení malé.
- Intro video fix neřeší.
- Hra po síti není vyzkoušená.

## Když to nefunguje

Podívejte se do `RallyXtremeFixCZ.log` ve složce hry.

- **Log chybí:** plugin se nenačetl. Zkontrolujte, že `dinput8.dll` je 32bitový a že je ve Wine nastavený override.
- **`pattern not found`:** vaše verze hry se liší. Napište to prosím do Issues.

## Překlad ze zdrojového kódu

Zdroj je jeden soubor v C, [`src/RallyXtremeFixCZ.c`](src/RallyXtremeFixCZ.c), a potřebuje jen `kernel32`. Vydané verze se překládají pomocí [llvm-mingw 20261215](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215) (UCRT):

```sh
LLVM_MINGW=/cesta/k/llvm-mingw ./build.sh   # přeloží build/RallyXtremeFixCZ.asi a porovná kontrolní součet
./package.sh                                # vytvoří oba ZIP soubory v dist/
```

S tímto překladačem vytvoří `build.sh` přesně stejný soubor, jaký je ve vydání.

SHA-256 verze 1.2:

```
100af506337c7778f9ecdba85e297b3da1133e7de924d1e444882cb6e111f665  RallyXtremeFixCZ.asi
```

Kontrolní součty ZIP souborů jsou u každého vydání v `SHA256SUMS.txt`.

## Autoři a licence

Vychází z [RallyChampionshipXtremeFOVFix](https://github.com/alphayellow1/AlphaYellowWidescreenFixes/tree/main/source/fixes/RallyChampionshipXtremeFOVFix), jehož autorem je **AlphaYellow** (MIT). Tohle je přepis do C. Původní fix čte zorný úhel kamery z pevné pozice, která je v české verzi jinde, a závod se v ní nespustil. Tento si pozici bere z kódu hry a přidává opravy menu, kariéry a pauzy.

[Licence MIT](LICENSE). Neoficiální fanouškovský projekt bez vazby na tvůrce a vydavatele hry. Neobsahuje žádné soubory hry, potřebujete vlastní kopii.
