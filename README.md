# Motocykly 2000 – HD Edition

![Motocykly 2000 – hra](docs/screenshots/motocykly2000.png)

## O projektu

**Motocykly 2000** je motocyklová simulace a katalog skutečných motocyklů, kterou Michal P. Pavelín vytvořil jako studentský projekt kolem roku 2000 v Borland C.

Po 26 letech byl původní projekt obnoven v moderním C++17 a Raylibu. Nová verze zachovává vzhled a zázemí staré hry, rozšiřuje ji o moderní vykreslování a umožňuje ji spustit jako samostatnou aplikaci pro Windows.

## Screenshot

![Motocykly 2000 – HD Edition](docs/screenshots/motocykly2000.png)

## Ovládání

- **LMB / Levé tlačítko myši:** Plynu
- **RMB / Pravé tlačítko myši:** Brzda
- **W / Šipka nahoru:** Zařazení vyššího rychlostního stupně
- **S / Šipka dolů:** Zařazení nižšího rychlostního stupně
- **Myš vlevo/vpravo:** Naklánění motocyklu
- **MEZERNÍK:** Jízda po zadním kole
- **F1 / H:** Detailní nápověda
- **M:** Zapnutí/vypnutí zvuku
- **ESC:** Zpět nebo konec

## Funkce

- výběr motocyklu z katalogu,
- technické parametry a popisy jednotlivých motocyklů,
- simulace jízdních vlastností podle převodových poměrů a technických parametrů,
- režimy `DEMO`, `MENU`, `SUBMENU`, `RACE` a `SCREENSAVER`,
- hry na živou s zvukem, grafikou a hudebním doprovodem,
- HTML/WebAssembly verze pro GitHub Pages.

## Požadavky

- Windows 10 / 11, 64-bit
- w64devkit s podporou C++17
- Raylib 5.x

## Kompilace

Otevřete terminál `w64devkit` v kořenovém adresáři projektu a sestavte Windows aplikaci příkazem:

```bash
g++ src/main.cpp -o Motocykly2000.exe -std=c++17 -O2 -static -static-libgcc -static-libstdc++ -I"C:\raylib\raylib\src" -L"C:\raylib\raylib\src" -lraylib -lopengl32 -lgdi32 -lwinmm
```

Kompilace vytváří samostatně spustitelný soubor `Motocykly2000.exe`. Statické knihovny jsou zkompilovány přímo do aplikace, některé systémové DLL Windows stále zůstávají součástí operačního systému.

## Struktura repozitáře

```text
Motocykly2000/
├── src/             # Moderní zdrojový kód C++17 a Raylib
├── data/            # Katalog, modely, grafika a tratě
├── legacy_dos/      # Archivní zdrojové soubory z roku 2000/2002
├── docs/            # Webová verze a zdroje dokumentace
└── README.md        # Dokumentace projektu
```

## Historie projektu

Původní zdrojový kód byl napsán v Borland C a archivní verze jsou uchované ve složce `legacy_dos/`. Moderní implementace používá C++17, Raylib a je připravena pro Windows i webové prostředí pomocí WebAssembly.

## Licence

Projekt je distribuován pod licencí MIT. Podrobnosti najdete v souboru [LICENSE](LICENSE).
