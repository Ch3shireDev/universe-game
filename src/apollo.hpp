#pragma once
inline double roverYaw[2]{139, -10}; // dokąd zwrócone są Curiosity i Perseverance; z assets/mars/laziki.txt
// Co zostało na lądowiskach Apollo. Położenia lądowników, stacji ALSEP i łazików: zdjęcia LRO (LROC, tabela z 2016 r.), błąd do kilku metrów.
// Flagi, plecaki i lustra stoją w przybliżeniu, według opisów misji. Modele: tools/fetch_apollo.py.
#include <array>
#include <string_view>
#include <vector>
#include "world.hpp"
struct Relic { int site, model; double lat, lon, yaw, east = 0, north = 0; }; // model: 0 lądownik, 1 łazik, 2 flaga, 3 flaga leżąca, 4 ALSEP, 5 lustro laserowe, 6 plecaki i torby; east, north: przesunięcie w metrach
inline constexpr Relic RELICS[] = {
    {11, 0, .67416, 23.47314, 180}, {11, 3, .67416, 23.47314, 300, -6.5, 5.5}, {11, 6, .67416, 23.47314, 20, -5, -3.5}, {11, 5, .67322, 23.47315, 90, 0, 4.5}, {11, 4, .67322, 23.47315, 90},
    {12, 0, -3.0128, 336.5781, 180}, {12, 2, -3.0128, 336.5781, 30, -9, 4}, {12, 6, -3.0128, 336.5781, 70, -5, -3}, {12, 4, -3.0098, 336.5751, 0},
    {14, 0, -3.64589, 342.52806, 180}, {14, 2, -3.64589, 342.52806, 100, -8, -6}, {14, 6, -3.64589, 342.52806, 140, -5, 3}, {14, 4, -3.64419, 342.52232, 0}, {14, 5, -3.64419, 342.52232, 90, -30, 0},
    {15, 0, 26.13239, 3.63330, 180}, {15, 1, 26.13174, 3.63803, 170}, {15, 2, 26.13239, 3.63330, 60, 4, 11}, {15, 6, 26.13239, 3.63330, 10, -5, -4}, {15, 4, 26.13406, 3.62991, 0}, {15, 5, 26.13406, 3.62991, 160, -12, -14},
    {16, 0, -8.9734, 15.5011, 180}, {16, 1, -8.9729, 15.5037, 185}, {16, 2, -8.9734, 15.5011, 20, -4, 12}, {16, 6, -8.9734, 15.5011, 200, -5, 3}, {16, 4, -8.9759, 15.4986, 0},
    {17, 0, 20.1911, 30.7723, 180}, {17, 1, 20.1896, 30.7769, 180}, {17, 2, 20.1911, 30.7723, 150, 5, 10}, {17, 6, 20.1911, 30.7723, 260, -5, -3}, {17, 4, 20.1923, 30.7655, 0},
    // Mars (od numeru 20): 7 Curiosity, 8 Perseverance, 9 InSight, 10 Viking, 11 Spirit i Opportunity, 12 śmigłowiec Ingenuity. Łaziki jeżdżące mają szerokość 0: miejsce bierze się z PLACEHOLDERS.
    {20, 7, 0, 0, 0}, {21, 8, 0, 0, 0}, {21, 12, 18.4517, 77.3295, 40}, {22, 10, 22.269, 312.049, 55}, {23, 10, 47.668, 134.280, 210}, {24, 9, 4.5024, 135.6234, 90}, {25, 11, -14.5692, 175.4729, 40}, {26, 11, -1.9462, 354.4734, 300}};
inline const Planet& relicWorld(const Relic& r) { return r.site < 20 ? MOON : MARS; }
inline dvec3 relicAt(const Relic& r) { const Planet& W = relicWorld(r); if (!W.terrain) return {}; double la = r.lat, lo = r.lon; if (r.model == 7 || r.model == 8) for (auto& q : PLACEHOLDERS) if (std::string_view(q.name).starts_with(r.model == 7 ? "Curiosity" : "Perseverance")) la = q.lat, lo = q.lon;
    const dvec3 p = W.point(la, lo); const Frame f(p); const dvec3 q = normalize(p + f.east * r.east + f.north * r.north); double low = W.ground(q); if (const double k = r.model == 1 || r.model >= 7 ? 1.05 : 0; k > 0) { double sum = 0; for (int c = 0; c < 4; c++) sum += W.ground(normalize(p + f.east * (r.east + (c & 1 ? k : -k)) + f.north * (r.north + (c & 2 ? k : -k)))) / 4; return q * (W.radius + sum - .03); } // stoją na nachylonej płaszczyźnie: relicLean
    const double w = r.model == 0 ? 3.1 : r.model == 1 || r.model >= 7 ? 1.1 : 0; // najniższa z podpór dotyka gruntu, reszta trochę się zapada
    if (w > 0) { double sum = 0; for (int k = 0; k < 4; k++) { const double g = W.ground(normalize(p + f.east * (r.east + (k & 1 ? w : -w)) + f.north * (r.north + (k & 2 ? w : -w)))); low = std::min(low, g); sum += g / 4; } low = std::max(low, sum - .25); } return q * (W.radius + low - .02); }
inline const std::vector<dvec3>& relicPlaces() { static const std::vector<dvec3> v = [] { std::vector<dvec3> o; for (auto& r : RELICS) o.push_back(relicAt(r)); return o; }(); return v; }
// Nachylenie gruntu pod każdą rzeczą: wschód, północ.
inline const std::vector<std::array<float, 2>>& relicLean() { static const auto v = [] { std::vector<std::array<float, 2>> o; const auto& at = relicPlaces(); for (size_t i = 0; i < at.size(); i++) { const Relic& r = RELICS[i]; const Planet& W = relicWorld(r); if (!W.terrain || (r.model != 1 && r.model < 7)) { o.push_back({0, 0}); continue; } const Frame f(at[i]); const double k = 1.05; auto g = [&](double e, double n) { return W.ground(normalize(at[i] + f.east * e + f.north * n)); }; o.push_back({float((g(-k, -k) + g(-k, k) - g(k, -k) - g(k, k)) / (4 * k)), float((g(-k, -k) + g(k, -k) - g(-k, k) - g(k, k)) / (4 * k))}); } return o; }(); return v; }
