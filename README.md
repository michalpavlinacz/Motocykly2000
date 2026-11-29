# Motocykly 2000 – HD Edition

![Motocykly 2000 – hra](docs/screenshots/motocykly2000.png)

## O projektu

**Motocykly 2000** je motocyklová simulace a katalog skutečných motocyklů. Původní hra vznikla jako středoškolský projekt kolem roku 2000 v jazyce C pro MS-DOS, pravděpodobně s Turbo/Borland C a grafickou knihovnou BGI. Byla později upravena do verze z roku 2002.

Po 26 letech byl původní projekt obnoven v moderním C++17 a Raylibu 5. Nová verze zachovává původní vzhled, data i atmosféru a zároveň umožňuje spuštění jako samostatná aplikace pro Windows. Jízdu ovlivňují převodové poměry jednotlivých rychlostních stupňů a další technické parametry skutečných motocyklů.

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

- výběr motocyklu z původního katalogu,
- technické parametry a popisy jednotlivých motocyklů,
- simulace jízdních vlastností podle převodových poměrů a technických parametrů,
- režimy `DEMO`, `MENU`, `SUBMENU`, `RACE` a `SCREENSAVER`,
- zvuk, grafika a hudební doprovod,
- katalog a tratě načtené z původních souborů projektu,
- rozpracovaná webová verze pomocí HTML a WebAssembly.

## Podporované platformy

- **Windows 10 / 11 (64bit):** dostupná a sestavená HD verze.
- **Web prohlížeč:** plánovaná publikace přes WebAssembly a GitHub Pages. Webová verze je rozpracována a zatím není součástí hotové distribuce.

## Spuštění

Rozbalte distribuční balíček a spusťte soubor `Motocykly2000.exe`. Pokud Windows Defender zobrazí modré upozornění, klikněte na **Další informace** a poté na **Přesto spustit**.

## Sestavení

Požadavky:

- Windows 10 / 11, 64bitový systém,
- kompilátor `w64devkit` s podporou C++17,
- Raylib 5 a statická knihovna `libraylib.a`.

Otevřete terminál `w64devkit` v kořenovém adresáři projektu a sestavte Windows aplikaci příkazem:

```bash
g++ src/main.cpp -o Motocykly2000.exe -std=c++17 -O2 -static -static-libgcc -static-libstdc++ -I"C:\raylib\raylib\src" -L"C:\raylib\raylib\src" -lraylib -lopengl32 -lgdi32 -lwinmm
```

Zkompilovaný soubor `Motocykly2000.exe` lze spolu se složkou `data/` použít jako samostatný distribuční balíček pro Windows. Příkaz `-mwindows` se nepoužívá, protože aplikace obsahuje konzolovou správu motocyklů používající standardní vstup a výstup.

Podrobnější informace o kompilaci a distribuci naleznete v souboru [README_BUILD.md](README_BUILD.md), pokud je dostupný.

## Struktura repozitáře

```text
Motocykly2000/
├── src/
│   ├── main.cpp          # Herní smyčka a stavový automat
│   └── engine.hpp        # Assety, tratě, zvuk a pomocné funkce
├── data/
│   ├── katalog/          # Seznamy motocyklů
│   ├── motocykly/        # Parametry a popisy
│   ├── grafika/          # Obrázky, textury a palety
│   └── trate/            # Mapy a podklady tratí
├── legacy_dos/           # Původní zdrojové soubory z let 2000/2002
├── docs/                 # Screenshoty a připravovaná webová verze
├── dist/                 # Windows distribuční složka
├── README.md             # Dokumentace projektu
├── README_BUILD.md       # Návod na sestavení a distribuci
└── LICENSE               # Licence MIT
```

Původní data jsou zachována ve formátech `.ini`, `.txt`, `.dat`, `.inf`, `.tex`, `.pal` a `.bmp`. Moderní verze je načítá bez ohledu na velikost písmen a hledá je také v odpovídajících podsložkách.

## Historie projektu

Původní zdrojový kód byl napsán v Borland C a používal grafiku BGI a zvuk PC Speakeru. Archivní verze je uchována ve složce `legacy_dos/`. Moderní implementace používá C++17 a Raylib 5; plánovaná verze pro prohlížeč bude sestavena pomocí Emscriptenu, OpenGL ES 2 a WebAssembly.

## Licence

Projekt je distribuován pod licencí MIT. Podrobnosti najdete v souboru [LICENSE](LICENSE).
