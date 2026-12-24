// Wczytanie mapy gwiazd EXR do formatu RGB9E5 (4 bajty na piksel, szeroki zakres jasności).
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include "stb/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb/stb_image_write.h"
#define TINYEXR_USE_MINIZ 0
#define TINYEXR_USE_STB_ZLIB 1
#define TINYEXR_USE_THREAD 1
#define TINYEXR_IMPLEMENTATION
#include "tinyexr.h"
#include "starmap.hpp"

static uint32_t pack(float r, float g, float b) {
    r = std::clamp(r, 0.f, 65000.f); g = std::clamp(g, 0.f, 65000.f); b = std::clamp(b, 0.f, 65000.f);
    float m = std::max({r, g, b}); int e; if (!(m > 1e-9f)) return 0;
    std::frexp(m, &e); e = std::max(e, -15); float s = std::ldexp(1.f, 9 - e);
    if (int(m * s + .5f) == 512) { e++; s *= .5f; }
    return uint32_t(r * s + .5f) | uint32_t(g * s + .5f) << 9 | uint32_t(b * s + .5f) << 18 | uint32_t(e + 15) << 27;
}
StarMap loadStars(const std::string& path) {
    StarMap m; EXRVersion v; EXRHeader h; EXRImage im; const char* err = nullptr; InitEXRHeader(&h); InitEXRImage(&im);
    if (ParseEXRVersionFromFile(&v, path.c_str()) || ParseEXRHeaderFromFile(&h, &v, path.c_str(), &err)) {
        std::fprintf(stderr, "Brak mapy gwiazd, niebo będzie czarne. Pobierz ją: tools/fetch_assets.sh\n"); return m;
    }
    for (int i = 0; i < h.num_channels; i++) h.requested_pixel_types[i] = TINYEXR_PIXELTYPE_FLOAT;
    if (LoadEXRImageFromFile(&im, &h, path.c_str(), &err) || h.num_channels < 3) { std::fprintf(stderr, "Uszkodzona mapa gwiazd: %s\n", err ? err : "kanały"); return m; }
    m.w = im.width; m.h = im.height; m.px.resize(size_t(m.w) * m.h);
    auto ch = [&](int i) { return reinterpret_cast<float*>(im.images[i]); }; // kolejność alfabetyczna: B, G, R
    for (size_t i = 0; i < m.px.size(); i++) m.px[i] = pack(ch(2)[i], ch(1)[i], ch(0)[i]);
    FreeEXRImage(&im); FreeEXRHeader(&h);
    return m;
}
char* inflateZlib(const char* data, int size, int expected, int* got) { return stbi_zlib_decode_malloc_guesssize_headerflag(data, size, expected, got, 1); }
