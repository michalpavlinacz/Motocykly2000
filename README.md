# Motocykly 2000 – HD Edition

> [!TIP]
> **Hru je možné spustit přímo v prohlížeči (bez instalace):**  
> **[https://michalpavlinacz.github.io/Motocykly2000/](https://michalpavlinacz.github.io/Motocykly2000/)**

![Jízda ve hře](docs/screenshots/motocykly2000.png)

**Motocykly 2000** je motocyklová simulace a katalog skutečných motocyklů. Původní hra vznikla jako středoškolský projekt kolem roku 2000 v jazyce C pro MS-DOS. Po 26 letech byla obnovena v C++17 a Raylibu 5.

Moderní verze zachovává původní katalogová data a grafické assety a převádí je do samostatně spustitelné aplikace pro Windows. Simulace používá technické údaje každého motocyklu, například převodové poměry, otáčky motoru a rozměry pneumatik.

## Screenshoty

![Nabídka hry](docs/screenshots/menu.png)

## Jak hra funguje

1. V katalogu vyberte značku a model motocyklu.
2. V detailu modelu si prohlédněte popis, technické údaje a orientační maximální rychlosti na jednotlivé rychlostní stupně.
3. Vyberte profil tratě a spusťte jízdu.
4. Zrychlujte, řaďte a ovládejte náklon myší. Průběh jízdy zobrazuje rychlost, otáčky, zařazený stupeň, čas, vzdálenost a postup okruhem.

Hra začíná úvodní prezentací, pokračuje katalogem a detailem motocyklu a po nečinnosti v menu přejde do spořiče obrazovky. Z menu lze také otevřít správu katalogu motocyklů.

## Ovládání

- **Levé tlačítko myši (LMB) / Šipka nahoru:** plyn
- **Pravé tlačítko myši (RMB) / Šipka dolů:** brzda
- **W:** zařazení vyššího rychlostního stupně (alternativně podržte LMB a klepněte RMB)
- **S:** podřazení (alternativně podržte RMB a klepněte LMB)
- **A:** přepnutí automatického / manuálního řazení (výchozí je automat)
- **Myš vlevo / vpravo nebo Šipky vlevo / vpravo:** řízení a naklánění v zatáčkách (automaticky se přepíná podle posledního vstupu)
- **MEZERNÍK:** pokus o jízdu po zadním kole (wheelie) na 1. nebo 2. stupni při plynu; v blízkosti železničního přejezdu slouží jako **skok přes koleje a jedoucí vlak**
- **J:** skok kdykoli na trati (při rychlosti ≥ 30 km/h)
- **P:** pauza během jízdy
- **R:** restart jízdy (po zničení motoru, v pauze nebo po dokončení Časovky)
- **F1 / H:** podrobná nápověda v menu
- **M:** vypnutí nebo zapnutí zvuku
- **ESC:** návrat z jízdy či detailu; v hlavním menu ukončení hry

## Otáčky motoru

Otáčky se při přidání plynu postupně zvyšují. Rychlost jejich nárůstu závisí na zařazeném stupni a aktuální zóně otáček: nejrychleji motor nabíhá od volnoběhu do nižších otáček, nad polovinou červené zóny se přírůstek postupně snižuje. Po uvolnění plynu otáčky klesají.

Na neutrálu se motor drží na volnoběhu odvozeném od hodnoty `c_ot`. Plyn v neutrálu zvyšuje otáčky bez pohybu vpřed. Brzdou lze neutrální rychlost postupně snižovat.

Po zařazení rychlostního stupně se otáčky svážou s rychlostí pomocí převodové konstanty daného stupně:

```text
rychlost = otáčky × převodová konstanta
```

Při řazení hra přepočítá otáčky na základě aktuální rychlosti. Výjimkou je přechod z neutrálu do prvního stupně při wheelie. Otáčky jsou omezeny hodnotou `c_ot` a červená zóna tachometru je založená na kombinaci `c_ot` a `max_ot`.

Přidávání rychlosti a otáček je zjednodušené — simulace nenese hmotnost, aerodynamický odpor ani reálnou dynamiku motorového momentu.

## Jízda po zadním kole

Wheelie lze zahájit dvěma způsoby:

- **Z neutrálu:** držte plyn, vytočte motor nad 65 % hodnoty `c_ot` a zařaďte první stupeň. Hra poté nastaví otáčky přibližně na 80 % `c_ot` a aktivuje wheelie.
- **Za jízdy:** na prvním nebo druhém stupni držte plyn a stiskněte mezerník, pokud otáčky přesahují 30 % hodnoty `c_ot`.

Wheelie skončí při uvolnění plynu, při sešlápnutí brzdy bez plynu, poklesu otáček pod 25 % `c_ot`, zařazení neutrálu nebo rychlosti blízké nule. Při wheelie je reakce řízení utlumená.

## Jízdní model a tratě

Jde o zjednodušený herní model, nikoli o plnohodnotnou fyzikální simulaci. Pro každý stupeň se vypočítá převodní konstanta z primárního a sekundárního převodu, převodu daného stupně, obvodu kola a rozměru pneumatiky. Detail motocyklu zobrazuje orientační maximální rychlost v každém stupni při použití hodnoty `c_ot`.

Trať je složena z úseků s délkou, proměnlivým zakřivením (zatáčka se může plynule utahovat nebo otevírat) a výškovým sklonem. Vozovka i paralaxní horizont se vykreslují s výhledem dopředu (až 320 m), takže nadcházející zatáčky i převýšení jsou vidět v předstihu:

- **Sklon tratě (do kopce / z kopce):** při jízdě do kopce motor ztrácí tah a je potřeba včas podřadit; při sjezdu z kopce gravitace pomáhá zrychlovat. Aktuální sklon zobrazuje panel vlevo nahoře.
- **Limity zatáček a přilnavost:** každá zatáčka má podle svého poloměru a kategorie motocyklu doporučenou maximální rychlost. Od 90 % limitu se objevuje jemné chvění na hraně přilnavosti; při překročení limitu postupně roste nedotáčivost (snižuje se účinek řízení a motorka klouže k vnější krajnici), dokud jezdec neubere plyn nebo nepřibrzdí.
- **Upozornění před zatáčkou:** horní banner sleduje trať až 220 m dopředu a zobrazuje směr, vzdálenost do zatáčky a doporučenou maximální rychlost (azurová = v limitu, oranžová = na hraně, červená = nutno brzdit).
- **Rozdíly podle kategorie motocyklu (`typ_m`):**
  - **Silniční (`2`):** nejvyšší povolená rychlost v zatáčkách na asfaltu, ale výrazné zpomalení při vyjetí na trávu.
  - **Chopper (`1`):** nižší limit rychlosti v ostrých zatáčkách kvůli menšímu náklonu, střední ztráta mimo vozovku.
  - **Cross (`3`):** o něco nižší limit na asfaltu, ale minimální zpomalení a vibrace při vyjetí mimo vozovku (lze projíždět i přes krajnici).

Ukazatel vzdálenosti, číslo kola, jeho postup i výpočet průměrné rychlosti vycházejí z délky zvoleného profilu.

- **Režimy jízdy:** v detailu motocyklu (`SUBMENU`) lze přepínat mezi **Volnou jízdou** a **Časovkou na 3 kola** s výsledkovou obrazovkou (celkový čas, nejlepší kolo, max. a průměrná rychlost).
- **Trvalé rekordy a Ghost:** hra ukládá nejlepší časy podle dvojice `trať|model` (na desktopu do `records.txt`, na webu do `localStorage`). V `SUBMENU` je vidět rekord tratě, držitel, průměrná rychlost i ztráta vybraného modelu. Tlačítkem **VŠECHNY REKORDY KOL** lze otevřít seřazenou tabulku nejlepších kol jednotlivých modelů pro vybranou trať včetně průměrné a maximální rychlosti. Průměrná rychlost se počítá z délky tratě a času kola; maximální rychlost se měří během nejlepšího kola. U dřívějších rekordů bez uložené maximální rychlosti se zobrazí „—“ až do zajetí nového nejlepšího kola. Při jízdě se zobrazuje poloprůhledný **Ghost** nejlepšího kola právě řízeného modelu včetně živého časového rozdílu (delta). Navíc se vykresluje výrazněji označený Ghost nejrychlejšího modelu celé tratě s animovanými plameny; použije jeho uložený průběh i sprity odpovídající kategorii `typ_m` (silniční, chopper nebo cross/enduro). Nejlepší průběhy jednotlivých modelů se ukládají vedle rekordů (desktop: `ghosts.txt`, web: `localStorage`). Starší záznamy v `records.txt`, které obsahují jen čas bez historie průjezdu, získají Ghost po zajetí nového nejlepšího kola daného modelu.
- **Aktivní železniční přejezd a tunely:** na trati *Rovinka* se střídají tunely (s tlumením a ozvěnou motoru i světelným kuželem) a přejezdy přes celou šířku obrazovky se spouštěnými závorami, cinkáním, houkačkou a projíždějícím vlakem, který lze v širokém okně přeskočit klávesou `SPACE`.
- **Zvuk a fyzika:** model zohledňuje aerodynamický odpor, odlišné křivky výkonu a setrvačnost podle kategorie, brzdění podle povrchu/náklonu, náporové chlazení motoru za jízdy a procedurální zvuky prostředí (vítr, tráva, přejezd kolejí, tunel, vlak).

## Katalog, zvuk a grafika

- Katalog je rozdělen podle značek a modelů; v detailu lze přepínat mezi modely stejné značky i profily tratí.
- Data motocyklu zahrnují značku, model, převody, otáčky, typ motocyklu a rozměry pneumatiky a kola. Popis se načítá zvlášť.
- Grafické sprity se volí podle kategorie motocyklu: chopper, silniční nebo cross. Kromě běžného naklánění existují i sprity zastavení a wheelie.
- Zvuk motoru se syntetizuje podle otáček a plynu; menu používá krátké zvukové signály. Klávesou **M** lze zvuk vypnout nebo zapnout.
- Správa motocyklů v menu umožňuje přes konzolové rozhraní přidat nebo odstranit záznam katalogu. Jde o funkci Windows sestavení, která vyžaduje dostupný konzolový vstup a výstup.

## Podporované platformy

- **Windows 10 / 11 (64bit):** nativní desktopové sestavení včetně konzolové správy katalogu.
- **Linux:** hru lze spustit v prohlížeči pomocí webové verze; nativní linuxové sestavení projekt neposkytuje.
- **Web (WebAssembly / Emscripten):** běží přímo v prohlížeči (Canvas + WebGL + WebAudio) s předbalenými daty katalogu; správa katalogu a tlačítko ukončení aplikace jsou ve webové verzi vypnuty (katalog je pouze ke čtení). Nasazení na GitHub Pages zajišťuje workflow [.github/workflows/pages.yml](.github/workflows/pages.yml).

### Omezení a chování webové verze

- **Zvuk (WebAudio):** prohlížeče blokují přehrávání zvuku až do první interakce uživatele — úvodní znělka při načtení bez kliknutí nebo stisku klávesy proto nemusí hrát hned od začátku, po prvním kliknutí/klávese již zvuk funguje normálně.
- **Ovládání:** hra podporuje jak myš, tak kompletní ovládání klávesnicí (šipky, `W`/`S`, `A`, `P`, `SPACE`/`J`, `R`), je tedy určena především pro počítačové prohlížeče.
- **Katalog a rekordy:** ve webové verzi je katalog pouze ke čtení (`WEB EDICE // JEN PRO ČTENÍ`), ale rekordy kol a Časovky se ukládají trvale do `localStorage` prohlížeče.

## Spuštění

### Windows

Rozbalte distribuční balíček včetně složky `data/` a spusťte `Motocykly2000.exe`. Hra potřebuje původní datové soubory; samotný spustitelný soubor nestačí. Pokud Windows Defender zobrazí upozornění, ověřte si původ souboru a rozhodněte se, zda jej chcete spustit.

### Web (GitHub Pages)

Webovou verzi lze hrát přímo v prohlížeči na adrese:

```text
https://michalpavlinacz.github.io/Motocykly2000/
```

Pro aktivaci automatického publikování v repozitáři na GitHubu:

1. Pushněte změny do větve `main` (složka `dist/` je v `.gitignore` — webový build sestaví přímo GitHub Actions).
2. V repozitáři na GitHubu otevřete **Settings → Pages**.
3. V sekci **Build and deployment → Source** zvolte **GitHub Actions**.
4. Po každém pushi do `main` (nebo po ručním spuštění v záložce **Actions**) se automaticky zkompiluje Raylib (tag `6.2`) i hra přes Emscripten a výsledek se nasadí na GitHub Pages. Průběh prvního nasazení lze zkontrolovat v záložce **Actions**.

## Sestavení pro Windows

Požadavky: Windows 10/11 (64bit), `w64devkit` s podporou C++17, Raylib 5 a její statická knihovna `libraylib.a`.

V terminálu `w64devkit` z kořenového adresáře projektu spusťte:

```bash
g++ src/*.cpp -o Motocykly2000.exe -std=c++17 -O2 -static -static-libgcc -static-libstdc++ -I"C:\raylib\raylib\src" -L"C:\raylib\raylib\src" -lraylib -lopengl32 -lgdi32 -lwinmm
```

Přepínač `-mwindows` nepoužívejte: správa katalogu používá `std::cin` a `std::cout`. Výslednou aplikaci distribuujte společně se složkou `data/`.

## Sestavení pro Web (WebAssembly / Emscripten)

Požadavky: Emscripten SDK (`emsdk`, výchozí cesta `C:\raylib\emsdk`) a webové sestavení knihovny Raylib (`libraylib.web.a` v `C:\raylib\raylib\src`).

Z kořenového adresáře projektu spusťte:

```bat
build_web.bat
```

Skript vygeneruje soubory `index.html`, `index.js`, `index.wasm` a `index.data` do složky `dist/web/`. Pro lokální otestování spusťte lokální HTTP server:

```bash
python -m http.server 8000 -d dist/web
```

a otevřete `http://localhost:8000` (WebAssembly nelze otevírat přímo přes `file://`).

### Linux (lokální webová verze)

Hra na Linuxu běží v prohlížeči jako WebAssembly. Potřebujete `git`, `make`, Python 3 a Emscripten SDK. Následující příkazy nainstalují Emscripten SDK do `~/emsdk` a Raylib 6.2 do `~/.cache/raylib`:

```sh
git clone https://github.com/emscripten-core/emsdk.git ~/emsdk
cd ~/emsdk
./emsdk install latest
./emsdk activate latest
source ./emsdk_env.sh

mkdir -p ~/.cache
git clone --depth 1 --branch 6.2 https://github.com/raysan5/raylib.git ~/.cache/raylib
make -C ~/.cache/raylib/src PLATFORM=PLATFORM_WEB -j"$(nproc)"
```

Poté z kořenového adresáře projektu, stále ve stejném terminálu s aktivním Emscriptenem, sestavte hru:

```sh
cd /cesta/k/Motocykly2000
mkdir -p dist/web
em++ src/*.cpp \
  -o dist/web/index.html \
  -std=c++17 -O2 \
  -DPLATFORM_WEB \
  -I"$HOME/.cache/raylib/src" \
  "$HOME/.cache/raylib/src/libraylib.web.a" \
  -s USE_GLFW=3 \
  -s ALLOW_MEMORY_GROWTH=1 \
  --preload-file data@data \
  --shell-file web/shell.html
```

Nahraďte `/cesta/k/Motocykly2000` skutečnou cestou ke klonu projektu. Pokud už adresáře `~/emsdk` nebo `~/.cache/raylib` existují, klonování přeskočte. Při každém otevření nového terminálu znovu aktivujte Emscripten příkazem `source ~/emsdk/emsdk_env.sh`.

Spusťte lokální HTTP server:

```sh
python3 -m http.server 8000 -d dist/web
```

Nechte server běžet a otevřete `http://localhost:8000` v prohlížeči. WebAssembly se nespouští přímým otevřením souboru přes `file://`.

## Struktura repozitáře

```text
Motocykly2000/
├── src/
│   ├── main.cpp          # Vstupní bod aplikace a hlavní smyčka (desktop i Emscripten)
│   ├── screens.hpp/.cpp  # Stavový automat (DEMO, MENU, SUBMENU, SCREENSAVER) a AppContext
│   ├── race.hpp/.cpp     # Fyzika jízdy, wheelie, přehřátí motoru, pseudo-3D silnice a HUD
│   ├── moto.hpp/.cpp     # Data motocyklů, profily tratí, sprity kategorií a konzolová správa
│   ├── ui.hpp/.cpp       # UI téma, fonty, tlačítka, náhled tratě a otáčkoměr
│   ├── audio.hpp/.cpp    # Procedurální syntéza zvuku motoru, menu a poruchy
│   └── assets.hpp/.cpp   # Vyhledávání assetů, CP1250->UTF-8 a načítání .pal/.tex/.bmp
├── web/
│   └── shell.html        # HTML šablona pro Emscripten WebAssembly build
├── .github/workflows/
│   └── pages.yml         # Automatický build a nasazení na GitHub Pages
├── data/
│   ├── motocykly/        # Složky značek a modelů (<Značka>/<Model>/*.dat, *.inf, *.bmp)
│   ├── grafika/          # Sdílené obrázky, textury a palety
│   └── trate/            # Podklady tratí
├── build_web.bat         # Skript pro lokální sestavení webové verze na Windows
├── legacy_dos/           # Archiv původního projektu
└── docs/screenshots/     # Snímky obrazovky
```

Původní data používají formáty `.ini`, `.txt`, `.dat`, `.inf`, `.tex`, `.pal` a `.bmp`. Program hledá assety v kořenové složce i příslušných podsložkách `data/` a při vyhledávání názvů souborů ignoruje velikost písmen.

## Historie a licence

Původní hra byla napsána v jazyce C pro MS-DOS s grafikou BGI. Archivní soubory z původního projektu jsou ve složce `legacy_dos/`. Moderní verze používá C++17 a Raylib 5.

Projekt je distribuován pod licencí MIT. Podrobnosti najdete v souboru [LICENSE](LICENSE).
