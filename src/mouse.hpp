#pragma once
// Mysz do rozglądania się: surowe zdarzenia XInput2 zamiast pozycji kursora. Mają ułamki piksela i nic nie ginie
// między odczytem a przestawieniem kursora na środek.
#include "vk.hpp" // zawiera XInput2
#include <algorithm>
#include <cmath>

struct Mouse {
    int opcode = -1; double x = 0, y = 0; // ruch jeszcze niezamieniony na obrót
    double restX = 0, restY = 0;

    bool init(Display* d) {
        int ev, er, major = 2, minor = 2;
        if (!XQueryExtension(d, "XInputExtension", &opcode, &ev, &er) || XIQueryVersion(d, &major, &minor) != Success) { opcode = -1; return false; }
        unsigned char bits[XIMaskLen(XI_LASTEVENT)]{}; XISetMask(bits, XI_RawMotion);
        XIEventMask m{XIAllMasterDevices, int(sizeof bits), bits}; XISelectEvents(d, DefaultRootWindow(d), &m, 1);
        return true;
    }
    // Zwraca true, gdy zdarzenie dotyczyło myszy.
    bool event(Display* d, XEvent& e, bool active) {
        if (e.type != GenericEvent || e.xcookie.extension != opcode || !XGetEventData(d, &e.xcookie)) return false;
        if (e.xcookie.evtype == XI_RawMotion && active) {
            auto* r = static_cast<XIRawEvent*>(e.xcookie.data); const double* v = r->valuators.values;
            for (int i = 0; i < 2 && i < r->valuators.mask_len * 8; i++) if (XIMaskIsSet(r->valuators.mask, i)) (i ? y : x) += *v++;
        }
        XFreeEventData(d, &e.xcookie); return true;
    }
    // Rozkłada ruch na ok. 2 klatki: pojedynczy impuls to 2 piksele obrazu, bez tego wolny ruch szedłby schodkami.
    void take(double dt, double& dx, double& dy) {
        restX += x; restY += y; x = y = 0;
        double k = 1 - std::exp(-dt / .028); dx = restX * k; dy = restY * k; restX -= dx; restY -= dy;
        if (std::hypot(restX, restY) < .01) restX = restY = 0;
    }
    void stop() { x = y = restX = restY = 0; }
};
