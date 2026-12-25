#pragma once
// Gra w oknie: klawisze, mysz, lot, autopilot, napisy, nagrywanie i dziennik FPS.
#include <chrono>
#include <unistd.h>
#include "ambient.hpp"
#include "mouse.hpp"
#include "offscreen.hpp"
#include "perf.hpp"
#include "scenario.hpp"
#include "track.hpp"

static int play(Renderer& r, const AirTables& air, Text& text, Display* dpy, int scr, bool full, const Options& o, const std::string& root) {
    const double demo = o.demo; r.look = o.look < 0 ? 1 : o.look; // w grze domyślnie kamera nasobna
    r.taa = o.taa; r.mist = o.mist; r.wet = o.wet; r.grime = o.grime; r.raysOn = o.rays; r.cloudsOn = o.clouds; r.treesOn = o.trees; r.housesOn = o.houses; if (o.scale > 0) { r.scale = o.scale; r.autoRes.on = false; }
    LastView last2;
    ::Window win = XCreateSimpleWindow(dpy, RootWindow(dpy, scr), 0, 0, r.W, r.H, 0, 0, 0);
    XStoreName(dpy, win, "Wszechświat");
    XSelectInput(dpy, win, KeyPressMask | KeyReleaseMask | ButtonPressMask | StructureNotifyMask | FocusChangeMask | PointerMotionMask);
    Atom del = XInternAtom(dpy, "WM_DELETE_WINDOW", 0), state = XInternAtom(dpy, "_NET_WM_STATE", 0), fs = XInternAtom(dpy, "_NET_WM_STATE_FULLSCREEN", 0);
    XSetWMProtocols(dpy, win, &del, 1);
    if (full) XChangeProperty(dpy, win, state, 4, 32, PropModeReplace, reinterpret_cast<unsigned char*>(&fs), 1);
    const long direct = 1; // pełny ekran bez pośrednictwa menedżera okien
    if (full) XChangeProperty(dpy, win, XInternAtom(dpy, "_NET_WM_BYPASS_COMPOSITOR", 0), 6, 32, PropModeReplace, reinterpret_cast<const unsigned char*>(&direct), 1);
    XMapWindow(dpy, win); XkbSetDetectableAutoRepeat(dpy, 1, nullptr); XFlush(dpy);
    char none[8]{}; Pixmap pm = XCreateBitmapFromData(dpy, win, none, 8, 8); XColor black{};
    Cursor blank = XCreatePixmapCursor(dpy, pm, pm, &black, &black, 0, 0);

    VkXlibSurfaceCreateInfoKHR xs{VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR}; xs.dpy = dpy; xs.window = win;
    VkSurfaceKHR surf; VKC(vkCreateXlibSurfaceKHR(r.g.inst, &xs, 0, &surf));
    VkBool32 can = 0; vkGetPhysicalDeviceSurfaceSupportKHR(r.g.pd, r.g.qf, surf, &can);
    if (!can) { std::fprintf(stderr, "Karta nie obsługuje tego okna\n"); return 1; }
    VkSwapchainKHR sw = 0; std::vector<VkImage> images; std::vector<VkSemaphore> done; VkExtent2D ext{};
    VkSemaphoreCreateInfo sc{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO}; VkSemaphore acq[2]; for (auto& q : acq) VKC(vkCreateSemaphore(r.g.d, &sc, 0, &q)); size_t turn = 0; // dwa na zmianę: poprzednia klatka może jeszcze czekać na swój
    auto makeSwap = [&] {
        vkDeviceWaitIdle(r.g.d);
        VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(r.g.pd, surf, &c));
        ext = c.currentExtent; if (!ext.width || !ext.height) return false;
        uint32_t n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(r.g.pd, surf, &n, 0);
        std::vector<VkSurfaceFormatKHR> f(n); vkGetPhysicalDeviceSurfaceFormatsKHR(r.g.pd, surf, &n, f.data());
        VkSurfaceFormatKHR k = f[0]; for (auto& x : f) if (x.format == VK_FORMAT_B8G8R8A8_UNORM || x.format == VK_FORMAT_R8G8B8A8_UNORM) { k = x; break; }
        VkSwapchainCreateInfoKHR s{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
        s.surface = surf; s.minImageCount = std::max(3u, c.minImageCount); if (c.maxImageCount) s.minImageCount = std::min(s.minImageCount, c.maxImageCount);
        s.imageFormat = k.format; s.imageColorSpace = k.colorSpace; s.imageExtent = ext; s.imageArrayLayers = 1; s.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        s.preTransform = c.currentTransform; s.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; s.presentMode = VK_PRESENT_MODE_FIFO_KHR; s.clipped = 1; s.oldSwapchain = sw;
        VkSwapchainKHR old = sw; VKC(vkCreateSwapchainKHR(r.g.d, &s, 0, &sw)); if (old) vkDestroySwapchainKHR(r.g.d, old, 0);
        vkGetSwapchainImagesKHR(r.g.d, sw, &n, 0); images.resize(n); vkGetSwapchainImagesKHR(r.g.d, sw, &n, images.data());
        while (done.size() < n) { VkSemaphore x; VKC(vkCreateSemaphore(r.g.d, &sc, 0, &x)); done.push_back(x); }
        if (int(ext.width) != r.W || int(ext.height) != r.H) r.resize(int(ext.width), int(ext.height));
        return true;
    };
    makeSwap();

    Crowd crowd, passers; for (auto& c : cities) if (!c.clear.empty() && o.people) crowd.density = o.crowd, crowd.start(c);
    PatchPicker picker; Flight f; f.visit(PLACEHOLDERS[0]); Ride ride; Pilot pilot; Voyage trip; Conditions conditions; conditions.forceRain = o.rain; conditions.forceWind = o.gust; double thump = 0; bool heavy = true, loud = true; Sound sound; double heavyShow = 0, loudShow = 0, noteShow = 0; std::string note; double lastAlt = (*HERE).altitude(f.pos), lastMach = 0; Sky sky = Sky::at(Sky::START);
    if (demo == 0 && o.replay.empty()) { const std::time_t today = std::time(nullptr); sky = Sky::at(today - today % 86400 + 41400); } // dzisiejsza data, ale południe: pora roku ma być prawdziwa, a po ciemku nic nie widać. Klawisz N daje prawdziwą godzinę
    Scenarios extra; double extraShow = 0; if (!o.scenario.empty()) { if (!extra.open(r, o.scenario)) return 1; if (demo == 0 && o.replay.empty() && extra.last) { extra.before = sky.days; Scenarios::go(*extra.last, extra.last->spots()[0], f, sky); ride.hover = HERE->clearance(f.pos) > 3; } }
    Mouse mouse; if (!mouse.init(dpy)) std::fprintf(stderr, "Brak XInput2, rozglądanie się nie zadziała\n");
    bool key[256]{}, grabbed = false, run = true, showFps = true;
    auto down = [&](KeySym s) { return key[XKeysymToKeycode(dpy, s) & 255]; };
    auto grab = [&](bool on) {
        if (on == grabbed) return;
        grabbed = on; mouse.stop();
        if (on) {
            XGrabPointer(dpy, win, 1, PointerMotionMask | ButtonPressMask, GrabModeAsync, GrabModeAsync, win, blank, CurrentTime); // win: kursor nie wyjdzie z okna
            XWarpPointer(dpy, 0, win, 0, 0, 0, 0, r.W / 2, r.H / 2); // kursor stoi w oknie, a ruch przychodzi osobno
        } else XUngrabPointer(dpy, CurrentTime);
    };
    const std::string cfg = root + "/ustawienia.cfg"; double sens = 1, sensShow = 0;
    { std::ifstream c(cfg); std::string k; double v; while (c >> k >> v) if (k == "czulosc_myszy") sens = std::clamp(v, .1, 10.); else if (k == "lot" && demo == 0) heavy = v > .5; else if (k == "dzwiek") loud = v > .5; else if (k == "mgla" && demo == 0 && o.mist == 1) r.mist = std::clamp(float(v), 0.f, 4.f); else if (k == "wilgoc" && demo == 0 && o.wet == .7f) r.wet = std::clamp(float(v), 0.f, 1.f); }
    if (std::ifstream c(cfg); demo == 0 && o.look < 0) { std::string k; double v; while (c >> k >> v) if (k == "kamera") r.look = std::clamp(int(v), 0, 3); }
    const Planet* menu = HERE; double menuShow = 0; double wetShow = 0, mistShow = 0, lookShow = 0; bool labels = o.labels; double step = 0, lean = 0; auto keep = [&] { std::ofstream(cfg) << "czulosc_myszy " << sens << "\nmgla " << r.mist << "\nwilgoc " << r.wet << "\nkamera " << r.look << "\nlot " << heavy << "\ndzwiek " << loud << "\n"; };
    dvec3 axis; // wygładzone wejście: x naprzód, y w prawo, z w górę
    FrameStats stats; FpsLog log; log.open(root + "/logs");
    const std::vector<Sample> track = o.replay.empty() ? std::vector<Sample>{} : Recorder::load(o.replay, root + "/logs"); size_t at = 0; if (!o.replay.empty() && track.empty()) { std::fprintf(stderr, "Brak nagrania\n"); return 1; }
    Recorder rec; if (track.empty() && demo == 0) rec.open(root + "/logs"); bool mark = false; double markShow = 0;
    using Clock = std::chrono::steady_clock; auto start = Clock::now(), last = start; double nextLog = 1, smooth = 1 / 60., pace = 1, wheel = 1;
    sound.load(root + "/assets/sound/tlo.bin"); if (o.sound && demo == 0 && track.empty() && !soundStart(sound)) std::fprintf(stderr, "Brak dźwięku: nie udało się otworzyć karty dźwiękowej\n");
    if (demo > 0 && o.pilot) { const Placeholder& p = PLACEHOLDERS[o.pilot - 1]; if (p.planet == HERE) pilot.start(*HERE, f, p, {}); else trip.start(*p.planet, f, p, sky); } // próba autopilota w prawdziwym oknie, przyspieszona
    std::vector<float> all; double hint = 12;
    while (run) {
        // Najpierw czekanie na wolny obraz, dopiero potem mysz i klawisze: inaczej ruch byłby o klatkę spóźniony.
        uint32_t ix; VkResult a = sw ? vkAcquireNextImageKHR(r.g.d, sw, UINT64_MAX, acq[turn], 0, &ix) : VK_ERROR_OUT_OF_DATE_KHR;
        if (a == VK_ERROR_OUT_OF_DATE_KHR) { if (!makeSwap()) usleep(50'000); continue; }
        VKC(a);
        auto now = Clock::now(); double raw = std::chrono::duration<double>(now - last).count(), t = std::chrono::duration<double>(now - start).count(); last = now;
        // Ekran odświeża się równo, a zegar procesora drży o ułamek milisekundy: ruch liczymy z czasu uśrednionego.
        smooth = std::abs(raw - smooth) < .003 ? smooth + (raw - smooth) * .08 : raw;
        const double dt = std::min(smooth, 0.05);
        stats.add(float(raw * 1000), r.gpuMs); if (t > 1.5) all.push_back(float(raw * 1000));

        while (XPending(dpy)) {
            XEvent e; XNextEvent(dpy, &e);
            if (mouse.event(dpy, e, grabbed)) continue;
            if (e.type == ClientMessage && Atom(e.xclient.data.l[0]) == del) run = false;
            else if (e.type == KeyPress) {
                key[e.xkey.keycode & 255] = true; KeySym s = XLookupKeysym(&e.xkey, 0);
                if (s == XK_j) { if (extraShow > 0 && extra.page + 1 < extra.pages()) extra.page++, extraShow = 15; else extraShow = extraShow > 0 ? 0 : 15, extra.page = 0; menuShow = 0; continue; } // opcjonalne scenariusze
                if (const int n = s == XK_0 ? 9 : int(s) - XK_1; extraShow > 0 && n >= 0 && n < 10) {
                    const Scenario::Spot* to = nullptr; std::vector<Scenario::Spot> places; if (n < extra.rows()) { Scenario& q = *Scenarios::all()[size_t(n)]; if (!extra.any()) extra.before = sky.days; extra.set(r, q, !q.on); if (q.on) places = q.spots(), to = &places[0]; else if (!extra.any() && !std::isnan(extra.before)) sky = {extra.before, {}, {}}, r.fresh = true; }
                    else if (extra.last) { places = extra.last->spots(); if (const size_t k = size_t(n - extra.rows() + extra.page * extra.perPage()); k < places.size()) to = &places[k]; }
                    if (to) { Scenarios::go(*extra.last, *to, f, sky); extra.tempo = 1; axis = {}; pilot.on = trip.on = false; ride.stop(); ride.hover = HERE->clearance(f.pos) > 3; r.fresh = true; r.weatherDay = -1e9; lastAlt = 1e30; note = to->name; noteShow = 5; extraShow = 0; } else extraShow = 15; continue; }
                if (extra.any() && (s == XK_comma || s == XK_period)) { extra.faster(s == XK_period ? 1 : -1); continue; }
                if (bool took = false; extra.any()) { for (auto* q : Scenarios::all()) if (q->on && !took && q->key(s, f, ride, note)) took = true, noteShow = 4, pilot.on = trip.on = false; if (took) continue; }
                if (s == XK_Tab) { extraShow = 0; // lista miejsc: pierwszy raz dla świata, na którym jesteś, potem kolejne światy
                    if (menuShow <= 0) menu = HERE; else do menu = WORLDS[size_t(menu->id + 1) % std::size(WORLDS)]; while (!menu->open()); menuShow = 12; continue; }
                const bool storm = menuShow > 0 && menu == &MARS && s == XK_0 && MARS.terrain; if (storm && !MarsWeather(sky.days).lookout(sky, HERE == &MARS ? f.up() : dvec3{}, DUST_SPOT)) { note = "Na Marsie jest teraz spokojnie, żadnej burzy"; noteShow = 4; continue; }
                const Placeholder* stop = nullptr; if (const int n = s == XK_0 ? 9 : int(s) - XK_1; menuShow > 0 && n >= 0 && n < 10) { int own = 0; while (spotOf(*menu, own) >= 0) own++; const auto more = Scenarios::stops(*menu); if (n >= own && size_t(n - own) < more.size()) stop = more[size_t(n - own)]; } // przystanek scenariusza
                const bool chase = storm || stop;
                if (const int spot = chase ? 0 : menuShow > 0 && s == XK_0 ? spotOf(*menu, 9) : menuShow > 0 && s >= XK_1 && s <= XK_9 ? spotOf(*menu, int(s - XK_1)) : s >= XK_1 && s <= XK_9 ? int(s - XK_1) : s >= XK_F5 && s <= XK_F9 ? int(s - XK_F5) + 11 : -1; spot >= 0 && (chase || PLACEHOLDERS[spot].planet == &EARTH || PLACEHOLDERS[spot].planet->open())) { // F5-F9: Mars 
                    if (!chase && PLACEHOLDERS[spot].planet->giant() && PLACEHOLDERS[spot].planet != &JUPITER && PLACEHOLDERS[spot].width > 0) { const Planet& ball = *PLACEHOLDERS[spot].planet; Sky then = sky; if (!down(XK_Shift_L)) then.days += (HERE == &ball ? 300 : 1500) / 86400.; const dvec3 day = then.sun(ball); PLACEHOLDERS[spot].lon = std::atan2(day.y, day.x) * 180 / std::numbers::pi - 25; } // cień planety kładzie się na pierścieniach po drugiej stronie
                    if (!chase && PLACEHOLDERS[spot].planet == &JUPITER && (std::string_view(PLACEHOLDERS[spot].name).starts_with("Jowisz") || std::string_view(PLACEHOLDERS[spot].name).starts_with("Równik"))) { // dzień trwa tam 5 godzin, więc punkt widokowy wybieramy po dziennej stronie w chwili przylotu
                        Sky then = sky; if (!down(XK_Shift_L)) then.days += (HERE == &JUPITER ? 300 : 1340) / 86400.; const dvec3 day = then.sun(JUPITER); PLACEHOLDERS[spot].lon = std::atan2(day.y, day.x) * 180 / std::numbers::pi - 25; }
                    if (!chase && PLACEHOLDERS[spot].width < 0 && HERE->gas() && PLACEHOLDERS[spot].planet == HERE) { const dvec3 u = f.up(); PLACEHOLDERS[spot].lat = std::asin(std::clamp(u.z, -1., 1.)) * 180 / std::numbers::pi; PLACEHOLDERS[spot].lon = std::atan2(u.y, u.x) * 180 / std::numbers::pi; } // w głąb leci się prosto w dół, z miejsca, w którym się jest
                    if (!chase && PLACEHOLDERS[spot].planet->ashore() && std::string_view(PLACEHOLDERS[spot].name).ends_with("cała tarcza")) { const dvec3 day = sky.sun(*PLACEHOLDERS[spot].planet); PLACEHOLDERS[spot].lon = std::atan2(day.y, day.x) * 180 / std::numbers::pi - 25; }
                    const bool night = !chase && (std::string_view(PLACEHOLDERS[spot].name).starts_with("Zorza") || std::string_view(PLACEHOLDERS[spot].name).ends_with("pod słońce")); if (night) { const dvec3 day = sky.sun(*PLACEHOLDERS[spot].planet); PLACEHOLDERS[spot].lon = std::atan2(-day.y, -day.x) * 180 / std::numbers::pi; } // zorzę i mgłę pod światło widać z nocnej strony
                    // Pod Jowiszem poranek byłby zaćmieniem (Słońce wschodzi tuż za planetą), więc tam bierzemy popołudnie, gdy Jowisz jest prawie w pełni.
                    // Przeskok na księżyc Jowisza trafia w poranek: doba trwa tam od 42 godzin do 17 dni, a rzeźbę i wielkość pokazują dopiero długie cienie.
                    if (!chase && !night && (PLACEHOLDERS[spot].planet->ashore() || std::string_view(PLACEHOLDERS[spot].name).starts_with("Ściana")) && down(XK_Shift_L) && !std::string_view(PLACEHOLDERS[spot].name).ends_with("cała tarcza")) { Placeholder& q = PLACEHOLDERS[spot]; const dvec3 u = normalize(q.planet->point(q.lat, q.lon)); Sky k = sky; double top = -90, when = 0; bool found = false; const bool dusk = std::string_view(q.name).ends_with("Jowisz nad horyzontem"); double was = dusk ? -90 : 90; for (int i = 0; i < 5200; i++, k.days += (q.planet->id == 10 ? 6 : q.planet->id == 13 ? 12 : q.planet->id == 16 ? 8 : 1) / 288.) { const double h = std::asin(std::clamp(dot(k.sun(*q.planet), u), -1., 1.)) * 180 / std::numbers::pi; if (h > top) top = h, when = k.days; if (h > 13 && h < 20 && (dusk ? was > h : was < h) && i) { found = true; sky.days = k.days; note = dusk ? "Przeskok do najbliższego popołudnia" : "Przeskok do najbliższego poranka"; noteShow = 4; break; } was = h; } if (!found && top < 13) { sky.days = when; note = top > 0 ? "Zima: Słońce nie wzniesie się tu wyżej" : "Noc polarna: Słońca tu teraz nie ma"; noteShow = 4; }
                        if (std::string_view(q.name).starts_with("Loki")) { const dvec3 d = sky.sun(*q.planet); const Frame fr(u); q.look = std::atan2(dot(d, fr.east), dot(d, fr.north)) * 180 / std::numbers::pi - 9; } }
                    const Placeholder& p = stop ? *stop : chase ? DUST_SPOT : PLACEHOLDERS[spot]; menuShow = 0;
                    if (heavy && !down(XK_Shift_L)) { if ((pilot.on && pilot.name == p.name) || (trip.on && trip.name == p.name)) { pilot.on = trip.on = false; note = "Autopilot wyłączony"; noteShow = 3; } else if (p.planet == HERE) { trip.on = false; pilot.start(*HERE, f, p, ride.vel); } else { pilot.on = false; trip.start(*p.planet, f, p, sky); note = std::string("Kurs: ") + p.name; noteShow = 5; } }
                    else { HERE = p.planet; f.visit(p); axis = {}; pilot.on = trip.on = false; ride.stop(); r.fresh = true; ride.hover = (*HERE).clearance(f.pos) > 3; lastAlt = 1e30; } // Shift: przeskok do testów
                }
                else if (s == XK_f && heavy) { ride.hover = !ride.hover; note = ride.hover ? "Zawis: silnik trzyma Cię w powietrzu" : "Zawis wyłączony: spadasz"; noteShow = 3; }
                else if (s == XK_g) { heavy = !heavy; ride.stop(); wheel = 1; heavyShow = 2.5; keep(); }
                else if (s == XK_v) { loud = !loud; loudShow = 2; keep(); }
                else if (s == XK_p) { mark = true; markShow = 2.5; }
                else if (s == XK_m) { r.mist = r.mist == 0 ? 1.f : r.mist < 2 ? 2.2f : 0.f; r.fresh = true; mistShow = 2; keep(); }
                else if (s == XK_o) { r.wet = r.wet == 0 ? .7f : r.wet < .9f ? 1.f : 0.f; wetShow = 2; keep(); }
                else if (s == XK_r) { r.raysOn = !r.raysOn; note = r.raysOn ? "Światło z promieni" : "Światło przybliżone"; noteShow = 2; }
                else if (s == XK_k) { r.look = (r.look + 1) % int(std::size(LOOKS)); r.fresh = true; lookShow = 2; keep(); }
                else if (s == XK_l) r.peopleOn = !r.peopleOn;
                else if (s == XK_h) labels = !labels;
                else if (s == XK_b) r.housesOn = !r.housesOn;
                else if (s == XK_t) r.treesOn = !r.treesOn;
                else if (s == XK_c) { r.cloudsOn = !r.cloudsOn; r.fresh = true; r.weatherDay = -1e9; }
                else if (s == XK_n) sky = Sky::at(std::time(nullptr));
                else if (s == XK_minus || s == XK_KP_Subtract || s == XK_equal || s == XK_KP_Add) {
                    sens = std::clamp(sens * (s == XK_minus || s == XK_KP_Subtract ? 1 / 1.15 : 1.15), .1, 10.); sensShow = 2;
                    keep();
                }
                else if (s == XK_F3) showFps = !showFps;
                else if (s == XK_Escape) { if (grabbed) grab(false); else run = false; }
            } else if (e.type == KeyRelease) key[e.xkey.keycode & 255] = false;
            else if (e.type == ButtonPress) {
                unsigned b = e.xbutton.button;
                if (b == 4) wheel = std::min(wheel * 1.25, heavy ? 1. : 64.); else if (b == 5) wheel = std::max(wheel / 1.25, heavy ? .05 : 1 / 64.); else grab(true);
                if (std::abs(wheel - 1) < .01) wheel = 1;
            } else if (e.type == FocusOut) { std::memset(key, 0, sizeof key); grab(false); }
        }
        FlightInput in;
        if (grabbed) {
            double dx, dy; mouse.take(dt, dx, dy); in.yaw = dx * .0019 * sens; in.pitch = -dy * .0019 * sens;
        }
        dvec3 want{double(down(XK_w)) - down(XK_s), double(down(XK_d)) - down(XK_a), double(down(XK_space)) - down(XK_Control_L)};
        axis = axis + (want - axis) * (1 - std::exp(-dt * 10));
        if (length(axis) < 1e-4) axis = {};
        in.forward = axis.x; in.right = axis.y; in.up = axis.z;
        const Sky earlier = sky; const double hurry = double(down(XK_bracketright)) - down(XK_bracketleft); const bool film = HERE == &JUPITER && hurry != 0 && JUPITER.altitude(f.pos) < 2.5 * JUPITER.radius, lit = sunHeight(f, sky) > 25; // nad Jowiszem: najpierw do dnia, potem klatka na obrót
        if (film && lit) { sky.jump(hurry * .5 * dt); sky.days += dt / 86400; note = "Film poklatkowy: jedna klatka na obrót planety, sekunda to pół doby"; noteShow = 1; } else sky.advance(dt / 86400 * (extra.tempo + 3600 * hurry), f.pos); // przytrzymanie: godzina na sekundę
        bool led = false; if (extra.any()) for (auto* q : Scenarios::all()) if (q->on && !led) led = q->drive(f, ride, in, dt * (down(XK_Shift_L) ? 4 : 1) * extra.tempo); // moduł prowadzi statek, np. kabina windy
        if (track.empty() && (demo == 0 || o.pilot) && !pilot.on && !film && !led) Drift(f.pos, earlier, sky).carry(f, &ride.vel, !trip.on); else f.free = 0;
        dvec3 before = led ? f.pos - ride.vel * dt : f.pos;
        if ((pilot.on || trip.on) && (!heavy || length(want) > 0)) { if (trip.on) ride.hover = HERE->clearance(f.pos) < 1e6; pilot.on = trip.on = false; note = "Autopilot wyłączony, lecisz sam"; noteShow = 3; }
        ride.beyond = 1e30; for (const Planet* p : WORLDS) if (p != HERE) ride.beyond = std::min(ride.beyond, std::max(length(f.pos - sky.other(*HERE, *p)) - p->radius, 0.));
        if (led) f.boost = 1; else if (trip.on) { f.boost = 1; if (trip.step(f, ride, sky, in, dt, demo > 0 ? trip.total / demo : down(XK_Shift_L) ? 4 : 1)) { before = f.pos - ride.vel * dt; lastAlt = 1e30; } if (!trip.on) { ride.hover = !ride.grounded; note = trip.name; noteShow = 5; } }
        else if (pilot.on) { f.boost = 1; pilot.step(f, ride, (*HERE), in, dt, demo > 0 ? pilot.total / demo : down(XK_Shift_L) ? 4 : 1); if (!pilot.on) { ride.hover = !ride.grounded; note = std::string(pilot.name) + (ride.hover ? ". Zawis trzyma Cię w miejscu, F go puszcza" : ""); noteShow = 5; } }
        else if (heavy) { f.boost = 1; const bool stood = ride.grounded; ride.step(f, (*HERE), in, dt, wheel, down(XK_Shift_L));
            if (extra.any() && stood && !ride.grounded && in.up > .05 && !ride.hover) { ride.hover = true; note = "Lecisz. Zawis trzyma Cię w powietrzu, F go puszcza"; noteShow = 4; } } // w scenariuszu się ogląda, więc puszczona Spacja nie zrzuca na bruk
        else { pace *= std::pow(wheel * (down(XK_Shift_L) ? 4 : 1) / pace, 1 - std::exp(-dt * 9)); f.boost = pace; f.step((*HERE), in, dt); f.boost = wheel; } // Shift i kółko rozpędzają płynnie
        if (!trip.on && track.empty() && (demo == 0 || o.pilot) && !(extra.any() && HERE == &EARTH && Scenarios::anchored(sky)) && settle(f, &ride.vel, sky)) { before = f.pos - ride.vel * dt; lastAlt = 1e30; note = HERE->id ? std::string("Teraz przyciąga Cię ") + HERE->name : "Wracasz pod władzę Ziemi"; noteShow = 5; }
        double speed = dt > 0 ? length(f.pos - before) / dt : 0;
        {   // porównania z wysokością i dźwięk
            const double alt = (*HERE).altitude(f.pos); if (lastAlt < 1e29 && track.empty() && demo == 0 && HERE == &EARTH) for (auto& m : MILESTONES) if (lastAlt < m.h && alt >= m.h) { note = m.text; noteShow = 5; } lastAlt = alt;
            if (heavy && lastMach < 1 && ride.mach >= 1 && ride.air > .05) { sound.booms++; note = "Bariera dźwięku za Tobą"; noteShow = 4; } lastMach = ride.mach;
            if (HERE->star() && heavy) ride.buffet = std::max(ride.buffet, .30 * std::exp(-std::max(HERE->altitude(f.pos), 0.) / 6e6) * std::clamp((length(f.pos) / SUN_R - .68) / .06, 0., 1.)); // konwekcja kołysze statkiem
            if (HERE->giant() && heavy) ride.buffet = std::max({ride.buffet, .42 * spotNear(f, false), std::min(conditions.cloud * .22, .5), .22 * conditions.crush * std::clamp(length(f.pos) / 1.5e7, 0., 1.)}); // prądy w chmurze trzęsą statkiem
            sound.press = float(ride.press); sound.thrust = float(ride.push); sound.air = float(ride.air); sound.heat = float(ride.heat); sound.speed = float(speed / 20); sound.buffet = float(ride.buffet);
            if (ride.hit > 3) { thump = std::min(ride.hit / 60, 1.); sound.blow = float(std::min(ride.hit / 40, 1.5)); sound.thuds++; if (ride.hit > 12) { note = fmt("Uderzenie w ziemię: %.0f km/h", ride.hit * 3.6); noteShow = 4; } } thump *= std::exp(-dt * 5); sound.volume = loud ? .7f : 0;
        }
        if (demo > 0) { if (!o.pilot) f = route(std::min(1., t / demo)); if (t > demo) run = false; }

        if (!track.empty()) { // odtwarzanie: kamera i czas z nagrania
            while (at + 1 < track.size() && track[at].t - track[0].t < t) at++;
            f = track[at].flight(); HERE = track[at].planet(); sky = track[at].sky(); if (at + 1 == track.size()) run = false;
        }
        rec.add({t, f.pos, f.heading, f.pitch, sky.days, sky.blown, sky.blown2, r.exposure, r.scale, r.gpuMs, raw * 1000, (r.cloudsOn ? Sample::CLOUDS : 0) + (r.treesOn ? Sample::TREES : 0) + (mark ? Sample::MARK : 0) + Sample::on(*HERE) + std::clamp(f.roll / (2 * std::numbers::pi) - std::floor(f.roll / (2 * std::numbers::pi)), 0., .9999)}); mark = false;
        // Kamera przypięta do piersi: oddech, kroki i przechył przy skręcie. Rusza się tylko obraz, tor lotu i nagranie zostają czyste.
        Flight eye = f;
        if (r.look == 1 && track.empty()) {
            const double low = 1 / (1 + (*HERE).clearance(f.pos) / 60), walk = std::clamp(speed / 5, 0., 1.) * low; step += dt * (4 + 5 * walk); lean += (std::clamp(-in.yaw / std::max(dt, .001) * .035, -.07, .07) - lean) * (1 - std::exp(-dt * 5));
            auto drift = [&](double a, double b) { return .6 * std::sin(t * a + b) + .4 * std::sin(t * a * 2.37 + b * 3); }; const double calm = .35 + .65 * low;
            if (f.free > 0) eye.turn(calm * .005 * drift(.9, 2), calm * .0045 * drift(1.3, 0)); else { eye.pitch = std::clamp(f.pitch + calm * .0045 * drift(1.3, 0) + walk * .006 * std::sin(step * 2), -Flight::MAX_PITCH, Flight::MAX_PITCH); const double side = calm * .005 * drift(.9, 2) + walk * .005 * std::sin(step);
            eye.heading = f.heading * std::cos(side) + cross(f.heading, f.up()) * std::sin(side); } eye.roll += calm * .008 * drift(.7, 5) + walk * .010 * std::sin(step + .6) + lean; eye.pos = f.pos + f.up() * (walk * .035 * (1 + std::cos(step * 2)));
        }
        const bool felt = heavy && r.look != 3 && track.empty() && (demo == 0 || o.pilot); const double stretch = felt ? feelRide(eye, ride, t) : 1; if (extra.any()) for (auto* q : Scenarios::all()) if (q->on) q->shake(eye, sky, t); if (felt && thump > .001) { eye.pitch = std::clamp(eye.pitch - thump * .16 * (1 + .5 * std::sin(t * 41)), -Flight::MAX_PITCH, Flight::MAX_PITCH); eye.roll += thump * .05 * std::sin(t * 37); }
        Uniforms u = makeView((*HERE), HERE->id == 2 ? r.marsTables : &air, sky, eye, r.W, r.H, r.look, stretch); r.wetness = conditions.apply(u, r.climate, r.coverNow, *HERE, f, sky, dt > 0 ? (f.pos - before) * (1 / dt) : dvec3{}, dt); moodOf(conditions); conditions.jove(u, *HERE, f, dt > 0 ? (f.pos - before) * (1 / dt) : dvec3{}, r.dustNow, dt); sound.crush = float(conditions.crush * hush(f)); sound.snaps = conditions.cracks; if (conditions.thunder > 0) { sound.roll = float(conditions.thunder); sound.rolls++; } conditions.visor(u, *HERE, f, dt > 0 ? (f.pos - before) * (1 / dt) : dvec3{}, stormAt(f, sky, r.dustNow), dt); if (HERE->id == 2 && r.dustNow >= 0) u.dust[1] = r.dustNow; if (felt) addRush(u, eye, ride);
        text.begin(); if ((menuShow -= dt) > 0) { // rysowana pierwsza, bo miejsc na napisy jest ograniczona liczba
            showPlaces(u, text, *menu, r.W, r.H, Scenarios::stops(*menu)); } else if ((extraShow -= dt) > 0) extra.list(u, text, r.W, r.H);
        if (labels && menuShow <= 0 && extraShow <= 0) addLabels(u, text, (*HERE), eye, r.W, r.H); addCredit(u, text, f, r.W, r.H);
        if ((markShow -= dt) > 0) text.add(u, "Zaznaczone. Opisz Claude'owi, co tu było nie tak", r.W / 2, r.H / 4, 28.f * r.H / 1080, .95f, 1);
        float mean = FrameStats::mean(stats.ft);
        if (labels && extraShow <= 0 && menuShow <= 0) extra.say(u, text, f, sky, r.W, r.H);
        if (labels) { Flight shown = f; shown.boost = wheel;
            if (trip.on) { const double left = trip.total - trip.t; text.add(u, std::string("Kurs: ") + trip.name + "   zostało " + (left > 90 ? fmt("%.0f min", std::ceil(left / 60)) : fmt("%.0f s", left)) + "   Shift przyspiesza, WASD przerywa", r.W / 2, r.H / 12, 24.f * r.H / 1080, .95f, 1); }
            else if (pilot.on) { const double left = pilot.total - pilot.t; text.add(u, std::string("Autopilot: ") + pilot.name + "   zostało " + (left > 90 ? fmt("%.0f min", std::ceil(left / 60)) : fmt("%.0f s", left)) + "   Shift przyspiesza, WASD przerywa", r.W / 2, r.H / 12, 24.f * r.H / 1080, .95f, 1); }
            else if (const double sink = -dot(ride.vel, f.up()); heavy && std::abs(sink) > 3) text.add(u, (sink > 0 ? "w dół " : "w górę ") + (std::abs(sink) < 1000 ? fmt("%.0f m/s", std::abs(sink)) : fmt("%.1f km/s", std::abs(sink) / 1000)), r.W / 2, r.H / 12, 24.f * r.H / 1080, .8f, 1);
            addStatus(u, text, (*HERE), sky, shown, speed / (HERE->gas() ? ride.haste : 1), showFps ? fmt("%.0f kl/s", 1000 / std::max(mean, .01f)) + fmt("   GPU %.1f ms", r.gpuMs) + fmt("   obraz %.0f%%", r.scale * 100) : "", r.H, &conditions, HERE->gas() ? ride.haste : 1); }
        if ((sensShow -= dt) > 0) text.add(u, fmt("Czułość myszy %.0f%%", sens * 100), r.W / 2, r.H / 6, 28.f * r.H / 1080, .95f, 1);
        if ((wetShow -= dt) > 0) text.add(u, r.wet == 0 ? "Grunt: suchy" : r.wet < .9f ? "Grunt: po deszczu" : "Grunt: po ulewie", r.W / 2, r.H / 6 + 40 * r.H / 1080, 28.f * r.H / 1080, .95f, 1);
        if ((mistShow -= dt) > 0) text.add(u, r.mist == 0 ? "Mgła i rozmycie dali: wyłączone" : r.mist < 2 ? "Mgła i rozmycie dali: zwykłe" : "Mgła i rozmycie dali: mocne", r.W / 2, r.H / 6, 28.f * r.H / 1080, .95f, 1);
        if ((noteShow -= dt) > 0 && labels) text.add(u, note, r.W / 2, r.H * 4 / 5, 30.f * r.H / 1080, float(std::min(noteShow, 1.)) * .95f, 1);
        if ((heavyShow -= dt) > 0) text.add(u, heavy ? "Lot z masą: ciąg, opór i ciążenie" : "Szybki podgląd: prędkość od razu, zależna od wysokości", r.W / 2, r.H / 6, 28.f * r.H / 1080, .95f, 1);
        if ((loudShow -= dt) > 0) text.add(u, loud ? "Dźwięk włączony" : "Dźwięk wyłączony", r.W / 2, r.H / 6, 28.f * r.H / 1080, .95f, 1);
        if ((lookShow -= dt) > 0) text.add(u, std::string("Obiektyw: ") + LOOKS[r.look].name, r.W / 2, r.H / 6, 28.f * r.H / 1080, .95f, 1);
        if ((hint -= dt) > 0 || (!grabbed && demo == 0))
            { const float px = 24.f * r.H / 1080; text.add(u, grabbed ? "WASD lot   Spacja start   Shift dopalacz   F zawis   kółko: przepustnica   G szybki podgląd   V dźwięk   1–5 autopilot   6–9 Księżyc   F5–F9 Mars" : "Kliknij, żeby się rozglądać   Esc kończy", r.W / 2, r.H - r.H / 8, px, .95f, 1);
              if (grabbed) text.add(u, "Tab lista miejsc   [ ] czas   J scenariusze   N teraz   C chmury   M mgła   K obiektyw   H napisy   T drzewa   B budynki   L ludzie   P zaznacz błąd   - = czułość myszy   Esc oddaje mysz", r.W / 2, r.H - r.H / 8 + int(px * 1.5f), px, .95f, 1); }
        u.wind = float(std::fmod(t, 3600)); last2.fill(u, eye, sky);
        listen(sound, r.traffic, crowd, passers, f, sky, heavy && !pilot.on ? speed : 0, r.dustNow, conditions.any ? &conditions.now : nullptr); if (extra.any()) for (auto* q : Scenarios::all()) if (q->on) q->listen(sound, f, sky);
        crowd.step(dt); crowd.collect(u, eye, folkShare(eye, sky)); streetLife(r.traffic, passers, eye, sky, o, dt); passers.collect(u, eye, 1); crowd.append(passers); const auto& patches = pickPatches(picker, (*HERE), eye, u);
        // Dopiero teraz czekamy na poprzednią klatkę: cała praca procesora powyżej szła równolegle z kartą. Niżej są zapisy do pamięci, którą karta czyta.
        r.wait(); r.adapt(dt); r.autoRes.add(r.gpuMs, float(raw * 1000), r.scale); r.crowd(crowd); r.eyeAt = eye.pos; extra.draw(r, u, eye, sky); r.upload(u, text, patches);
        if (t > nextLog) { log.row(t, true, r.W, r.H, r.rw, r.rh, r.scale, 1000 / std::max(mean, .01f), FrameStats::low(stats.ft), r.gpuMs); nextLog = t + 1; }

        r.begin();
        Gpu::barrier(r.cb, images[ix], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkImageBlit bl{}; bl.srcSubresource = bl.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        bl.srcOffsets[1] = {r.W, r.H, 1}; bl.dstOffsets[1] = {int(ext.width), int(ext.height), 1};
        vkCmdBlitImage(r.cb, r.out.i, VK_IMAGE_LAYOUT_GENERAL, images[ix], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bl, VK_FILTER_NEAREST);
        Gpu::barrier(r.cb, images[ix], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
        r.submit(acq[turn], done[ix]); turn ^= 1;
        VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR}; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &done[ix]; pi.swapchainCount = 1; pi.pSwapchains = &sw; pi.pImageIndices = &ix;
        VkResult p = vkQueuePresentKHR(r.g.q, &pi);
        if (p == VK_ERROR_OUT_OF_DATE_KHR || p == VK_SUBOPTIMAL_KHR) makeSwap(); else VKC(p);
    }
    soundStop(); r.wait(); vkDeviceWaitIdle(r.g.d); grab(false);
    if (demo > 0 && !all.empty())
        std::printf("Okno %dx%d: średnio %.1f kl/s, najsłabszy 1%% %.1f kl/s\n", r.W, r.H, 1000 / FrameStats::mean(all), FrameStats::low(all));
    return 0;
}
