// Drzewa: wspólny opis dla rozmieszczania (trees.comp) i rysowania (tree.vert).
struct Tree { vec3 pos; float height; float radius; uint seed; uint kind; float shade; };   // kind: 0 liściaste, 1 iglaste, 2 dżungla, 3 akacja, 4 liściaste tropikalne, 5 krzak
// kind + 8: kępa, czyli kilkanaście odległych drzew jako jedna niska kopuła.
// Listy: 0-3 coraz dalsze drzewa, 4 rzucające cień, 5 kępy. Razem jak w render.hpp.
const uint CAP[6] = uint[](1500u, 12000u, 50000u, 130000u, 6000u, 100000u), START[6] = uint[](0u, 1500u, 13500u, 63500u, 193500u, 199500u);
const uint GROWN_NEAR = 21600u, GROWN_FAR = 1020u;   // wierzchołki drzewa z bliska i z daleka, jak NEAR i FAR w src/growth.hpp
// Gatunek z rodzaju i numeru: 0 dąb, 1 lipa, 2 brzoza, 3 świerk, 4 sosna, 5 dżungla, 6 akacja, 7 krzak.
uint speciesOf(uint kind, uint seed) { uint r = (seed * 2654435761u) >> 24; return kind == 0u ? (r < 95u ? 0u : r < 190u ? 1u : 2u) : kind == 1u ? (r < 140u ? 3u : 4u) : kind == 2u ? 5u : kind == 3u ? 6u : kind == 5u ? 7u : 1u; }
// Wyhodowane odmiany każdego gatunku: numer pierwszej, ile ich jest, promień korony i wysokość wzorca w metrach.
const uint FIRST[8] = uint[](0u, 3u, 6u, 9u, 12u, 14u, 16u, 18u), MANY[8] = uint[](3u, 3u, 3u, 3u, 2u, 2u, 2u, 2u); const vec2 SIZE[8] = vec2[](vec2(5.4, 15), vec2(4.7, 17), vec2(4.0, 18), vec2(3.75, 19), vec2(3.7, 21), vec2(6.8, 30), vec2(4.1, 7.5), vec2(1.1, 1.6));
uint mixer(uint x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; return x ^ (x >> 16); }
float rnd(uint seed, uint n) { return float(mixer(seed + n * 0x9E3779B9u) >> 8) / 16777216.; }
const float FAR_TREES = 3000.;   // odległości wspólne z treeCover w common.glsl
