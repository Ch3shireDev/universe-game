#pragma once
// Scenariusze: opcjonalne moduły z katalogu scenariusze/. Gra zna tylko ten plik, a spis modułów pisze Makefile z listy katalogów.
// Wyłączony moduł nie kosztuje nic: jego shader nie jest nawet wczytany. Jak dodać własny: scenariusze/README.md.
#include <string_view>
#include "render.hpp"
#include "ride.hpp"
#include "sky.hpp"
#include "sound.hpp"
#include "view.hpp"

struct Scenario {
    using Data = std::array<std::array<float, 4>, 16>; // to, co dostaje shader jako S.v[16]; więcej karta nie gwarantuje w stałych wpychanych
    struct Spot { const char* name; double lat, lon, high, look, pitch, minutes = NAN; const Planet* world = &EARTH; }; // high: m nad gruntem; look, pitch: stopnie; minutes: chwila względem zero(), NAN: bez zmiany zegara
    // Kamera względem Ziemi, także gdy gracz jest w układzie innego ciała, np. na Księżycu.
    struct Home {
        bool away; dvec3 pos; Frame here; const Sky& sky;
        Home(const Flight& f, const Sky& s) : away(HERE != &EARTH), pos(away ? s.carry(f.pos, *HERE, EARTH) : f.pos), here(f.pos), sky(s) {}
        bool near() const { return length(pos) < 3e9; } // dalej budowla jest mniejsza od piksela
        std::array<float, 4> dir(dvec3 v, double w) const { const F3 k = f3(here.local(away ? sky.fromStars(sky.toStars(v, EARTH), *HERE) : v)); return {k.x, k.y, k.z, float(w)}; } // z osi Ziemi do osi kamery
        std::array<float, 4> centre() const { return dir(pos * -1., away); } // home w stage.glsl
    };
    const char *id, *name;
    bool on = false;
    Scenario(const char* id, const char* name) : id(id), name(name) {}
    virtual ~Scenario() = default;
    virtual std::vector<Spot> spots() const = 0;                    // miejsca na liście spod klawisza J; pierwsze otwiera się przy włączeniu
    virtual const Placeholder* stop() const { return nullptr; }     // cel autopilota na liście spod Tab, gdy moduł jest włączony; musi istnieć cały czas
    virtual double zero() const { return Sky::at(Sky::START).days; } // chwila, od której liczą się minuty w spots() i w --pose
    virtual void enter() {}                                         // włączenie i wyłączenie: tu podmienia się np. tor Księżyca
    virtual void leave() {}
    virtual bool key(KeySym, Flight&, Ride&, std::string&) { return false; } // własny klawisz modułu; tekst trafia na ekran
    virtual bool drive(Flight&, Ride&, const FlightInput&, double) { return false; } // true: w tej klatce statkiem kieruje moduł
    virtual bool anchored(const Sky&) const { return false; }       // true: gracz zostaje przy Ziemi, nawet gdy bliżej jest inne ciało
    virtual bool draw(Data&, const Uniforms&, const Flight&, const Sky&) = 0;        // false: nie ma czego rysować
    virtual void shake(Flight&, const Sky&, double) {}              // rusza tylko obrazem, nie torem lotu
    virtual void listen(Sound&, const Flight&, const Sky&) {}
    virtual std::vector<std::string> say(const Flight&, const Sky&) { return {}; } // wiersze na górze ekranu
    virtual void test(const std::function<void(bool, const char*, double)>&) {}
};

struct Scenarios {
    static std::vector<Scenario*>& all() { static std::vector<Scenario*> v; return v; }
    struct Join { explicit Join(Scenario* s) { all().push_back(s); } };
    int page = 0; // strona listy miejsc: cyfr jest za mało na wszystkie
    double tempo = 1, before = NAN; Scenario* last = nullptr; // before: zegar sprzed scenariusza
    static constexpr double PACES[] = {1, 2, 5, 10, 30, 60, 120};

    bool any() const { for (auto* s : all()) if (s->on) return true; return false; }
    static std::vector<const Placeholder*> stops(const Planet& e) { std::vector<const Placeholder*> v; for (auto* s : all()) if (const Placeholder* p = s->on ? s->stop() : nullptr; p && p->planet == &e) v.push_back(p); return v; }
    static Scenario* find(std::string_view id) { for (auto* s : all()) if (id == s->id) return s; return nullptr; }
    static bool anchored(const Sky& sky) { for (auto* s : all()) if (s->on && s->anchored(sky)) return true; return false; }
    void set(Renderer& r, Scenario& s, bool on) {
        if (s.on == on) return; r.wait();
        if (on) { if (!r.extra(s.id)) return; s.on = true; last = &s; tempo = 1; s.enter(); }
        else { s.on = false; s.leave(); r.drop(s.id); if (last == &s) { last = nullptr; for (auto* q : all()) if (q->on) last = q; } if (!any()) tempo = 1; }
        r.fresh = true;
    }
    // --scenario winda,pierscien
    bool open(Renderer& r, const std::string& list) {
        for (size_t a = 0; a < list.size();) { const size_t b = std::min(list.find(',', a), list.size()); const std::string id = list.substr(a, b - a); a = b + 1; Scenario* s = find(id);
            if (!s) { std::fprintf(stderr, "Nie ma scenariusza „%s”. Są:", id.c_str()); for (auto* q : all()) std::fprintf(stderr, " %s", q->id); std::fprintf(stderr, "\n"); return false; } set(r, *s, true); }
        return true;
    }
    static void go(const Scenario& s, const Scenario::Spot& p, Flight& f, Sky& sky) {
        HERE = p.world; if (!std::isnan(p.minutes)) { sky = {s.zero() + p.minutes / 1440, {}, {}}; } f = {}; f.place(*HERE, p.lat, p.lon, p.high);
        const double a = radians(p.look); f.heading = f.heading * std::cos(a) + f.right() * std::sin(a); f.pitch = radians(p.pitch);
    }
    void faster(int way) { int k = 0; while (k + 1 < int(std::size(PACES)) && PACES[k] < tempo) k++; tempo = PACES[std::clamp(k + way, 0, int(std::size(PACES)) - 1)]; }
    // Lista spod klawisza J: najpierw moduły, potem miejsca ostatnio włączonego.
    int rows() const { return int(all().size()); }
    int perPage() const { return std::max(10 - rows(), 1); }
    int pages() const { return last ? std::max((int(last->spots().size()) + perPage() - 1) / perPage(), 1) : 1; }
    void list(Uniforms& u, Text& text, int W, int H) const {
        const float px = 26.f * H / 1080; int y = H / 5, n = 1; auto line = [&](const std::string& t, float a) { text.add(u, t, W / 2, y, px, a, 1); y += int(px * 1.45f); };
        line(all().empty() ? "Brak modułów w katalogu scenariusze/" : page + 1 < pages() ? "Scenariusze: cyfra włącza i wyłącza, J dalsze miejsca" : "Scenariusze: cyfra włącza i wyłącza, J zamyka", .95f);
        for (auto* s : all()) line(std::to_string(n++) + "   " + s->name + (s->on ? "   (włączony)" : ""), s->on ? .95f : .7f);
        if (last) { const auto v = last->spots(); for (size_t k = size_t(page * perPage()); k < v.size(); k++) if (const auto& p = v[k]; n < 11) line(std::to_string(n++ % 10) + "   przenieś: " + p.name, .95f); }
    }
    void draw(Renderer& r, const Uniforms& u, const Flight& f, const Sky& sky) const { for (auto* s : all()) if (s->on) { Scenario::Data d{}; const bool seen = s->draw(d, u, f, sky); r.feed(s->id, seen ? d.data()->data() : nullptr); } }
    void say(Uniforms& u, Text& text, const Flight& f, const Sky& sky, int W, int H) const {
        const float px = 24.f * H / 1080; int y = H / 12 + int(px * 1.5f); auto line = [&](const std::string& t) { text.add(u, t, W / 2, y, px, .95f, 1); y += int(px * 1.4f); };
        for (auto* s : all()) if (s->on) for (auto& t : s->say(f, sky)) if (!t.empty()) line(t);
        if (tempo != 1) line(fmt("Czas x%.0f", tempo));
    }
};
#if __has_include("scenariusze.hpp")
#include "scenariusze.hpp" // build/scenariusze.hpp, patrz Makefile
#endif
