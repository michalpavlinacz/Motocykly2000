# Motocykly 2000 – HD Edition

Tento soubor shrnuje architekturu, strukturu a způsoby sestavení projektu **Motocykly 2000** pro rychlou orientaci při dalším vývoji.

## Základní přehled
- **Co projekt dělá:** Retro motocyklová simulace a katalog skutečných motocyklů.
- **Původ:** Obnovená a modernizovaná verze středoškolského projektu z roku 2000 (původně v jazyce C pro MS-DOS / BGI).
- **Technologie:** C++17 a knihovna **Raylib** (Raylib 5 pro Windows desktop, Raylib 6.2 pro WebAssembly přes Emscripten).
- **Cílové platformy:**
  - **Windows 10/11 (64bit):** nativní desktopová aplikace včetně konzolové správy katalogu.
  - **Web (WebAssembly / Emscripten):** běží v prohlížeči (Canvas + WebGL + WebAudio) s předbalenými daty ze složky `data/`, v režimu jen pro čtení (`WEB EDICE`).

## Struktura repozitáře
- `src/main.cpp` – vstupní bod aplikace (`main`) a hlavní smyčka (desktop i Emscripten).
- `src/screens.hpp` / `src/screens.cpp` – stavový automat (`AppState`), centrální `AppContext` a obrazovky `DEMO`, `MENU`, `SUBMENU` a `SCREENSAVER`.
- `src/race.hpp` / `src/race.cpp` – `RaceState`, jízdní model (otáčky, převody, wheelie, přehřátí motoru, zatáčky), pseudo-3D vykreslování silnice a HUD včetně modelového a traťového Ghostu.
- `src/moto.hpp` / `src/moto.cpp` – `MotoData`, výpočet převodových konstant `konst`, `TrackInfo` / `DiscoverTracks`, `CategorySprites` a konzolová správa katalogu (`SpravaMotocykluKonzole`).
- `src/ui.hpp` / `src/ui.cpp` – barvy (`UI_*`), fonty (`Barlow-Medium.ttf` / `Barlow-Bold.ttf`), tlačítka v `1280×960`, `DrawTrackVectorPreview` a `DrawModernTachometer`.
- `src/audio.hpp` / `src/audio.cpp` – `EngineAudio` (procedurální syntéza zvuku motoru, úvodní znělky, pípání a poruchy).
- `src/assets.hpp` / `src/assets.cpp` – case-insensitive vyhledávání assetů (`ResolveAssetPath`), převod CP1250→UTF-8 (`EnsureUtf8FromCp1250`) a načítání `.pal`, `.tex`, `.bmp`.
- `data/` – původní datové soubory a assety:
  - `data/katalog/` – seznamy značek (`znacky.ini`) a modelů (`*.txt`).
  - `data/motocykly/` – technická data (`*.dat`), textové popisy (`*.inf`) a obrázky modelů (`*.bmp`).
  - `data/grafika/` – sprity motorek (`*.tex`), palety (`*.pal`, např. `barvy.pal`), loga a úvodní snímky (`1dem.bmp`–`4dem.bmp`).
  - `data/trate/` – podklady tratí (`0.bmp`, `1.bmp`, `2.bmp`, ...).
  - `data/fonts/` – UI fonty (`Barlow-Medium.ttf`, `Barlow-Bold.ttf`).
- `web/shell.html` – HTML šablona pro Emscripten build (obsahuje načítací obrazovku a zachytávání kláves).
- `build_web.bat` – skript pro lokální sestavení WebAssembly verze na Windows.
- `.github/workflows/pages.yml` – GitHub Actions workflow pro automatický build (Emscripten + Raylib 6.2) a nasazení na GitHub Pages.
- `legacy_dos/` – archiv původní MS-DOS verze.
- `docs/screenshots/` – snímky obrazovky pro dokumentaci.

## Jak je aplikace postavena

### 1. Stavový automat (`AppState` v `src/main.cpp`)
Aplikace (`AppContext`) přepíná mezi 5 hlavními stavy:
1. `DEMO` – úvodní prezentace se snímky `1dem.bmp`–`4dem.bmp` a úvodní znělkou (`EngineAudio::UpdateIntro`).
2. `MENU` – katalog značek a modelů, náhodné logo, nápověda (`F1`/`H`), přechod do spořiče po 30 s nečinnosti a (na Windows) tlačítko pro konzolovou správu katalogu.
3. `SUBMENU` – detail vybraného motocyklu (popis z `.inf`, obrázek `.bmp`, orientační max. rychlosti pro jednotlivé stupně, výběr profilu tratě).
4. `RACE` – samotná jízda po trati.
5. `SCREENSAVER` – jednoduchý vektorový spořič obrazovky s hodinami.

### 2. Zobrazení a souřadnicový systém
- Virtuální rozlišení je pevně `1280x960` (`VIRT_W` × `VIRT_H`), škálované do okna přes `Camera2D` se zachováním poměru stran (`FLAG_WINDOW_RESIZABLE`).
- UI prvky i vyhodnocování kliknutí myší pracují jednotně přímo v HD souřadnicích `1280×960` (`mouseHD`, `IsUiHovered`, `IsUiClicked`).
- Během jízdy se vozovka vykresluje pseudo-3D metodou po vodorovných pruzích (`SLICES = 46`) s perspektivním zužováním, patníky, zakřivením podle profilu tratě a paralaxou horizontu (`horizonPan`).

### 3. Datové struktury a načítání assetů (`src/engine.hpp`)
- **`ResolveAssetPath`:** hledá soubory bez ohledu na velikost písmen (case-insensitive) v kořenu i podsložkách `data/*`.
- **Texty a kódování:** `ReadLines` automaticky převádí texty z Windows-1250 do UTF-8 (`EnsureUtf8FromCp1250`), pokud nejsou validní UTF-8.
- **Grafika:** `LoadVgaPalette` načítá 16barevnou paletu (`.pal`), `LoadTexSprite` dekóduje 4bitové rastrové sprity (`.tex`) s průhledností a `LoadBmp16` načítá 16barevné BMP.
- **Kategorie motocyklů (`CategorySprites`):** podle `typ_m` načítá odlišné sady spritů (`1` = chopper, `2` = silniční, `3` = cross) včetně náklonů, stání a wheelie.
- **Fyzika a převody (`MotoData`):** ze souboru `.dat` načítá primární/sekundární převod, převodové stupně, rozměr pneumatiky/ráfku a otáčky (`c_ot`, `max_ot`). Z obvodu kola a převodů počítá převodové konstanty `konst[n]`, takže platí `rychlost = otacky * konst[stupen]`.
- **Zvuk (`EngineAudio`):** procedurální syntéza přes `AudioStream` (44100 Hz, 16bit mono) bez externích WAV/MP3 souborů – generuje zvuk motoru podle RPM a plynu, pípání v menu i efekt poruchy/přehřátí motoru.
- **Ghost rekordy:** nejlepší záznam kola každého modelu se ukládá do `ghosts.txt` na desktopu nebo do `localStorage` na webu. Při startu závodu se najde model s nejlepším časem tratě a vykreslí se jeho duch výraznějším zvýrazněním; uložené `typ_m` vybere správnou sadu spritů (chopper, silniční nebo cross/enduro).
- **Tabulka rekordů:** `GetTrackLapRecords` načítá a řadí nejlepší časy jednotlivých modelů pro vybranou trať z `records.txt` nebo `localStorage`, včetně průměrné rychlosti vypočtené z času a délky tratě a maximální rychlosti nejlepšího kola. Starší záznamy bez maximální rychlosti zůstávají platné a zobrazí se u nich „—“. Tabulka v detailu motocyklu se otevírá tlačítkem a umí posouvání pro delší seznamy.

### 4. Rozdíly mezi Windows a Web verzí (`#ifdef __EMSCRIPTEN__`)
- Na webu běží smyčka přes `emscripten_set_main_loop_arg`, velikost okna se bere z `window.innerWidth` / `window.innerHeight` a velikost audio bufferu je zvětšená (`2048` oproti `1024`).
- Pod `__EMSCRIPTEN__` je vypnuta konzolová správa motocyklů (`SpravaMotocykluKonzole`) i tlačítko pro ukončení aplikace (`X` / `ESC` v menu).

## Sestavení projektu

### Windows (nativní desktop)
Vyžaduje `w64devkit` (C++17) a statickou knihovnu `libraylib.a`:
```bash
g++ src/*.cpp -o Motocykly2000.exe -std=c++17 -O2 -static -static-libgcc -static-libstdc++ -I"C:\raylib\raylib\src" -L"C:\raylib\raylib\src" -lraylib -lopengl32 -lgdi32 -lwinmm
```
*(Pozn.: Nepoužívejte `-mwindows`, aby fungovala konzolová správa katalogu přes `std::cin` / `std::cout`.)*

### Web (WebAssembly / Emscripten)
- Na Windows lze použít skript `build_web.bat` (výstup do `dist/web/`).
- Na Linuxu nebo v CI (`.github/workflows/pages.yml`) se kompiluje pomocí `em++ src/*.cpp` s `-DPLATFORM_WEB`, `-s USE_GLFW=3`, `-s ALLOW_MEMORY_GROWTH=1`, `--preload-file data@data` a `--shell-file web/shell.html`.
- Lokální spuštění vyžaduje HTTP server (např. `python3 -m http.server 8000 -d dist/web`), nikoli `file://`.
