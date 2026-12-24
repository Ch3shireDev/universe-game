#pragma once
// Świat w skali 1:1. Jednostka: metr. Początek układu: środek planety, oś Z: biegun północny.
#include <cmath>
#include <numbers>
#include <vector>
#include "atmosphere.hpp"

struct dvec3 { double x = 0, y = 0, z = 0; };
inline dvec3 operator+(dvec3 a, dvec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline dvec3 operator-(dvec3 a, dvec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline dvec3 operator*(dvec3 a, double s) { return {a.x * s, a.y * s, a.z * s}; }
inline double dot(dvec3 a, dvec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline dvec3 cross(dvec3 a, dvec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double length(dvec3 a) { return std::sqrt(dot(a, a)); }
inline dvec3 normalize(dvec3 a) { return a * (1 / length(a)); }
inline double radians(double deg) { return deg * std::numbers::pi / 180; }

struct Terrain;
inline double (*cityHeight)(dvec3 direction, double coarse) = nullptr; // dokładny grunt w miastach, ustawia go loadCities (tylko Ziemia)

// Ciało niebieskie. Ziemia to tylko pierwszy wpis; reszta kodu dostaje planetę jako parametr.
struct Planet {
    const char* name;
    double radius;
    const Terrain* terrain = nullptr; // brak: gładka kula
    const Atmosphere* air = nullptr; // brak: niebo czarne także w dzień
    double gravity = 9.80665;        // na powierzchni, m/s2
    int id = 0;                      // 0 Ziemia, 1 Księżyc: numer świata w shaderach (U.world) i w Sky
    double datum = 0;                // o ile kula odniesienia leży niżej niż umowne zero wysokości
    double squash = 0;               // gazowy olbrzym: ile razy promień równikowy jest większy od biegunowego; 0: ciało z gruntem
    double floor = 0;                // jak głęboko pod poziom 1 bara wolno zejść, m (ujemne)

    bool gas() const { return squash > 0; }                                // brak gruntu: gazowy olbrzym albo Słońce
    bool icy() const { return id == 18 || id == 19; }                      // lodowy olbrzym: Uran albo Neptun, liczby w ice.hpp
    bool giant() const { return gas() && !star(); }
    bool star() const { return id == 8; }
    bool moonlet() const { return hostId(id) >= 0; }                       // zwrócony do swojej planety jedną stroną, patrz hostOf
    bool veiled() const { return id == 16 || id == 17; }                   // grunt pod grubą atmosferą, rysuje ją veil.glsl
    bool ashore() const { return id > 3 && terrain; }                      // jest po czym chodzić, a nie jest to Ziemia, Księżyc ani Mars
    static constexpr int hostId(int id) { return id >= 4 && id <= 7 ? 3 : id == 10 || id == 15 || id == 17 ? 9 : id == 11 ? 12 : id == 12 ? 11 : id == 20 ? 19 : -1; }
    bool open() const { return terrain || gas(); }                         // czy jest po czym albo w czym latać
    double level(dvec3 p) const { if (!gas()) return radius; const double s = p.z / length(p); return radius / std::sqrt(1 + (squash * squash - 1) * s * s); } // promień poziomu zero w tym kierunku

    dvec3 point(double lat, double lon, double height = 0) const {
        double a = radians(lat), o = radians(lon), r = radius + height;
        return {r * std::cos(a) * std::cos(o), r * std::cos(a) * std::sin(o), r * std::sin(a)};
    }
    double altitude(dvec3 p) const { return length(p) - level(p); }          // nad poziomem morza
    double column(dvec3 p) const { return gas() ? altitude(p) * (radius / level(p)) : altitude(p); } // głębokość w tabelach wnętrza: spłaszczenie nie zmienia tego, że środek jest jeden
    double pull(double r) const { return star() ? gravity * sunGravity(r / radius) : id == 9 ? gravity * saturnGravity(r / radius) : icy() ? gravity * iceGravity(id, r / radius) : gas() ? gravity * joveGravity(r / radius) : gravity * radius * radius / (r * r); } // ciążenie w odległości r od środka
    double ground(dvec3 p) const;                                          // wysokość gruntu albo wody w tym kierunku
    double clearance(dvec3 p) const { return altitude(p) - ground(p); }    // nad gruntem
};
inline Planet EARTH{"Ziemia", 6'371'008.8, nullptr, &EARTH_AIR}; // na razie kula, bez spłaszczenia (ok. 21 km)
// Kula odniesienia leży 9,5 km pod umownym zerem (1737,4 km), głębiej niż najniższy krater: reszta gry zna tylko wysokości dodatnie.
inline Planet MOON{"Księżyc", 1'737'400.0 - 9500, nullptr, nullptr, 1.625, 1, 9500};
// Wysokości Marsa liczymy od 9 km pod umownym zerem: dno krateru Hellas leży na -8,2 km.
inline Planet MARS{"Mars", 3'389'500.0 - 9000, nullptr, &MARS_AIR, 3.721, 2, 9000};
// Zero to poziom 1 bara, tuż pod wierzchołkami chmur. Dno to środek planety.
inline Planet JUPITER{"Jowisz", 71'492'000.0, nullptr, &JUPITER_AIR, 24.79, 3, 0, 71492. / 66854, -71492e3};
// Księżyce Jowisza. Zero to równiny; dna kalder na Io i kraterów na Europie leżą niżej. Wysokości są odtworzone (tools/fetch_galilean.py).
inline Planet IO{"Io", 1'821'600.0 - 4000, nullptr, nullptr, 1.796, 4, 4000};
inline Planet EUROPA{"Europa", 1'560'800.0 - 2000, nullptr, nullptr, 1.314, 5, 2000};
inline Planet GANYMEDE{"Ganimedes", 2'634'100.0 - 3000, nullptr, nullptr, 1.428, 6, 3000};
inline Planet CALLISTO{"Kallisto", 2'410'300.0 - 3000, nullptr, nullptr, 1.235, 7, 3000};
// Słońce. Zero to fotosfera, czyli miejsce, z którego dociera do nas światło.
inline Planet SUN{"Słońce", SUN_R, nullptr, &SUN_AIR, 274.0, 8, 0, 1.0, -SUN_R};
// Saturn: zero to 1 bar, promień równikowy. Japet: kula odniesienia leży niżej niż dna największych kraterów.
inline Planet SATURN{"Saturn", SATURN_R, nullptr, &SATURN_AIR, 10.44, 9, 0, 60268. / 54364, -SATURN_R};
inline Planet IAPETUS{"Japet", 734'500.0 - 12000, nullptr, nullptr, .223, 10, 12000};
// Pluton i Charon, z prawdziwych pomiarów sondy New Horizons. Oba są zwrócone do siebie zawsze tą samą stroną.
inline Planet PLUTO{"Pluton", 1'188'300.0 - 6000, nullptr, nullptr, .620, 11, 6000};
inline Planet CHARON{"Charon", 606'000.0 - 15000, nullptr, nullptr, .288, 12, 15000};
// Zmierzone wysokości Merkurego (MESSENGER) i Ceres (Dawn); kształt Enceladusa jest odtworzony ze zdjęć (tools/fetch_planets.py).
inline Planet MERCURY{"Merkury", 2'439'400.0 - 6000, nullptr, nullptr, 3.70, 13, 6000};
inline Planet CERES{"Ceres", 470'000.0 - 9000, nullptr, nullptr, .284, 14, 9000};
inline Planet ENCELADUS{"Enceladus", 252'100.0 - 3000, nullptr, nullptr, .113, 15, 3000};
// Wenus: wysokości z radaru sondy Magellan. Tytan: odtworzone ze zdjęć i spisu nazw; metanowe jeziora leżą 500 m pod umownym zerem.
inline Planet VENUS{"Wenus", 6'051'000.0 - 4000, nullptr, &VENUS_AIR, 8.87, 16, 4000};
inline Planet TITAN{"Tytan", 2'574'700.0 - 2500, nullptr, &TITAN_AIR, 1.352, 17, 2500};
// Uran i Neptun: zero to 1 bar, promień równikowy. Tryton: wysokości odtworzone ze zdjęć Voyagera 2, półkuli północnej nikt nie widział z bliska.
inline Planet URANUS{"Uran", 25'559e3, nullptr, &URANUS_AIR, 8.87, 18, 0, 25559. / 24973, -25'559e3};
inline Planet NEPTUNE{"Neptun", 24'764e3, nullptr, &NEPTUNE_AIR, 11.15, 19, 0, 24764. / 24341, -24'764e3};
inline Planet TRITON{"Tryton", 1'353'400.0 - 2500, nullptr, nullptr, .779, 20, 2500};
inline Planet* const WORLDS[] = {&EARTH, &MOON, &MARS, &JUPITER, &IO, &EUROPA, &GANYMEDE, &CALLISTO, &SUN, &SATURN, &IAPETUS, &PLUTO, &CHARON, &MERCURY, &CERES, &ENCELADUS, &VENUS, &TITAN, &URANUS, &NEPTUNE, &TRITON}; inline constexpr int WORLD_COUNT = 21;  // kolejność jak w U.world
static_assert(std::size(WORLDS) == WORLD_COUNT);
inline const Planet& hostOf(const Planet& p) { return *WORLDS[std::max(Planet::hostId(p.id), 0)]; } // planeta, wokół której krąży księżyc; pytaj tylko, gdy moonlet()
inline const Planet* HERE = &EARTH;                    // świat, w którego układzie jest kamera; zmienia go settle() z voyage.hpp
inline double reachOf(const Planet& p) { // bliżej niż tyle od środka ciała lecimy w jego układzie; dalej rządzi Ziemia
    static constexpr double R[]{1e30, 6e7, 5e8, 6e9, 2.5e7, 4e7, 6e7, 7e7, 2.5e10, 6e9, 3e7, 2e8, 6e6, 1.1e8, 3e7, 6e6, 6e8, 8e7, 3e9, 4e9, 4e7}; static_assert(std::size(R) == WORLD_COUNT); return R[p.id]; }

// Gaz w tym miejscu, tempo spadania, pole ochronne i bieg czasu: Jowisz albo Słońce. h: Planet::column.
inline GasPoint gasAt(const Planet& e, double h) { return e.star() ? sunAt(h) : e.id == 9 ? saturnAt(h) : e.icy() ? gasRow(iceOf(e.id).in, h) : joveAt(h); }
inline double gasFall(const Planet& e, double h) { return e.star() ? sunFall(h) : e.id == 9 ? saturnFall(h) : e.icy() ? iceFall(e.id, h) : joveFall(h); }
inline double gasShield(const Planet& e, double h) { return e.star() ? sunShield(h) : e.id == 9 ? saturnShield(h) : e.icy() ? iceShield(h) : joveShield(h); }
inline double gasHaste(const Planet& e, double h, bool up) { return e.star() ? sunHaste(h) : e.id == 9 ? saturnHaste(h, up) : e.icy() ? iceHaste(e.id, h, up) : joveHaste(h, up); }
inline double gasSensors(const Planet& e, double h) { return e.star() ? 0 : e.id == 9 ? saturnSensors(h) : e.icy() ? iceSensors(h) : joveSensors(h); }
inline double ringNear(const Planet& e, dvec3 p) { return e.id == 9 ? ringHold(std::hypot(p.x, p.y), p.z) : 0; } // 0-1: na ile statek krąży z pierścieniami

// Osie w danym miejscu: wschód, północ, góra.
struct Frame {
    dvec3 east, north, up;
    explicit Frame(dvec3 p) : up(normalize(p)) {
        dvec3 e = cross({0, 0, 1}, up);
        east = length(e) > 1e-12 ? normalize(e) : dvec3{0, 1, 0}; // na biegunie wschodu nie ma
        north = cross(up, east);
    }
    dvec3 local(dvec3 v) const { return {dot(v, east), dot(v, north), dot(v, up)}; }
};

// Atrapy: proste bryły o prawdziwych wymiarach, żeby było widać skalę. top: szerokość szczytu względem podstawy.
struct Placeholder { const Planet* planet; const char* name; double lat, lon, width, height, top; float color[3]; double away = 0, look = 0; }; // away, look: skąd patrzeć (m, kierunek w stopniach); 0: z południa, z całą bryłą w kadrze
inline Placeholder PLACEHOLDERS[] = {
    {&EARTH, "Rynek Starego Miasta", 52.24978, 21.01217, 0.5, 5, 0.7, {.95f, .35f, .15f}, 15.5, -41},
    {&EARTH, "Pałac Kultury", 52.2319, 21.0067, 60, 237, 0.3, {.85f, .72f, .50f}},
    {&EARTH, "Empire State Building", 40.7484, -73.9857, 60, 443, 0.3, {.55f, .65f, .80f}},
    {&EARTH, "Ujście Amazonki", -0.5, -50.0, 100, 1000, 1.0, {.20f, .75f, .40f}},
    {&EARTH, "Mount Everest", 27.9881, 86.9250, 0, 0, 1, {}}, // góra jest prawdziwa, zostaje sam napis
    // Lądowniki Apollo według zdjęć sondy LRO (LROC, 2016). Same obiekty stawia apollo.hpp.
    {&MOON, "Apollo 11, Morze Spokoju", .67416, 23.47314, 9, 3.2, 1, {}, 21, 305},
    {&MOON, "Apollo 15, Hadley", 26.13239, 3.63330, 9, 3.2, 1, {}, 24, 130},
    {&MOON, "Apollo 17, Taurus-Littrow", 20.1911, 30.7723, 9, 3.2, 1, {}, 24, 250},
    {&MOON, "Apollo 16, Descartes", -8.9734, 15.5011, 9, 3.2, 1, {}, 24, 40},
    {&MOON, "Apollo 12, Ocean Burz", -3.0128, 336.5781, 9, 3.2, 1, {}, 24, 80},
    {&MOON, "Apollo 14, Fra Mauro", -3.64589, 342.52806, 9, 3.2, 1, {}, 24, 280},
    // Mars. Współrzędne łazików Curiosity i Perseverance zastępuje przy starcie bieżące położenie z assets/mars/laziki.txt.
    {&MARS, "Curiosity, krater Gale", -4.82915, 137.38969, 3, 2.2, 1, {}, 9, 200},
    {&MARS, "Perseverance, krater Jezero", 18.43556, 77.23274, 3, 2.2, 1, {}, 9, 60},
    {&MARS, "Olympus Mons, brzeg kaldery", 17.8075, -133.6837, 0, 0, 1, {}, 1, 42},
    {&MARS, "Valles Marineris, urwisko", -12.5001, -74.5663, 0, 0, 1, {}, 1, 44},
    {&MARS, "Viking 1", 22.269, 312.049, 3, 2, 1, {}, 9, 40},
    {&MARS, "Viking 2", 47.668, 134.280, 3, 2, 1, {}, 9, 40},
    {&MARS, "InSight", 4.5024, 135.6234, 3, 1.5, 1, {}, 9, 40},
    {&MARS, "Spirit", -14.5692, 175.4729, 3, 1.5, 1, {}, 9, 40},
    {&MARS, "Opportunity", -1.9462, 354.4734, 3, 1.5, 1, {}, 9, 40},
    // Jowisz: width to wysokość nad chmurami (m), away pochylenie wzroku, look kierunek (stopnie).
    {&JUPITER, "Jowisz, cała tarcza", 4, -75, 1.25e8, 0, 1, {}, -88, 0},
    {&JUPITER, "Wielka Czerwona Plama", -20.2, -49, 1.7e7, 0, 1, {}, -88, 0},
    {&JUPITER, "Ściana Wielkiej Czerwonej Plamy", -24.9245, -44.2098, 1.2e4, 0, 1, {}, 12, 24},
    {&JUPITER, "Równik, nad morzem chmur", -2, -20, 1.5e5, 0, 1, {}, -9, 80},
    {&JUPITER, "Miejsce sondy Galileo", 6.5, -4.4, 4e4, 0, 1, {}, -8, 270},
    {&JUPITER, "Biegun północny, cyklony", 79, -60, 1.4e7, 0, 1, {}, -62, 0},
    {&JUPITER, "Czerwony żar, 1000 barów", -2, -20, -5.7e5, 0, 1, {}, -10, 80},
    {&JUPITER, "Biały żar, 10 tys. barów", -2, -20, -1.375e6, 0, 1, {}, -6, 80},
    {&JUPITER, "Nad oceanem metalicznego wodoru", -2, -20, -8.3e6, 0, 1, {}, -22, 80},
    {&JUPITER, "Środek Jowisza, 41 milionów barów", -2, -20, -71486e3, 0, 1, {}, 6, 8},
    // Słońce: jak przy Jowiszu, width to wysokość nad fotosferą.
    {&SUN, "Słońce, cała tarcza", 6, -8, 2.3e9, 0, 1, {}, -88, 0},
    {&SUN, "Grupa plam większa od Jowisza", 5, 22, 2.4e8, 0, 1, {}, -62, 0},
    {&SUN, "Łuki plazmy nad plamami", 13, 3, 3.5e7, 0, 1, {}, 1, 88},
    {&SUN, "Nad morzem granul", 2, -10, 3.2e6, 0, 1, {}, -16, 60},
    {&SUN, "Strefa konwekcji", 2, -10, -6e7, 0, 1, {}, -14, 60},
    {&SUN, "Tachoklina, kuźnia pola magnetycznego", 2, -10, -1.97e8, 0, 1, {}, -4, 80},
    {&SUN, "Strefa promienista", 2, -10, -3.6e8, 0, 1, {}, -14, 60},
    {&SUN, "Brzeg jądra", 2, -10, -5.35e8, 0, 1, {}, -30, 60},
    {&SUN, "Środek Słońca, 15,7 mln stopni", 2, -10, -695.69e6, 0, 1, {}, 6, 8},
    // Saturn: jak przy Jowiszu; height to przechył kadru w stopniach, bo przy pierścieniach „podłogą” ma być ich płaszczyzna. Zimą 2026 r. Słońce świeci na nie od południa.
    {&SATURN, "Saturn, cała tarcza", -17, -20, 2.05e8, 0, 1, {}, -88, 0},
    {&SATURN, "Nad pierścieniami", -1.55, -30, 5.2e7, -90, 1, {}, -26, 84},
    {&SATURN, "Wewnątrz pierścienia A, bryły lodu", -.0000032, -30, 6.75e7, -90, 1, {}, -8, 92},
    {&SATURN, "Chmury Saturna, pierścienie na niebie", -24, -30, 9e4, 0, 1, {}, 14, 28},
    {&SATURN, "Sześciokąt na biegunie", 77, -30, 2.4e7, 0, 1, {}, -76, 0},
    {&SATURN, "Czerwony żar, 1000 barów", -24, -30, -9.5e5, 0, 1, {}, -10, 80},
    {&SATURN, "Deszcz helu w metalicznym wodorze", -24, -30, -2.7e7, 0, 1, {}, -14, 80},
    {&SATURN, "Środek Saturna", -24, -30, -60262e3, 0, 1, {}, 6, 8},
    // Księżyce Jowisza: height ujemne znaczy punkt widokowy w powietrzu: width m nad gruntem, away pochylenie, look kierunek (stopnie).
    {&IO, "Io, cała tarcza", 5, 35, 7.5e6, -1, 1, {}, -88, 0},
    {&IO, "Loki Patera, jezioro lawy", 11.5, 50, 400, -1, 1, {}, -4, 80},
    {&IO, "Pele, pióropusz 300 km", -15.5, 88, 9e4, -1, 1, {}, 2, 106},
    {&IO, "Prometheus, potoki lawy", -3.2, 204.6, 9000, -1, 1, {}, -8, 30},
    {&IO, "Góry Boösaule, 17 km", -6.6, 88.4, 7000, -1, 1, {}, 2, 42},
    {&IO, "Równina siarkowa, Jowisz nad głową", 5, 22, 1.8, -1, 1, {}, 30, 262},
    {&EUROPA, "Europa, cała tarcza", 5, 70, 6.5e6, -1, 1, {}, -88, 0},
    {&EUROPA, "Conamara, potrzaskany lód", 9.0, 86.2, 350, -1, 1, {}, -5, 262},
    {&EUROPA, "Krater Pwyll", -25.95, 87.9, 5000, -1, 1, {}, -14, 40},
    {&EUROPA, "Grzbiety lodu, zmierzch pod Jowiszem", 14.6, 71, 1.8, -1, 1, {}, 5, 258},
    {&EUROPA, "Gejzer przy Pwyll (możliwy)", -24, 88, 4e4, -1, 1, {}, 6, 334},
    {&GANYMEDE, "Ganimedes, cała tarcza", 5, -150, 1.0e7, -1, 1, {}, -88, 0},
    {&GANYMEDE, "Bruzdy Uruk Sulcus", 3.4, -160, 1200, -1, 1, {}, -9, 320},
    {&GANYMEDE, "Krater Osiris", -39.4, -166.3, 6000, -1, 1, {}, -14, 0},
    {&GANYMEDE, "Brzeg Galileo Regio", 14, -148, 1200, -1, 1, {}, -7, 40},
    {&GANYMEDE, "Lodowe grzbiety, Jowisz nad horyzontem", 9, -78, 700, -1, 1, {}, 3, 90},
    {&GANYMEDE, "Zorza Ganimedesa", 25, 20, 9e5, -1, 1, {}, -34, 0},
    {&CALLISTO, "Kallisto, cała tarcza", 5, -60, 9.0e6, -1, 1, {}, -88, 0},
    {&CALLISTO, "Lodowe iglice", 25, -130.3, 60, -1, 1, {}, -3, 60},
    {&CALLISTO, "Valhalla, środek uderzenia", 11, -56, 9000, -1, 1, {}, -10, 0},
    {&CALLISTO, "Pierścienie Valhalli z wysoka", 14.7, -72, 1.3e6, -1, 1, {}, -55, 90},
    {&CALLISTO, "Krater Burr", 40.6, -134.5, 6000, -1, 1, {}, -14, 0},
    {&IAPETUS, "Japet, cała tarcza", 5, -5, 2.6e6, -1, 1, {}, -88, 0},
    {&IAPETUS, "Grań równikowa", -2.1, -118, 9000, -1, 1, {}, -4, 62},
    {&IAPETUS, "Granica bieli i czerni", 27, -5, 2.2e4, -1, 1, {}, -16, 250},
    {&IAPETUS, "Krater Turgis", 5, -28.4, 1.6e4, -1, 1, {}, -7, 0},
    {&MERCURY, "Merkury, cała tarcza", 12, 0, 8.5e6, -1, 1, {}, -88, 0},
    {&MERCURY, "Basen Caloris z wysoka", 18, 162, 9e5, -1, 1, {}, -50, 0},
    {&MERCURY, "Pająk w kraterze Apollodorus", 28.6, 163.3, 7e4, -1, 1, {}, -36, 0},
    {&MERCURY, "Urwisko Enterprise, planeta się kurczy", -36.75, 77.2, 1.0e4, -1, 1, {}, -12, 263},
    {&MERCURY, "Krater Kuiper i jego promienie", -14.2, 328.7, 9e4, -1, 1, {}, -32, 0},
    {&MERCURY, "Lód w wiecznym cieniu, Prokofjew", 84.4, 62, 1.6e4, -1, 1, {}, -14, 0},
    {&MERCURY, "Wielkie Słońce nad równiną", 6, 125, 1.8, -1, 1, {}, 8, 88},
    {&CERES, "Ceres, cała tarcza", 10, 240, 1.7e6, -1, 1, {}, -88, 0},
    {&CERES, "Krater Occator, białe sole", 17.2, 239.6, 3e4, -1, 1, {}, -34, 0},
    {&CERES, "Cerealia Facula z bliska", 19.3, 239.35, 900, -1, 1, {}, -9, 32},
    {&CERES, "Ahuna Mons, wulkan z solanki", -7.9, 316.4, 3200, -1, 1, {}, -4, 184},
    {&CERES, "Krater Haulani", 3.4, 10.8, 9000, -1, 1, {}, -15, 0},
    {&ENCELADUS, "Enceladus, cała tarcza", -25, 40, 9.5e5, -1, 1, {}, -88, 0},
    {&ENCELADUS, "Gejzery pod słońce", -52, 0, 3.2e4, -1, 1, {}, 2, 180},
    {&ENCELADUS, "Tygrysie pasy z wysoka", -72, 100, 6e4, -1, 1, {}, -34, 190},
    {&ENCELADUS, "Nad szczeliną Damascus", -79.6, 72, 1300, -1, 1, {}, -7, 205},
    {&ENCELADUS, "Saturn nad śniegiem", 6, 52, 300, -1, 1, {}, 16, 264},
    {&URANUS, "Uran, cała tarcza", 30, 0, 9.5e7, 0, 1, {}, -88, 0},
    {&URANUS, "Pierścienie Urana z bliska", 9, 0, 3.6e7, 0, 1, {}, -66, 120},
    {&URANUS, "Nad mgłą Urana", 38, 0, 7e4, 0, 1, {}, -5, 30},
    {&URANUS, "Chmury siarkowodoru, 3 bary", 38, 0, -3.2e4, 0, 1, {}, 2, 30},
    {&URANUS, "Ocean wody i bezładne pole", 38, 0, -8.5e6, 0, 1, {}, -14, 80},
    {&URANUS, "Deszcz diamentów (hipoteza)", 38, 0, -1.6e7, 0, 1, {}, -10, 80},
    {&URANUS, "Środek Urana", 38, 0, -25'553e3, 0, 1, {}, 6, 8},
    {&NEPTUNE, "Neptun, cała tarcza", -22, 0, 9.2e7, 0, 1, {}, -88, 0},
    {&NEPTUNE, "Nad obłokami metanu", -30, 0, 6e4, 0, 1, {}, -8, 60},
    {&NEPTUNE, "Między chmurami Neptuna, 3 bary", -30, 0, -2.6e4, 0, 1, {}, 2, 60},
    {&NEPTUNE, "Ocean wody pod wodorem", -30, 0, -7.5e6, 0, 1, {}, -14, 80},
    {&NEPTUNE, "Diamenty nad jądrem (hipoteza)", -30, 0, -1.55e7, 0, 1, {}, -10, 80},
    {&NEPTUNE, "Środek Neptuna", -30, 0, -24'758e3, 0, 1, {}, 6, 8},
    {&TRITON, "Tryton, cała tarcza", -20, 0, 4.4e6, -1, 1, {}, -88, 0},
    {&TRITON, "Gejzer Hili", -58.4, 33.2, 13000, -1, 1, {}, -14, 36},
    {&TRITON, "Gejzer Mahilani", -51.6, 357.4, 11000, -1, 1, {}, -12, 50},
    {&TRITON, "Teren jak skórka melona", 12, 350, 16000, -1, 1, {}, -20, 30},
    {&TRITON, "Neptun nad czapą lodową", -64, 25, 700, -1, 1, {}, 13, 333},
    {&VENUS, "Wenus, cała tarcza", 10, 0, 1.6e7, -1, 1, {}, -88, 0},
    {&VENUS, "Nad oceanem chmur", 12, 40, 7.6e4, -1, 1, {}, -7, 90},
    {&VENUS, "Między piętrami chmur, 55 km", 12, 40, 5.55e4, -1, 1, {}, 2, 90},
    {&VENUS, "Góry Maxwella, 11 km", 63.6, 2.4, 1500, -1, 1, {}, 3, 12},
    {&VENUS, "Wulkan Maat Mons, 8 km", -0.2, 194.5, 1500, -1, 1, {}, 3, 10},
    {&VENUS, "Miejsce lądowania Wenery 13", -7.5, 303, 1.8, -1, 1, {}, -14, 40},
    {&VENUS, "Kanion Diana", -16.2, 154.5, 2500, -1, 1, {}, -7, 15},
    {&TITAN, "Tytan, cała tarcza", 15, 0, 8.5e6, -1, 1, {}, -88, 0},
    {&TITAN, "Mgła Tytana pod słońce", -20, 0, 3.2e6, -1, 1, {}, -88, 0},
    {&TITAN, "Brzeg Morza Krakena", 63.95, 33.05, 900, -1, 1, {}, -6, 315},
    {&TITAN, "Morze Ligeia, metan jak lustro", 78.45, 137.3, 500, -1, 1, {}, -6, 45},
    {&TITAN, "Wydmy Shangri-La", -8, 195, 700, -1, 1, {}, -8, 80},
    {&TITAN, "Miejsce lądowania Huygensa", -10.3, 167.7, 1.8, -1, 1, {}, -9, 60},
    {&TITAN, "Krater Selk, cel sondy Dragonfly", 5.6, 161, 9000, -1, 1, {}, -14, 0},
    {&IAPETUS, "Oko Japeta", 0, 0, 260, -1, 1, {}, 5, 0},   // miejsce wpisuje aimMonolith
    // Pluton: Słońce stoi teraz 60 stopni nad równikiem, więc na północy trwa dzień polarny, a na południu noc.
    {&PLUTO, "Pluton, cała tarcza", 28, 175, 3.4e6, -1, 1, {}, -88, 0},
    {&PLUTO, "Brzeg serca, góry al-Idrisi", 35.5, 160.5, 3500, -1, 1, {}, -9, 262},
    {&PLUTO, "Ślady ciekłego azotu", 40, 169, 1.6e5, -1, 1, {}, -50, 200},
    {&PLUTO, "Góry Tenzinga, 6 km lodu", -12.2, 177.2, 2500, -1, 1, {}, -3, 195},
    {&PLUTO, "Wright Mons, lodowy wulkan", -16.8, 173.6, 1.6e4, -1, 1, {}, -13, 185},
    {&PLUTO, "Ostrza Tartarus Dorsa", 13, 232, 1200, -1, 1, {}, -9, 205},
    {&PLUTO, "Charon nad horyzontem", 22, 62, 700, -1, 1, {}, 9, 255},
    {&PLUTO, "Mgła Plutona pod słońce", -60, 0, 1.5e6, -1, 1, {}, -88, 0},
    {&CHARON, "Charon, cała tarcza", 25, 5, 1.7e6, -1, 1, {}, -88, 0},
    {&CHARON, "Wielki kanion Charona", 13.2, -20.5, 3500, -1, 1, {}, -5, 58},
    {&CHARON, "Kubrick Mons, góra w fosie", 6.6, 30.8, 5500, -1, 1, {}, -14, 180},
    {&CHARON, "Góry Clarke'a", -1.9, 7.1, 5000, -1, 1, {}, -12, 180},
    {&CHARON, "Neverland, czerwony biegun", 70, 40, 9e4, -1, 1, {}, -28, 5},
    {&CHARON, "Pluton nad Charonem", 14, 64, 400, -1, 1, {}, 12, 262},
};

// Monolit. W powieści Clarke'a stoi na Japecie, pośrodku białego owalu, i ma ok. 2 km; w filmie Kubricka pierwszy (3,4 m) wykopano w kraterze Tycho na Księżycu. Proporcje 1:4:9. Nie ma go na liście miejsc ani na podpisach.
struct Monolith { const Planet* planet; double lat, lon, yaw, tall; };
inline constexpr double EYE_LAT = 8.4, EYE_LON = 71.5; // Oko Japeta; te same liczby (jako wektor) w galilean.frag
inline const Monolith MONOLITHS[] = {{&IAPETUS, EYE_LAT, EYE_LON, 72, 2000}, {&MOON, -43.36, -10.86, 24, 3.4}};
inline std::vector<uint8_t> iapetusIce; // 512x256: ile lodu jest w okolicy; od tego zależy barwa głazów pod nogami
inline double monolithFar(const Planet& e, dvec3 p) { double d = 1e30; for (auto& m : MONOLITHS) if (m.planet == &e && e.terrain) { const dvec3 q = e.point(m.lat, m.lon); d = std::min(d, length(normalize(q) * (e.radius + e.ground(q) + m.tall / 2) - p)); } return d; }
