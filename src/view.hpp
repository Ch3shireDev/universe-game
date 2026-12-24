#pragma once
// Przełożenie stanu lotu na dane shadera i napisy na ekranie.
#include <array>
#include "render.hpp"
#include "sky.hpp"
#include "terrain.hpp"
#include "city.hpp"
#include "ride.hpp"
#include "crowd.hpp"
#include "voyage.hpp"
#include "dust.hpp"
#include "climate.hpp"

inline std::string fmt(const char* f, double v) {
    char b[64]; std::snprintf(b, sizeof b, f, v);
    std::string s = b; std::replace(s.begin(), s.end(), '.', ','); return s;
}
inline std::string distanceText(double m) { return m < 1000 ? fmt(m < 100 ? "%.1f m" : "%.0f m", m) : fmt(m < 1e5 ? "%.1f km" : "%.0f km", m / 1000); }

inline constexpr double TAN_HALF_FOV = 0.5206; // pionowo 55 stopni, szeroki ekran widzi więcej na boki

// Obiektywy: nazwa, ile szerzej rysujemy obraz i jak mocno szkło go wygina. Środek kadru ma w dwóch pierwszych prawie tę samą skalę.
struct Look { const char* name; double wide; float bend; };
inline constexpr Look LOOKS[] = {{"zwykła kamera", 1.10, .12f}, {"kamera nasobna", 1.30, .35f}, {"zdjęcie makiety", .62, 0}, {"bez obiektywu", 1, 0}};
// Gdzie na ekranie ląduje punkt obrazu -1..1 po wygięciu przez szkło; odwrotność bent() z final.comp.
inline void lensPoint(const Uniforms& u, double& x, double& y) {
    const double k = u.ty / u.tx, a = u.bend, top = 1 + a * (1 + k * k); double X = x * top, Y = y * top;
    for (int i = 0; i < 12; i++) { double s = 1 + a * (X * X + Y * Y * k * k); X = (X + x * top / s) / 2; Y = (Y + y * top / s) / 2; } x = X; y = Y;
}

inline double sunHeight(const Flight& f, const Sky& sky) { return std::asin(std::clamp(dot(f.up(), sky.sun(*HERE)), -1., 1.)) * 180 / std::numbers::pi; } // stopnie nad horyzontem

// Wiatr i cyklony. Układy pogody wynikają z samej daty; drobne kłęby płyną z wiatrem od początku lotu.
inline void addClouds(Uniforms& u, const Sky& sky, const Flight& f) {
    const double days = sky.days + 22; // przesunięcie dobrane tak, żeby na starcie nad Warszawą świeciło Słońce między obłokami, jak na zdjęciach Rynku
    const double M = 1 << 20;
    auto wrap = [&](double x) { x = std::fmod(x, M); return x < 0 ? x + M : x; };
    auto shift = [&](dvec3 v) { return f3({wrap(f.pos.x + v.x), wrap(f.pos.y + v.y), wrap(f.pos.z + v.z)}); };
    u.drift = shift(sky.blown); u.drift2 = shift(sky.blown2);
    u.day = float(std::fmod(days, 8000));
    for (int i = 0; i < 28; i++) {
        const bool tropical = i < 7; const double life = tropical ? 11 : 7, a = days / life + i * .618034, k = std::floor(a), age = a - k;
        auto rnd = [&](int n) { double x = std::sin(k * 12.9898 + i * 78.233 + n * 37.719) * 43758.5453; return x - std::floor(x); };
        const double side = i % 2 ? 1 : -1, bend = age * age;
        double lat = side * (tropical ? 9 + 6 * rnd(0) + 16 * bend : 38 + 20 * rnd(0) + 8 * age), lon = 360 * rnd(1) + (tropical ? -45 * age + 45 * bend : 60 * age);
        double power = std::pow(std::sin(std::numbers::pi * age), .7) * (.55 + .45 * rnd(2));
        dvec3 c = EARTH.point(lat, lon) * (1 / EARTH.radius);
        float* s = u.storms[i]; s[0] = float(c.x); s[1] = float(c.y); s[2] = float(c.z);
        float* e = u.storms2[i]; e[0] = float(tropical ? 330 + 250 * rnd(3) : 750 + 750 * rnd(3)); e[1] = float(power); e[2] = tropical && power > .55 ? .10f : 0;
    }
}

inline Uniforms makeView(const Planet& planet, const AirTables* air, const Sky& sky, const Flight& f, int W, int H, int look = 3, double stretch = 1) {
    Uniforms u{}; u.look = look; u.bend = LOOKS[look].bend;
    const Frame fr(f.pos);
    const double h = planet.altitude(f.pos), R = planet.level(f.pos);
    dvec3 fwd = f.forward(), right = f.right(), up = cross(right, fwd);
    u.right = f3(fr.local(right)); u.up = f3(fr.local(up)); u.fwd = f3(fr.local(fwd));
    u.ty = float(TAN_HALF_FOV * LOOKS[look].wide * stretch); u.tx = u.ty * float(W) / float(H);
    u.R = float(R); u.res[0] = W; u.res[1] = H; u.h = float(h); u.cc = float(h * (h + 2 * R)); u.groundH = float(planet.ground(f.pos));
    u.axis[0] = f3(fr.local({1, 0, 0})); u.axis[1] = f3(fr.local({0, 1, 0})); u.axis[2] = f3(fr.local({0, 0, 1}));
    {   // Miejsce kamery na ścianie sześcianu i przelicznik metrów na kratki poziomu 24, dla cieni blisko kamery.
        glsl::Spot s = Terrain::spot(fr.up); const double n = 1 << 24, d = 1e-5;
        double fx = (s.x + double(s.fx)) / (1u << 30) * n, fy = (s.y + double(s.fy)) / (1u << 30) * n;
        u.camFace = s.face; u.camX = uint32_t(fx); u.camY = uint32_t(fy); u.camFx = float(fx - u.camX); u.camFy = float(fy - u.camY);
        dvec3 a = fr.local(Terrain::direction(s.face, fx / n + d, fy / n) - Terrain::direction(s.face, fx / n - d, fy / n)) * (R / (2 * d * n));
        dvec3 b = fr.local(Terrain::direction(s.face, fx / n, fy / n + d) - Terrain::direction(s.face, fx / n, fy / n - d)) * (R / (2 * d * n));
        double det = a.x * b.y - a.y * b.x;
        u.camInv[0] = float(b.y / det); u.camInv[1] = float(-b.x / det); u.camInv[2] = float(-a.y / det); u.camInv[3] = float(a.x / det);
    }
    addClouds(u, sky, f);
    {   // burze na Marsie: potrzebne także z daleka, bo widać je na tarczy
        const MarsWeather w(sky.days); u.dust[0] = float(w.haze); u.dust[1] = planet.id == 2 ? float(w.above(fr.up, h)) : 0; u.dust[2] = float(w.n); u.dust[3] = planet.id == 2 ? float(w.wind(fr.up, dot(fr.up, sky.sun(planet)))) : 0;
        for (int i = 0; i < w.n; i++) { const auto& s = w.storm[i]; u.dustAt[i][0] = float(s.at.x); u.dustAt[i][1] = float(s.at.y); u.dustAt[i][2] = float(s.at.z); u.dustIs[i][0] = float(s.radius); u.dustIs[i][1] = float(s.tau); u.dustGo[i][0] = float(s.go.x); u.dustGo[i][1] = float(s.go.y); u.dustGo[i][2] = float(s.go.z); }
    }
    const dvec3 sun = sky.sun(planet); if (!planet.air || planet.gas() || planet.veiled()) air = nullptr; // Jowisz ma własne powietrze w gas.glsl
    u.world = planet.id; u.host = Planet::hostId(planet.id); u.plots = std::min(glsl::plotMany[planet.id], 8); u.plotFrom = glsl::plotFrom[planet.id]; for (int i = 0; i < u.plots; i++) { const auto& q = glsl::plots[size_t(u.plotFrom + i)]; u.plot[i][0] = int(q.face); u.plot[i][1] = q.x; u.plot[i][2] = q.y; u.plot[i][3] = q.low; u.plotInfo[i][0] = float(q.level); u.plotInfo[i][1] = q.unit; }
    if (planet.id) { const auto& at = relicPlaces(); double best = 3000; int site = 0; for (size_t i = 0; i < at.size(); i++) if (relicWorld(RELICS[i]).id == planet.id) if (const double d = length(at[i] - f.pos); d < best) best = d, site = RELICS[i].site;
        for (size_t i = 0; i < at.size(); i++) if (site && RELICS[i].site == site) { const int m = RELICS[i].model, k = m == 0 || m == 7 || m == 8 || m == 11 ? 0 : m == 4 ? 1 : m == 1 ? 2 : -1; if (k < 0) continue; const F3 p = f3(fr.local(at[i] - f.pos)); u.camp[k][0] = p.x; u.camp[k][1] = p.y; u.camp[k][2] = p.z; u.camp[k][3] = 1; if (m >= 7) { const double y = radians(m == 7 ? roverYaw[0] : m == 8 ? roverYaw[1] : RELICS[i].yaw); u.camp[1][0] = float(std::sin(y)); u.camp[1][1] = float(std::cos(y)); } } }
    if (planet.id == 10 && !iapetusIce.empty()) { const dvec3 n = fr.up; const int y = std::clamp(int((.5 - std::asin(n.z) / std::numbers::pi) * 256), 0, 255), x = int((std::atan2(n.y, n.x) / (2 * std::numbers::pi) + .5) * 512) & 511; u.camp[0][3] = iapetusIce[size_t(y * 512 + x)] / 255.f; }
    int order[WORLD_COUNT]; double away[WORLD_COUNT]; for (int k = 0; k < WORLD_COUNT; k++) order[k] = k, away[k] = length(sky.other(planet, *WORLDS[k]) - f.pos); std::sort(order, order + WORLD_COUNT, [&](int a, int b) { return away[a] > away[b]; });
    for (int m = 0, n = 0; m < WORLD_COUNT; m++) if (const int k = order[m]; k != planet.id) { // pozostałe ciała na niebie, od najdalszego: bliższe zasłaniają dalsze
        const Planet& o = *WORLDS[k]; u.otherId[n] = k; u.other[n] = f3(fr.local(sky.other(planet, o) - f.pos)); u.otherR[n] = float(o.radius + o.datum); const dvec3 unit[3]{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}; for (int i = 0; i < 3; i++) u.otherAx[n * 3 + i] = f3(fr.local(sky.fromStars(sky.toStars(unit[i], o), planet))); n++;
    }
    u.sunSize = planet.star() ? 1.f : float(149'597'870'700. / length(sky.sunStars() - sky.place(planet)));
    if (planet.gas()) { // Z daleka elipsoida, z bliska kula o promieniu z tego miejsca: inaczej poziom chmur byłby pochylony względem ciążenia o 3,7 stopnia.
        const double far = MarsWeather::smooth(4e6, 5e7, h), k = 1 + (planet.squash - 1) * far, s = fr.up.z, m = 1 + (k * k - 1) * s * s; u.R = float(R); u.gas[0] = float(m * h * (h + 2 * R)); u.gas[1] = float(k); u.gas[2] = float(R * std::sqrt(m)); }
    if (planet.gas()) { if (planet.id == 9 || planet.icy()) { const double rc = std::hypot(f.pos.x, f.pos.y), hi = std::floor(rc / 65536) * 65536; u.ring[0] = float(hi); u.ring[1] = float(rc - hi); u.ring[2] = float(f.pos.z); u.ring[3] = float(ringNear(planet, f.pos)); } u.core = f3(f.pos * 1e-6); u.sense = float(gasSensors(planet, planet.column(f.pos))); }
    u.gas[3] = float(std::fmod((sky.days + sky.ahead) / 2.4, 1.)); u.spotTurn = float(std::fmod((sky.days + sky.ahead) / 6, 1.) * 2 * std::numbers::pi);
    u.season = float(sun.z / .398);
    u.sun = f3(fr.local(sun)); u.starE = f3(sky.toStars(fr.east, planet)); u.starN = f3(sky.toStars(fr.north, planet)); u.starU = f3(sky.toStars(fr.up, planet));
    {   // Mapa cienia drzew: kwadrat przed kamerą, przesuwany o całe piksele, żeby brzegi cieni nie migotały.
        const double span = 170, texel = 2 * span / 2048; const dvec3 X = normalize(cross({0, 0, 1}, sun)), Y = cross(sun, X), c = f.pos + (fwd - fr.up * dot(fwd, fr.up)) * (span * .55);
        auto off = [&](dvec3 a) { return float(std::round(dot(c, a) / texel) * texel - dot(f.pos, a)); };
        u.lightX = f3(fr.local(X)); u.lightY = f3(fr.local(Y)); u.lightOff[0] = off(X); u.lightOff[1] = off(Y); u.lightSpan = float(span);
        const double wide = 1100, step = 2 * wide / 3072, down = std::max(0., planet.clearance(f.pos)), reach = std::min(wide * .7 + down * .6, 6000.); // dalsza mapa: środek na ziemi przed kamerą
        const dvec3 c2 = f.pos + (fwd - fr.up * dot(fwd, fr.up)) * reach - fr.up * down; auto off2 = [&](dvec3 a) { return float(std::round(dot(c2, a) / step) * step - dot(f.pos, a)); };
        u.farOff[0] = off2(X); u.farOff[1] = off2(Y); u.farSpan = float(wide);
    }
    u.cities = &planet == &EARTH ? int(cities.size()) : 0;
    for (int i = 0; i < u.cities; i++) { const City& c = cities[size_t(i)]; u.city[i] = {f3(fr.local(c.origin - f.pos)), f3(fr.local(c.axes->east)), f3(fr.local(c.axes->north)), f3(fr.local(c.axes->up)), float(c.half)}; }
    for (auto& c : cities) if (&planet == &EARTH && !c.clear.empty()) { const dvec3 q = c.at(oldtown::MIDDLE[0], oldtown::MIDDLE[1], c.height(oldtown::MIDDLE[0], oldtown::MIDDLE[1])); u.oldTown = f3(fr.local(q - f.pos)); u.oldAxis = f3(fr.local(c.axes->east * .755 + c.axes->north * .656)); u.oldOn = 1; }
    u.sunSeen = {1, 1, 1};
    if (planet.star()) u.sunSeen = {0, 0, 0}; else if (planet.moonlet()) { const Planet& J = hostOf(planet); const dvec3 c = sky.other(planet, J) - f.pos; const double far = length(c), apart = std::acos(std::clamp(dot(c * (1 / far), sun), -1., 1.)); const float s = float(std::clamp((apart - std::asin(std::min(J.radius / far, 1.))) / .0018 + .5, 0., 1.)); u.sunSeen = {s, s, s}; } // zaćmienie: raz na obieg księżyc wchodzi w cień Jowisza
    if (planet.veiled()) { const float k = float(planet.id == 16 ? MarsWeather::smooth(62e3, 88e3, h) : MarsWeather::smooth(120e3, 330e3, h)); u.sunSeen = {u.sunSeen.x * k, u.sunSeen.y * k, u.sunSeen.z * k}; } // z dołu tarczy Słońca nie widać
    if (air) {
        const Atmosphere& a = air->air; Rgb s = air->sun(h, dot(sun, fr.up));
        u.air = 1; u.Rt = float(air->Rt); u.top = float(a.top); u.sunSeen = {float(s.r), float(s.g), float(s.b)};
        u.rayleigh = {float(a.rayleigh.r), float(a.rayleigh.g), float(a.rayleigh.b)}; u.ozone = {float(a.ozone.r), float(a.ozone.g), float(a.ozone.b)};
        u.hazeExt = float(a.haze); u.hazeScatter = float(a.haze * a.hazeAlbedo);
    }
    for (const Placeholder& p : PLACEHOLDERS) {
        if (p.planet != &planet) continue;
        if (p.height == 0 || planet.id || cityAt(planet.point(p.lat, p.lon))) continue; // prawdziwy budynek zastępuje atrapę
        dvec3 base = planet.point(p.lat, p.lon); Frame a(base); base = a.up * (R + planet.ground(base));
        double hw = p.width / 2, below = p.width * .3 + .3; // fundament: grunt pod podstawą nie jest równy
        u.box[u.boxes++] = {f3(fr.local(base - f.pos)), float(hw), f3(fr.local(a.east)), float(p.height), f3(fr.local(a.north)), float(p.top),
                            f3(fr.local(a.up)), float(below), {p.color[0], p.color[1], p.color[2]}, float(std::hypot(p.width, p.height))};
    }
    for (const Monolith& m : MONOLITHS) if (m.planet == &planet && planet.terrain && u.boxes < 8) { // barwa ujemna: rysuje go osobny kod w scene.comp
        dvec3 base = normalize(planet.point(m.lat, m.lon)); const Frame a(base); base = base * (R + planet.ground(base)); if (length(base - f.pos) > m.tall * 4000) continue; const double y = radians(m.yaw), hw = m.tall * 2 / 9; const dvec3 wide = a.east * std::cos(y) - a.north * std::sin(y), thin = a.north * std::cos(y) + a.east * std::sin(y);
        u.box[u.boxes++] = {f3(fr.local(base - f.pos)), float(hw), f3(fr.local(wide)), float(m.tall), f3(fr.local(thin * 4)), 1.f, f3(fr.local(a.up)), float(m.tall * .3), {-1, float(m.tall), 0}, float(m.tall * 1.1)}; }
    return u;
}

inline void addLabels(Uniforms& u, Text& text, const Planet& planet, const Flight& f, int W, int H) {
    if (!planet.gas() || u.h > 0) for (int n = 0; n < WORLD_COUNT - 1; n++) if (WORLDS[u.otherId[n]]->open() && !(WORLDS[u.otherId[n]]->moonlet() && std::hypot(u.other[n].x, u.other[n].y, u.other[n].z) > 2e10)) {   // nazwy pozostałych ciał obok ich tarcz
        const float px = 20.f * H / 1080; const F3& o = u.other[n]; auto d3 = [&](const F3& a) { return double(o.x) * a.x + double(o.y) * a.y + double(o.z) * a.z; }; const double z = d3(u.fwd), far = std::sqrt(double(o.x) * o.x + double(o.y) * o.y + double(o.z) * o.z), D = u.R + u.h, dip = -std::sqrt(std::max(0., double(u.h) * (u.h + 2. * u.R))) / D;
        if (z > 0 && o.z / far > dip) { double x = d3(u.right) / z / u.tx, y = d3(u.up) / z / u.ty + u.otherR[n] / far / u.ty; if (std::abs(x) < 1 && std::abs(y) < 1) { lensPoint(u, x, y); text.add(u, std::string(WORLDS[u.otherId[n]]->name) + "  " + (far < 2e9 ? distanceText(far - u.otherR[n]) : fmt("%.0f mln km", far / 1e9)), int((x + 1) / 2 * W), std::max(0, int((1 - y) / 2 * H - px * 1.8)), px, .8f, 1); } }
    }
    const float px = 20.f * H / 1080;
    if (planet.id == 2) for (int i = 0; i < int(u.dust[2]); i++) {   // burze: napis nad środkiem, dopóki jest się na zewnątrz
        const dvec3 c{u.dustAt[i][0], u.dustAt[i][1], u.dustAt[i][2]}, v = c * (planet.radius + 45e3) - f.pos; const double dist = length(v), z = dot(v, f.forward()); if (z <= 0 || length(f.up() - c) * planet.radius < u.dustIs[i][0]) continue;
        double sx = dot(v, f.right()) / z / u.tx, sy = dot(v, cross(f.right(), f.forward())) / z / u.ty; if (std::abs(sx) > 1 || std::abs(sy) > 1) continue; lensPoint(u, sx, sy); const dvec3 d = v * (1 / dist); const double b = dot(f.pos, d); if (std::sqrt(std::max(0., dot(f.pos, f.pos) - b * b)) < planet.radius && b < 0 && -b < dist) continue;
        text.add(u, "Burza pyłowa  " + distanceText(dist), int((sx + 1) / 2 * W), std::max(0, int((1 - sy) / 2 * H - px * 1.6)), px, .75f, 1);
    }
    std::vector<std::array<int, 3>> taken; // x, y, połowa szerokości
    for (const Placeholder& p : PLACEHOLDERS) {
        if (p.planet != &planet || std::string_view(p.name).starts_with("Oko") || (planet.gas() && (planet.altitude(f.pos) < 0 || p.width < 0 || planet.id != 3 || std::string_view(p.name).starts_with("Jowisz") || std::string_view(p.name).starts_with("Równik") || std::string_view(p.name).starts_with("Słońce")))) continue; // pod chmurami nic nie widać, a dwa punkty to tylko miejsca do patrzenia
        const bool spot = planet.id == 3 && std::string_view(p.name).starts_with("Wielka"); dvec3 v = spot ? planet.point(-20.2, -49) : planet.point(p.lat, p.lon); v = normalize(v) * (planet.level(v) + (planet.gas() ? 0 : planet.ground(v)) + p.height * 1.05) - f.pos;
        double dist = length(v), z = dot(v, f.forward());
        if (z <= 0) continue;
        double sx = dot(v, f.right()) / z / u.tx, sy = dot(v, cross(f.right(), f.forward())) / z / u.ty;
        if (std::abs(sx) > 1 || std::abs(sy) > 1) continue;
        lensPoint(u, sx, sy);
        // Przygaszony napis: miejsce jest po drugiej stronie planety.
        dvec3 d = v * (1 / dist); double b = dot(f.pos, d), closest = std::sqrt(std::max(0., dot(f.pos, f.pos) - b * b));
        bool hidden = closest < planet.radius * (planet.gas() ? .97 : 1) && b < 0 && -b < dist;
        int x = int((sx + 1) / 2 * W), y = std::max(0, int((1 - sy) / 2 * H - px * 1.6));
        std::string t = std::string(p.name) + "  " + distanceText(dist);
        int half = int(text.font.width(t, px) / 2 + px);
        bool clash = false; // z daleka miejsca zlewają się w jeden punkt, zostaje pierwszy napis
        for (auto& o : taken) clash |= std::abs(o[0] - x) < o[2] + half && std::abs(o[1] - y) < int(px * 1.5f);
        if (clash) continue;
        taken.push_back({x, y, half});
        text.add(u, t, x, y, px, hidden ? .4f : .95f, 1);
    }
}

// Licencja ODbL wymaga podpisu, gdy na ekranie jest miasto z OpenStreetMap.
inline void addCredit(Uniforms& u, Text& text, const Flight& f, int W, int H) {
    if (HERE != &EARTH) return; for (auto& c : cities) if (length(c.origin - f.pos) < 40'000) { const float px = 17.f * H / 1080; const std::string t = "Mapa miasta © autorzy OpenStreetMap"; text.add(u, t, W - int(text.font.width(t, px)) - int(px * 1.6f), H - int(px * 2.f), px, .75f); return; }
}

// Pogoda wokół kamery i to, co z niej trafia do shaderów. force: wymuszony opad (mm/h) i wiatr (m/s) do prób, -1: z klimatu.
struct Conditions {
    Weather now; double travel = 0, clock = 0; bool any = false; double forceRain = -1, forceWind = -1;
    // vel: prędkość kamery w osiach planety; dt < 0: od razu, bez wygładzania. Zwraca, ile wody jest na ziemi (0..1).
    float apply(Uniforms& u, const float (&map)[4], float cover, const Planet& e, const Flight& f, const Sky& sky, dvec3 vel, double dt) {
        double falling; u.late = float(lateSeason(sky.days, &falling)); const double north = f.pos.z >= 0 ? 1 : -1; u.fallSign = float(std::clamp(falling * north * 2, 0., 1.)); u.sky2[1] = 1; if (e.id) { any = false; return 1; }
        Weather w = weatherAt(e, f.pos, sky.days, map, cover); if (forceRain >= 0) w.rain = forceRain; if (forceWind >= 0) { w.wind = forceWind; w.blow = w.snow * std::clamp((w.wind - 9) / 14, 0., 1.) * std::exp(-e.clearance(f.pos) / 250) * (w.temp < -1); }
        const double k = dt < 0 || !any ? 1 : 1 - std::exp(-dt / 1.5); any = true; for (auto m : {&Weather::temp, &Weather::wind, &Weather::rain, &Weather::snow, &Weather::cover, &Weather::fog, &Weather::leaf, &Weather::blow, &Weather::chill}) now.*m += (w.*m - now.*m) * k;
        clock += std::max(dt, 0.); const double gust = 1 + .28 * Weather::pulse(clock, .37), curtain = 1 + .35 * Weather::pulse(clock, .23), white = 1 - MarsWeather::smooth(.2, 2, now.temp), drop = 1.3 * white + 8.5 * (1 - white);
        const double lat = std::asin(std::clamp(f.up().z, -1., 1.)), a = .7 * std::sin(sky.days * 1.7) + (std::abs(lat) < .42 ? std::numbers::pi : 0), near = .55 + .45 * std::clamp(e.clearance(f.pos) / 60, 0., 1.); const Frame fr(f.pos); const dvec3 v = fr.local(vel), rel = dvec3{std::cos(a) * now.wind * gust * near, std::sin(a) * now.wind * gust * near, -drop} - v;
        travel = std::fmod(travel + length(rel) * std::max(dt, 0.), 4096); u.fall = f3(rel);
        u.sky1[0] = float(now.snow); u.sky1[1] = float(now.rain * curtain * (1 - white)); u.sky1[2] = float(now.rain * curtain * white * 1.4); u.sky1[3] = float(now.wind); u.sky2[0] = float(now.blow * gust); u.sky2[1] = float(now.leaf); u.chill = float(now.chill); u.sky2[2] = float(travel);
        const float t = map[2] - glsl::LAPSE * float(std::max(e.ground(f.pos), 0.)); u.sky2[3] = u.fallSign * glsl::ramp1(t, 5, 7.5f) * (1 - glsl::ramp1(t, 9, 13.5f)); return float(std::clamp(.45 + now.rain * .8 + now.cover * .2, 0., 1.));
    }
    // Szybka przed obiektywem: 0 woda, 1 piach, 2 szron, 3 rysy; każde narasta i schodzi we własnym tempie (sekundy).
    dvec3 walk{1000, 1000, 0}; // droga względem brył w pierścieniach Saturna: na zewnątrz i wzdłuż obiegu, m (modulo 4096)
    double glass[4]{}, run = 7.3, crush = 0, ember = 0; int cracks = 0, broken = 0; // pęknięcia i żar na wizjerze; cracks rośnie o jeden z każdym trzaskiem
    // storm: grubość optyczna burzy pyłowej wokół kamery. Szron bierze się z wymiany ciepła, więc potrzebuje powietrza: w próżni nie ma co chłodzić szyby.
    void visor(Uniforms& u, const Planet& e, const Flight& f, dvec3 vel, double storm, double dt) {
        const double v = length(vel), low = std::exp(-std::max(e.clearance(f.pos), 0.) / 3000), rho = e.star() ? 0 : e.gas() ? gasAt(e, e.column(f.pos)).density : e.air ? e.air->density(std::max(e.altitude(f.pos), 0.)) : 0; double want[4]{};
        if ((!e.id || e.gas()) && !e.star() && any) { want[0] = std::clamp(std::sqrt(u.sky1[1] / 5.), 0., 1.) + (now.temp > -1.5 && now.temp < 2 ? std::min(u.sky1[2] * .15, .35) : 0); const double skin = now.temp + v * v / 2010; // pęd powietrza grzeje szybę
            want[2] = std::clamp((-3 - skin) / 22, 0., 1.) * std::clamp(std::sqrt(rho / .35), 0., 1.) * (1 - std::exp(-rho * 40)); }
        if (e.id == 2) want[1] = want[3] = std::clamp((storm - .4) / 3, 0., 1.) * low;
        static constexpr double GROW[4]{2.5, 9, 22, 28}, FADE[4]{5, 3.5, 7, 4.5};
        for (int k = 0; k < 4; k++) { want[k] = std::min(want[k], 1.); glass[k] += (want[k] - glass[k]) * (dt < 0 ? 1 : 1 - std::exp(-dt / (want[k] > glass[k] ? GROW[k] : FADE[k]))); if (want[k] == 0 && glass[k] < .004) glass[k] = 0; u.visor[k] = float(glass[k]); }
        run = std::fmod(run + std::max(dt, 0.) * (1 + std::min(v / 25, 5.)), 3600); u.visorRun = float(run); // w locie krople spływają szybciej
    }
    // Wnętrze chmur Jowisza: błyskawice, grom, opad i wstrząsy. thick: gęstość chmury przy kamerze zmierzona przez kartę.
    struct Flash { dvec3 at; double age = 9, power = 0; }; Flash flash[3]; std::vector<std::array<double, 2>> rumble; double cloud = 0, thunder = 0; uint32_t luck = 0x51ab37u; bool showBolt = false;
    double rnd() { luck ^= luck << 13; luck ^= luck >> 17; luck ^= luck << 5; return (luck >> 8) / 16777216.; }
    static double blink(double t) { double s = 0; for (const auto& [at, k] : {std::pair{0., 1.}, {.09, .7}, {.21, .9}, {.37, .4}}) if (t >= at) s += k * std::exp(-(t - at) / .055); return s; } // kilka wyładowań tym samym kanałem
    void jove(Uniforms& u, const Planet& e, const Flight& f, dvec3 vel, double thick, double dt) {
        if (e.star()) { rumble.clear(); cloud = thunder = crush = ember = 0; any = false; for (auto& b : u.bolt) b[3] = 0; u.swirl[2] = 1e9f; return; }
        const double bar = e.gas() ? gasAt(e, e.column(f.pos)).bar : 0, kelvin = e.gas() ? gasAt(e, e.column(f.pos)).kelvin : 0, wantCrush = std::clamp(std::log(std::max(bar, 1.) / 170) / std::log(70.), 0., 1.), wantEmber = MarsWeather::smooth(980, 2100, kelvin) * (e.gas() && e.altitude(f.pos) < 0);
        { const auto go = [&](double& x, double to, double up, double down) { x = dt < 0 ? to : x + (to - x) * (1 - std::exp(-dt / (to > x ? up : down))); if (to == 0 && x < .003) x = 0; }; go(crush, wantCrush, 1.5, 6); go(ember, wantEmber, 4, 5); const int now2 = int(crush * 26); if (now2 > broken && dt >= 0) cracks++; broken = now2; const double inner = e.gas() ? gasSensors(e, e.column(f.pos)) : 0; u.crush = float(crush * (1 - .38 * inner)); u.ember = float(ember * (1 - inner)); } // po powrocie w górę szyba sama się zrasta
        thunder = 0; if (!e.gas()) { rumble.clear(); cloud = 0; return; } const bool ringed = e.id == 9; const double h = e.column(f.pos) * (ringed ? .5 : 1); const GasPoint g = gasAt(e, e.column(f.pos)); any = true; if (ringed && dt > 0) { const double c = std::hypot(f.pos.x, f.pos.y); const dvec3 out{f.pos.x / c, f.pos.y / c, 0}, along{-out.y, out.x, 0}; walk.x = std::fmod(walk.x + dot(vel, out) * dt + 4096, 4096); walk.y = std::fmod(walk.y + dot(vel, along) * dt + 4096, 4096); } u.walk = f3(walk); now = {}; now.temp = g.kelvin - 273.15; now.leaf = 1;
        cloud += (std::max(thick, 0.) - cloud) * (dt < 0 ? 1 : 1 - std::exp(-dt / .8)); const Frame fr(f.pos); clock += std::max(dt, 0.);
        if (e.icy()) for (auto& b : u.bolt) b[3] = 0; else if (h < 3e6) for (auto& b : flash) {
            if (dt >= 0) b.age += dt; if ((dt >= 0 && b.age > 1.2 && rnd() < dt / 2.6) || (dt < 0 && showBolt && (b.power == 0 || length(b.at - f.pos) > 3e5 + 2 * std::max(h, 0.)))) { // zwykle z chmur wodnych, czasem płytko, z kropli amoniaku z wodą
                const double wide = std::max(h, 0.) * 1.3, d = 22e3 + (210e3 + wide) * std::pow(rnd(), 1.3), a = rnd() * 6.2832, z = rnd() < .3 ? -14e3 : -34e3 - 22e3 * rnd(); const double wide2 = ringed ? 2 : 1; const dvec3 q = f.pos + (fr.east * std::cos(a) + fr.north * std::sin(a)) * (d * wide2); b = {normalize(q) * (e.level(q) + z * wide2), dt < 0 ? .02 : 0, (.5 + 1.3 * rnd()) * (1 + std::max(h, 0.) / 9e4)};
                const double way = length(b.at - f.pos); if (way < 330e3 && h < 6e4) rumble.push_back({way / 950, std::exp(-way / 95e3)}); } // w wodorze dźwięk biegnie ok. 950 m/s
            const int i = int(&b - flash); const F3 p = f3(fr.local(b.at - f.pos)); u.bolt[i][0] = p.x; u.bolt[i][1] = p.y; u.bolt[i][2] = p.z; u.bolt[i][3] = b.power > 0 && b.age < 1 ? float(b.power * blink(b.age)) : 0; }
        for (auto& r : rumble) if ((r[0] -= std::max(dt, 0.)) <= 0) thunder = std::max(thunder, r[1]); std::erase_if(rumble, [](auto& r) { return r[0] <= 0; });
        double lat = std::asin(std::clamp(fr.up.z, -1., 1.)) * 180 / std::numbers::pi, lon = std::atan2(fr.up.y, fr.up.x) * 180 / std::numbers::pi, we = 0, wn = 0; const double rim = e.id != 3 ? 1e9 : spotRim(lat, lon), maw = spotMaw(rim, h), gust = spotWind(rim); spotFlow(lat, lon, we, wn);
        u.swirl[0] = float(we * 5600 * std::max(dt, 0.)); u.swirl[1] = float(wn * 5600 * std::max(dt, 0.)); u.swirl[2] = rim < 0 ? std::max(float(rim), -9e8f) : float(rim); // o ile przesunęła się ściana od poprzedniej klatki
        const double wet = std::max(std::min(cloud * 1.6, 3.), 1.1 * maw * (h > -60e3)), warm = MarsWeather::smooth(-61e3, -53e3, h); u.sky1[1] = h < -40e3 ? float(wet * (1 - warm) * 1.6) : 0; u.sky1[2] = float(wet * (h < -40e3 ? warm * .9 : .7)); const dvec3 rel = dvec3{0, 0, -(h < -40e3 ? 13. : 3.)} + dvec3{we, wn, 0} * (gust * maw) - fr.local(vel); travel = std::fmod(travel + length(rel) * std::max(dt, 0.), 4096); u.fall = f3(rel); u.sky2[2] = float(travel);
    }
    std::string text(const Flight& f) const {
        const bool white = now.temp < 1.1; const double r = now.rain; const char* what = now.blow > .35 ? "Zamieć" : r > .12 ? white ? r > 1.5 ? "Śnieżyca" : r > .5 ? "Śnieg" : "Prószy śnieg" : now.temp < 2.2 ? "Śnieg z deszczem" : r > 4 ? "Ulewa" : r > .9 ? "Deszcz" : "Mżawka" : now.fog > .45 ? "Mgła" : now.cover > .75 ? "Pochmurno" : now.cover > .4 ? "Częściowe zachmurzenie" : "Pogodnie";
        (void)f; const double wind = now.wind * 3.6, feel = now.temp < 10 && wind > 5 ? 13.12 + .6215 * now.temp - 11.37 * std::pow(wind, .16) + .3965 * now.temp * std::pow(wind, .16) : now.temp; return std::string(what) + fmt("   %.0f °C", now.temp) + (now.temp - feel > 3 ? fmt(", odczuwalna %.0f °C", feel) : "") + fmt("   wiatr %.0f km/h", wind); // wzór na temperaturę odczuwalną: JAG/TI 2001
    }
};

// Gdzie jesteśmy względem pierścieni Saturna. Granice według Cassini.
template <class L> void ringText(const Planet&, const Flight& f, L&& line) {
    const double r = std::hypot(f.pos.x, f.pos.y) / 1e6, z = std::abs(f.pos.z); if (r < 74 || r > 141.5 || z > 4e6) return; const char* name = r < 74.66 ? "Brzeg pierścieni" : r < 92 ? "Pierścień C, rzadki i ciemny" : r < 117.58 ? "Pierścień B, najgęstszy" : r < 122.17 ? "Przerwa Cassiniego" : r > 133.4 && r < 133.75 ? "Przerwa Enckego" : r < 136.78 ? "Pierścień A" : "Za pierścieniem A";
    line(std::string(name) + (z > 30 ? fmt(z < 1000 ? "   płaszczyzna pierścieni %.0f m stąd" : "   płaszczyzna pierścieni %.0f km stąd", z < 1000 ? z : z / 1000) : "   jesteś w środku warstwy lodu") + (ringHold(r * 1e6, z) > .5 ? fmt(", krążysz z nimi %.1f km/s", ringTurn(r * 1e6) * r * 1e3) : "")); }
inline const char* saturnText(double deep, double r, bool in) { return deep > -1.2e4 ? in ? "W chmurach amoniaku" : "Nad chmurami amoniaku, w żółtawej mgle" : deep > -6e4 ? in ? "W chmurach wodorosiarczku amonu" : "Czysty wodór między piętrami chmur" : deep > -1.45e5 ? in ? "W chmurach wodnych, burze" : "Między kolosami burzowymi" : deep > -2.6e5 ? "Pod chmurami, resztki światła" : deep > -6e5 ? "Ciemność: tu nie dociera żadne światło" : deep > -1.2e6 ? "Pierwszy żar: świeci sam gaz" : deep > -1.95e6 ? "Pomarańczowy żar, wodór gęstnieje w ciecz" : deep > -2.7e6 ? "Chmury skalne: skroplone krzemiany" : deep > -3e6 ? "Biały żar, jak włókno żarówki" : deep > -2.1e7 ? "Widać tylko białą mgłę, więc to obraz z czujników: temperatura" : deep > -2.5e7 ? "Wodór staje się metalem. Światło: zero" : deep > -3.6e7 ? "Deszcz helu: to on grzeje Saturna od środka" : r > 3e5 ? "Rozmyte jądro: sięga ponad połowy promienia" : "Środek Saturna. Nie ma tu „w dół”"; }

// Jedno zdanie o miejscu, nad którym się jest: co wiadomo z pomiarów i świeżych badań.
inline const char* factOf(const Planet& p, double lat, double lon, double over) {
    const auto at = [&](double la, double lo, double deg) { return std::acos(std::clamp(std::sin(radians(la)) * std::sin(radians(lat)) + std::cos(radians(la)) * std::cos(radians(lat)) * std::cos(radians(lo - lon)), -1., 1.)) < radians(deg); };
    if (p.id == 13) return over > 3e6 ? "Od 2026 r. krąży tu sonda BepiColombo" : at(-36.5, 76.5, 7) ? "Urwisko powstało, gdy stygnąca planeta się kurczyła" : at(31.6, 162, 17) ? "Basen Caloris: 1550 km, ślad jednego uderzenia" : lat > 80 ? "W kraterach, gdzie nigdy nie świeci Słońce, leży lód" : over < 3e5 ? "W dzień do 430 °C, w nocy -180 °C" : nullptr;
    if (p.id == 16) return at(65.2, 3.3, 7) ? "Na szczytach osiada metaliczny szron" : at(.5, 194.6, 5) ? "Czy ten wulkan jest czynny? W 2026 r. badacze znów się o to spierają" : at(-7.5, 303, 3) ? "Wenera 13 wytrzymała tu 127 minut w 1982 r." : nullptr;
    if (p.id == 17) return over < 5e4 && lat > 58 ? "Morza ciekłego metanu i etanu, jedyne poza Ziemią" : at(7, 161, 4) ? "Tu ma latać Dragonfly, wiropłat NASA" : at(-10.3, 167.7, 3) ? "Huygens wylądował tu w 2005 r., najdalej od Ziemi" : over < 5e4 && std::abs(lat) < 28 ? "Wydmy z organicznego piasku, ustawia je wiatr" : nullptr;
    if (p.id == 18) { const double r = p.radius + over; return over > 1e7 && r < 5.4e7 ? "13 wąskich pierścieni, ciemnych jak węgiel. Oś planety leży, więc stoją pionowo" : nullptr; }
    if (p.id == 19) return over > 3e5 && over < 3e8 ? "Wiatry do 2000 km/h, najszybsze w Układzie Słonecznym. Był tu tylko Voyager 2, w 1989 r." : nullptr;
    if (p.id == 20) return at(-57, 35, 6) || at(-50.5, 359.5, 6) ? "Ciemny słup ma 8 km wysokości, dalej niesie go wiatr. Przyczyna wciąż jest sporna" : over < 1e5 && lat > -12 ? "„Skórka melona”: zagłębienia co ok. 47 km, pewnie po bryłach lodu, które wypłynęły z głębi" : over < 1e5 ? "Zamarznięty azot, -235 °C. Tryton krąży pod prąd, więc to raczej schwytana planeta karłowata" : nullptr;
    if (p.id == 14) return at(19.8, 239.6, 6) ? "Białe plamy to sole z podziemnej solanki, młode jak na planetę" : at(-10.5, 316.2, 6) ? "Ahuna Mons, 4 km: wulkan z błota i solanki" : over < 1e6 ? "Największe ciało pasa planetoid, średnica 940 km" : nullptr;
    if (p.id == 15) return lat < -62 ? "Spod lodu tryska ocean: woda, sole, związki organiczne i fosfor" : over < 5e5 ? "Najbielszy świat Układu Słonecznego: śnieg z własnych gejzerów" : nullptr;
    return nullptr; }
inline void addStatus(Uniforms& u, Text& text, const Planet& planet, const Sky& sky, const Flight& f, double speed, const std::string& extra, int H, const Conditions* weather = nullptr, double haste = 1) {
    const float px = 24.f * H / 1080; const int x = int(px * .6f); int y = x;
    const Frame fr(f.pos); const double deg = 180 / std::numbers::pi;
    double lat = std::asin(std::clamp(fr.up.z, -1., 1.)) * deg, lon = std::atan2(fr.up.y, fr.up.x) * deg;
    auto line = [&](const std::string& t) { text.add(u, t, x, y, px, .95f); y += int(px * 1.4f); };
    double sea = planet.altitude(f.pos) - planet.datum, over = planet.gas() ? sea : planet.clearance(f.pos);
    if (planet.star()) line((over < 0 ? "Głębokość  " : "Wysokość  ") + distanceText(std::abs(over)) + (over < 0 ? " pod powierzchnią Słońca" : " nad powierzchnią Słońca")); else if (planet.gas()) line((over < 0 ? "Głębokość  " : "Wysokość  ") + distanceText(std::abs(over)) + (over < 0 ? " pod poziomem 1 bara" : " nad chmurami")); else line("Wysokość  " + distanceText(over) + (std::abs(sea - over) > 1 && over < 1e5 ? "   (" + fmt("%.0f m", sea) + (planet.id ? " od umownego zera)" : " n.p.m.)") : ""));
    line("Prędkość  " + (speed < 1000 ? fmt("%.0f km/h", speed * 3.6) : fmt("%.1f km/s", speed / 1000)) + (planet.air && planet.air->density(std::max(sea, 0.)) > 1e-4 && speed > 200 && !planet.gas() ? fmt("   Mach %.1f", speed / (sea < 11e3 ? 340 - 45 * std::max(sea, 0.) / 11e3 : 295)) : "") + (f.boost != 1 ? fmt("  (x%.3g)", f.boost) : ""));
    if (planet.star()) {
        const double r = length(f.pos), part = r / planet.radius; line(fmt("Ciążenie  %.0f m/s²", planet.pull(r)) + fmt(" (%.0f razy ziemskie)", planet.pull(r) / 9.81) + (over < 0 ? "   do środka " + distanceText(r) : "") + (haste > 1.05 ? fmt("   czas x%.0f", haste) : "")); const GasPoint g = sunAt(sea);
        line((g.kelvin > 1e6 ? fmt("Temperatura  %.1f mln K", g.kelvin / 1e6) : fmt("Temperatura  %.0f K", std::round(g.kelvin / 100) * 100)) + (g.density < 1e-3 ? std::string("   prawie próżnia") : fmt(g.density < 10 ? "   gęstość %.2f kg/m³" : "   gęstość %.0f kg/m³", g.density)) + (g.bar >= 1e9 ? fmt("   %.0f mld barów", g.bar / 1e9) : g.bar >= 1e6 ? fmt("   %.0f mln barów", g.bar / 1e6) : g.bar >= 1e3 ? fmt("   %.0f tys. barów", g.bar / 1e3) : ""));
        line(sea > 3e9 ? "Wizjer przyciemnia widok. Gołym okiem nic byś tu nie zobaczył" : sea > 9e6 ? "Korona: ponad milion stopni, ale prawie nic tu nie ma" : sea > 2.2e6 ? "Dno korony: w kilkaset kilometrów robi się sto razy goręcej" : sea > 5e5 ? "Chromosfera: czerwona łąka z iskier plazmy" : sea > -4e5 ? "Fotosfera: stąd pochodzi światło dzienne" : part > .725 ? "Strefa konwekcji: gorąca plazma się unosi, chłodna opada" : part > .69 ? "Tachoklina: ścinanie wiatrów nawija pole magnetyczne" : part > .25 ? "Strefa promienista: światło błądzi tędy ponad 100 tys. lat" : r > 4e5 ? "Jądro: wodór zamienia się w hel, 4 mln ton masy na sekundę w światło" : "Środek Słońca. Tu zaczyna się światło");
        if (sea < -4e5) line("Obraz z czujników: plazma jest nieprzezroczysta"); }
    else if (planet.gas() && sea < -6e4) line(fmt("Ciążenie  %.1f m/s²", planet.pull(length(f.pos))) + (length(f.pos) < 3.5e7 ? "   do środka " + distanceText(length(f.pos)) : "") + (haste > 1.05 ? fmt("   czas x%.0f", haste) : ""));
    line(fmt("%.4f°", std::abs(lat)) + (lat < 0 ? " S  " : " N  ") + fmt("%.4f°", std::abs(lon)) + (lon < 0 ? " W" : " E"));
    if (planet.id == 3 && sea < 1.5e6 && sea > -5e5) { const double rim = spotRim(lat, lon); if (rim < 2e6) line(std::string("Wielka Czerwona Plama: ") + (rim > 0 ? "ściana wiru za " : "w środku wiru, ściana ") + distanceText(std::max(std::abs(rim), 100.)) + (rim > 0 ? "" : " za Tobą") + fmt(", wiatr %.0f km/h", spotWind(rim) * 3.6)); }
    if (planet.star()) {} else if (planet.gas()) { const double deep = planet.column(f.pos), inner = gasSensors(planet, deep); if (planet.id == 9) ringText(planet, f, line); if (sea < 3e5 * (planet.id == 9 ? 2 : 1)) { const GasPoint g = gasAt(planet, deep); line("Ciśnienie  " + (g.bar < .01 ? std::string("poniżej 0,01 bara") : g.bar >= 1e6 ? fmt("%.1f", g.bar / 1e6) + " mln barów" : g.bar >= 2000 ? fmt("%.1f", g.bar / 1000) + " tys. barów" : fmt(g.bar < 10 ? "%.2f bara" : "%.0f barów", g.bar)) + fmt("   %.0f °C", g.kelvin - 273.15) + fmt("   gęstość %.2f kg/m³", g.density)); if (planet.id == 9) { if (sea < 8e4) line(saturnText(deep, length(f.pos), weather && weather->cloud > .06)); } else if (planet.icy()) { if (sea < 8e4) line(iceText(planet.id, deep, length(f.pos), weather && weather->cloud > .06)); } else if (sea < 4e4) { const bool in = weather && weather->cloud > .06; line(std::string(sea > -4e3 ? in ? "W chmurach amoniaku" : "Nad chmurami amoniaku" : sea > -10e3 ? in ? "W chmurze" : "Czysty wodór między piętrami chmur" : sea > -29e3 ? in ? "W chmurach wodorosiarczku amonu" : "Czysty wodór, rdzawe piętro w pobliżu" : sea > -72e3 ? in ? "W chmurach wodnych, burze" : sea > -46e3 ? "Nad kolosami burzowymi" : "Między kolosami burzowymi" : sea > -130e3 ? "Pod chmurami, resztki światła" : sea > -300e3 ? "Ciemność: tu nie dociera żadne światło" : sea > -350e3 ? "Pierwszy żar: świeci sam gaz" : sea > -440e3 ? "Mgły soli potasowej, ciemna czerwień" : sea > -600e3 ? "Mgły siarczku sodu, żar jak w piecu" : sea > -960e3 ? "Pomarańczowy żar, wodór gęstnieje w ciecz" : sea > -1280e3 ? "Chmury skalne: skroplone krzemiany" : inner <= 0 ? "Biały żar, jak włókno żarówki" : deep > -9.4e6 ? "Widać tylko białą mgłę, więc to obraz z czujników: temperatura" : deep > -11.5e6 ? "Wodór staje się metalem. Światło: zero" : deep > -2.6e7 ? "Metaliczny wodór i deszcz helu. Obraz: przewodność i pole" : deep > -4.4e7 ? "Metaliczny wodór, dynamo pola magnetycznego" : length(f.pos) > 3e5 ? "Rozmyte jądro: skały i lody rozpuszczone w wodorze" : "Środek Jowisza. Nie ma tu „w dół”")); } } else line("Powietrze  próżnia"); }
    else if (planet.id == 2 && over < 6e4) {
        const MarsWeather w(sky.days); const double h = planet.altitude(f.pos), storm = std::max(u.dust[1] - w.haze * std::exp(-std::max(h - 5000, 0.) / 11000), 0.); int k = -1; const double x = w.inside(fr.up, &k);
        line(std::string(storm > 1.2 ? "Burza pyłowa" : storm > .3 ? "Skraj burzy pyłowej" : w.haze > .15 ? "Powietrze zapylone" : "Pogodnie") + "   widać na " + distanceText(w.visibility(fr.up, h, storm)) + fmt("   wiatr %.0f km/h", w.wind(fr.up, dot(fr.up, sky.sun(planet)), storm) * 3.6) + (storm < .3 && k >= 0 && -x < 3e6 ? "   burza za " + distanceText(std::max(-x, 1000.)) : ""));
    } else if (planet.veiled()) { const bool ven = planet.id == 16; const double z = std::max(sea, 0.), bar = (ven ? 92 : 1.45) * std::exp(-z / (ven ? 15'900. : 20'000.)), deg2 = ven ? std::max(464 - 7.7e-3 * z, -100.) : -179.;
        if (sea < (ven ? 1.2e5 : 3e5)) line("Ciśnienie  " + (bar < .01 ? std::string("poniżej 0,01 bara") : fmt(bar < 10 ? "%.2f bara" : "%.0f barów", bar)) + (sea < 9e4 ? fmt("   %.0f °C", deg2) : "") + fmt("   gęstość %.1f razy ziemska", planet.air->density(planet.altitude(f.pos)))); else line("Powietrze  próżnia");
        if (ven) line(sea > 7.2e4 ? sea < 1.2e5 ? "Nad chmurami: jasno jak na śniegu" : "Chmury odbijają trzy czwarte światła" : sea > 4.75e4 ? "W chmurach kwasu siarkowego, wiatr 400 km/h" : sea > 3e4 ? "Pod chmurami: czysto, coraz cieplej i ciaśniej" : "Dociera tu 2-3% światła, a błękit ginie po drodze"); else line(sea > 4e5 ? "Oderwana warstwa mgły" : sea > 3e4 ? "Smog z węglowodorów" : "Azot i metan. Przy tak słabym ciążeniu człowiek ze skrzydłami by tu latał");
    } else if (planet.air) {
        double d = planet.air->density(planet.altitude(f.pos)), rel = d * 100, see = planet.air->visibility(planet.altitude(f.pos));
        line(d < 1e-6 ? "Powietrze  próżnia" : "Powietrze  " + (rel < .1 ? std::string("poniżej 0,1") : fmt(rel < 10 ? "%.1f" : "%.0f", rel)) + "% gęstości przy morzu" + (see < 2e6 ? "   bez mgły widać na " + distanceText(see) : ""));
    }
    if (const char* fact = factOf(planet, lat, lon, over)) line(fact);
    if (planet.moonlet() && over < 2e6) { const Planet& J = hostOf(planet); if (planet.id == 11) line(over < 3e5 ? fmt("Azot, ok. %.1f mikrobara i coraz mniej. Mgła: ok. 20 warstw", 8.7 * std::exp(-std::max(sea, 0.) / 5e4)) : "Powietrze  prawie próżnia"); if (planet.id == 11 && over < 6e4 && lat > 33 && lat < 48 && lon > 155 && lon < 185) line("Ciemne żyły: tu spod lodowca mógł niedawno wypływać ciekły azot"); if (planet.id == 12 && lat > 68 && over < 4e5) line("Czerwień to metan, który uciekł z Plutona i zamarzł tutaj"); if (monolithFar(planet, f.pos) < 1500) line("Mój Boże, tu jest pełno gwiazd…"); const dvec3 c = sky.other(planet, J) - f.pos; const double far = length(c), rise = std::asin(std::clamp(dot(c, fr.up) / far, -1., 1.)) * deg, full = .5 - .5 * dot(c * (1 / far), sky.sun(planet)); // na księżycu zwróconym jedną stroną Jowisz zawsze wisi w tym samym miejscu
        line(u.sunSeen.x < .5f ? std::string("Zaćmienie: Słońce schowane za ") + (J.id == 9 ? "Saturnem" : J.id == 11 ? "Plutonem" : J.id == 12 ? "Charonem" : J.id == 19 ? "Neptunem" : "Jowiszem") : rise > -std::asin(J.radius / far) * deg ? std::string(J.name) + fmt(" %.0f° nad horyzontem", rise) + fmt(", oświetlony w %.0f%%", full * 100) : std::string(J.name) + " pod horyzontem"); }
    if (weather && weather->any && !planet.id && over < 15e3) line(weather->text(f));
    std::time_t now = sky.unix(); char b[64]; std::strftime(b, sizeof b, "%d.%m.%Y %H:%M UTC", std::gmtime(&now));
    line(std::string(b) + ((planet.gas() && sea < -2e5) || planet.star() ? std::string() : fmt("   Słońce %.0f°", sunHeight(f, sky))));
    if (!extra.empty()) line(extra);
}

// Kawałki terenu widoczne z kamery.
inline const std::vector<Patch>& pickPatches(PatchPicker& k, const Planet& planet, const Flight& f, const Uniforms& u) {
    dvec3 fw = f.forward(), r = f.right(), up = cross(r, fw);
    const dvec3 planes[4] = {normalize(fw * u.tx + r), normalize(fw * u.tx - r), normalize(fw * u.ty + up), normalize(fw * u.ty - up)};
    if (!planet.terrain) { k.out.clear(); return k.out; } k.pick(planet, f.pos, planes); return k.out;
}

// Co widać przy dużej prędkości: smugi wilgoci, żar i obłok przy barierze dźwięku. Rysuje je final.comp.
inline void addRush(Uniforms& u, const Flight& f, const Ride& r) {
    const double v = length(r.vel); if (v < 1) return;
    u.rushDir = f3(Frame(f.pos).local(r.vel * (1 / v))); u.heat = float(r.heat); u.streak = float(r.press * std::clamp(1.3 - EARTH.altitude(f.pos) / 14e3, 0., 1.));
    const double x = (r.mach - 1.02) / .09; u.burst = float(std::exp(-x * x) * std::clamp(r.air * 1.6, 0., 1.));
}

// Napór powietrza trzęsie obrazem, ciąg wciska w fotel i rozciąga kadr, a w próżni wszystko cichnie. Zwraca, ile szerszy ma być kadr.
inline double feelRide(Flight& eye, const Ride& r, double t) {
    const double force = .0016 * r.press * r.press + .0062 * r.buffet + .0007 * std::abs(r.push) + .0022 * r.heat;
    auto buzz = [&](double b) { return .45 * std::sin(t * 53 + b) + .35 * std::sin(t * 83.7 + b * 2.3) + .2 * std::sin(t * 31.3 + b * 5); };
    const double side = force * .8 * buzz(2); if (eye.free > 0) eye.turn(side, force * buzz(0) + .010 * r.push);
    else eye.pitch = std::clamp(eye.pitch + force * buzz(0) + .010 * r.push, -Flight::MAX_PITCH, Flight::MAX_PITCH), eye.heading = eye.heading * std::cos(side) + cross(eye.heading, eye.up()) * std::sin(side); eye.roll += force * .7 * buzz(4);
    return 1 + .09 * std::max(r.push, 0.) - .05 * std::max(-r.push, 0.) + .05 * r.press;
}

// Poprzednia kamera w osiach bieżącej: potrzebna do uśredniania chmur w czasie.
struct LastView {
    dvec3 pos, right, up, fwd; double days = 0; bool any = false; float tx = 0, ty = 0;
    void fill(Uniforms& u, const Flight& f, const Sky& sky, bool keep = false) {
        const Frame fr(f.pos); dvec3 r = f.right(), w = f.forward(), v = cross(r, w);
        if (keep || !any) { tx = u.tx; ty = u.ty; pos = f.pos; right = r; up = v; fwd = w; }
        u.prevPos = f3(fr.local(pos - f.pos)); u.prevRight = f3(fr.local(right)); u.prevUp = f3(fr.local(up)); u.prevFwd = f3(fr.local(fwd));
        u.prevTan[0] = tx; u.prevTan[1] = ty; tx = u.tx; ty = u.ty;
        // Skok w inne miejsce albo w inny czas: stare chmury do niczego się nie przydadzą.
        u.reset = !any || length(pos - f.pos) > 2e4 + .3 * std::max(HERE->clearance(f.pos), 0.) || std::abs(sky.days - days) > .02;
        pos = f.pos; right = r; up = v; fwd = w; days = sky.days; any = true;
    }
};
