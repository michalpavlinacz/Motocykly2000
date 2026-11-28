MOTOCYKLY 2000 - NAVOD NA KOMPILACI (BUILD) A PRIPRAVU DISTRIBUCE

================================================================



Tento dokument popisuje kompletni postup pro sestaveni samostatne

spustitelneho souboru (Motocykly2000.exe) a cisteho distribucniho

balicku (Motocykly2000_HD.zip) pro operacni system Windows.





1. POZADAVKY NA VYVOJOVE PROSTREDI

----------------------------------

- Operacni system: Windows 10 / 11 (64-bit)

- Kompilator: w64devkit (GCC / MinGW-w64 s podporou C++17)

- Knihovna: Raylib 5.x (zdrojove kody a staticka knihovna libraylib.a

  umistena v C:\raylib\raylib\src)



Struktura projektu v C:\Motocykly2000:

- main.cpp    : hlavni herni smycka, stavovy automat (DEMO, MENU,

                SUBMENU, RACE, SCREENSAVER) a vykreslovani UI

- engine.hpp  : nacitani originalnich assetu, vyhledavani v podslozkach

                (ResolveAssetPath), vektorove nahledy trati a synteza zvuku

- datove soubory hry (.ini, .txt, .dat, .inf, .tex, .pal, .bmp)





2. STATICKA KOMPILACE SPUSTITELNEHO SOUBORU (.EXE)

--------------------------------------------------

Aby hra fungovala na cizich pocitacich bez nutnosti instalovat w64devkit

nebo prikladat externi knihovny (libstdc++-6.dll, libgcc_s_seh-1.dll,

raylib.dll), musi byt prelozena se statickym linkovanim.



Otevri terminal w64devkit v adresari C:\Motocykly2000 a spust:



g++ main.cpp -o Motocykly2000.exe -std=c++17 -O2 -static -static-libgcc -static-libstdc++ -I"C:\raylib\raylib\src" -L"C:\raylib\raylib\src" -lraylib -lopengl32 -lgdi32 -lwinmm



Poznamka ke konzolovemu oknu:

Nepridavej prepinac -mwindows. Funkce SpravaMotocykluKonzole() v menu

vyuziva standardni konzolovy vstup a vystup (std::cin / std::cout) pro

pridavani novych motocyklu.



Overeni nezavislosti na externich .dll:

Pomoci objdump zkontroluj, ze binarka vyzaduje pouze standardni

systemove knihovny Windows:



objdump -p Motocykly2000.exe | grep "DLL Name:"



Ocekavany vystup obsahuje pouze knihovny systemu Windows (GDI32.dll,

KERNEL32.dll, msvcrt.dll, SHELL32.dll, USER32.dll, WINMM.dll).





3. PRIPRAVA CISTE DISTRIBUCNI SLOZKY A ZIP ARCHIVU

--------------------------------------------------

Hra automaticky vyhledava soubory v podslozkach data/* bez ohledu na

velikost pismen v nazvu ci pripone. V koreni distribuce tak zustane

pouze samotny program a textovy navod.



Cilova struktura balicku:

Motocykly2000_HD/

|-- Motocykly2000.exe

|-- CTI_ME.txt

`-- data/

    |-- katalog/     (znacky.ini, *.txt se seznamy modelu)

    |-- motocykly/   (*.dat, *.inf s parametry a popisy)

    |-- grafika/     (*.tex, *.pal, *.bmp krome trati)

    `-- trate/       (0.bmp, 1.bmp, 2.bmp...)



Automatizovany prikazy pro sestaveni distribuce a ZIPu:

V terminalu w64devkit (C:/Motocykly2000 $) spust nasledujici blok:



rm -rf dist && mkdir -p dist/data/katalog dist/data/motocykly dist/data/grafika dist/data/trate && \

cp Motocykly2000.exe dist/ && \

find . -maxdepth 1 -type f \( -iname "*.ini" -o -iname "*.txt" \) ! -iname "CTI_ME.txt" ! -iname "README_BUILD.txt" -exec cp -f {} dist/data/katalog/ \; && \

find . -maxdepth 1 -type f \( -iname "*.dat" -o -iname "*.inf" \) -exec cp -f {} dist/data/motocykly/ \; && \

find . -maxdepth 1 -type f \( -iname "*.tex" -o -iname "*.pal" -o -iname "*.bmp" \) -exec cp -f {} dist/data/grafika/ \; && \

for f in dist/data/grafika/[0-9]*.[bB][mM][pP]; do [ -e "$f" ] && mv "$f" dist/data/trate/; done && \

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

EOF

cd dist && powershell -Command "Compress-Archive -Path * -DestinationPath ../Motocykly2000_HD.zip -Force" && cd ..





4. FINALNI KONTROLA PRED ODESLANIM

----------------------------------

1. Test spusteni mimo vyvojovou slozku:

   Rozbal Motocykly2000_HD.zip do docasne slozky (napr. na Plochu)

   a spust Motocykly2000.exe poklikanim v Pruzkumniku Windows.



2. Kontrola obsahu hry:

   - Nactou se uvodni obrazky (1dem.bmp az 4dem.bmp) a prehraje se znelka.

   - V katalogu se zobrazi vsechny znacky z znacky.ini a po kliknuti

     se rozbali seznamy modelu.

   - V detailu motorky funguje prepinani modelu, prepinani trati

     (< Trat >) s vektorovym nahledem a samotny zavod.



3. Upozorneni pro prijemce:

   Protoze .exe soubor nema komercni digitalni podpis, Windows Defender

   SmartScreen muze pri prvnim spusteni zobrazit modre okno "System

   Windows ochranil vas pocitac". Staci kliknout na "Dalsi informace"

   a zvolit "Presto spustit".