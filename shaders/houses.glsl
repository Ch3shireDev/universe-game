struct House { vec3 pos; float height; vec2 half2; vec2 ax; uint seed; uint roof; float ground; float pad; };   // ax: kierunek dłuższego boku; roof: 0 płaski, 1 dwuspadowy, 2 odległy kwartał
const uint HOUSES = 130000u, HOUSE_SHADOWS = 20000u;   // jak w render.hpp
const float FAR_HOUSES = 6000., FAR_BLOCKS = 16000.;
