#pragma once
// Dźwięk lotu liczony na żywo: wiatr, silnik, grom przy barierze dźwięku. render() działa w wątku audio: bez alokacji i blokad.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

struct Sound {
    std::atomic<float> press{0}, thrust{0}, air{1}, heat{0}, volume{1}, speed{0}, buffet{0}, blow{0}; std::atomic<int> booms{0}, thuds{0};
    // Otoczenie, 0-1: miasto (tło ulic), tłum, ptaki, liście, noc; auta: głośność, strona (-1 lewo, 1 prawo) i prędkość czterech najbliższych; feet: metry na sekundę.
    static constexpr int PASS = 4; std::atomic<float> town{0}, crowd{0}, birds{0}, leaves{0}, night{0}, feet{0}, gain[PASS]{}, pan[PASS]{}, pace[PASS]{};
    std::atomic<float> cosmos[4]{}; // tło kosmosu, 0-1: przestrzeń (fale radiowe Saturna), pasy radiacyjne Ziemi, Księżyc, Mars. To fale zamienione na dźwięk, więc słychać je i w próżni
    std::atomic<int> rolls{0}; std::atomic<float> roll{0}; // grom: siła zależy od odległości
    std::atomic<float> maw{0}; // ryk Wielkiej Czerwonej Plamy 0-1
    std::atomic<float> crush{0}; std::atomic<int> snaps{0}; // ciśnienie na kadłubie 0-1 i licznik trzasków szyby
    std::atomic<float> gale{0}, sand{0}, rain{0}, muffle{0}; // rain: deszcz, muffle: śnieg tłumi miasto; // burza na Marsie, 0-1: wicher i ziarna piasku bijące o kadłub
    struct Loop { const int16_t* d = nullptr; size_t n = 0; }; std::vector<Loop> loops; size_t where[8]{}; float deepNear[4]{};
    // Nagrania tła: wspólne dla wszystkich, wczytane przed startem dźwięku. Każde zaczyna się w innym miejscu.
    void load(const std::string& path) {
        static std::vector<int16_t> all; static std::vector<size_t> size; if (all.empty()) { std::ifstream f(path, std::ios::binary); char id[4]{}; uint32_t n = 0; f.read(id, 4); f.read(reinterpret_cast<char*>(&n), 4); if (!f || std::string(id, 4) != "TLO1" || n > 8) { std::printf("Bez odgłosów tła. Pobierz je: python3 -P tools/fetch_sounds.py\n"); return; } size_t sum = 0; for (uint32_t k = 0; k < n; k++) { uint32_t m = 0; f.read(reinterpret_cast<char*>(&m), 4); if (m > 48000u * 600) return; size.push_back(m); sum += m; } all.resize(sum * 2); f.read(reinterpret_cast<char*>(all.data()), std::streamsize(all.size() * 2)); if (!f) { all.clear(); size.clear(); return; } }
        size_t at = 0; for (size_t k = 0; k < size.size(); k++) { loops.push_back({&all[at * 2], size[k]}); if (k < 8) where[k] = size[k] * (k + 1) / 7; at += size[k]; }
    }
    void render(float* out, int n) {
        const float P = press, T = thrust, A = std::min(air.load(), 1.f), H = heat, V = volume, S = speed; const int b = booms;
        if (b != heard) { heard = b; boom = 0; } if (const int d = thuds; d != felt) { felt = d; thud = 0; weight = blow; } const float B = buffet;
        const float to[6]{town, crowd, birds, leaves, night, feet}; float carTo[PASS][3]; for (int k = 0; k < PASS; k++) carTo[k][0] = gain[k], carTo[k][1] = pan[k], carTo[k][2] = pace[k];
        for (int i = 0; i < n; i++) {
            auto ease = [](float& x, float to, float k) { x += (to - x) * k; };
            ease(p, P, 1e-4f); ease(t, T, 5e-5f); ease(a, A, 5e-5f); ease(h, H, 5e-5f); ease(v, V, 2e-4f); ease(s, S, 1e-4f); ease(q, B, 2e-4f);
            gust += 2.1f / RATE; if (gust > 6283.185f) gust -= 6283.185f; const float wave = 1 + .22f * std::sin(gust) + .13f * std::sin(gust * 2.7f + 1);
            const float ear = std::sqrt(a);                               // w próżni nie ma czego słuchać
            drone += (31 + 24 * std::abs(t)) / RATE; drone -= std::floor(drone);
            const float hum = std::sin(6.283185f * drone) + .5f * std::sin(12.56637f * drone + .7f) + .28f * std::sin(18.84956f * drone);
            float beat = 0; if (boom >= 0) { const float x = boom++ / RATE; beat = std::sin(6.283185f * (26 * x + 5 * (1 - std::exp(-x * 9)))) * std::exp(-x * 2.6f) * std::min(x * 200, 1.f) + .6f * (x > .13f ? std::sin(6.283185f * 34 * (x - .13f)) * std::exp(-(x - .13f) * 3.2f) : 0); if (x > 4) boom = -1; }
            if (thud >= 0) { const float x = thud++ / RATE; beat += weight * std::sin(6.283185f * (34 * x + 3 * (1 - std::exp(-x * 14)))) * std::exp(-x * 7) * std::min(x * 400, 1.f); if (x > 1.2f) thud = -1; }
            for (int k = 0; k < 6; k++) ease(near[k], to[k], 6e-5f); float life[2]; around(life, carTo, ear);
            float sky[2]{}; for (size_t k = 4; k < loops.size() && k < 8; k++) { ease(deepNear[k - 4], cosmos[k - 4], 2e-5f); const Loop& l = loops[k]; const float g = deepNear[k - 4]; if (!l.n) continue; size_t& at = where[k]; if (at >= l.n) at = 0; if (g > 1e-3f) { sky[0] += float(l.d[at * 2]) / 32768 * g; sky[1] += float(l.d[at * 2 + 1]) / 32768 * g; } at++; }
            ease(raining, rain, 3e-5f); ease(muted, muffle, 3e-5f); const float hush = 1 - .6f * muted; ease(blowing, gale, 3e-5f); ease(grains, sand, 3e-5f); flow += (noise() - flow) * 4e-5f; flow2 += (flow - flow2) * 6e-5f; const float puff = std::clamp(1 + flow2 * 330, .35f, 2.2f); // porywy bez rytmu: sinus brzmiałby jak melodia
            if (const int z = rolls; z != rolled) { rolled = z; int k = 0; for (int j = 1; j < 4; j++) if (left(j) < left(k)) k = j; peal[k] = 0; pealed[k] = std::max(float(roll), .05f); }   // cztery głosy, żeby nowy grom nie ucinał poprzedniego
            float growl = 0; for (int k = 0; k < 4; k++) if (peal[k] >= 0) { const float x = peal[k]++ / RATE, p = pealed[k], near1 = p * p; growl += p * (std::min(x * (4 + 40 * near1), 1.f) * std::exp(-x * (.42f + .35f * near1)) * std::clamp(.75f + flow2 * 260, .15f, 1.6f) + near1 * std::exp(-x * 7) * std::min(x * 300, 1.f)); if (x > 11) peal[k] = -1; }   // im dalej, tym bardziej grom się toczy, a mniej trzaska
            // Kadłub pod ciśnieniem: metal trzeszczy seriami szarpnięć (tarcie skokowe), a szyba strzela. Tylko szum przez filtry, bez czystych tonów.
            ease(jaws, maw, 2e-5f); if (jaws > .002f) { surge += (noise() - surge) * 1.6e-5f; surge2 += (surge - surge2) * 2.5e-5f; } const float heave = std::clamp(1 + surge2 * 300, .65f, 1.5f);
            ease(squeeze, crush, 3e-5f); if (const int z = snaps; z != snapped) { snapped = z; snap = 0; } float hull = 0; if (squeeze > .01f || snap >= 0) {
                if (creak <= 0 && noise() * .5f + .5f < squeeze * .55f / RATE) { creak = int(RATE * (.5f + .9f * (noise() * .5f + .5f))); creakLong = creak; jerk = 26 + 40 * (noise() * .5f + .5f); tone1 = 95 + 150 * (noise() * .5f + .5f); }
                float kick = 0; if (creak > 0) { const float u = 1 - float(creak) / float(creakLong); jerkAt += jerk * (.55f + .9f * u * (1 - u) * 2) / RATE; if (jerkAt > 1) { jerkAt -= 1; pulse = .6f + .4f * noise(); } kick = pulse * std::sin(3.14159f * u); creak--; } pulse *= .985f;
                hull = (steel.band(noise() * kick, tone1, .10f) * 2.6f + steel2.band(noise() * kick, tone1 * 3.7f, .12f) * 1.3f) * (.3f + .7f * squeeze);
                if (snap >= 0) { const float x = snap++ / RATE; hull += glassy.band(noise(), 3400, .5f) * std::exp(-x * 60) * .9f + glassy2.band(noise(), 1500, .35f) * (std::exp(-x * 24) + .5f * std::exp(-std::abs(x - .06f) * 140)) * .7f; if (x > .5f) snap = -1; } }
            const float knock = 1 + .8f * std::sin(gust * 47) * std::sin(gust * 31 + 1);
            for (int c = 0; c < 2; c++) {
                Ear& e = side[c]; const float w = noise();
                const float wind = e.wind.band(w, (170 + 1500 * p) * wave, .55f) * (.012f * ear * std::min(s, 1.f) + 1.15f * p * std::sqrt(p)) * wave + e.hiss.band(w, 3200 + 2500 * p, .8f) * .22f * p * p;
                float storm = 0; if (blowing > .002f || grains > .002f) {   // cienkie powietrze dławi wysokie tony, więc wicher jest niski, a szeleszczy tylko piasek na kadłubie
                    storm = blowing * blowing * puff * (e.howl.band(w, 150 + 130 * puff, .8f) * 2.5f + e.moan.band(w, 420 + 240 * puff, .6f) * .7f * puff) + grains * e.hail.band(w, 4300, .8f) * .06f * puff * puff;
                    const float dice = noise() * .5f + .5f; if (dice < grains * puff * 160 / RATE) e.tick = noise() * (.25f + .75f * dice * RATE / (grains * puff * 160 + 1e-6f)); if (dice > 1 - grains * .10f / RATE) e.spark = 1; // grad ziaren i z rzadka trzask wyładowania
                    storm += e.ping.band(e.tick, 2900, .45f) * grains * .9f + noise() * e.spark * grains * .16f; e.tick *= .55f; e.spark *= .9972f; }
                if (raining > .002f) {   // deszcz: równy szum daleko, a blisko pojedyncze krople; im mocniej pada, tym niższy szum
                    storm += (e.pour.band(w, 5200 - 2600 * raining, .75f) * .26f + e.sheet.band(w, 900, .6f) * .16f * raining) * std::sqrt(raining) * (.9f + .1f * puff);
                    const float dice = noise() * .5f + .5f; if (dice < raining * 240 / RATE) e.drop = noise() * (.3f + .7f * dice * RATE / (raining * 240 + 1e-6f)); storm += e.plop.band(e.drop, 1700, .5f) * .95f; e.drop *= .72f; }
                if (jaws > .002f) {   // ryk: masa powietrza, więc sam niski szum w trzech warstwach, które wzbierają niezależnie i trochę inaczej w każdym uchu; bez tonów
                    e.maw1 += (w - e.maw1) * .0052f; e.maw2 += (e.maw1 - e.maw2) * .0075f; e.maw3 += (e.maw2 - e.maw3) * .0035f; const float body2 = (e.maw2 - e.maw3) * 52 * heave, throat = e.throat.band(w, 95 + 55 * heave, .9f) * 2.6f * heave, air2 = e.gale2.band(w, 330 + 190 * puff, .7f) * .55f * puff;
                    storm += std::tanh((body2 + throat + air2) * jaws * 1.5f) * .95f; }
                e.brown += (w - e.brown) * .012f; e.deep += (e.brown - e.deep) * .010f;
                const float core = e.deep * 9 + hum * .10f, roar = (e.brown * 1.6f * ear + core * (.30f + .7f * ear)) * std::max(t, 0.f) * .55f + e.brown * 1.2f * std::max(-t, 0.f) * ear;   // kadłub przenosi pomruk także w próżni
                const float fire = e.brown * (2.2f + .8f * std::sin(gust * 9)) * h * .8f;
                out[i * 2 + c] = std::tanh((wind + roar + fire + e.brown * 3.2f * q * knock * ear + beat * .8f * ear + life[c] * ear * hush + sky[c] + storm + growl * (e.brown * 3.4f + e.deep * 11) + hull * .8f + squeeze * (e.deep * 6 + e.brown * .5f)) * 1.1f) * v * .8f;
            }
        }
    }
private:
    // Trzy warstwy, jak w miastach z gier: jednostajne tło, grupy (auta, tłum) i nagrania miejsca.
    void around(float* out, const float (*carTo)[3], float) {
        auto ease = [](float& x, float to, float k) { x += (to - x) * k; }; const float w0 = noise(), w1 = noise(); swell += .35f / RATE; if (swell > 6283.185f) swell -= 6283.185f; const float breath = 1 + .25f * std::sin(swell) + .18f * std::sin(swell * 2.3f + 2);
        for (int c = 0; c < 2; c++) { const float w = c ? w1 : w0; low[c] += (w - low[c]) * .010f; low2[c] += (low[c] - low2[c]) * .016f; under[c] += (low2[c] - under[c]) * .006f; const float bed = (low2[c] - under[c]) * 4.2f + mid[c].band(w, 380, .6f) * .11f + high[c].band(w, 1100, .5f) * .022f; const float rustle = leaf[c].band(w, 2600 + 900 * breath, .7f) * .15f * breath * breath; out[c] = bed * near[0] * breath * (loops.empty() ? .55f : .22f) + rustle * near[3]; }
        for (int k = 0; k < PASS; k++) { Pass& a = pass[k]; ease(a.g, carTo[k][0], 1.5e-4f); ease(a.p, carTo[k][1], 1.5e-4f); ease(a.v, carTo[k][2], 5e-5f); if (a.g < 1e-4f) continue; a.t += (34 + 3.1f * a.v) / RATE; a.t -= std::floor(a.t); const float tyre = a.f.band(noise(), 480 + 62 * a.v, .55f) * std::min(a.v / 9, 1.4f), grumble = a.r.band(noise(), 95 + 4 * a.v, .8f), s = a.g * (tyre * 1.0f + grumble * .5f); out[0] += s * (.55f - .45f * a.p); out[1] += s * (.55f + .45f * a.p); }
        // Gwar, ulica, ptaki i świerszcze to nagrania (tools/fetch_sounds.py). Synteza głosów i ptaków z czystych tonów brzmiała jak psychodeliczna muzyka: nie wracać do niej.
        const float want[4]{near[1] * 1.15f, near[0] * .62f, near[2] * (1 - near[4]) * .75f, near[4] * std::min(1.f, near[3] + near[2]) * .45f};
        for (size_t k = 0; k < loops.size() && k < 4; k++) { const Loop& l = loops[k]; if (!l.n) continue; size_t& at = where[k]; if (at >= l.n) at = 0; if (want[k] > 1e-3f) { out[0] += float(l.d[at * 2]) / 32768 * want[k]; out[1] += float(l.d[at * 2 + 1]) / 32768 * want[k]; } at++; }
        // Własne kroki: obcas, a po nim podeszwa.
        if (near[5] > .2f) { stride += near[5] / .78f / RATE; if (stride > 1) { stride -= 1; tread = 0; } } if (tread >= 0) { const float x = tread++ / RATE; const float s = (shoe.band(noise(), near[3] > .4f ? 900 : 1500, .6f) * (std::exp(-x * 90) + .55f * std::exp(-std::abs(x - .07f) * 70)) + std::sin(6.2832f * 72 * x) * std::exp(-x * 45) * .5f) * .055f; out[0] += s; out[1] += s; if (x > .35f) tread = -1; }
    }
    static constexpr float RATE = 48000;
    struct Filter { float lo = 0, bp = 0; float band(float x, float f, float q) { const float k = 2 * std::sin(3.14159265f * std::min(f, 7000.f) / RATE); lo += k * bp; const float hi = x - lo - q * bp; bp += k * hi; return bp * q; } };
    float jaws = 0, surge = 0, surge2 = 0; struct Ear { Filter wind, hiss, howl, moan, hail, ping, pour, sheet, plop, throat, gale2; float maw1 = 0, maw2 = 0, maw3 = 0, brown = 0, deep = 0, tick = 0, spark = 0, drop = 0; } side[2]; float squeeze = 0, jerk = 30, jerkAt = 0, pulse = 0, tone1 = 120; int creak = 0, creakLong = 1, snapped = 0, snap = -1; Filter steel, steel2, glassy, glassy2; int rolled = 0, peal[4]{-1, -1, -1, -1}; float pealed[4]{}; float left(int k) const { return peal[k] < 0 ? 0 : pealed[k] * std::exp(-.42f * peal[k] / 48000.f); } float raining = 0, muted = 0, blowing = 0, grains = 0, flow = 0, flow2 = 0;
    uint32_t seed = 0x1234567; float noise() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return float(int32_t(seed)) / 2147483648.f; }
    struct Pass { float g = 0, p = 0, v = 0, t = 0; Filter f, r; } pass[PASS];
    float under[2]{}; Filter mid[2], high[2], leaf[2], shoe; float near[6]{}, low[2]{}, low2[2]{}, swell = 0, stride = 0; int tread = -1;
    float p = 0, t = 0, a = 1, h = 0, v = 0, s = 0, gust = 0, drone = 0, q = 0, weight = 0; int heard = 0, boom = -1, felt = 0, thud = -1;
};
bool soundStart(Sound& s);
void soundStop();
