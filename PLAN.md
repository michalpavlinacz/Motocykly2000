# Plán dalšího vývoje a vylepšení – Motocykly 2000 (HD Edition)

Tento dokument shrnuje dosavadní modernizaci hry podle historie Gitu a navrhuje konkrétní kroky, jak projekt **Motocykly 2000** dále rozvíjet – od oprav drobných limitů v aktuálním kódu přes nové herní mechanismy až po technickou udržitelnost.

---

## 1. Co už bylo v projektu vylepšeno (přehled z Gitu)

Původní projekt z roku 2000 (C pro MS-DOS / BGI v [legacy_dos/moto.cpp](legacy_dos/moto.cpp)) prošel několika výraznými vlnami modernizace:

1. **Přepis do C++17 a Raylibu (`14e9283`, `763069d`, `a5eff30`)**
   - Převedení původního katalogu a jízdy do virtuálního HD rozlišení `1280×960` s plynulým škálováním okna (`Camera2D`), moderním UI, digitálním/analogovým kokpitem a procedurální syntézou zvuku (`EngineAudio`) bez externích zvukových souborů.
2. **WebAssembly port a GitHub Pages (`85dff46`, `f46c926`, `835ddf2`)**
   - Podpora Emscriptenu (`#ifdef __EMSCRIPTEN__`), vlastní načítací šablona [web/shell.html](web/shell.html), skripty `build_web.bat`, `local_install.sh`, `local_run.sh` a automatický build/deploy přes [.github/workflows/pages.yml](.github/workflows/pages.yml).
3. **Česká typografie a diakritika (`4b3718b`)**
   - Přechod na hladké fonty `Barlow-Medium` a `Barlow-Bold` se znaky Latin Extended-A, automatický převod starých souborů z Windows-1250 do UTF-8 (`EnsureUtf8FromCp1250`) a doplnění diakritiky napříč UI i `.inf` popisy.
4. **Přetáčení na neutrál a přehřátí motoru (`43707dc`)**
   - Omezení otáček na neutrál hodnotou `max_ot`, výstražný banner při držení plného plynu v omezovači a po 10 s zadření/zničení motoru s částicovým kouřem (`SmokeParticle`), zvukem poruchy (`TriggerBreakdown`) a rychlým restartem klávesou `R`.
5. **Pročištění katalogu a modulární refaktoring (`f509888`, `142a3fc`)**
   - Promazání nevhodných/testovacích položek z původního archivu (`AUTO.TXT`, mopedy aj.) a rozdělení kódu z původního monolitu do přehledných modulů (`main`, `screens`, `race`, `moto`, `ui`, `audio`, `assets`).
6. **Pokročilejší jízdní model, tratě a vizuál (`88af5f7`, `eddb993`, `8a69442`, `0e00040`, `649b8aa`, `972af88`)**
   - Proměnné poloměry zatáček a výhled dopředu (až 320 m).
   - Výškový profil tratě (kopce: stoupání ubírá tah motoru, klesání zrychluje, ukazatel sklonu v HUD).
   - Limity přilnavosti v zatáčkách podle kategorie (`Silniční`, `Chopper`, `Cross`), progresivní nedotáčivost místo skokového vyhození, chvění na hraně limitu a 3stupňový varovný banner před zatáčkou (220 m dopředu).
   - Vrstvené paralaxní pozadí horizontu (slunce se září, plující mraky, zasněžené štíty, kopce, lesíky).
   - Speciální prvky tratě na *Rovince*: tunely (klenba, ztmavení, stropní světla) a železniční přejezdy (pražce, kolejnice, výstražné kříže, blikající světla, drncání při přejezdu) včetně doladění perspektivy (`649b8aa`).
7. **Složková organizace katalogu a grafická správa motocyklů (`fa1a58d`, `c429a73`)**
   - Přechod z `data/katalog/*.txt` a `znacky.ini` na čistou strukturu `data/motocykly/<Značka>/<Model>/`.
   - Modální okno `Parametry (.dat)` v detailu motocyklu s tabulkou převodů, obvodem kola a `Vmax`.
   - Nahrazení konzolové správy plnohodnotnou grafickou obrazovkou `MANAGE_MOTO` pro desktop i web (přidání/smazání motocyklu, čipy pro pneu/otáčky, živý výpočet `Vmax`) a přidání modelu `Yamaha XSR900 GP`.

---

## 2. Plán dalších vylepšení

Návrhy jsou seřazeny podle dopadu a návaznosti na současný stav kódu – od odstranění aktuálních omezení přes nové herní prvky až po refaktoring a testy.

### Fáze 1 – Oprava aktuálních limitů a dokončení detailů (nejvyšší priorita)

#### 1.1 Scrollování a oříznutí seznamů v Menu a Submenu (`src/screens.cpp`)
- **Problém v kódu:**
  - V `DrawMenu` nemají seznamy značek a modelů posuvník ani `BeginScissorMode`. Každá položka má výšku `48 px` od `y = 96` v kartě končící na `y = 932`. Značka `Yamaha` už má **17 modelů** (`96 + 16 × 48 + 44 = 908 px`) – stačí přidat jediný další model a seznam přeteče mimo panel. Totéž hrozí u seznamu značek při přidávání vlastních značek.
  - V `DrawSubmenu` má box `MAX. RYCHLOST` výšku `196 px` (`y = 640..836`), což stačí pro 6 stupňů. Formulář `ManageMoto` ale dovoluje nastavit až `8` stupňů (a `SaveMotoToCatalog` až `12`), což způsobí přetečení do tlačítka `VYRAZIT NA TRAŤ` (`y = 850`).
  - Dlouhé popisy `.inf` se v `DrawSubmenu` uříznou při `y > 900` bez možnosti scrollování.
- **Řešení:**
  - Přidat scrollování kolečkem myši + vizuální posuvník a `BeginScissorMode` pro seznamy v `MENU` i pro panel `.inf` v `SUBMENU`.
  - V boxu `MAX. RYCHLOST` pro `poc_p > 6` automaticky zmenšit řádkování nebo přepnout výpis do dvou sloupců.

#### 1.2 Rozšíření grafické správy motocyklů (`MANAGE_MOTO` v `src/screens.cpp`)
- **Editace existujícího motocyklu:** Dnes lze motocykl jen přidat nebo smazat. Přidat tlačítko/režim **Upravit** (načte existující `.dat` a `.inf` zpět do formuláře) a varování před nechtěným přepsáním existující složky `fileStem`.
- **Nahrání / přiřazení obrázku modelu (`.bmp` / `.png`):** Nově přidané motorky dnes nemají vlastní náhled a v `SUBMENU` spadnou na `default.bmp`. Na desktopu lze podpořit přetažení souboru do okna (`IsFileDropped` / `LoadDroppedFiles`), případně výběr z dostupných obrázků či import na webu.
- **Kolize čipů značek (`BuildBrandChips`):** Čipy začínají na `y = 150` s krokem `36 px`. Po přidání několika nových značek se 3. řádek dostane na `y = 222..252` a překryje popisek i vstupní pole `kFldBrand` (`y = 234`). Je potřeba dynamický layout nebo kompaktní rolovací výběr.
- **Komfort textových vstupů (`HandleTextFieldInput`):** Přidat vložení ze schránky (`Ctrl+V` přes `GetClipboardText()`), pohyb kurzoru šipkami (`Left`/`Right`/`Home`/`End`) a scrollování u delšího textu v multiline poli `.inf` (`kFldInf`).
- **Trvalé uložení ve webové verzi (IndexedDB / Export):** V Emscriptenu (`__EMSCRIPTEN__`) se dnes změny ukládají jen do dočasné paměti (`MEMFS`) a po obnovení stránky zmizí. Připojit Emscripten `IDBFS` pro perzistentní katalog v prohlížeči a doplnit možnost stáhnout/exportovat `.dat` a `.inf` soubory.

#### 1.3 Drobná UI doladění a úklid dat/dokumentace
- **Reset spořiče obrazovky (`UpdateMenu`):** Dnes se `idleTimer` resetuje pouze pohybem myši a kliknutím LMB – doplnit i stisk klávesy, RMB a kolečko myši.
- **Konzistentní navigace a mute v menu:** Přidat klikací tlačítko `< Zpět` v `SUBMENU` (vedle RMB/ESC) a indikaci/tlačítko stavu zvuku (`M`) i v horní liště menu.
- **Úklid a doplnění katalogu (`data/motocykly/`, `data/grafika/`):**
  - Doplnit chybějící `.bmp` obrázky a `.inf` popisy u 8 modelů (`H-D/VR1000`, `Honda/NSR500`, `Honda/X4`, `Jawa/typ20`, `Suzuki/RGV250`, `Yamaha/TZ125`, `Yamaha/TZ250`, `Yamaha/YZ125`) a `.inf` u `Jawa/350638`.
  - Vyřešit osiřelý soubor `data/grafika/650E.bmp` (zůstal po smazání `650E.DAT` v `f509888`).
  - Aktualizovat [README.md](README.md), [GEMINI.md](GEMINI.md) a [data/katalog/build.txt](data/katalog/build.txt) podle nové složkové struktury a odstranění konzolové správy.

---

### Fáze 2 – Herní cíl, tratě a znovuhratelnost

#### 2.1 Časomíra, kola, rekordy a Ghost (Time Attack)
- **Aktuální stav:** Jízda nemá startovní/cílovou čáru, neměří časy jednotlivých kol ani neukládá nejlepší výsledky.
- **Návrh:**
  - [x] Přidat viditelnou **startovní/cílovou bránu** na `km = 0` se šachovnicí.
  - [x] Sledovat **aktuální čas kola**, **poslední kolo**, **nejlepší kolo (Best Lap)** a **maximální dosaženou rychlost** v jízdě.
  - [x] Zavést volitelný režim **Časovka na 3 kola** s přehlednou výsledkovou obrazovkou po dojetí (včetně průměrné rychlosti).
  - [x] Ukládat **tabulku rekordů** podle tratě a modelu (lokálně do `records.txt`, na webu do `localStorage`) včetně zobrazení rekordu, držitele, průměrné rychlosti a ztráty v `SUBMENU`.
  - [x] **Duch (Ghost) nejlepšího kola:** zaznamenávat `(time, posKm, pm, poloha, wheelie)` s frekvencí 10 Hz pro každou dvojici `trať|model`, vykreslovat poloprůhledný sprite na silnici a zobrazovat čas i živé delta v HUD.

#### 2.2 Externí definice tratí, nová prostředí a šotolina pro Cross
- **Aktuální stav:** Profily tratí jsou natvrdo v `DiscoverTracks()` ([src/moto.cpp](src/moto.cpp)), přičemž funkce hledá neexistující `0.bmp`.. a okruhy č. 1 a 2 nejsou v `DrawTrackVectorPreview` geometricky uzavřené.
- **Návrh:**
  - Načítat tratě z datových souborů v `data/trate/*.track` (definice úseků, název, obtížnost, barevná paleta prostředí).
  - Přidat **nové tratě a biomy**:
    - **Motokrosová / šotolinová trať:** dnes mají Cross motorky (`typ_m == 3`) výhodu jen při vyjetí na trávu; vlastní nezpevněná trať se skoky (prudké zlomy sklonu) jim dá jasný smysl.
    - **Noční jízda / západ slunce:** tmavá obloha, hvězdy, kužel předního světlometu motorky a svítící odrazky na patnících.
    - **Geometricky uzavřený okruh** (kde součet změn úhlu dává `2π`), aby náhled tratě v `SUBMENU` vypadal jako skutečný okruh, ideálně doplněný i o **malý výškový profil** (křivka stoupání a klesání).

#### 2.3 Živější přejezdy, tunely a volitelný provoz / soupeři
- [x] **Aktivní železniční přejezd:** pravidelný cyklus spouštěných závor s červeným blikajícím světlem, kolejemi přes celou šířku obrazovky a projíždějícím vlakem (včetně kolize i benevolentního skoku přes vlak klávesou `SPACE`/`J` s odrazovou zónou).
- [ ] **Volitelný provoz nebo AI soupeři:** pomalejší vozidla jedoucí v pravém/levém pruhu nebo 2–3 AI motorky v perspektivě vozovky, které hráč předjíždí (s kolizním modelem a penalizací rychlosti či pádem při srážce).

---

### Fáze 3 – Fyzika, pocit z jízdy, ovládání a audio

#### 3.1 Realističtější pocit ze stopy a fyzikální model (`src/race.cpp`)
- [x] **Boční posun perspektivy vozovky podle `race.pm`:** Dnes se `race.pm` promítá jen do X pozice spritu motorky, zatímco střed silnice u spodního okraje (`centerX[SLICES]`) zůstává pevně na `640 px`. Posouvání nejbližších pruhů vozovky proti `pm` (klasický pseudo-3D efekt) výrazně zvýší pocit změny jízdní stopy v pruhu. *(hotovo v `f1ea0cb`)*
- [x] **Vylepšená křivka výkonu, odpor vzduchu a realističtější fyzika:** *(hotovo v `f1ea0cb`)*
  - [x] **Simulace aerodynamického odporu vzduchu:** Odpor roste se čtvercem rychlosti ($F_{\text{aero}} \propto v^2$) a liší se podle aerodynamiky kategorie `typ_m` (nejnižší u silniční, střední u endura, nejvyšší u chopperu). Motocykl tak nedosáhne nereálných rychlostí (např. 1000 km/h), i když na to má teoreticky převody – maximální rychlost se ustálí tam, kde tah motoru vyrovná odpor vzduchu a sklon tratě.
  - [x] **Odlišný průběh výkonu pro 3 typy motorů (`typ_m`):**
    - *Silniční (`2`):* vlažnější spodek, výrazná výkonová špička ve vyšších otáčkách před červeným polem.
    - *Chopper (`1`):* silný zátah a krouticí moment od nízkých otáček, v horním pásmu výkon rychle vadne.
    - *Cross / Enduro (`3`):* pružný, vyrovnaný průběh se silným středním pásmem pro rychlé reakce na plyn.
  - [x] **Ukončení wheelie na omezovači:** Při jízdě po zadním kole a dosažení omezovače (`otacky >= c_ot` na zařazený stupeň) motor přestane dál zrychlovat, ztratí tah zvedající přední kolo a motorka přestane jet po zadním (`wheelie = false`). Volitelně doplnit pulzování omezovače (rev-limiter cut) a vliv sklonu tratě či rychlosti na snadnost zvednutí na zadní.
  - [x] **Hmotnost, setrvačnost, brzdění a chlazení:** Rozdílná setrvačnost podle kategorie `typ_m`, brzdná dráha závislá na povrchu (asfalt vs. tráva) a náklonu, a náporové chlazení motoru za jízdy v `UpdateEngineOverheat` (pomalá jízda do kopce v červeném poli motor zahřívá, vysoká rychlost ho chladí).
  - [x] **Podřazení do přetočení (over-rev):** Při podřazení nad `1.03 × c_ot` dojde ke krátkému prokluzu zadního kola, postupnějšímu zbrzdění, písknutí a zahřátí motoru.
- [x] **Vizuální efekty na trati:** odletující drny/prach na trávě, kouř od zadního kola při ostrém startu (`launchSlip`), over-rev i tvrdém brzdění, jemné naklopení kamery v ostrých zatáčkách a světelný kužel v tunelu.

#### 3.2 Alternativní ovládání a pauza ve hře
- **Aktuální stav:** Ovládání závisí na myši (`LMB`, `RMB`, osa X), což je nepohodlné na touchpadu notebooku nebo na mobilním webu.
- **Návrh:**
  - [x] **Klávesnicové ovládání:** šipky vlevo/vpravo pro plynulé naklánění s automatickým návratem (automaticky se přepíná s myší), šipky nahoru/dolů pro plyn a brzdu, `W/S` pro řazení, `A` pro přepínání automatického/manuálního řazení (výchozí automat) a `SPACE` pro wheelie. Ovládání myší zůstává beze změny.
  - [ ] **Podpora gamepadu** přes vestavěné funkce Raylibu (`IsGamepadAvailable`, analogové páčky a triggery).
  - [ ] **Dotykové ovládání pro web** (virtuální tlačítka plyn/brzda/řazení a náklon prstem nebo gyroskopem pro mobilní prohlížeče).
  - [x] **Herní pauza (`P`):** pozastavení času, časomíry kola i fyziky během jízdy, s nápovědou ovládání, restartem (`R`) a návratem do menu (`ESC`).

#### 3.3 Bohatší procedurální zvuk (`src/audio.cpp`)
- [x] **Rozlišení charakteru motoru podle `typ_m`:** Chopper (hlubší nepravidelný V-twin pulz), Silniční (čistší vysokootáčkový tón), Cross (ostřejší jednoválcový/dvoutaktní zvuk).
- [x] **Okolní a mechanické zvuky:** tiché cvaknutí převodovky při přeřazení, šustění trávy při vyjetí mimo vozovku, písknutí zadního kola při over-rev, dvojité drncání při přejezdu kolejí, cinkání přejezdu, rachot a houkačka vlaku, akustické tlumení/ozvěna v tunelu a šum větru podle rychlosti.
- [x] **Plynulé obálky (fade-in/fade-out):** odstranění lupnutí při přechodu tónů v `UpdateIntro` a `Beep`.

#### 3.4 Katalogové filtry, srovnávač a „Retro DOS HUD“
- **Vyhledávání a filtrování v `MENU`:** filtr podle kategorie (`Vše / Silniční / Chopper / Cross`), rychlé hledání a zobrazení celého názvu modelu z `.dat` namísto samotného názvu složky.
- **Porovnání dvou motocyklů v `SUBMENU`:** rychlé srovnání převodů a `Vmax` dvou vybraných modelů vedle sebe.
- **Nostalgický přepínač HUD (`PANEL.TEX`):** v `data/grafika/PANEL.TEX` stále existuje původní DOS palubní deska – lze nabídnout přepínač *Moderní HD HUD* vs. *Retro DOS 2000*.
- **Nastavení a Fullscreen (`F11`):** uložení uživatelských předvoleb (zvuk, citlivost myši, režim ovládání, HUD) do konfiguračního souboru / `localStorage`.

---

### Fáze 4 – Architektura kódu, testy a CI/CD

#### 4.1 Rozdělení `src/screens.cpp` a sjednocení UI prvků
- Soubor [src/screens.cpp](src/screens.cpp) má aktuálně **1 181 řádků**, protože v sobě kombinuje 5 různých obrazovek včetně celého formuláře `MANAGE_MOTO`.
- **Návrh:**
  - Vyčlenit grafickou správu katalogu do samostatného modulu `src/manage_moto.hpp/.cpp`.
  - Sdílené ovládací prvky (scrollovatelný seznam, textové pole, výběrové čipy, modální okno) přesunout do `src/ui.hpp/.cpp`.

#### 4.2 Automatické testy a kompletní CI kontrola
- Projekt aktuálně nemá jednotkové testy a GitHub Actions workflow ověřuje pouze Emscripten build.
- **Návrh:**
  - Přidat sadu lehkých C++ testů (`tests/`) pro klíčovou logiku:
    - výpočet převodových konstant (`MotoData::SpoctiKonstanty`),
    - interpolace zakřivení a sklonu tratě (`TrackInfo::EvaluateCurvatureAt`, `EvaluateSlopeAt`),
    - převod CP1250 → UTF-8 (`EnsureUtf8FromCp1250`),
    - validace a ukládání do katalogu (`SaveMotoToCatalog`),
    - kontrola integrity všech `.dat` a `.inf` souborů v `data/motocykly/` (čitelnost, kladné převody, platné UTF-8).
  - Rozšířit [.github/workflows/pages.yml](.github/workflows/pages.yml) (nebo přidat `ci.yml`) o kompilaci desktopové verze s `-Wall -Wextra` a spouštění testů při každém pushi a pull requestu.
