# Motocykly 2000 – HD Edition

![Motocykly 2000 – hra](docs/screenshots/motocykly2000.png)

## O projektu

**Motocykly 2000** je motocyklová simulace a katalog skutečných motocyklů, kterou Michal Pavelína vytvořil jako studentský projekt kolem roku 2000 v Borland C.

Po 26 letech byl původní projekt obnoven v moderním C++17 a Raylibu. Nová verze zachovává vzhled a atmosféru původní hry, rozšiřuje ji o moderní vykreslování a umožňuje její spuštění jako samostatné aplikace pro Windows.

Jízdu ovlivňují převodové poměry jednotlivých rychlostních stupňů a další technické parametry skutečných motocyklů.

## Screenshoty

![Jízda ve hře](docs/screenshots/motocykly2000.png)

![Nabídka hry](docs/screenshots/menu.png)

## Ovládání

- **Levé tlačítko myši (LMB):** plyn
- **Pravé tlačítko myši (RMB):** brzda
- **W / Šipka nahoru:** zařazení vyššího rychlostního stupně
  - alternativně: podržet LMB a klepnout RMB
- **S / Šipka dolů:** řazení dolů / podřazování
  - alternativně: podržet RMB a klepnout LMB
- **Myš vlevo / vpravo:** naklánění motocyklu
- **MEZERNÍK:** jízda po zadním kole
  - další způsob: v neutrálu zvýšit otáčky nad 65 % a zařadit první rychlostní stupeň
- **F1 / H:** podrobná nápověda v menu
- **M:** vypnutí nebo zapnutí zvuku
- **ESC:** návrat zpět nebo ukončení hry

## Funkce

- výběr motocyklu z katalogu,
- technické parametry a popisy jednotlivých motocyklů,
- simulace jízdních vlastností podle převodových poměrů a technických parametrů,
- režimy `DEMO`, `MENU`, `SUBMENU`, `RACE` a `SCREENSAVER`,
- zvuk, grafika a hudební doprovod,
- webová verze pomocí HTML a WebAssembly.

## Spuštění

Rozbalte distribuční balíček a spusťte soubor `Motocykly2000.exe`. Pokud Windows Defender zobrazí modré upozornění, klikněte na **Další informace** a poté na **Přesto spustit**.

## Sestavení

Požadavky:

- Windows 10 / 11, 64bitový systém,
- kompilátor `w64devkit` s podporou C++17,
- Raylib 5.x a statická knihovna `libraylib.a`.

Otevřete terminál `w64devkit` v kořenovém adresáři projektu a sestavte Windows aplikaci příkazem:

```bash
g++ src/main.cpp -o Motocykly2000.exe -std=c++17 -O2 -static -static-libgcc -static-libstdc++ -I"C:\raylib\raylib\src" -L"C:\raylib\raylib\src" -lraylib -lopengl32 -lgdi32 -lwinmm
```

Zkompilovaný soubor `Motocykly2000.exe` lze spolu se složkou `data/` použít jako samostatný distribuční balíček pro Windows.

## Struktura repozitáře

```text
Motocykly2000/
├── src/             # Zdrojový kód C++17 a Raylib
├── data/            # Katalog, modely, grafika a tratě
├── legacy_dos/      # Archivní zdrojové soubory z roku 2000/2002
├── docs/            # Webová verze a dokumentace
└── README.md        # Dokumentace projektu
```

## Historie projektu

Původní zdrojový kód byl napsán v Borland C. Archivní verze je uchována ve složce `legacy_dos/`. Moderní implementace používá C++17 a Raylib a je připravena pro Windows i webové prostředí pomocí WebAssembly.

## Licence

Projekt je distribuován pod licencí MIT. Podrobnosti najdete v souboru [LICENSE](LICENSE).
