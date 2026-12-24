// Budynki: wspólne dla wierzchołków i elewacji. Układ jak w src/city.hpp.
struct Building { float base, height; uint low; float area; uint seed; float eave, x, y; };   // low: w kamienicach Starówki bity opisu elewacji (src/oldtown.hpp); eave: góra ścian (niżej niż kalenica), x, y: środek w osiach miasta
float h1(uint x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return float(x >> 8) / 16777216.; }
