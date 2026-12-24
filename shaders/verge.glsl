// Trawa i krawężniki: układ wspólny dla verge.comp, grass.* i curb.*. Pojemności powtarzają się w plantTrees (render.hpp).
struct Tuft { vec3 pos; float height; uint seed, color; };   // color: barwa jako pierwiastki po 8 bitów, w najwyższych ile dociera Słońca
struct Curb { vec3 a, b, na, nb; float ua, ub; uint kind; }; // odcinek krawężnika; na, nb: poziomo ku wyższej stronie; kind: 0 trawnik, 1 jezdnia
const uint TUFTS = 40000u, CURBS = 16000u;
