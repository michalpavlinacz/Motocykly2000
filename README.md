# Motocykly 2000 – Návod na kompilaci (Build) a přípravu distribuce

Tento dokument popisuje kompletní postup pro sestavení samostatně spustitelného souboru (`Motocykly2000.exe`) a čistého distribučního balíčku (`Motocykly2000_HD.zip`) pro operační systém Windows.

---

## 1. Požadavky na vývojové prostředí

- **Operační systém:** Windows 10 / 11 (64-bit)
- **Kompilátor:** `w64devkit` (GCC / MinGW-w64 s podporou C++17)
- **Knihovna:** Raylib 5.x (zdrojové kódy a statická knihovna `libraylib.a` umístěná v `C:\raylib\raylib\src`)

### Aktuální struktura repozitáře v `C:\Motocykly2000`

```text
Motocykly2000/
├── src/
│   ├── main.cpp          # Hlavní herní smyčka, stavový automat (DEMO, MENU, SUBMENU, RACE, SCREENSAVER) a UI
│   └── engine.hpp        # Načítání originálních assetů, vyhledávání v podsložkách (ResolveAssetPath), tratě a zvuk
├── data/
│   ├── katalog/          # znacky.ini a seznamy modelů (*.txt)
│   ├── motocykly/        # Technické parametry (*.dat) a popisy (*.inf)
│   ├── grafika/          # Obrázky, textury a palety (*.bmp, *.tex, *.pal)
│   └── trate/            # Mapové podklady tratí (0.bmp, 1.bmp, 2.bmp...)
├── legacy_dos/           # Archivní zdrojový kód z roku 2000/2002 (MOTO.c, BGI fonty)
├── dist/                 # Čistá distribuční složka pro Windows (.exe + data/)
└── docs/                 # Webová verze pro GitHub Pages (index.html, .wasm, .data)
2. Statická kompilace spustitelného souboru (.exe)
Aby hra fungovala na cizích počítačích bez nutnosti instalovat w64devkit nebo přikládat externí knihovny (libstdc++-6.dll, libgcc_s_seh-1.dll, raylib.dll), musí být přeložena se statickým linkováním.

Otevři terminál w64devkit v adresáři C:\Motocykly2000 a spusť:

Bash
g++ src/main.cpp -o Motocykly2000.exe -std=c++17 -O2 -static -static-libgcc -static-libstdc++ -I"C:\raylib\raylib\src" -L"C:\raylib\raylib\src" -lraylib -lopengl32 -lgdi32 -lwinmm
Poznámka ke konzolovému oknu: Nepřidávej přepínač -mwindows. Funkce SpravaMotocykluKonzole() v menu využívá standardní konzolový vstup a výstup (std::cin / std::cout) pro přidávání nových motocyklů.

Ověření nezávislosti na externích .dll
Pomocí objdump zkontroluj, že binárka vyžaduje pouze standardní systémové knihovny Windows:

Bash
objdump -p Motocykly2000.exe | grep "DLL Name:"
Očekávaný výstup obsahuje pouze knihovny systému Windows (GDI32.dll, KERNEL32.dll, msvcrt.dll, SHELL32.dll, USER32.dll, WINMM.dll).

3. Příprava čisté distribuční složky a ZIP archivu
Protože jsou herní assety již roztříděné ve složce data/*, příprava distribuce spočívá pouze v přeložení binárky, zkopírování složky data/, vygenerování návodu CTI_ME.txt a zabalení do ZIP archivu.

Cílová struktura balíčku
Plaintext
Motocykly2000_HD/
├── Motocykly2000.exe
├── CTI_ME.txt
└── data/
    ├── katalog/          # znacky.ini, *.txt se seznamy modelů
    ├── motocykly/        # *.dat, *.inf s parametry a popisy
    ├── grafika/          # *.tex, *.pal, *.bmp kromě tratí
    └── trate/            # 0.bmp, 1.bmp, 2.bmp...
Automatizovaný příkaz pro sestavení distribuce a ZIPu
V terminálu w64devkit (C:/Motocykly2000 $) spusť následující blok:

Bash
rm -rf dist && mkdir -p dist && \
g++ src/main.cpp -o dist/Motocykly2000.exe -std=c++17 -O2 -static -static-libgcc -static-libstdc++ -I"C:\raylib\raylib\src" -L"C:\raylib\raylib\src" -lraylib -lopengl32 -lgdi32 -lwinmm && \
cp -f dist/Motocykly2000.exe Motocykly2000.exe && \
cp -r data dist/data && \
cat << 'EOF' > dist/CTI_ME.txt
MOTOCYKLY 2000 - HD Edition
===========================

Spusteni:
Spustte soubor Motocykly2000.exe.
(Pokud Windows Defender zobrazi modre upozorneni, kliknete na "Dalsi informace" -> "Presto spustit".)

Ovladani:
- Leve tlacitko mysi (LMB): Plyn
- Prave tlacitko mysi (RMB): Brzda
- W / Sipka nahoru (nebo drzet LMB + kliknout RMB): Razeni nahoru
- S / Sipka dolu (nebo drzet RMB + kliknout LMB): Podrazovani
- Pohyb mysi vlevo / vpravo: Naklapeni motocyklu
- MEZERNIK (SPACE): Jizda po zadnim kole (nebo na neutral vytocit nad 65 % a zaradit 1)
- F1 / H: Podrobna napoveda v menu
- M: Ztlumit / zapnout zvuk
- ESC: Zpet / Konec