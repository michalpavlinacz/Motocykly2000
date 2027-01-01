#pragma once
#include <array>
#include <string>
#include <vector>
#include "raylib.h"

// Technické parametry jednoho motocyklu načtené ze souboru .dat.
struct MotoData {
    std::string brandFolder;     // Název složky značky (např. "Honda")
    std::string modelFolder;     // Název složky modelu (např. "CBR600F")
    std::string modelDir;        // Cesta ke složce modelu (např. "data/motocykly/Honda/CBR600F")
    std::string fileStem;        // Název souboru bez přípony (např. "CBR600F"), slouží k dohledání .inf a .bmp
    std::string znacka;
    std::string model;
    float prim_p = 1.0f;         // Primární převod
    float sek_p  = 1.0f;         // Sekundární převod
    int poc_p    = 5;            // Počet rychlostních stupňů
    std::vector<float> prevod;   // Převodové poměry jednotlivých stupňů
    int c_ot     = 6500;         // Začátek červené zóny otáčkoměru (a limit otáček pod zátěží)
    int max_ot   = 8500;         // Maximální rozsah otáčkoměru (a limit na neutrál)
    int typ_m    = 1;            // Kategorie motorky: 1 = Chopper, 2 = Silniční, 3 = Cross
    int sirka_pneu = 180;        // Šířka zadní pneumatiky (mm)
    int proc_vyska = 70;         // Profilové číslo pneumatiky (%)
    int vel_kola   = 16;         // Průměr ráfku (palce)
    std::vector<float> konst;    // Předpočítané převodové konstanty: rychlost [km/h] = otáčky * konst[stupeň]

    // Spočítá obvod zadního kola a z něj převodovou konstantu pro každý rychlostní stupeň.
    void SpoctiKonstanty();
};

// Vrátí kořenovou složku s motocykly ("data/motocykly").
std::string GetMotoRootDir();

// Vyhledá v adresáři soubor s danou příponou (preferuje název odpovídající preferredStem).
std::string FindMotoFileInDir(const std::string& dir, const std::string& preferredStem, const std::string& extLower);

// Načte seznam značek ze složek v data/motocykly/.
std::vector<std::string> DiscoverBrands();

// Načte seznam modelů dané značky ze složek v data/motocykly/<brandFolder>/.
std::vector<std::string> DiscoverModels(const std::string& brandFolder);

// Načte technické údaje motocyklu ze souboru .dat a spočítá převodové konstanty.
bool LoadMotoData(const std::string& datFile, MotoData& out);

// Načte technické údaje motocyklu ze složky data/motocykly/<brandFolder>/<modelFolder>/.
bool LoadMotoDataFromFolder(const std::string& brandFolder, const std::string& modelFolder, MotoData& out);

// Speciální prvky na trati (tunel, železniční přejezd).
enum class TrackFeature { NONE, TUNNEL, CROSSING };

// Úsek tratě definovaný délkou, zakřivením (- = vlevo, 0 = rovinka, + = vpravo)
// a sklonem (- = z kopce, 0 = rovina, + = do kopce).
// Rozdílné start/end hodnoty umožňují plynulé změny poloměru i převýšení.
struct TrackSegment {
    float lengthKm;
    float startCurvature;
    float endCurvature;
    float startSlope = 0.0f;
    float endSlope   = 0.0f;
    TrackFeature feature = TrackFeature::NONE;

    TrackSegment(float len, float curve, TrackFeature feat = TrackFeature::NONE)
        : lengthKm(len), startCurvature(curve), endCurvature(curve), feature(feat) {}
    TrackSegment(float len, float startCurve, float endCurve, TrackFeature feat = TrackFeature::NONE)
        : lengthKm(len), startCurvature(startCurve), endCurvature(endCurve), feature(feat) {}
    TrackSegment(float len, float startCurve, float endCurve, float sSlope, float eSlope,
                 TrackFeature feat = TrackFeature::NONE)
        : lengthKm(len), startCurvature(startCurve), endCurvature(endCurve),
          startSlope(sSlope), endSlope(eSlope), feature(feat) {}
};

struct TrackInfo {
    int id = 0;
    std::string bmpFile;
    std::string name;
    std::vector<TrackSegment> segments;

    // Celková délka jednoho kola tratě v kilometrech.
    float TotalLengthKm() const;

    // Vrátí cílové zakřivení vozovky v dané ujeté vzdálenosti (s plynulou změnou v úseku).
    float EvaluateCurvatureAt(float distanceKm) const;

    // Vrátí sklon vozovky v dané ujeté vzdálenosti (> 0 do kopce, < 0 z kopce).
    float EvaluateSlopeAt(float distanceKm) const;

    // Vrátí speciální prvek tratě (tunel / přejezd) v dané vzdálenosti.
    TrackFeature EvaluateFeatureAt(float distanceKm) const;
};

// Vyhledá soubory tratí (0.bmp, 1.bmp, ...) a přiřadí jim jízdní profily.
std::vector<TrackInfo> DiscoverTracks();

// Sada retro spritů pro jednu kategorii motocyklu (7 úhlů náklonu, 3 wheelie, 1 zastavení).
struct CategorySprites {
    std::array<Texture2D, 7> lean{};
    std::array<Texture2D, 3> wheelie{};
    Texture2D stopTex{};

    // Výchozí pozice vykreslení v původním rozlišení 640×480 (při kreslení se násobí 2×).
    int leanOffX = 275, leanOffY = 200;
    int wheelOffX = 282, wheelOffY = 165;
    int stopOffX = 295, stopOffY = 180;

    void Load(int typ_m);
    void Unload();
};

// Uloží nový motocykl do katalogu (data/motocykly/<značka>/<fileStem>/), včetně volitelného popisu .inf.
bool SaveMotoToCatalog(const MotoData& moto, const std::string& infText, std::string& outError);

// Smaže motocykl z katalogu (odstraní složku modelu a případně i prázdnou složku značky).
bool DeleteMotoFromCatalog(const std::string& brandFolder, const std::string& modelFolder, std::string& outError);
