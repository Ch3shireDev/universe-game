// Klimat Ziemi: temperatura, wiatr i liście z szerokości, pory roku, wysokości i odległości od oceanu. Kompiluje się i jako GLSL, i jako C++ (src/climate.hpp),
// więc bez swizzli i "out". Dopasowany do średnich: Warszawa, Moskwa, Jakuck, Nowy Jork, Everest, Wostok (test w --selftest).
const float LAPSE = 0.0058;   // o tyle stopni chłodniej na każdy metr w górę
float ramp1(float x, float a, float b) { float t = clamp((x - a) / (b - a), 0.0, 1.0); return t * t * (3.0 - 2.0 * t); }
// Średnia roczna przy morzu, w ruchomych odcinkach co 10 stopni szerokości.
float yearly(float lat) {
    float a = abs(lat) / 10.0; int i = int(min(floor(a), 8.0)); float f = a - float(i);
    float N[10] = NUMS(27.0, 27.0, 25.0, 20.5, 15.5, 12.0, 4.5, -7.0, -15.0, -18.0), Z[10] = NUMS(27.0, 26.0, 23.0, 18.5, 12.5, 5.5, -2.0, -14.0, -25.0, -29.0);
    return lat >= 0.0 ? N[i] * (1.0 - f) + N[i + 1] * f : Z[i] * (1.0 - f) + Z[i + 1] * f;
}
// season: -1 środek zimy na północy, 1 środek lata, już z miesięcznym opóźnieniem; land: ile lądu leży od strony, z której wieje (0..1).
float seaLevelT(float lat, float season, float land) {
    if (lat < -66.0) land = 0.62; float s = sin(min(abs(lat), 90.0) * 0.0174533), swing = 30.0 * s * sqrt(s) * (0.16 + 0.86 * land * land), warm = season * (lat >= 0.0 ? 1.0 : -1.0);
    // Lądolód jest zimą zimny długo i równo (bez wyraźnego minimum), a lato ma krótkie.
    if (lat < -66.0) warm = warm < 0.0 ? warm * 0.75 - 0.10 : warm;
    return yearly(lat) - 7.0 * land * land * land * land * ramp1(abs(lat), 34.0, 56.0) + swing * warm;
}
// Najcieplejszy miesiąc w tym miejscu: poniżej ok. 8 stopni drzewa nie rosną. Tak wychodzi i górna, i polarna granica lasu.
float bestMonth(float lat, float h) { return seaLevelT(lat, lat >= 0.0 ? 1.0 : -1.0, 0.65) - LAPSE * h; }
// Ile liści mają drzewa liściaste przy tej średniej temperaturze (0 gołe, 1 pełna korona).
float leafing(float t) { return ramp1(t, 5.5, 10.5); }
// Prąd strumieniowy i pasaty: wiatr swobodny na wysokości h (m), m/s.
float freeWind(float lat, float season, float h) {
    float warm = season * (lat >= 0.0 ? 1.0 : -1.0), a = abs(lat), jet = exp(-pow((a - 33.0 - 9.0 * warm) / 11.0, 2.0)) * (0.62 - 0.38 * warm), west = exp(-pow((a - 48.0) / 14.0, 2.0)) * (0.55 - 0.15 * warm);
    return 4.0 + 58.0 * jet * exp(-pow((h - 11000.0) / 5200.0, 2.0)) + 16.0 * west * ramp1(h, 200.0, 5000.0) * exp(-pow(max(h - 9000.0, 0.0) / 6000.0, 2.0));
}
