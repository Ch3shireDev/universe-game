#pragma once
// Tryby bez okna: ujęcia, pomiary, odtwarzanie nagrań i zapis dźwięku do pliku.
#include "stb/stb_image_write.h"
#include "ambient.hpp"
#include "track.hpp"
#include "scenario.hpp"

// Trasa pomiarowa: Rynek, orbita, Nowy Jork. u od 0 do 1.
static Flight route(double u) {
    const Placeholder &a = PLACEHOLDERS[0], &b = PLACEHOLDERS[2];
    dvec3 p = normalize(EARTH.point(a.lat, a.lon)), q = normalize(EARTH.point(b.lat - 0.01, b.lon));
    double s = std::pow(std::sin(std::numbers::pi * u), 2), k = std::clamp((u - .3) / .4, 0., 1.); k = k * k * (3 - 2 * k);
    double w = std::acos(dot(p, q));
    dvec3 n = p * (std::sin((1 - k) * w) / std::sin(w)) + q * (std::sin(k * w) / std::sin(w));
    Flight f;
    f.pos = normalize(n) * (EARTH.radius + EARTH.ground(n) + 1.8 * std::exp(s * std::log(8e6 / 1.8)));
    dvec3 side = normalize(cross(p, q));
    f.heading = normalize(cross(side, f.up()));
    f.pitch = -1.2 * s + .05;
    return f;
}

static int saveWav(const std::string& path, const std::vector<int16_t>& pcm) {
    std::ofstream w(path, std::ios::binary); const uint32_t bytes = uint32_t(pcm.size() * 2); auto put = [&](uint32_t v, int n) { w.write(reinterpret_cast<const char*>(&v), n); };
    w << "RIFF"; put(36 + bytes, 4); w << "WAVEfmt "; put(16, 4); put(1, 2); put(2, 2); put(48000, 4); put(192000, 4); put(4, 2); put(16, 2); w << "data"; put(bytes, 4); w.write(reinterpret_cast<const char*>(pcm.data()), bytes); return w ? 0 : 1;
}
// --sound: start z ulicy na orbitę, samo brzmienie.
static int soundOfLaunch(const Options& o) {
    Sound s; Ride r; Flight f; f.place(EARTH, 52.2497, 21.0122, 1.8); f.pitch = Flight::MAX_PITCH; s.volume = .7f; std::vector<int16_t> pcm; float block[1600]; double mach = 0;
    for (int i = 0; i < 60 * 110; i++) { r.step(f, EARTH, {.up = i > 180 && i < 60 * 95 ? 1. : 0.}, 1 / 60., 1, false); if (mach < 1 && r.mach >= 1) s.booms++; mach = r.mach;
        s.press = float(r.press); s.thrust = float(r.push); s.air = float(r.air); s.heat = float(r.heat); s.speed = float(length(r.vel) / 20); s.buffet = float(r.buffet); s.render(block, 800); for (float x : block) pcm.push_back(int16_t(std::clamp(x, -1.f, 1.f) * 32767)); }
    return saveWav(o.wav, pcm);
}
// --sound z --pose: 40 sekund stania w tym miejscu.
static int soundOfPlace(const Options& o) {
    const auto& p = o.poses[0]; Sound s; s.volume = .7f; s.load(o.root + "/assets/sound/tlo.bin"); Traffic cars; Crowd crowd, folk; for (auto& c : cities) if (!c.clear.empty()) crowd.start(c); if (o.world && o.world->open()) HERE = o.world; Flight f; f.place(*HERE, p[0], p[1], 0); f.pos = normalize(f.pos) * (HERE->gas() ? HERE->level(f.pos) + p[2] : length(f.pos) - HERE->clearance(f.pos) + std::max(p[2], 1.8)); Sky sky = Sky::at(Sky::START); sky.days += p[5] / 1440; std::vector<int16_t> pcm; float block[1600];
    const float t0 = glsl::seaLevelT(float(p[0]), float(lateSeason(sky.days)), .6f), map[4]{t0, float(std::max(o.rain, 0.)), t0, 0}; Weather here = weatherAt(EARTH, f.pos, sky.days, map, .3f); if (o.gust >= 0) here.wind = o.gust; Conditions air2; Uniforms u{}; const double thick = HERE == &JUPITER && o.rain > 0 ? o.rain : 0;
    for (int i = 0; i < 60 * 40; i++) { streetLife(cars, folk, f, sky, o, 1 / 60.); crowd.step(1 / 60.); listen(s, cars, crowd, folk, f, sky, 0, HERE == &JUPITER ? thick : -1, HERE == &EARTH ? &here : nullptr); air2.jove(u, *HERE, f, {}, thick, 1 / 60.); if (air2.thunder > 0) { s.roll = float(air2.thunder); s.rolls++; } s.crush = float(air2.crush * hush(f)); s.snaps = air2.cracks + (i % 540 == 539 && air2.crush > 0 ? 1 : 0); s.air = float(HERE->air ? HERE->air->density(HERE->altitude(f.pos)) : 0); s.render(block, 800); for (float x : block) pcm.push_back(int16_t(std::clamp(x, -1.f, 1.f) * 32767)); }
    std::printf("Mars: wicher %.2f, piasek %.2f\n", s.gale.load(), s.sand.load()); std::printf("Kosmos: przestrzeń %.2f, pasy %.2f, Księżyc %.2f, Mars %.2f\n", s.cosmos[0].load(), s.cosmos[1].load(), s.cosmos[2].load(), s.cosmos[3].load()); std::printf("Słychać: miasto %.2f, tłum %.2f, ptaki %.2f, liście %.2f, noc %.2f, najbliższe auto %.2f\n", s.town.load(), s.crowd.load(), s.birds.load(), s.leaves.load(), s.night.load(), s.gain[0].load()); return saveWav(o.wav, pcm);
}

static int offscreen(Renderer& r, const AirTables& air, Text& text, const Options& o) {
    Flight scene; // widok startowy scenariusza
    PatchPicker picker; Crowd crowd, passers; for (auto& c : cities) if (!c.clear.empty()) { crowd.density = o.crowd; crowd.start(c); if (o.lineup >= 0) crowd.lineup(oldtown::MIDDLE[0] + 9, oldtown::MIDDLE[1] - 9, -2.2, o.lineup); } double dt = -1; float wind = 0; double stretch = 1; const Ride* shown = nullptr; // oko od razu przyzwyczajone
    Conditions air2; air2.forceRain = o.rain; air2.forceWind = o.gust; air2.showBolt = o.flash; LastView last; r.look = std::max(o.look, 0); // pomiary na zwykłej kamerze, żeby wyniki dało się porównywać
    r.taa = o.taa; r.mist = o.mist; r.wet = o.wet; r.grime = o.grime; r.raysOn = o.rays; r.cloudsOn = o.clouds; r.treesOn = o.trees; r.housesOn = o.houses;
    Sky sky = Sky::at(Sky::START); Scenarios extra; if (!o.scenario.empty() && !extra.open(r, o.scenario)) return 1; if (!o.scenario.empty() && extra.last && !HERE->id) Scenarios::go(*extra.last, extra.last->spots()[0], scene, sky); const double base = extra.last ? extra.last->zero() : Sky::at(Sky::START).days;
    auto frame = [&](const Flight& f, bool read) {
        Uniforms u = makeView((*HERE), HERE->id == 2 ? r.marsTables : &air, sky, f, r.W, r.H, r.look, stretch); r.wetness = air2.apply(u, r.climate, r.coverNow, *HERE, f, sky, shown ? shown->vel : dvec3{}, dt < 0 ? -1 : dt); moodOf(air2); air2.jove(u, *HERE, f, shown ? shown->vel : dvec3{}, r.dustNow, dt < 0 ? -1 : dt); air2.visor(u, *HERE, f, shown ? shown->vel : dvec3{}, stormAt(f, sky, r.dustNow), dt < 0 ? -1 : dt);
        text.begin(); if (o.list) { if (o.scenario.empty()) showPlaces(u, text, *HERE, r.W, r.H); else extra.list(u, text, r.W, r.H); } else if (o.labels) extra.say(u, text, f, sky, r.W, r.H); addCredit(u, text, f, r.W, r.H); if (o.labels && !o.list) { addLabels(u, text, (*HERE), f, r.W, r.H); addStatus(u, text, (*HERE), sky, f, shown ? length(shown->vel) : HERE->gas() ? 0. : f.speed((*HERE)), "", r.H, &air2); }
        u.streak = o.rush[0]; u.heat = o.rush[1]; u.burst = o.rush[2]; u.rushDir = u.fwd; if (shown) addRush(u, f, *shown);
        const auto& patches = pickPatches(picker, (*HERE), f, u); r.eyeAt = f.pos; extra.draw(r, u, f, sky);
        u.wind = wind; last.fill(u, f, sky); if (o.people) { crowd.step(dt < 0 ? 0 : dt); crowd.collect(u, f, folkShare(f, sky)); } streetLife(r.traffic, passers, f, sky, o, dt < 0 ? 0 : dt); if (o.people) { passers.collect(u, f, 1); crowd.append(passers); r.crowd(crowd); }
        if (read && dt < 0) for (int i = 0; i < 25; i++) { // także rozgrzewka: po zapisie pliku karta ma zwolniony zegar
            r.upload(u, text, patches); r.offscreen(false); r.adapt(dt); last.fill(u, f, sky, true); r.wetness = air2.apply(u, r.climate, r.coverNow, *HERE, f, sky, {}, -1); moodOf(air2); air2.jove(u, *HERE, f, {}, r.dustNow, -1); air2.visor(u, *HERE, f, {}, stormAt(f, sky, r.dustNow), -1); if (i == 1 && o.people) crowd.collect(u, f, folkShare(f, sky)), passers.collect(u, f, 1), crowd.append(passers), r.crowd(crowd); }
        r.upload(u, text, patches);
        const uint8_t* px = r.offscreen(read); r.adapt(dt < 0 ? 0 : dt);
        return px;
    };
    if (!o.replay.empty()) {
        const auto track = Recorder::load(o.replay, o.root + "/logs"); if (track.empty()) { std::fprintf(stderr, "Brak nagrania %s\n", o.replay.c_str()); return 1; }
        auto where = [&](const Sample& s) { // gotowy argument dla --pose
            const Frame fr(s.pos); const double deg = 180 / std::numbers::pi, lat = std::asin(std::clamp(fr.up.z, -1., 1.)) * deg, lon = std::atan2(fr.up.y, fr.up.x) * deg;
            char b[200]; std::snprintf(b, sizeof b, "%.6f,%.6f,%.1f,%.1f,%.1f,%.2f", lat, lon, (*HERE).altitude(s.pos), std::atan2(dot(s.heading, fr.east), dot(s.heading, fr.north)) * deg, s.pitch * deg, (s.days - Sky::at(Sky::START).days) * 1440);
            return std::string(b);
        };
        std::printf("Czas %.0f s. Zaznaczone błędy:\n", track.back().t); int marks = 0;
        for (auto& s : track) if (s.has(Sample::MARK)) { std::printf("  %2d. w %.1f s: --pose %s\n", ++marks, s.t, where(s).c_str()); }
        std::vector<size_t> slow; double late = 0; for (size_t i = 60; i < track.size(); i++) if (track[i].frameMs > 25) { late++; if (slow.empty() || track[i].t - track[slow.back()].t > 2) slow.push_back(i); }
        std::printf("Zgubione klatki podczas gry: %.0f. Miejsca:\n", late); for (size_t i = 0; i < std::min<size_t>(slow.size(), 12); i++) std::printf("  %.1f s, %.0f ms, GPU %.1f ms, skala %.0f%%: --pose %s\n", track[slow[i]].t, track[slow[i]].frameMs, track[slow[i]].gpuMs, track[slow[i]].scale * 100, where(track[slow[i]]).c_str());
        auto set = [&](const Sample& s) { HERE = s.planet(); sky = s.sky(); r.cloudsOn = s.has(Sample::CLOUDS) && o.clouds; r.treesOn = s.has(Sample::TREES) && o.trees; return s.flight(); };
        if (o.tail > 0 && o.pure) { // błąd wobec wzorca: każda klatka lotu porównana z tą samą klatką uśrednioną w bezruchu. Zostaje samo migotanie, bez ruchu obrazu
            std::filesystem::create_directories(o.shots); size_t from = 0; while (from + 1 < track.size() && track[from].t < track.back().t - o.tail) from++; const size_t N = std::min<size_t>(14, track.size() - from), warm = 24, n4 = size_t(r.W) * r.H; r.look = o.look < 0 ? 3 : o.look; const size_t start = from > warm ? from - warm : 0; std::vector<std::vector<uint8_t>> live, truth; dt = -1;
            for (size_t i = start; i < from + N; i++) { wind = float(track[from].t); r.scale = o.scale > 0 ? o.scale : track[from].scale; const uint8_t* px = frame(set(track[i]), true); dt = 1 / 60.; if (i >= from) { live.emplace_back(n4); for (size_t q = 0; q < n4; q++) live.back()[q] = px[q * 4 + 1]; if (o.every < 1) stbi_write_png((o.shots + "/s" + std::to_string(i - from) + ".png").c_str(), r.W, r.H, 4, px, r.W * 4); if (i == from + N / 2) stbi_write_png((o.shots + "/kadr.png").c_str(), r.W, r.H, 4, px, r.W * 4); } }
            for (size_t i = from; i < from + N; i++) { dt = -1; const uint8_t* px = nullptr; for (int k = 0; k < 48; k++) { px = frame(set(track[i]), k == 47); dt = 1e-6; } if (i == from + N / 2) stbi_write_png((o.shots + "/wzor.png").c_str(), r.W, r.H, 4, px, r.W * 4); truth.emplace_back(n4); for (size_t q = 0; q < n4; q++) truth.back()[q] = px[q * 4 + 1]; }
            std::vector<uint8_t> map(n4), blur(n4); double sum = 0, bad = 0, off = 0; for (size_t q = 0; q < n4; q++) { float s = 0, e = 0; for (size_t i = 0; i < N; i++) { const int a = int(live[i][q]) - truth[i][q]; e += float(std::abs(a)); if (i > 1) { const int b = int(live[i - 1][q]) - truth[i - 1][q], c = int(live[i - 2][q]) - truth[i - 2][q]; if ((b > a) == (b > c)) s += float(std::min(std::abs(b - a), std::abs(b - c))); } } s /= float(N - 2); e /= float(N); sum += s; off += e; bad += s > 3; map[q] = uint8_t(std::min(255.f, s * 25)); blur[q] = uint8_t(std::min(255.f, e * 8)); }
            stbi_write_png((o.shots + "/migot.png").c_str(), r.W, r.H, 1, map.data(), r.W); stbi_write_png((o.shots + "/blad.png").c_str(), r.W, r.H, 1, blur.data(), r.W); std::printf("Czyste migotanie: średnio %.3f/255, wyraźnie %.3f%%, błąd wobec wzorca %.2f/255\n", sum / double(n4), 100 * bad / double(n4), off / double(n4)); return 0;
        }
        if (o.tail > 0 && !o.shots.empty()) { // końcówka lotu klatka po klatce, jak w grze, i mapa miejsc, które na przemian jaśnieją i ciemnieją
            std::filesystem::create_directories(o.shots); size_t from = 0; while (from + 1 < track.size() && track[from].t < track.back().t - o.tail) from++; const size_t to = std::min(track.size(), from + size_t(o.span * 60)); r.look = o.look < 0 ? 1 : o.look; dt = -1; frame(set(track[from]), true); std::vector<float> b[3], heat(size_t(r.W) * r.H); double sum = 0, bad = 0, n = 0;
            for (size_t i = from; i < to; i++) { dt = i ? std::clamp(track[i].t - track[i - 1].t, .004, .05) : 1 / 60.; wind = float(track[i].t); r.scale = o.scale > 0 ? o.scale : track[i].scale; const uint8_t* px = frame(set(track[o.still ? from : i]), true); auto& c = b[i % 3]; c.resize(heat.size()); for (size_t q = 0; q < c.size(); q++) c[q] = px[q * 4 + 1];
                if (i >= from + 20) for (size_t q = 0; q < c.size(); q++) { const float x = b[(i + 1) % 3][q], y = b[(i + 2) % 3][q], z = c[q], d = (y > x) == (y > z) ? std::min(std::abs(y - x), std::abs(z - y)) : 0; heat[q] += d; sum += d; bad += d > 6; n++; }
                if ((i - from) % 60 == 30) stbi_write_png((o.shots + "/k" + std::to_string((i - from) / 60) + ".png").c_str(), r.W, r.H, 4, px, r.W * 4); }
            std::vector<uint8_t> g(heat.size()); const float k = 255.f / (float(to - from) * 2.5f); for (size_t q = 0; q < g.size(); q++) g[q] = uint8_t(std::min(255.f, heat[q] * k)); stbi_write_png((o.shots + "/mapa.png").c_str(), r.W, r.H, 1, g.data(), r.W); std::printf("Migotanie %.1f-%.1f s: średnio %.3f/255, wyraźnie %.3f%%; od %s do %s\n", track[from].t, track[to - 1].t, sum / n, 100 * bad / n, where(track[from]).c_str(), where(track[to - 1]).c_str()); return 0;
        }
        if (o.bench) { // co czwarta klatka lotu, żeby długie nagranie nie trwało wieki
            std::vector<float> ms; dt = 1 / 15.; size_t worst = 0, step = std::max<size_t>(4, track.size() / 3000); for (size_t i = 0; i < track.size(); i += step) { frame(set(track[i]), false); ms.push_back(r.gpuMs); if (r.gpuMs > ms[worst]) worst = ms.size() - 1; }
            auto sorted = ms; std::sort(sorted.begin(), sorted.end()); std::printf("GPU na trasie gracza, %dx%d: mediana %.1f ms, 95%% klatek poniżej %.1f ms, najwięcej %.1f ms: --pose %s\n", r.W, r.H, sorted[sorted.size() / 2], sorted[sorted.size() * 95 / 100], sorted.back(), where(track[worst * step]).c_str());
        }
        if (!o.shots.empty()) {
            std::filesystem::create_directories(o.shots); dt = -1; double nextT = 0; int n = 0;
            for (auto& s : track) if (s.t >= nextT || s.has(Sample::MARK)) {
                const uint8_t* px = frame(set(s), true); char b[64]; std::snprintf(b, sizeof b, "/lot%04d-%07.2fs%s.png", n++, s.t, s.has(Sample::MARK) ? "-BLAD" : ""); stbi_write_png((o.shots + b).c_str(), r.W, r.H, 4, px, r.W * 4); if (s.t >= nextT) nextT = s.t + o.every;
            }
            std::printf("Zapisane klatki: %d\n", n);
        }
        return 0;
    }
    if (o.pilot > 0) { // lot autopilota z Rynku do podanego miejsca; rysowana co 1/30 trasy
        r.look = o.look < 0 ? 1 : o.look; const Placeholder& to = PLACEHOLDERS[o.pilot - 1]; Ride ride; Pilot p; Flight f; f.visit(PLACEHOLDERS[0]);
        if (to.planet != HERE) { Voyage v; v.start(*to.planet, f, to, sky); std::printf("Kurs: %s, %.0f s\n", v.name, v.total); std::filesystem::create_directories(o.shots.empty() ? "." : o.shots); int n = 0; for (int i = 0; v.on; i++) { v.step(f, ride, sky, {}, 1 / 60., 1); sky.days += 1 / 60. / 86400; if (v.on && v.t < v.total * n / 15.02) continue; dt = -1; const uint8_t* px = frame(f, true); stbi_write_png((o.shots + "/kurs" + (n < 10 ? "0" : "") + std::to_string(n) + ".png").c_str(), r.W, r.H, 4, px, r.W * 4); std::printf("%2d  %5.0f s  %s  %12.3f km  %10.3f km/s\n", n++, v.t, HERE->name, HERE->clearance(f.pos) / 1000, length(ride.vel) / 1000); } return 0; }
        p.start((*HERE), f, to, {}); std::filesystem::create_directories(o.shots.empty() ? "." : o.shots); int n = 0; double t = 0;
        std::printf("Autopilot: %s, %.0f s\n", p.name, p.total); for (int i = 0; p.on; i++, t += 1 / 60.) {
            p.step(f, ride, (*HERE), {}, 1 / 60., 1); wind = float(t); if (t < p.total * n / 11.02) continue;
            Flight eye = f; stretch = feelRide(eye, ride, t); shown = &ride; dt = -1; const uint8_t* px = frame(eye, true); char b[64]; std::snprintf(b, sizeof b, "/auto%02d.png", n++); if (!o.shots.empty()) stbi_write_png((o.shots + b).c_str(), r.W, r.H, 4, px, r.W * 4);
        }
        return 0;
    }
    if (o.launch) { // start z Rynku na orbitę i powrót, z fizyką gry; co czwarta klatka jest rysowana
        r.look = o.look < 0 ? 1 : o.look; Ride ride; Flight f; f.visit(PLACEHOLDERS[0]); f.heading = f.heading * .3 + f.right() * -1; f.heading = normalize(f.heading); dt = -1; frame(f, true); dt = 1 / 15.; double t = 0, next = 0, down = 0; std::vector<float> ms; int n = 0; if (!o.shots.empty()) std::filesystem::create_directories(o.shots);
        for (int i = 0; t < 900; i++, t += 1 / 60.) {
            const bool back = down > 0; if (!back && (*HERE).altitude(f.pos) > 400e3) { down = t; std::printf("400 km po %.0f s, koniec ciągu, spadam\n", t); }
            if (back && (*HERE).clearance(f.pos) < 3) break;
            f.pitch += ((back ? -1.1 : t < 6 ? .15 : 1.25) - f.pitch) * .012; const bool rise = t < 8; ride.step(f, (*HERE), {.forward = back || rise ? 0. : 1., .up = rise ? 1. : 0.}, 1 / 60., 1, true); sky.advance(1 / 60. / 86400, f.pos); wind = float(t);
            if (i % (t < 60 ? 4 : 12)) continue;
            Flight eye = f; stretch = feelRide(eye, ride, t); shown = &ride; const bool keep = t >= next && !o.shots.empty(); const uint8_t* px = frame(eye, keep); ms.push_back(r.gpuMs);
            if (keep) { char b[64]; std::snprintf(b, sizeof b, "/start%03.0fs.png", t); stbi_write_png((o.shots + b).c_str(), r.W, r.H, 4, px, r.W * 4); next = t + o.every; n++;
                std::printf("%4.0f s  %8.1f km  %7.2f km/s  Mach %4.1f  napór %.2f  bariera %.2f  żar %.2f\n", t, (*HERE).altitude(f.pos) / 1000, length(ride.vel) / 1000, ride.mach, ride.press, ride.buffet, ride.heat); }
        }
        std::sort(ms.begin(), ms.end()); std::printf("Cały lot %.0f s. GPU: mediana %.1f ms, 95%% klatek poniżej %.1f ms\n", t, ms[ms.size() / 2], ms[ms.size() * 95 / 100]); return 0;
    }
    if (o.bench) {
        for (int i = 0; i < 30; i++) frame(route(0), false); // rozgrzewka zegarów karty
        float sum = 0, top = 0, land = 0, sky2 = 0; const int N = 600; size_t most = 0; dt = 1 / 60.;
        for (int i = 0; i < N; i++) { frame(route(double(i) / N), false); sum += r.gpuMs; land += r.groundMs; sky2 += r.cloudMs; if (o.automatic) r.autoRes.add(r.gpuMs, 1000 / 60.f, r.scale); top = std::max(top, r.gpuMs); most = std::max(most, picker.out.size()); }
        std::printf("GPU %dx%d: średnio %.2f ms, najwięcej %.2f ms (budżet 14,7 ms), z tego teren średnio %.2f ms, chmury %.2f ms; skala na końcu %.0f%%\n", r.W, r.H, sum / N, top, land / N, sky2 / N, r.scale * 100);
        r.scale = Renderer::SCALE;
        std::printf("teren: najwięcej %zu kawałków po 8192 trójkąty\n", most);
        dt = -1;
        for (auto [la, lo] : {std::pair{52.2497, 21.0122}, {27.9, 86.9}, {40.0, -105.6}}) { // grunt narysowany musi być tam, gdzie grunt z kolizji
            Flight f; f.place((*HERE), la, lo, 1.8); f.pitch = -Flight::MAX_PITCH; frame(f, true);
            std::printf("zgodność gruntu %.1f %.1f: oczy na 1.80 m, na obrazie %.2f m\n", la, lo, r.below * std::sin(Flight::MAX_PITCH));
        }
        // Drżenie: kamera przesunięta o 0,01 mm musi dać prawie ten sam obraz.
        struct { const char* name; double lat, lon, h; } spots[] = {
            {"Rynek, 1,8 m", 52.2497, 21.0122, 1.8}, {"przy linii 50N 20E, 1,8 m", 49.99999, 20.00001, 1.8}, {"Rynek, 1 km", 52.2497, 21.0122, 1000}, {"orbita 400 km", 52.2497, 21.0122, 4e5}};
        for (auto& p : spots) {
            Flight f; f.place((*HERE), p.lat, p.lon, p.h); f.pitch = -.3;
            const uint8_t* px = frame(f, true); std::vector<uint8_t> a(px, px + size_t(r.W) * r.H * 4);
            f.pos = f.pos + f.right() * 1e-5; px = frame(f, true);
            int worst = 0; size_t changed = 0;
            for (size_t i = 0; i < a.size(); i++) { int d = std::abs(int(a[i]) - px[i]); worst = std::max(worst, d); changed += d > 8; }
            std::printf("drżenie, %s: największa różnica %d/255, wyraźnie zmienionych %.4f%%\n", p.name, worst, 100. * double(changed) / double(a.size()));
        }
        // Pulsowanie w locie: jasność kwadratów 16x16 ma się zmieniać równo, a nie skakać tam i z powrotem między klatkami.
        struct { const char* name; double lat, lon, h, dir, pitch; int min; } flights[] = {{"miasto pod Słońce", 52.2320, 21.0165, 170, 262, -.1, 330}, {"las", 52.33, 20.62, 130, 40, -.17, 340}, {"Himalaje", 27.70, 86.70, 4500, 60, -.12, 60}};
        for (auto& p : flights) {
            sky = Sky::at(Sky::START + p.min * 60); Flight f; f.place((*HERE), p.lat, p.lon, 0); f.pos = f.up() * ((*HERE).level(f.pos) + p.h); double a = radians(p.dir); f.heading = f.heading * std::cos(a) + f.right() * std::sin(a); f.pitch = p.pitch; dt = -1; frame(f, true); dt = 1 / 60.;
            const int bw = r.W / 16, bh = r.H / 16; std::vector<float> b[3]; double sum = 0, top2 = 0; size_t n = 0;
            for (int k = 0; k < 24; k++) {
                f.pos = f.pos + f.forward() * .5; const uint8_t* px = frame(f, true); auto& c = b[k % 3]; c.assign(size_t(bw) * bh, 0);
                for (int y = 0; y < bh * 16; y += 2) for (int x = 0; x < bw * 16; x += 2) c[size_t(y / 16) * bw + x / 16] += px[(size_t(y) * r.W + x) * 4 + 1] / 64.f;
                if (k >= 2) for (size_t q = 0; q < c.size(); q++) { double d = std::abs(b[(k - 2) % 3][q] - 2 * b[(k - 1) % 3][q] + c[q]); sum += d; top2 = std::max(top2, d); n++; }
            }
            std::printf("pulsowanie w locie 30 m/s, %s: średnio %.3f/255, najwięcej %.1f/255\n", p.name, sum / n, top2);
        }
        // Migotanie liści. Wolny krok: pojedyncze piksele, które na przemian jaśnieją i ciemnieją. Marsz 1,2 m/s: to samo dla kwadratów 4x4,
        // bo przy takim ruchu listki i tak przesuwają się przez piksele. Z --shots zapisuje też mapę migoczących miejsc.
        struct { const char* name; double lat, lon, h, dir, pitch; int min; } walks[] = {{"w lesie", 52.33, 20.62, 0, 40, .1, 60}, {"skraj lasu", 52.33, 20.62, 80, 40, -.17, 240}, {"drzewa w parku", 52.2465, 21.0130, 135, 0, -.2, 240}, {"Rynek", 52.24975, 21.01226, 0, -41, .1, 0}, {"Starówka z góry", 52.2490, 21.0132, 165, -35, -.5, 0}, {"Starówka z 1 km", 52.2440, 21.0150, 700, -20, -.7, 0}};
        for (auto& p : walks) for (int side : {1, 4}) {
            sky = Sky::at(Sky::START + p.min * 60); Flight f; f.place((*HERE), p.lat, p.lon, 0); f.pos = f.up() * ((*HERE).radius + std::max(p.h, (*HERE).ground(f.pos) + Flight::EYE)); double a = radians(p.dir); f.heading = f.heading * std::cos(a) + f.right() * std::sin(a); f.pitch = p.pitch; dt = -1; frame(f, true); dt = 1 / 60.;
            const int bw = r.W / side, bh = r.H / side; const size_t N2 = size_t(bw) * bh; std::vector<float> b[3]; double sum = 0; size_t n = 0, bad = 0; std::vector<uint8_t> heat(N2); const float limit = side == 1 ? 12 : 5;
            for (int k = 0; k < 14; k++) {
                f.pos = f.pos + f.right() * (side == 1 ? .003 : .02); wind = k / 60.f; const uint8_t* px = frame(f, true); auto& c = b[k % 3]; c.assign(N2, 0);
                for (int y = 0; y < bh * side; y++) for (int x = 0; x < bw * side; x++) c[size_t(y / side) * bw + x / side] += px[(size_t(y) * r.W + x) * 4 + 1] / float(side * side);
                if (k >= 4) for (size_t q = 0; q < N2; q++) { float x = b[(k - 2) % 3][q], y = b[(k - 1) % 3][q], z = c[q], d = std::min(std::abs(y - x), std::abs(z - y)); if ((y > x) == (y > z) && y != x && y != z) { sum += d; bad += d > limit; heat[q] = uint8_t(std::min(255.f, heat[q] + d)); } n++; }
            }
            if (!o.shots.empty()) { std::filesystem::create_directories(o.shots); stbi_write_png((o.shots + "/migotanie-" + std::to_string(int(&p - walks)) + "-" + std::to_string(side) + ".png").c_str(), bw, bh, 1, heat.data(), bw); }
            std::printf("migotanie, %s, %s: średnio %.3f/255, wyraźnie migocze %.3f%%\n", p.name, side == 1 ? "wolny krok, piksele" : "marsz, kwadraty 4x4", sum / n, 100. * bad / n);
        }
    }
    if (!o.shots.empty()) {
        std::filesystem::create_directories(o.shots); dt = -1;
        auto save = [&](const Flight& f, const std::string& name) {
            const uint8_t* px = frame(f, true);
            stbi_write_png((o.shots + "/" + name + ".png").c_str(), r.W, r.H, 4, px, r.W * 4);
            std::printf("%s: %.1f m, GPU %.2f ms (teren z cieniem %.1f, sam cień %.1f, sadzenie %.1f, chmury %.1f, powietrze %.1f, promienie %.1f, obiektyw %.1f)\n", name.c_str(), (*HERE).altitude(f.pos), r.gpuMs, r.groundMs, r.shadeMs, r.plantMs, r.cloudMs, r.airMs, r.rayMs, r.lensMs);
        };
        int i = 1; Flight f;
        for (auto& p : o.poses) { // kolejne ujęcia z wiersza poleceń zamiast stałego zestawu
            f.place((*HERE), p[0], p[1], 0); sky = {base, {}, {}}; if (extra.last) sky.days += p[5] / 1440; else sky.advance(p[5] / 1440, f.pos); /* w scenariuszu jak w Scenarios::go: inaczej pogoda na ujęciu różni się od tej w grze */ f.pos = f.up() * (HERE->level(f.pos) + std::max(p[2] + HERE->datum, HERE->ground(f.pos) + Flight::EYE));
            double a = radians(p[3]); f.heading = f.heading * std::cos(a) + f.right() * std::sin(a); f.pitch = radians(p[4]); f.roll = radians(p[6]); save(f, "poza" + std::to_string(i++));
        }
        if (!o.poses.empty()) return 0;
        if (extra.last) { for (auto* s : Scenarios::all()) if (s->on) for (auto& p : s->spots()) { Scenarios::go(*s, p, scene, sky); save(scene, std::string(s->id) + std::to_string(i++)); } return 0; }
        for (const Placeholder& p : PLACEHOLDERS) { if (p.planet != HERE) continue; f.visit(p); save(f, "atrapa" + std::to_string(i++)); }
        for (double h : {300., 10e3, 400e3, 20e6, 400e6}) {
            f.place((*HERE), 52.2497, 21.0122, h);
            f.pitch = h < 1e6 ? -.35 : -Flight::MAX_PITCH;
            save(f, "wys" + std::to_string(long(h)));
        }
        f.place((*HERE), 90, 0, 2e6); f.pitch = -1.2; save(f, "biegun");
        // Bieguny z góry, każdy w swoje lato: granice śniegu i lodu nie mogą być okręgami.
        for (int side : {1, -1}) { sky = Sky::at(Sky::START + (side < 0 ? 15'811'200 : 0)); f.place((*HERE), 89.9 * side, 0, 9e6); f.pitch = -Flight::MAX_PITCH; save(f, side > 0 ? "polnoc" : "poludnie"); }
        sky = Sky::at(Sky::START);
        f.place((*HERE), 0, 179.99, 5000); f.pitch = -.4; save(f, "linia-dat");
        // Powietrze na kolejnych wysokościach, ten sam kierunek: Pałac Kultury z Rynku i dalej w górę.
        for (double h : {1.8, 3e3, 12e3, 35e3, 80e3, 200e3}) { f.place((*HERE), 52.2497, 21.0122, h); f.pitch = .05 - std::acos((*HERE).radius / ((*HERE).radius + h)); save(f, "powietrze" + std::to_string(long(h))); }
        // Góry i cienie: Himalaje, Alpy i Tatry przy niskim Słońcu.
        struct { const char* name; double lat, lon, h, dir, pitch; int min; } hills[] = {{"himalaje", 27.70, 86.70, 1500, 60, -.12, 60}, {"alpy", 45.75, 7.60, 1800, 200, -.2, 370}, {"alpy-poludnie", 45.75, 7.60, 1800, 200, -.2, 0},
            {"tatry", 49.35, 20.05, 1200, 180, -.12, 360}, {"kanion", 36.0, -112.2, 1500, 20, -.25, 180}, {"gory-z-gory", 46.2, 8.0, 60e3, 90, -1.0, 390}, {"stopa-gory", 45.75, 7.60, 1.8, 200, .12, 370}};
        for (auto& p : hills) { sky = Sky::at(Sky::START + p.min * 60); f.place((*HERE), p.lat, p.lon, p.h); double a = radians(p.dir); f.heading = f.heading * std::cos(a) + f.right() * std::sin(a); f.pitch = p.pitch; save(f, p.name); }
        // Zmierzch i noc; o 23 UTC widać Drogę Mleczną.
        for (int m : {465, 495, 525, 690}) { sky = Sky::at(Sky::START + m * 60); f.place((*HERE), 52.2497, 21.0122, 300); dvec3 s = sky.sun(), up = f.up(); f.heading = normalize(s - up * dot(s, up)); f.pitch = m > 600 ? .6 : .15; save(f, "zmierzch" + std::to_string(m)); }
        // Orion z kosmosu: kontrola położenia i odbicia lustrzanego gwiazd (rektascensja 5h35m, deklinacja 0).
        sky = Sky::at(Sky::START); { dvec3 d = sky.fromStars({std::cos(radians(83.8)), std::sin(radians(83.8)), 0}); f.pos = d * 2e7; f.heading = {0, 0, 1}; f.pitch = Flight::MAX_PITCH; save(f, "orion"); }
        { dvec3 d = sky.sun(); f.pos = normalize(d * -1 + dvec3{0, 0, .45}) * 2e7; dvec3 up = f.up(), to = normalize(f.pos * -1); f.heading = normalize(d - up * dot(d, up)); f.pitch = -Flight::MAX_PITCH + .25; (void)to; save(f, "nocna-strona"); }
    }
    return 0;
}
