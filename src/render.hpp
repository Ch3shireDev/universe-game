#pragma once
#include <utility>
// Teren z trójkątów (4 próbki na piksel), potem jeden przebieg compute: atrapy, powietrze, gwiazdy, napisy.
// Wynik w obrazie RGBA8, kopiowanym do okna albo na dysk.
#include <fstream>
#include <future>
#include <map>
#include "flight.hpp"
#include "font.hpp"
#include "perf.hpp"
#include "terrain.hpp"
#include "city.hpp"
#include "life.hpp"
#include "moon.hpp"
#include "starmap.hpp"
#include "vk.hpp"
#include "body.hpp"
#include "growth.hpp"
#include "rays.hpp"

inline F3 f3(dvec3 v) { return {float(v.x), float(v.y), float(v.z)}; }

// Układ musi zgadzać się z blokiem UB w shaders/common.glsl (scalar).
struct Uniforms {
    struct Box { F3 c; float hw; F3 ax; float h; F3 ay; float top; F3 az; float below; F3 color; float bound; };
    struct Quad { int dst[4], src[2]; float alpha; int pad; };
    F3 right; float tx; F3 up; float ty; F3 fwd; float R;
    int res[2]; float h, cc; int boxes, quads;
    F3 axis[3]; float groundH, camInv[4]; uint32_t camFace, camX, camY; float camFx, camFy;
    F3 drift, drift2; float day, season; F3 prevPos, prevRight, prevUp, prevFwd; int prevRes[2], outRes[2]; uint32_t frame; int reset, clouds; float wind; int trees; float storms[28][4], storms2[28][4]; F3 lightX, lightY; float lightOff[2], lightSpan, farOff[2], farSpan; int cities; struct CityFrame { F3 pos, ax, ay, az; float extent; } city[4];
    F3 sun; float Rt; F3 starE; float exposure; F3 starN; float top; F3 starU; int air;
    F3 rayleigh; float hazeScatter; F3 ozone; float hazeExt; F3 sunSeen; float mist; float jitter[2], prevJitter[2]; int taa, look; float bend, focus, prevTan[2]; F3 rushDir; float streak, heat, burst; F3 oldTown; float oldOn; F3 oldAxis; float wet, grime, rt; int cars; int world, plots, plotFrom; F3 other[WORLD_COUNT - 1]; float otherR[WORLD_COUNT - 1]; F3 otherAx[3 * (WORLD_COUNT - 1)]; int otherId[WORLD_COUNT - 1]; int plot[8][4]; float plotInfo[8][2]; float camp[3][4]; float sky1[4], sky2[4]; F3 fall; float late, fallSign; float visor[4], gas[4], visorRun, sunSize, spotTurn, chill, crush, ember; F3 core; float sense, bolt[3][4], swirl[4], ring[4]; F3 walk; int mapSlot, host; float dust[4], dustAt[8][4], dustIs[8][4], dustGo[8][4]; // camp: lądownik, stacja i łazik najbliższej misji: stąd biorą się ślady stóp i kół
    Box box[8]; Quad quad[24];
};
static_assert(sizeof(Uniforms::Box) == 80 && sizeof(Uniforms::Quad) == 32);

// Napisy: jeden kanał, przepisywane co klatkę wierszami.
struct Text {
    static constexpr int W = 2048, H = 1024;
    TypeFont font;
    std::vector<uint8_t> px = std::vector<uint8_t>(W * H);
    int used = 0;
    explicit Text(const std::string& path) : font(path) {}
    void begin() { std::fill(px.begin(), px.begin() + W * used, 0); used = 0; }
    // align: 0 lewy brzeg w x, 1 środek w x
    void add(Uniforms& u, const std::string& t, int x, int y, float size, float alpha, int align = 0) {
        int h = int(size * 1.4f), w = std::min(W, int(font.width(t, size)) + int(size));
        if (u.quads >= 24 || used + h > H) return;
        font.draw(px, W, H, t, size * .5f, used + size, size);
        u.quad[u.quads++] = {{align ? x - w / 2 : x, y, w, h}, {0, used}, alpha, 0};
        used += h;
    }
};

struct Renderer {
    Gpu g; int W = 0, H = 0;
    Img out; Buf ub, atlas, shot;
    VkDescriptorSetLayout dsl; VkPipelineLayout pl; VkPipeline pipe; VkDescriptorSet ds;
    VkCommandBuffer cb; VkFence fence; VkQueryPool qp;
    bool pending = false; float gpuMs = 0, groundMs = 0;
    struct Draw { uint32_t city, first, count; bool near = false; };
    // Teren: bufory próbek i ich średnie; wszystko stale w układzie GENERAL.
    Img msColor, msDist, msDirect, msAmb, depth; Rays rays; bool raysOn = true; VkPipeline rayPass[4], rayTrees; float rayMs = 0; Buf patchBuf, mapBuf, coverBuf, index, eye, eyeGpu; VkPipeline moonGround; VkPipeline marsGround; VkPipeline ioGround; static constexpr int BODIES = 23; Img globes[BODIES]; Img airs[3][4]; int airWorld = 0; int world = 0; bool cloudsNow = true; VkPipeline ground, shade, weather, cloud, cloudMix, hud; VkPipeline plant, plantFar, tree[6], house[3], bent, bentLodge, settle, settleFar, lodge[3]; Buf houseBuf, propBuf, cityProps; VkPipeline prop[2][2]; std::vector<Draw> propDraws[2]; Img cityMap[4], cityRelief[4]; Buf peopleIn, peopleBuf, boneBuf, bodyVerts, bodyIndex; Img skins[2], scans[2], carSkin; Buf carParts, carIn, carBuf; struct CarModel { uint32_t first = 0, count = 0; }; std::vector<CarModel> carModels; CarModel statue; CarModel relics[13]; Traffic traffic; struct CarGpu { F3 pos; float ax, ay, sx, sz; uint32_t kind, seed; float lean[2]{}; }; struct CarBatch { uint32_t kind, first, count, seen; }; std::vector<CarBatch> carBatches; uint32_t carsNow = 0; static constexpr uint32_t CARS = 1200; VkPipeline carPass[2]; VkSampler skinS, globeS; struct Batch { uint32_t first, count, kind; int lod; bool seen; }; std::vector<Batch> batches; VkPipeline person[2]; uint32_t people = 0, peopleTris = 0; size_t boneBytes = 0; static constexpr uint32_t PEOPLE = 900, BONE = body::BONES * 48; bool peopleOn = true; Buf cityVerts, cityIndex, cityInfo; VkSampler mapS; std::vector<Draw> cityDraws[3]; Buf treeBuf, drawBuf, tuftBuf, curbBuf, bushBuf, groveBuf; uint32_t bushes = 0; VkPipeline lawn, curb, verge[4], plantBush; Img noise; double weatherDay = -1e9; bool fresh = true;
    AutoRes autoRes; float scale = SCALE; static constexpr float SCALE = .80f; /* resztę odtwarza taa.comp */ int rw = 0, rh = 0, prevW = 0, prevH = 0; uint32_t frameNo = 0; float cloudMs = 0, shadeMs = 0, plantMs = 0; uint32_t patches = 0;
    // Oko: ekspozycja goni jasność obrazu; below: odległość na środku ekranu, do testu.
    struct Eye { uint32_t bins[64], total; float below, dust, local[5]; }; float dustNow = -1, climate[4]{15, 0, 15, 0}, coverNow = .3f; float exposure = 7, below = 0; // dustNow: pył nad kamerą zmierzony w poprzedniej klatce
    static constexpr uint32_t BIND = 52, TEX = 36; int look = 0; float focus = 10; float jit[2]{}; bool taa = true; VkPipeline calm; static constexpr int AIR_W = 240, AIR_H = 68, AIR_D = 80; Img cells[2], airSum; VkPipeline airLight, airAdd, glowDown[5], glowUp[4], film; float wet = .7f, grime = 1; /* kałuże i brud: grime.glsl */ float mist = 1, airMs = 0, lensMs = 0; Img tex[TEX]; VkSampler clampS, wrapS; // powietrze: 4 tablice, gwiazdy, kolor, odległość, światło i cień terenu; chmury: nowe, odległość, dwie historie, pogoda; obraz przed powiększeniem

    void init(bool window, int w, int h, const std::string& root, const AirTables* air, const Terrain& terrain, const std::vector<uint32_t>& cover) {
        home = root; auto bodyWork = std::async(std::launch::async, body::load, root + "/assets/people/ludzie.bin"); auto treeWork = std::async(std::launch::async, growth::build); g.init(window);
        VkSamplerCreateInfo si{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO}; si.magFilter = si.minFilter = VK_FILTER_LINEAR;
        si.addressModeU = si.addressModeV = si.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(g.d, &si, 0, &clampS));
        si.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT; VKC(vkCreateSampler(g.d, &si, 0, &wrapS)); { VkSamplerCreateInfo m = si; m.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; m.maxLod = 14; VKC(vkCreateSampler(g.d, &m, 0, &globeS)); }
        const std::vector<float> none(4); using A = AirTables;
        auto table = [&](int i, int tw, int th, const std::vector<float>* p) { tex[i] = p ? texture(tw, th, VK_FORMAT_R32G32B32A32_SFLOAT, p->data(), 16) : texture(1, 1, VK_FORMAT_R32G32B32A32_SFLOAT, none.data(), 16); };
        table(0, A::DN, 1, air ? &air->density : nullptr); table(1, A::TW, A::TH, air ? &air->transmit : nullptr);
        table(2, A::MW, A::MH, air ? &air->multi : nullptr); table(3, A::EN, 1, air ? &air->sky : nullptr);
        for (int i = 0; i < 4; i++) airs[0][i] = tex[i]; if (marsTables) { const AirTables* m = marsTables; table(0, A::DN, 1, &m->density); table(1, A::TW, A::TH, &m->transmit); table(2, A::MW, A::MH, &m->multi); table(3, A::EN, 1, &m->sky); for (int i = 0; i < 4; i++) airs[2][i] = tex[i]; for (int i = 0; i < 4; i++) tex[i] = airs[0][i]; }
        StarMap stars = loadStars(root + "/assets/sky/starmap_2020_8k.exr");
        tex[4] = texture(stars.w, stars.h, VK_FORMAT_E5B9G9R9_UFLOAT_PACK32, stars.px.data(), 4);
        ub = g.buf(sizeof(Uniforms), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
        atlas = g.buf(Text::W * Text::H, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true);
        patchBuf = g.buf(sizeof(Patch) * PatchPicker::LIMIT, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true);
        eyeGpu = g.buf(sizeof(Eye), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT); // liczniki w pamięci karty: przez szynę kosztowały 10 ms
        eye = g.buf(sizeof(Eye), VK_BUFFER_USAGE_TRANSFER_DST_BIT, true, true); std::memset(eye.p, 0, sizeof(Eye));
        {   // mapa, a zaraz za nią najwyższe punkty okolicy
            // Trzy miejsca: Ziemia, świat, na którym jesteśmy, i ten, do którego się zbliżamy. Za nimi dokładne kwadraty. Przesunięcia liczy ground.glsl (MAP_LONG).
            slotBytes = (terrain.map.size() + 6 * 64 * 64) * 2; size_t all = 3 * slotBytes; for (auto& q : glsl::plots) all += q.h.size() * 2; mapBuf = g.buf(all, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT); ferry = g.buf(FERRY, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
            sendMap(0, EARTH); size_t at = 3 * slotBytes; for (auto& q : glsl::plots) { send(at, q.h.data(), q.h.size() * 2); at += q.h.size() * 2; }
            const auto globe = [&](WorldData& d, int ch, const uint8_t* plain) { const VkFormat f = ch == 2 ? VK_FORMAT_R8G8_UNORM : VK_FORMAT_R8G8B8A8_SRGB; Img m = d.sw ? mipped(d.sw, d.sh, f, d.skin, ch) : texture(1, 1, f, plain, ch); d.skin = {}; return m; };
            const uint8_t none[4]{}; globes[10] = globe(ringData, 4, none); for (int i = 13; i < BODIES; i++) globes[i] = texture(1, 1, VK_FORMAT_R8G8B8A8_SRGB, none, 4); for (auto& f : WORLD_FILES) globes[f.globe] = globe(*f.data, f.ch == 2 ? 2 : 4, f.plain); globes[21] = globe(uranusRings, 4, none); globes[22] = globe(neptuneRings, 4, none); auto blue = earthFromAfar(terrain, cover); shrinkInto(blue, 1024, 512, 4); globes[1] = mipped(1024, 512, VK_FORMAT_R8G8B8A8_UNORM, blue, 4);
        }
        coverBuf = g.upload(cover.data(), cover.size() * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        std::vector<uint16_t> ix;
        for (int s = 0; s < 64; s += 8) for (int y = 0; y < 64; y++) for (int x = s; x < s + 8; x++) { // wąskie pasy: wierzchołki wracają z pamięci podręcznej karty
            int a = y * 65 + x; for (int k : {a, a + 1, a + 65, a + 1, a + 66, a + 65}) ix.push_back(uint16_t(k)); }
        index = g.upload(ix.data(), ix.size() * 2, VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
        const VkDescriptorType types[] = {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
            VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
            g.ray ? VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE}; // 51 mapa klimatu, 50 Księżyc i Ziemia z daleka, od 40: promienie (rays.hpp), 46 skany, 47-49 auta
        VkDescriptorSetLayoutBinding b[BIND]{}; VkDescriptorPoolSize ps[BIND];
        for (uint32_t i = 0; i < BIND; i++) { uint32_t n = i == 3 ? TEX : i == 10 || i == 25 || i == 30 || i == 35 || i == 46 ? 2 : i == 18 || i == 31 || i == 41 ? 4 : i == 27 ? 3 : i == 50 ? BODIES : i == 28 || i == 29 ? 5 : 1; b[i] = {i, types[i], n, VK_SHADER_STAGE_ALL, nullptr}; ps[i] = {types[i], n}; }
        VkDescriptorSetLayoutCreateInfo lc{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; lc.bindingCount = BIND; lc.pBindings = b;
        VKC(vkCreateDescriptorSetLayout(g.d, &lc, 0, &dsl));
        VkPipelineLayoutCreateInfo pc{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; pc.setLayoutCount = 1; pc.pSetLayouts = &dsl;
        VKC(vkCreatePipelineLayout(g.d, &pc, 0, &pl));
        auto module = [&](const char* name) {
            std::ifstream f(root + "/build/" + name + ".spv", std::ios::binary); std::vector<char> code{std::istreambuf_iterator<char>(f), {}};
            if (code.empty()) { std::fprintf(stderr, "Brak build/%s.spv, uruchom: make\n", name); std::exit(1); }
            VkShaderModuleCreateInfo mc{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; mc.codeSize = code.size(); mc.pCode = reinterpret_cast<uint32_t*>(code.data());
            VkShaderModule m; VKC(vkCreateShaderModule(g.d, &mc, 0, &m)); return m;
        };
        VkShaderModule m = module("scene.comp"); ground = groundPipeline(module("terrain.vert"), module("terrain.frag"), -1); moonGround = groundPipeline(module("terrain.vert"), module("moon.frag"), -1); marsGround = groundPipeline(module("terrain.vert"), module("mars.frag"), -1); ioGround = groundPipeline(module("terrain.vert"), module("galilean.frag"), -1);
        for (int i = 0; i < 3; i++) house[i] = groundPipeline(module("building.vert"), module("building.frag"), 10 + i);
        const VkShaderModule walls[2]{module("wall.tesc"), module("wall.tese")}; bent = groundPipeline(module("building.vert"), module("building.frag"), 10, -1, false, walls); bentLodge = groundPipeline(module("house.vert"), module("building.frag"), 10, -1, false, walls);
        for (int i = 0; i < 3; i++) lodge[i] = groundPipeline(module("house.vert"), module("building.frag"), 10 + i);
        houseBuf = g.buf(150'000 * 52, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); // HOUSES + HOUSE_SHADOWS z houses.glsl
        for (int c = 0; c < 2; c++) for (int i = 0; i < 2; i++) prop[c][i] = groundPipeline(module("prop.vert"), module("building.frag"), 10 + i, c);
        for (int i = 0; i < 2; i++) person[i] = groundPipeline(module("person.vert"), module("person.frag"), 10 + i, -1, i == 0);
        {   // ludzie: siatki i tekstury z pliku, pozy jadą co klatkę przez bufor pośredni, bo wierzchołki czytają je tysiące razy
            body::lib = bodyWork.get(); body::Library& L = body::lib; const uint32_t none[16]{}; bodyVerts = L.ok() ? g.upload(L.verts.data(), L.verts.size() * sizeof L.verts[0], VK_BUFFER_USAGE_STORAGE_BUFFER_BIT) : g.upload(none, 64, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); bodyIndex = L.ok() ? g.upload(L.index.data(), L.index.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT) : g.upload(none, 64, VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
            VkSamplerCreateInfo sk = si; sk.addressModeU = sk.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT; sk.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; sk.maxLod = 12; sk.anisotropyEnable = 1; sk.maxAnisotropy = 4; VKC(vkCreateSampler(g.d, &sk, 0, &skinS));
            Buf px = g.buf(L.pixels.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); std::memcpy(px.p, L.pixels.data(), L.pixels.size()); size_t at = 0;
            skins[0] = g.layers(px, at, L.colorSize, L.colors, L.colorMips, VK_FORMAT_BC3_SRGB_BLOCK); skins[1] = g.layers(px, at, L.normalSize, L.normals, L.normalMips, VK_FORMAT_BC5_UNORM_BLOCK); g.free(px); std::vector<char>().swap(L.pixels);
            peopleIn = g.buf(PEOPLE * (32 + BONE), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); peopleBuf = g.buf(PEOPLE * 32, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT); boneBuf = g.buf(PEOPLE * BONE, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        }
        {   // skany powierzchni z tools/fetch_materials.py; bez pliku zostają gładkie, neutralne
            std::ifstream f(root + "/assets/materials/skany.bin", std::ios::binary); struct { char id[4]; uint32_t version, size, n, mips; } h{}; f.read(reinterpret_cast<char*>(&h), sizeof h); std::vector<char> px; if (f && !std::memcmp(h.id, "SKAN", 4)) { px.assign(std::istreambuf_iterator<char>(f), {}); } else { std::printf("Bez skanów powierzchni: uruchom python3 -P tools/fetch_materials.py\n"); h.size = 4; h.n = h.mips = 1; px.assign(32, char(0x80)); }
            Buf s = g.buf(px.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); std::memcpy(s.p, px.data(), px.size()); size_t at = 0; scans[0] = g.layers(s, at, h.size, h.n, h.mips, VK_FORMAT_BC3_SRGB_BLOCK); scans[1] = g.layers(s, at, h.size, h.n, h.mips, VK_FORMAT_BC5_UNORM_BLOCK); g.free(s);
        }
        {   // auta z tools/fetch_cars.py; bez pliku zostają bryły z prop.vert
            std::ifstream f(root + "/assets/cars/auta.bin", std::ios::binary); struct { char id[4]; uint32_t version, models, verts, size, mips; } h{}; f.read(reinterpret_cast<char*>(&h), sizeof h); std::vector<char> px, v; if (f && !std::memcmp(h.id, "AUTA", 4)) { carModels.resize(h.models); f.read(reinterpret_cast<char*>(carModels.data()), h.models * 8); v.resize(size_t(h.verts) * 24); f.read(v.data(), std::streamsize(v.size())); px.assign(std::istreambuf_iterator<char>(f), {}); } else { std::printf("Bez modeli aut: uruchom python3 -P tools/fetch_cars.py\n"); h.size = 4; h.models = h.mips = 1; px.assign(32, 0); v.assign(64, 0); }
            {   // Syrenka z tools/make_statue.py: rysowana jak auto, bo tylko ta droga ma gładkie normalne
                std::ifstream p(root + "/assets/models/syrenka.bin", std::ios::binary); struct { char id[4]; uint32_t version, n; } q{}; p.read(reinterpret_cast<char*>(&q), sizeof q); if (p && !std::memcmp(q.id, "POMN", 4)) { if (v.size() == 64) v.clear(); statue = {uint32_t(v.size() / 24), q.n}; const size_t at = v.size(); v.resize(at + size_t(q.n) * 24); p.read(v.data() + at, std::streamsize(q.n * 24)); } else std::printf("Bez pomnika: uruchom python3 -P tools/make_statue.py\n"); }
            {   // lądowiska Apollo (tools/fetch_apollo.py) i sprzęt na Marsie (tools/fetch_rovers.py), tą samą drogą co pomnik
                const struct { const char *file, *id, *tool; uint32_t from, n; const Planet* p; } sets[]{{"/assets/moon/obiekty.bin", "KSOB", "fetch_apollo", 0, 7, &MOON}, {"/assets/mars/obiekty.bin", "MAOB", "fetch_rovers", 7, 6, &MARS}};
                for (auto& k : sets) { std::ifstream p(root + k.file, std::ios::binary); struct { char id[4]; uint32_t n, verts; } q{}; p.read(reinterpret_cast<char*>(&q), sizeof q); if (p && !std::memcmp(q.id, k.id, 4) && q.n == k.n) { if (v.size() == 64) v.clear(); p.read(reinterpret_cast<char*>(relics + k.from), std::streamsize(k.n * sizeof(CarModel))); const size_t at = v.size(); for (uint32_t m = 0; m < k.n; m++) relics[k.from + m].first += uint32_t(at / 24); v.resize(at + size_t(q.verts) * 24); p.read(v.data() + at, std::streamsize(size_t(q.verts) * 24)); } else if (k.p->terrain) std::printf("Bez sprzętu: uruchom python3 -P tools/%s.py\n", k.tool); } }
            carParts = g.upload(v.data(), v.size(), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); Buf s = g.buf(px.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); std::memcpy(s.p, px.data(), px.size()); size_t at = 0; carSkin = g.layers(s, at, h.size, h.models * 2, h.mips, VK_FORMAT_BC3_SRGB_BLOCK); g.free(s); carBuf = g.buf(CARS * sizeof(CarGpu), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true); static_assert(sizeof(CarGpu) == 44); for (int i = 0; i < 2; i++) carPass[i] = groundPipeline(module("car.vert"), module("car.frag"), 10 + i);
        }
        propBuf = g.buf(24'000 * sizeof(Prop), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); // PROPS z props.glsl
        const auto grove = treeWork.get(); rays.build(g, cities, grove); loadCityBuffers(si);
        tex[16] = g.img(3072, 3072, DEPTH, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, 1, VK_IMAGE_ASPECT_DEPTH_BIT);
        g.once([&](VkCommandBuffer c) { Gpu::barrier(c, tex[16].i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, 0, 1, VK_IMAGE_ASPECT_DEPTH_BIT); });
        for (int i = 0; i < 6; i++) tree[i] = groundPipeline(module("tree.vert"), module("tree.frag"), i);
        treeBuf = g.buf(299'500 * 32, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); { groveBuf = g.upload(grove.data(), grove.size() * sizeof grove[0], VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); } tuftBuf = g.buf(40'000 * 24, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); curbBuf = g.buf(16'000 * 60, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); lawn = groundPipeline(module("grass.vert"), module("grass.frag"), -1); curb = groundPipeline(module("curb.vert"), module("curb.frag"), -1); drawBuf = g.buf(11 * 16, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT); // pojemność jak CAP w trees.glsl
        tex[15] = g.img(2048, 2048, DEPTH, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, 1, VK_IMAGE_ASPECT_DEPTH_BIT);
        g.once([&](VkCommandBuffer c) { Gpu::barrier(c, tex[15].i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, 0, 1, VK_IMAGE_ASPECT_DEPTH_BIT); });

        VkComputePipelineCreateInfo cc{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO}; cc.layout = pl;
        cc.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, 0, 0, VK_SHADER_STAGE_COMPUTE_BIT, m, "main", 0};
        VKC(vkCreateComputePipelines(g.d, 0, 1, &cc, 0, &pipe));
        VkPipeline noiseP; const std::pair<const char*, VkPipeline*> more[] = {{"shade.comp", &shade}, {"weather.comp", &weather}, {"cloud.comp", &cloud}, {"cloudmix.comp", &cloudMix}, {"hud.comp", &hud}, {"noise.comp", &noiseP}, {"trees.comp", &plant}, {"houses.comp", &settle}, {"airlight.comp", &airLight}, {"airsum.comp", &airAdd}, {"final.comp", &film}, {"taa.comp", &calm}};
        for (auto& [name, p] : more) { cc.stage.module = module(name); VKC(vkCreateComputePipelines(g.d, 0, 1, &cc, 0, p)); }
        const uint32_t one = 1; const VkSpecializationMapEntry clump{0, 0, 4}; const VkSpecializationInfo farSpec{1, &clump, 4, &one};
        cc.stage.module = module("verge.comp"); for (uint32_t i = 0; i < 4; i++) { const VkSpecializationInfo sp{1, &clump, 4, &i}; cc.stage.pSpecializationInfo = &sp; VKC(vkCreateComputePipelines(g.d, 0, 1, &cc, 0, &verge[i])); }
        if (g.ray) { cc.stage.module = module("rays.comp"); for (uint32_t i = 0; i < 4; i++) { const VkSpecializationInfo sp{1, &clump, 4, &i}; cc.stage.pSpecializationInfo = &sp; VKC(vkCreateComputePipelines(g.d, 0, 1, &cc, 0, &rayPass[i])); } cc.stage.module = module("raytrees.comp"); cc.stage.pSpecializationInfo = nullptr; VKC(vkCreateComputePipelines(g.d, 0, 1, &cc, 0, &rayTrees)); raysReady = true; }
        cc.stage.module = module("trees.comp"); { const uint32_t two = 2; const VkSpecializationInfo sp{1, &clump, 4, &two}; cc.stage.pSpecializationInfo = &sp; VKC(vkCreateComputePipelines(g.d, 0, 1, &cc, 0, &plantBush)); } cc.stage.pSpecializationInfo = &farSpec; VKC(vkCreateComputePipelines(g.d, 0, 1, &cc, 0, &plantFar)); cc.stage.module = module("houses.comp"); VKC(vkCreateComputePipelines(g.d, 0, 1, &cc, 0, &settleFar));
        const VkSpecializationMapEntry step2[2]{{0, 0, 4}, {1, 4, 4}}; cc.stage.module = module("glow.comp");
        for (int i = 0; i < 9; i++) { const int v[2]{i < 5 ? i : i - 5, i < 5 ? 0 : 1}; const VkSpecializationInfo sp{2, step2, 8, v}; cc.stage.pSpecializationInfo = &sp; VKC(vkCreateComputePipelines(g.d, 0, 1, &cc, 0, i < 5 ? &glowDown[i] : &glowUp[i - 5])); }
        cc.stage.pSpecializationInfo = nullptr;
        VkDescriptorPoolCreateInfo dc{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO}; dc.maxSets = 1; dc.poolSizeCount = BIND; dc.pPoolSizes = ps;
        VkDescriptorPool dp; VKC(vkCreateDescriptorPool(g.d, &dc, 0, &dp));
        VkDescriptorSetAllocateInfo da{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; da.descriptorPool = dp; da.descriptorSetCount = 1; da.pSetLayouts = &dsl;
        VKC(vkAllocateDescriptorSets(g.d, &da, &ds));
        VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; ca.commandPool = g.pool; ca.commandBufferCount = 1;
        VKC(vkAllocateCommandBuffers(g.d, &ca, &cb));
        VkFenceCreateInfo fc{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; VKC(vkCreateFence(g.d, &fc, 0, &fence));
        VkQueryPoolCreateInfo qc{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO}; qc.queryType = VK_QUERY_TYPE_TIMESTAMP; qc.queryCount = 10;
        VKC(vkCreateQueryPool(g.d, &qc, 0, &qp));
        VkSamplerCreateInfo sn = si; sn.addressModeU = sn.addressModeV = sn.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT; sn.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; sn.maxLod = 8; VKC(vkCreateSampler(g.d, &sn, 0, &loopS));
        noise = g.img(NOISE, NOISE, VK_FORMAT_R8G8_UNORM, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, 8, VK_IMAGE_ASPECT_COLOR_BIT, NOISE);
        VkImageViewCreateInfo nv{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO}; nv.image = noise.i; nv.viewType = VK_IMAGE_VIEW_TYPE_3D; nv.format = VK_FORMAT_R8G8_UNORM; nv.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}; VKC(vkCreateImageView(g.d, &nv, 0, &noiseTop));
        for (Img* i : {&cells[0], &cells[1], &airSum}) *i = g.img(AIR_W, AIR_H, COLOR, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, 1, VK_IMAGE_ASPECT_COLOR_BIT, AIR_D);
        tex[13] = g.img(2048, 1024, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
        tex[35] = g.img(2048, 1024, VK_FORMAT_R16G16B16A16_SFLOAT, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
        g.once([&](VkCommandBuffer c) { for (Img* i : {&noise, &tex[13], &tex[35], &cells[0], &cells[1], &airSum}) Gpu::barrier(c, i->i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL); });
        resize(w, h);
        g.once([&](VkCommandBuffer c) { // szum chmur i jego pomniejszone kopie
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_COMPUTE, noiseP); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, 0); vkCmdDispatch(c, NOISE / 4, NOISE / 4, NOISE / 4); Gpu::sync(c);
            for (uint32_t m = 1; m < 8; m++) {
                VkImageBlit b{}; int a = NOISE >> (m - 1), z = NOISE >> m; b.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, m - 1, 0, 1}; b.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, m, 0, 1}; b.srcOffsets[1] = {a, a, a}; b.dstOffsets[1] = {z, z, z};
                vkCmdBlitImage(c, noise.i, VK_IMAGE_LAYOUT_GENERAL, noise.i, VK_IMAGE_LAYOUT_GENERAL, 1, &b, VK_FILTER_LINEAR); Gpu::sync(c);
            } });
    }
    static constexpr int NOISE = 128; VkSampler loopS; VkImageView noiseTop;
    static constexpr VkFormat COLOR = VK_FORMAT_R16G16B16A16_SFLOAT, DIST = VK_FORMAT_R32G32_SFLOAT, DEPTH = VK_FORMAT_D32_SFLOAT, DIRECT = VK_FORMAT_R16G16B16A16_SFLOAT, SHADE = VK_FORMAT_R16G16B16A16_SFLOAT, AMB = VK_FORMAT_B10G11R11_UFLOAT_PACK32;
    // lod < 0: teren; 0-3: drzewa coraz dalsze; 4: mapa cienia drzew; 5: kępy; 10: budynki; 11, 12: ich cień blisko i daleko
    VkPipeline groundPipeline(VkShaderModule vs, VkShaderModule fs, int lod, int variant = -1, bool fuzzy = false, const VkShaderModule* bend = nullptr) { // bend: krawędzie dzielone i wyginane przez wall.tesc i wall.tese; // fuzzy: miękkie brzegi włosów z przezroczystości
        const bool shadow = lod == 4 || lod == 11 || lod == 12; const uint32_t spec[2]{variant >= 0 ? uint32_t(variant) : lod == 4 ? 1u : lod == 5 ? 3u : uint32_t(std::max(lod, 0)), lod == 4 ? 1u : lod > 10 ? uint32_t(lod - 10) : 0u}; const VkSpecializationMapEntry me[2]{{0, 0, 4}, {1, 4, 4}}; const VkSpecializationInfo sp{2, me, 8, spec};
        VkPipelineShaderStageCreateInfo st[2]{{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, 0, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", 0}, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, 0, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", 0}}; if (lod >= 0) st[0].pSpecializationInfo = st[1].pSpecializationInfo = &sp;
        VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO}; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO}; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO}; rs.lineWidth = 1; // bez odrzucania tyłów: ściany sześcianu mają różny obieg
        VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO}; rs.depthClampEnable = shadow; ms.rasterizationSamples = shadow ? VK_SAMPLE_COUNT_1_BIT : VK_SAMPLE_COUNT_4_BIT; ms.alphaToCoverageEnable = fuzzy || (lod >= 0 && lod <= 2);
        VkPipelineDepthStencilStateCreateInfo dp{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO}; dp.depthTestEnable = dp.depthWriteEnable = 1; dp.depthCompareOp = VK_COMPARE_OP_GREATER;
        VkPipelineColorBlendAttachmentState ba[4]{}; for (auto& b : ba) b.colorWriteMask = 15;
        VkPipelineColorBlendStateCreateInfo bl{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO}; bl.attachmentCount = shadow ? 0 : 4; bl.pAttachments = ba;
        VkDynamicState dy[2]{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo ds2{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO}; ds2.dynamicStateCount = 2; ds2.pDynamicStates = dy;
        const VkFormat cf[4]{COLOR, DIST, DIRECT, AMB}; VkPipelineRenderingCreateInfo rc{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO}; rc.colorAttachmentCount = shadow ? 0 : 4; rc.pColorAttachmentFormats = cf; rc.depthAttachmentFormat = DEPTH;
        VkGraphicsPipelineCreateInfo c{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &rc}; c.stageCount = lod > 10 ? 1 : 2; c.pStages = st; c.pVertexInputState = &vi; c.pInputAssemblyState = &ia; c.pViewportState = &vp;
        c.pRasterizationState = &rs; c.pMultisampleState = &ms; c.pDepthStencilState = &dp; c.pColorBlendState = &bl; c.pDynamicState = &ds2; c.layout = pl;
        VkPipelineShaderStageCreateInfo four[4]{st[0], st[1], st[1], st[1]}; VkPipelineTessellationStateCreateInfo ts{VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO}; ts.patchControlPoints = 3;
        if (bend) { four[1].stage = VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT; four[1].module = bend[0]; four[2].stage = VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT; four[2].module = bend[1]; four[1].pSpecializationInfo = four[2].pSpecializationInfo = nullptr; c.pStages = four; c.stageCount = 4; c.pTessellationState = &ts; ia.topology = VK_PRIMITIVE_TOPOLOGY_PATCH_LIST; }
        VkPipeline out3; VKC(vkCreateGraphicsPipelines(g.d, 0, 1, &c, 0, &out3)); return out3;
    }
    void loadCityBuffers(VkSamplerCreateInfo si) {
        std::vector<CityVertex> v; std::vector<uint32_t> ix; std::vector<Building> b; std::vector<Prop> pr;
        si.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; si.maxLod = 12; si.addressModeU = si.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(g.d, &si, 0, &mapS));
        const uint32_t none = 0; int n = 0;
        for (City& c : cities) {
            v.insert(v.end(), c.verts.begin(), c.verts.end()); ix.insert(ix.end(), c.index.begin(), c.index.end()); b.insert(b.end(), c.info.begin(), c.info.end()); pr.insert(pr.end(), c.props.begin(), c.props.end()); c.props = {};
            const uint32_t dry = 0; cityRelief[n] = c.cells ? texture(c.cells, c.cells, VK_FORMAT_R16G16_UNORM, c.relief.data(), 4) : texture(1, 1, VK_FORMAT_R16G16_UNORM, &dry, 4);
            cityMap[n++] = g.texture(uint32_t(c.side), uint32_t(c.side), VK_FORMAT_R8G8B8A8_UNORM, c.ground.data(), 4); c.verts = {}; c.index = {}; // odtąd tylko na karcie; mapa gruntu zostaje, bo liczy się z niej wysokość
        }
        for (; n < 4; n++) cityRelief[n] = texture(1, 1, VK_FORMAT_R16G16_UNORM, &none, 4), cityMap[n] = g.texture(1, 1, VK_FORMAT_R8G8B8A8_UNORM, &none, 4);
        v.resize(std::max<size_t>(v.size(), 1)); ix.resize(std::max<size_t>(ix.size(), 1)); b.resize(std::max<size_t>(b.size(), 1)); pr.resize(std::max<size_t>(pr.size(), 1)); cityProps = g.upload(pr.data(), pr.size() * sizeof pr[0], VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        cityVerts = g.upload(v.data(), v.size() * sizeof v[0], VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); cityIndex = g.upload(ix.data(), ix.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); bushes = uint32_t(cityBushes.size()); { std::vector<Bush> few = cityBushes; few.resize(std::max<size_t>(few.size(), 1)); bushBuf = g.upload(few.data(), few.size() * sizeof few[0], VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); } cityInfo = g.upload(b.data(), b.size() * sizeof b[0], VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    }
    // Które kwartały 768x768 m rysować: 0 w kadrze, 1 i 2 rzucające cień w bliskiej i dalekiej mapie.
    void pickCity(const Uniforms& u) {
        for (auto& d : cityDraws) d.clear();
        for (auto& d : propDraws) d.clear();
        auto dot3 = [](F3 a, F3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; };
        for (int i = 0; i < u.cities; i++) {
            const City& c = cities[size_t(i)]; const auto& f = u.city[i]; if (dot3(f.pos, f.pos) > 4e10f) continue; // dalej niż 200 km
            if (u.h - u.groundH < 300 && !c.firstSmall.empty()) { const float ex = -dot3(f.pos, f.ax), ey = -dot3(f.pos, f.ay), s = float(2 * c.half / City::FINE); const int x0 = int(std::floor((ex + c.half) / s)), y0 = int(std::floor((ey + c.half) / s));
                for (int y = std::max(y0 - 3, 0); y <= std::min(y0 + 3, City::FINE - 1); y++) for (int x = std::max(x0 - 3, 0); x <= std::min(x0 + 3, City::FINE - 1); x++) { const size_t k = size_t(y) * City::FINE + size_t(x); const uint32_t n = c.firstSmall[k + 1] - c.firstSmall[k]; if (!n) continue; const float cx = (float(x) + .5f) * s - float(c.half), cy = (float(y) + .5f) * s - float(c.half); const F3 p{f.pos.x + f.ax.x * cx + f.ay.x * cy, f.pos.y + f.ax.y * cx + f.ay.y * cy, 0}; const float w = p.x * u.fwd.x + p.y * u.fwd.y, r = s * .8f; const Draw d{uint32_t(i), c.propBase + c.firstSmall[k], n};
                    if (std::hypot(p.x, p.y) < 300 + r && (w > -r || std::abs(u.fwd.z) > .5f)) propDraws[0].push_back(d); if (u.sun.z > .01f && std::abs(x - x0) < 2 && std::abs(y - y0) < 2) propDraws[1].push_back(d); } }
            for (int k = 0; k < City::GRID * City::GRID; k++) {
                const uint32_t all = c.first[k + 1] - c.first[k]; if (!all) continue;
                const float x = float((k % City::GRID + .5) * City::CHUNK - c.half), y = float((k / City::GRID + .5) * City::CHUNK - c.half), z = 100 + c.top[k] / 2;
                const F3 p{f.pos.x + f.ax.x * x + f.ay.x * y + f.az.x * z, f.pos.y + f.ax.y * x + f.ay.y * y + f.az.y * z, f.pos.z + f.ax.z * x + f.ay.z * y + f.az.z * z};
                const float r = 620 + c.top[k] / 2, d = std::sqrt(dot3(p, p)), w = dot3(p, u.fwd); const uint32_t n = d < 14000 ? all : c.tall[k]; const float ex = -dot3(f.pos, f.ax) - x, ey = -dot3(f.pos, f.ay) - y; const Draw draw{uint32_t(i), c.indexBase + c.first[k], n, u.h - u.groundH < 220 && std::max(std::abs(ex), std::abs(ey)) < City::CHUNK / 2 + 225}; // near: tu krawędzie są krzywe
                if (n && w > -r && std::abs(dot3(p, u.right)) < std::max(w, 0.f) * u.tx + r * 2.1f && std::abs(dot3(p, u.up)) < std::max(w, 0.f) * u.ty + r * 1.2f) cityDraws[0].push_back(draw);
                const uint32_t few = c.firstProp[k + 1] - c.firstProp[k]; const Draw things{uint32_t(i), c.propBase + c.firstProp[k], few};
                if (few && d < 800 + r && w > -r && std::abs(dot3(p, u.right)) < std::max(w, 0.f) * u.tx + r * 2.1f) propDraws[0].push_back(things);
                if (u.sun.z > .01f) { const float lx = dot3(p, u.lightX), ly = dot3(p, u.lightY);
                    if (u.h - u.groundH < 170 && std::max(std::abs(lx - u.lightOff[0]), std::abs(ly - u.lightOff[1])) < u.lightSpan + r) { cityDraws[1].push_back({uint32_t(i), c.indexBase + c.first[k], all}); if (few) propDraws[1].push_back(things); }
                    if (u.h - u.groundH < 9000 && std::max(std::abs(lx - u.farOff[0]), std::abs(ly - u.farOff[1])) < u.farSpan + r) cityDraws[2].push_back({uint32_t(i), c.indexBase + c.first[k], all}); }
            }
        }
    }
    void lodges(int pass) { if (housesNow) { vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, !pass && nearWalls ? bentLodge : lodge[pass]); vkCmdDrawIndirect(cb, drawBuf.b, pass ? 7 * 16 : 6 * 16, 1, 16); } }
    void props(int pass) {
        if (housesNow) { vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, prop[0][pass]); vkCmdDrawIndirect(cb, drawBuf.b, 8 * 16, 1, 16); }
        if (!propDraws[pass].empty()) { vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, prop[1][pass]); for (auto& d : propDraws[pass]) vkCmdDraw(cb, 162, d.count, 0, d.first); }
    }
    // Auta bliżej niż 200 m: modele. Wołaj po wait().
    dvec3 eyeAt; // położenie kamery w double, ustawia je LastView
    void pickCars(const Uniforms& u) {
        carBatches.clear(); carsNow = 0; if (statue.count && u.oldOn > 0 && housesOn && u.oldTown.x * u.oldTown.x + u.oldTown.y * u.oldTown.y + u.oldTown.z * u.oldTown.z < 700 * 700) { const F3& a = u.oldAxis; const float l = std::hypot(a.x, a.y); *static_cast<CarGpu*>(carBuf.p) = {{u.oldTown.x, u.oldTown.y, u.oldTown.z + 1.95f}, a.y / l, -a.x / l, 1.25f, 1.25f, 9, 1}; carBatches.push_back({9, 0, 1, 1}); carsNow = 1; } if (u.world && relics[0].count) {   // lądowiska do 8 km
            const auto& at = relicPlaces(); const dvec3 eye2 = eyeAt; const Frame fr(eye2); auto* o = static_cast<CarGpu*>(carBuf.p);
            for (size_t i = 0; i < at.size(); i++) { const dvec3 d = at[i] - eye2; const double far = length(d); const Relic& q = RELICS[i]; if (relicWorld(q).id != u.world || !relics[q.model].count || far > (q.model == 0 ? 8000 : 1500)) continue; const F3 p = f3(fr.local(d)); const Frame there(at[i]); const double y = radians(q.model == 7 ? roverYaw[0] : q.model == 8 ? roverYaw[1] : q.yaw); const dvec3 ax = fr.local(there.east * std::sin(y) + there.north * std::cos(y)); const float l = float(std::hypot(ax.x, ax.y)), w = p.x * u.fwd.x + p.y * u.fwd.y + p.z * u.fwd.z;
                o[carsNow] = {p, float(ax.x) / l, float(ax.y) / l, 1, 1, 16u + uint32_t(q.model), uint32_t(i), {relicLean()[i][0], relicLean()[i][1]}}; carBatches.push_back({16u + uint32_t(q.model), carsNow++, 1, w > -8}); }
            return; }
        if (u.world || carModels.empty() || !housesOn || u.h - u.groundH > 180) return; auto dot3 = [](F3 a, F3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }; std::vector<CarGpu> group[8];
        const auto stand = [R = EARTH.radius](const Uniforms::CityFrame& f, double x, double y, double up) { const double z = up - (x * x + y * y) / (2 * R), k = 1 + up / R; return F3{float(f.pos.x + f.ax.x * x * k + f.ay.x * y * k + f.az.x * z), float(f.pos.y + f.ax.y * x * k + f.ay.y * y * k + f.az.y * z), float(f.pos.z + f.ax.z * x * k + f.ay.z * y * k + f.az.z * z)}; }; // miejsce w mieście na krzywiźnie Ziemi
        rays.nearby(u); for (uint32_t ci : rays.close) { const auto& q = rays.cars[ci]; const auto& f = u.city[q.city]; const F3 p = stand(f, q.x, q.y, q.z); if (dot3(p, p) >= 200 * 200) continue;
            const float w = dot3(p, u.fwd); const bool seen = w > -4 && std::abs(dot3(p, u.right)) < std::max(w, 0.f) * u.tx + 5; const float r1 = body::hash(q.seed + 21), r2 = body::hash(q.seed + 22); const uint32_t kind = std::min<uint32_t>(r1 < .56f ? 0 : r1 < .95f ? 1 : 2, uint32_t(carModels.size()) - 1); const float turn = r2 < .5f ? 1.f : -1.f, ax = (f.ax.x * q.ax + f.ay.x * q.ay) * turn, ay = (f.ax.y * q.ax + f.ay.y * q.ay) * turn, l = std::hypot(ax, ay);
            group[kind * 2 + !seen].push_back({p, ax / l, ay / l, .96f + .08f * body::hash(q.seed + 23), .95f + .10f * body::hash(q.seed + 24), kind, q.seed}); }
        for (auto& q : traffic.cars) if (traffic.c) { const auto& f = u.city[traffic.c - cities.data()]; const F3 p = stand(f, q.x, q.y, q.z); const float w = dot3(p, u.fwd), cs = float(std::cos(q.dir)), sn = float(std::sin(q.dir)), ax = f.ax.x * cs + f.ay.x * sn, ay = f.ax.y * cs + f.ay.y * sn, l = std::hypot(ax, ay), r1 = body::hash(q.seed + 21); const bool seen = w > -4 && std::abs(dot3(p, u.right)) < std::max(w, 0.f) * u.tx + 5; const uint32_t kind = std::min<uint32_t>(r1 < .56f ? 0 : r1 < .95f ? 1 : 2, uint32_t(carModels.size()) - 1);
            group[kind * 2 + !seen].push_back({p, ax / l, ay / l, .96f + .08f * body::hash(q.seed + 23), .95f + .10f * body::hash(q.seed + 24), kind | 256u, q.seed}); } // 256: jedzie, więc świeci
        auto* o = static_cast<CarGpu*>(carBuf.p); for (uint32_t k = 0; k < 8; k++) { const uint32_t n = std::min(uint32_t(group[k].size()), CARS - carsNow); if (!n) continue; std::memcpy(o + carsNow, group[k].data(), n * sizeof(CarGpu)); carBatches.push_back({k / 2, carsNow, n, !(k & 1)}); carsNow += n; }
    }
    void parked(int pass) { if (carsNow) { vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, carPass[pass]); for (auto& b : carBatches) if (pass || b.seen) { const CarModel& m = b.kind >= 16 ? relics[b.kind - 16] : b.kind == 9 ? statue : carModels[b.kind]; vkCmdDraw(cb, m.count, b.count, m.first, b.first); } } }
    void folk(int pass) { // cień z rzadszej siatki: różnicy nie widać
        if (!people || !peopleOn) return; vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, person[pass]); vkCmdBindIndexBuffer(cb, bodyIndex.b, 0, VK_INDEX_TYPE_UINT32); if (!pass) peopleTris = 0;
        for (auto& b : batches) if (pass || b.seen) { const body::Mesh& m = body::lib.avatars[b.kind].mesh[pass ? std::max(b.lod, 2) : b.lod]; vkCmdDrawIndexed(cb, m.count, b.count, m.first, int32_t(m.base), b.first); if (!pass) peopleTris += m.count / 3 * b.count; }
    }
    // Wywołuj po wait(): bufor pośredni czyta karta.
    template <class C> void crowd(const C& c) { people = uint32_t(std::min<size_t>(c.out.size(), PEOPLE)); batches.clear(); for (auto& b : c.batches) batches.push_back({b.first, b.count, b.kind, b.lod, b.seen}); static_assert(sizeof(c.out[0]) == 32); if (people) { folk2.resize(people); std::memcpy(folk2.data(), c.out.data(), people * 32); std::memcpy(peopleIn.p, c.out.data(), people * 32); boneBytes = c.bones.size() * 48; std::memcpy(static_cast<char*>(peopleIn.p) + PEOPLE * 32, c.bones.data(), boneBytes); } }
    void drawCity(int pass) {
        if (cityDraws[pass].empty()) return; bool bound = false;
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, house[pass]); vkCmdBindIndexBuffer(cb, cityIndex.b, 0, VK_INDEX_TYPE_UINT32);
        for (int near = 0; near < 2; near++) for (auto& d : cityDraws[pass]) if (int(d.near) == near) { if (near && !std::exchange(bound, true)) vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pass ? house[pass] : bent); vkCmdDrawIndexed(cb, d.count, 1, d.first, int32_t(cities[d.city].vertexBase), d.city); }
    }
    bool nearGround = false, nearWalls = false; bool treesOn = true, treesNow = false, housesOn = true, housesNow = false;
    // Karta sama liczy, ile jest drzew każdego rodzaju, i zapisuje to w rozkazach rysowania.
    void plantTrees() {
        const uint32_t d[11][4]{{growth::NEAR, 0, 0, 0}, {growth::FAR, 0, 1500, 0}, {6 * 3 * 6, 0, 13500, 0}, {4 * 2 * 6, 0, 63500, 0}, {growth::FAR, 0, 193500, 0}, {4 * 2 * 6, 0, 199500, 0}, {42, 0, 0, 0}, {42, 0, 130000, 0}, {162, 0, 0, 0}, {117, 0, 0, 0}, {30, 0, 0, 0}}; // od siódmego: domy, ich cienie, miarki, trawa, krawężniki
        uint32_t cmd[11][4]; for (int i = 0; i < 11; i++) { cmd[i][0] = d[i][0]; cmd[i][1] = 0; cmd[i][2] = 0; cmd[i][3] = d[i][2]; } // wierzchołki, sztuki, pierwszy wierzchołek, pierwsza sztuka
        vkCmdUpdateBuffer(cb, drawBuf.b, 0, sizeof cmd, cmd); Gpu::sync(cb);
        if (treesNow) { run(plant, 640, 640); run(plantFar, 640, 640); if (bushes) run(plantBush, int(bushes) * 8, 1); if (nearGround) { run(verge[0], 128, 128); run(verge[1], 144, 144); run(verge[3], 168, 168); } }
        if (nearGround) run(verge[2], 160, 160);
        if (housesNow) { run(settle, 640, 640); run(settleFar, 640, 640); }
        auto map = [&](Img& to, uint32_t side, auto draw) {
            VkRenderingAttachmentInfo a{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO}; a.imageView = to.v; a.imageLayout = VK_IMAGE_LAYOUT_GENERAL; a.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; a.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO}; ri.renderArea = {{0, 0}, {side, side}}; ri.layerCount = 1; ri.pDepthAttachment = &a; vkCmdBeginRendering(cb, &ri);
            VkViewport v{0, 0, float(side), float(side), 0, 1}; vkCmdSetViewport(cb, 0, 1, &v); vkCmdSetScissor(cb, 0, 1, &ri.renderArea);
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds, 0, 0); draw(); vkCmdEndRendering(cb); };
        map(tex[15], 2048, [&] { if (treesNow) { vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, tree[4]); vkCmdDrawIndirect(cb, drawBuf.b, 4 * 16, 1, 16); } drawCity(1); lodges(1); props(1); parked(1); folk(1); });
        map(tex[16], 3072, [&] { drawCity(2); lodges(2); });
        Gpu::sync(cb);
    }
    void drawGround() {
        const VkImageLayout GEN = VK_IMAGE_LAYOUT_GENERAL;
        auto att = [&](Img& i, Img* to) { VkRenderingAttachmentInfo a{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO}; a.imageView = i.v; a.imageLayout = GEN; a.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; a.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            if (to) { a.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT; a.resolveImageView = to->v; a.resolveImageLayout = GEN; } return a; };
        VkRenderingAttachmentInfo ca[4]{att(msColor, &tex[5]), att(msDist, &tex[6]), att(msDirect, &tex[7]), att(msAmb, &tex[30])}, da = att(depth, nullptr); // zera: niebo, a głębia 0 to nieskończoność
        VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO}; ri.renderArea = {{0, 0}, {uint32_t(rw), uint32_t(rh)}}; ri.layerCount = 1; ri.colorAttachmentCount = 4; ri.pColorAttachments = ca; ri.pDepthAttachment = &da;
        vkCmdBeginRendering(cb, &ri);
        VkViewport v{jit[0], jit[1], float(rw), float(rh), 0, 1}; vkCmdSetViewport(cb, 0, 1, &v); vkCmdSetScissor(cb, 0, 1, &ri.renderArea);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds, 0, 0);
        auto trees = [&](int from, int to) { if (treesNow) for (int i = from; i < to; i++) { vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, tree[i]); vkCmdDrawIndirect(cb, drawBuf.b, VkDeviceSize(i) * 16, 1, 16); } };
        drawCity(0); lodges(0); props(0); parked(0); folk(0); if (nearGround) for (int i = 0; i < 2; i++) { vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, i ? curb : lawn); vkCmdDrawIndirect(cb, drawBuf.b, VkDeviceSize(9 + i) * 16, 1, 16); } trees(0, 3); // budynki i drzewa przed gruntem: zasłaniają go, a to jego kolor jest najdroższy
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, world > 3 ? ioGround : world == 2 ? marsGround : world ? moonGround : ground); vkCmdBindIndexBuffer(cb, index.b, 0, VK_INDEX_TYPE_UINT16);
        if (patches) vkCmdDrawIndexed(cb, 64 * 64 * 6, patches, 0, 0, 0);
        trees(3, 4); trees(5, 6);
        vkCmdEndRendering(cb); Gpu::sync(cb);
        vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, qp, 4);
        run(shade, (rw + 1) / 2, (rh + 1) / 2);
        vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, qp, 2); Gpu::sync(cb);
    }
    // Mierzy najjaśniejsze kilka procent kadru: dopóki widać cokolwiek jasnego, oko zostaje przymknięte. dt < 0: od razu.
    float wetness = 1; // ile wody zostawiła pogoda: mnoży ustawienie gracza (klawisz O)
    float gloom = 1; // w burzy pyłowej aparat nie wyrównuje jasności do końca, bo inaczej półmrok wyglądałby jak pogodny dzień
    float dimmest = .03f;
    void adapt(double dt) {
        Eye& e = *static_cast<Eye*>(eye.p); below = e.below; dustNow = (world == 2 || WORLDS[world]->giant()) && cloudsNow ? e.dust : -1; if (world == 0 && e.total) { std::copy(e.local, e.local + 4, climate); coverNow = e.local[4]; }
        const float aim = std::clamp(below > 0 ? below : 1e5f, .5f, 1e6f); focus = dt < 0 ? aim : focus * std::pow(aim / focus, float(1 - std::exp(-dt / .25))); // ostrość na środek kadru
        if (e.total) {
            const bool body = look == 1; // tania automatyka patrzy na przeciętną jasność, więc niebo wychodzi białe, a poprawki są szybkie
            uint32_t need = uint32_t(e.total * (WORLDS[world]->gas() || world == 10 ? .998 : body ? .93 : .99)), sum = 0; int i = 0; // Jowisz to jasna tarcza w czarnym kadrze: mierzymy ją, a nie tło
            while (i < 63 && sum + e.bins[i] < need) sum += e.bins[i++];
            float in = e.bins[i] ? float(need - sum) / float(e.bins[i]) : 0, bright = std::exp2((float(i) + in) / 2 - 24);
            float want = std::clamp(7 * std::pow(.125f / bright, .8f) * gloom, WORLDS[world]->giant() ? .03f : world == 20 ? 1.4f : world == 8 ? dimmest : 3.f, 130.f), tau = body ? (want < exposure ? .45f : .9f) : want < exposure ? .35f : 1.8f; // mruży szybko, przyzwyczaja się do ciemności wolniej
            if (dt < 0) exposure = want; else if (std::abs(std::log2(want / exposure)) > .05f) { // drobnych wahań nie goni, a szybkość ma granicę: skok o 13% w jednej klatce wyglądał jak błysk
                const float most = float(1.6 * dt), step = std::clamp(std::log2(want / exposure) * float(1 - std::exp(-dt / tau)), -most, most); exposure *= std::exp2(step); }
        }
    }
    Img texture(int w, int h, VkFormat f, const void* px, size_t bpp) {
        Img t = g.img(w, h, f, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
        Buf s = g.buf(size_t(w) * h * bpp, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); std::memcpy(s.p, px, size_t(w) * h * bpp);
        g.once([&](VkCommandBuffer c) { Gpu::recUpload(c, t, s, 1); }); g.free(s); return t;
    }
    // Mapy gruntu na karcie. Mapa następnego świata jedzie po kawałku na klatkę, gdy statek się do niego zbliża, więc przejście przez granicę nie szarpie obrazem.
    static constexpr size_t FERRY = 8 << 20; Buf ferry; size_t slotBytes = 0, sent = 0; int slotWorld[3]{0, -1, -1}, coming = -1; std::future<std::vector<int16_t>> top; // coming: numer świata w drodze; top: najwyższe punkty jego okolic
    void send(size_t at, const void* p, size_t n) { for (size_t k = 0; k < n; k += FERRY) { const size_t m = std::min(FERRY, n - k); std::memcpy(ferry.p, static_cast<const char*>(p) + k, m); g.once([&](VkCommandBuffer c) { VkBufferCopy r{0, at + k, m}; vkCmdCopyBuffer(c, ferry.b, mapBuf.b, 1, &r); }); } }
    void sendMap(int slot, const Planet& p) { const size_t map = p.terrain->map.size() * 2; send(size_t(slot) * slotBytes, p.terrain->map.data(), map); const auto high = p.terrain->peaks(); send(size_t(slot) * slotBytes + map, high.data(), high.size() * 2); slotWorld[slot] = p.id; }
    int slotOf(int id) const { for (int i = 0; i < 3; i++) if (slotWorld[i] == id) return i; return -1; }
    // Zwraca miejsce mapy świata, na którym jesteśmy, i dosyła następny kawałek mapy świata przed nami.
    int bringMaps(const Uniforms& u) {
        const Planet& here = *WORLDS[u.world]; if (here.terrain && slotOf(u.world) < 0) { coming = -1; top = {}; sendMap(world && slotWorld[1] == world ? 2 : 1, here); } // przeskok: wszystko naraz
        const int own = std::max(slotOf(u.world), 0), spare = own == 1 ? 2 : 1; int next = -1; double least = 5;
        for (int n = 0; n < WORLD_COUNT - 1; n++) if (const Planet& p = *WORLDS[u.otherId[n]]; p.id && p.terrain) if (const F3& o = u.other[n]; const double near1 = std::sqrt(double(o.x) * o.x + double(o.y) * o.y + double(o.z) * o.z) / reachOf(p)) if (near1 < least) least = near1, next = p.id;
        if (next < 0 || slotOf(next) >= 0) return own; const Terrain& t = *WORLDS[next]->terrain;
        if (coming != next) { if (top.valid() && top.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return own; coming = next; sent = 0; slotWorld[spare] = -1; top = std::async(std::launch::async, [&t] { return t.peaks(); }); return own; } // przy okazji wciąga plik z dysku do pamięci
        const size_t map = t.map.size() * 2; if (sent < map) { const size_t n = std::min(FERRY, map - sent); send(size_t(spare) * slotBytes + sent, reinterpret_cast<const char*>(t.map.data()) + sent, n); sent += n; }
        else if (top.wait_for(std::chrono::seconds(0)) == std::future_status::ready) { const auto high = top.get(); send(size_t(spare) * slotBytes + map, high.data(), high.size() * 2); slotWorld[spare] = next; coming = -1; } return own;
    }
    // Mapa z pomniejszeniami: barwy globów widzianych z daleka.
    Img mipped(int w, int h, VkFormat f, const std::vector<uint8_t>& all, int ch) { // all: obraz i jego mniejsze kopie ze shrinkInto
        uint32_t n = 0; std::vector<VkBufferImageCopy> cp; size_t at = 0; for (int pw = w, ph = h;; pw = std::max(pw / 2, 1), ph = std::max(ph / 2, 1)) { VkBufferImageCopy r{}; r.bufferOffset = at; r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, n++, 0, 1}; r.imageExtent = {uint32_t(pw), uint32_t(ph), 1}; cp.push_back(r); if (pw == 1 && ph == 1) break; at = (at + size_t(pw) * ph * ch + 15) & ~size_t(15); }
        Img t = g.img(uint32_t(w), uint32_t(h), f, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, n); Buf s = g.buf(all.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); std::memcpy(s.p, all.data(), all.size());
        g.once([&](VkCommandBuffer c) { Gpu::barrier(c, t.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, n, VK_IMAGE_ASPECT_COLOR_BIT); vkCmdCopyBufferToImage(c, s.b, t.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, uint32_t(cp.size()), cp.data()); Gpu::barrier(c, t.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, n, VK_IMAGE_ASPECT_COLOR_BIT); }); g.free(s); return t;
    }
    void resize(int w, int h) {
        vkDeviceWaitIdle(g.d);
        W = w; H = h; g.free(out);
        out = g.img(w, h, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
        const VkImageUsageFlags col = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, MS4 = VK_SAMPLE_COUNT_4_BIT;
        for (Img* i : {&msColor, &msDist, &msDirect, &msAmb, &depth, &tex[5], &tex[6], &tex[7], &tex[8], &tex[9], &tex[10], &tex[11], &tex[12], &tex[14]}) g.free(*i);
        for (uint32_t i = 17; i < 35; i++) g.free(tex[i]);
        msColor = g.img(w, h, COLOR, col, 1, VK_IMAGE_ASPECT_COLOR_BIT, 1, VkSampleCountFlagBits(MS4)); msDist = g.img(w, h, DIST, col, 1, VK_IMAGE_ASPECT_COLOR_BIT, 1, VkSampleCountFlagBits(MS4));
        msDirect = g.img(w, h, DIRECT, col, 1, VK_IMAGE_ASPECT_COLOR_BIT, 1, VkSampleCountFlagBits(MS4));
        msAmb = g.img(w, h, AMB, col, 1, VK_IMAGE_ASPECT_COLOR_BIT, 1, VkSampleCountFlagBits(MS4)); tex[30] = g.img(w, h, AMB, col | VK_IMAGE_USAGE_SAMPLED_BIT); for (int i = 31; i < 35; i++) tex[i] = g.img((w + 1) / 2, (h + 1) / 2, VK_FORMAT_R32G32B32A32_SFLOAT, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
        tex[7] = g.img(w, h, DIRECT, col | VK_IMAGE_USAGE_SAMPLED_BIT); tex[8] = g.img((w + 1) / 2, (h + 1) / 2, SHADE, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
        const VkImageUsageFlags st = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT; const int hw = (w + 1) / 2, hh = (h + 1) / 2;
        for (int i : {9, 11, 12}) tex[i] = g.img(hw, hh, COLOR, st);
        tex[10] = g.img(hw, hh, VK_FORMAT_R32_SFLOAT, st); tex[14] = g.img(w, h, VK_FORMAT_R8G8B8A8_UNORM, st); fresh = true;
        tex[17] = g.img(w, h, COLOR, st); for (int i = 0; i < 5; i++) { const int k = 2 << i; tex[18 + i] = g.img((w + k - 1) / k, (h + k - 1) / k, COLOR, st); tex[23 + i] = g.img((w + k - 1) / k, (h + k - 1) / k, COLOR, st); } for (int i : {28, 29}) tex[i] = g.img(w, h, COLOR, st);
        depth = g.img(w, h, DEPTH, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, 1, VK_IMAGE_ASPECT_DEPTH_BIT, 1, VkSampleCountFlagBits(MS4));
        tex[5] = g.img(w, h, COLOR, col | VK_IMAGE_USAGE_SAMPLED_BIT); tex[6] = g.img(w, h, DIST, col | VK_IMAGE_USAGE_SAMPLED_BIT);
        g.once([&](VkCommandBuffer c) {
            for (Img* i : {&out, &msColor, &msDist, &msDirect, &msAmb, &tex[5], &tex[6], &tex[7], &tex[8], &tex[9], &tex[10], &tex[11], &tex[12], &tex[14]}) Gpu::barrier(c, i->i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
            for (uint32_t i = 17; i < 35; i++) Gpu::barrier(c, tex[i].i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
            Gpu::barrier(c, depth.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, 0, 1, VK_IMAGE_ASPECT_DEPTH_BIT); });
        VkDescriptorBufferInfo bu{ub.b, 0, VK_WHOLE_SIZE}, ba{atlas.b, 0, VK_WHOLE_SIZE};
        VkDescriptorImageInfo im{0, out.v, VK_IMAGE_LAYOUT_GENERAL};
        VkDescriptorImageInfo ti[TEX]; for (uint32_t i = 0; i < TEX; i++) ti[i] = {i == 4 || i == 13 || i == 35 ? wrapS : clampS, tex[i].v, i > 4 ? VK_IMAGE_LAYOUT_GENERAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkDescriptorBufferInfo bt[3]{{patchBuf.b, 0, VK_WHOLE_SIZE}, {mapBuf.b, 0, VK_WHOLE_SIZE}, {eyeGpu.b, 0, VK_WHOLE_SIZE}};
        VkWriteDescriptorSet wr[BIND]{};
        for (uint32_t i = 0; i < BIND; i++) { wr[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; wr[i].dstSet = ds; wr[i].dstBinding = i; wr[i].descriptorCount = 1; }
        wr[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; wr[0].pBufferInfo = &bu;
        wr[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; wr[1].pImageInfo = &im;
        wr[2].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wr[2].pBufferInfo = &ba;
        wr[3].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wr[3].descriptorCount = TEX; wr[3].pImageInfo = ti;
        for (int i = 0; i < 3; i++) { wr[4 + i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wr[4 + i].pBufferInfo = &bt[i]; }
        VkDescriptorImageInfo si{0, tex[8].v, VK_IMAGE_LAYOUT_GENERAL}; wr[7].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; wr[7].pImageInfo = &si;
        VkDescriptorImageInfo ci[8]{{0, tex[9].v, VK_IMAGE_LAYOUT_GENERAL}, {0, tex[10].v, VK_IMAGE_LAYOUT_GENERAL}, {0, tex[11].v, VK_IMAGE_LAYOUT_GENERAL}, {0, tex[12].v, VK_IMAGE_LAYOUT_GENERAL},
            {0, tex[13].v, VK_IMAGE_LAYOUT_GENERAL}, {loopS, noise.v, VK_IMAGE_LAYOUT_GENERAL}, {0, noiseTop, VK_IMAGE_LAYOUT_GENERAL}, {0, tex[14].v, VK_IMAGE_LAYOUT_GENERAL}};
        const int from[7]{0, 1, 2, 4, 5, 6, 7};
        for (int i = 0; i < 7; i++) { wr[8 + i].descriptorType = i == 4 ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; wr[8 + i].descriptorCount = i == 2 ? 2 : 1; wr[8 + i].pImageInfo = &ci[from[i]]; }
        VkDescriptorBufferInfo cv{coverBuf.b, 0, VK_WHOLE_SIZE}; wr[15].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wr[15].pBufferInfo = &cv;
        VkDescriptorBufferInfo tb[2]{{treeBuf.b, 0, VK_WHOLE_SIZE}, {drawBuf.b, 0, VK_WHOLE_SIZE}}; for (int i = 0; i < 2; i++) { wr[16 + i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wr[16 + i].pBufferInfo = &tb[i]; }
        VkDescriptorImageInfo cm[4]; for (int i = 0; i < 4; i++) cm[i] = {mapS, cityMap[i].v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkDescriptorBufferInfo hb[5]{{cityVerts.b, 0, VK_WHOLE_SIZE}, {cityInfo.b, 0, VK_WHOLE_SIZE}, {houseBuf.b, 0, VK_WHOLE_SIZE}, {propBuf.b, 0, VK_WHOLE_SIZE}, {cityProps.b, 0, VK_WHOLE_SIZE}}; wr[18].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wr[18].descriptorCount = 4; wr[18].pImageInfo = cm;
        for (int i = 0; i < 5; i++) { wr[19 + i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wr[19 + i].pBufferInfo = &hb[i]; }
        const VkImageLayout GEN = VK_IMAGE_LAYOUT_GENERAL; VkDescriptorImageInfo hi{0, tex[17].v, GEN}, ai[2]{{0, cells[0].v, GEN}, {0, cells[1].v, GEN}}, as{0, airSum.v, GEN}, at[3]{{clampS, cells[0].v, GEN}, {clampS, cells[1].v, GEN}, {clampS, airSum.v, GEN}}, gl[12];
        for (int i = 0; i < 12; i++) gl[i] = {0, tex[18 + i].v, GEN};
        const std::pair<uint32_t, const VkDescriptorImageInfo*> lens[7]{{1, &hi}, {2, ai}, {1, &as}, {3, at}, {5, gl}, {5, gl + 5}, {2, gl + 10}};
        for (int i = 0; i < 7; i++) { wr[24 + i].descriptorType = i == 3 ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; wr[24 + i].descriptorCount = lens[i].first; wr[24 + i].pImageInfo = lens[i].second; }
        VkDescriptorImageInfo cr[4]; for (int i = 0; i < 4; i++) cr[i] = {clampS, cityRelief[i].v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}; wr[31].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wr[31].descriptorCount = 4; wr[31].pImageInfo = cr;
        VkDescriptorBufferInfo pp[3]{{peopleBuf.b, 0, VK_WHOLE_SIZE}, {bodyVerts.b, 0, VK_WHOLE_SIZE}, {boneBuf.b, 0, VK_WHOLE_SIZE}}; for (int i = 0; i < 3; i++) { wr[32 + i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wr[32 + i].pBufferInfo = &pp[i]; }
        VkDescriptorImageInfo sk[2]{{skinS, skins[0].v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}, {skinS, skins[1].v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}}; wr[35].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wr[35].descriptorCount = 2; wr[35].pImageInfo = sk;
        VkDescriptorBufferInfo vg[4]{{tuftBuf.b, 0, VK_WHOLE_SIZE}, {curbBuf.b, 0, VK_WHOLE_SIZE}, {bushBuf.b, 0, VK_WHOLE_SIZE}, {groveBuf.b, 0, VK_WHOLE_SIZE}}; for (int i = 0; i < 4; i++) { wr[36 + i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wr[36 + i].pBufferInfo = &vg[i]; }
        VkDescriptorImageInfo sc[2]{{skinS, scans[0].v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}, {skinS, scans[1].v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}}; wr[46].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wr[46].descriptorCount = 2; wr[46].pImageInfo = sc;
        VkDescriptorBufferInfo cb2[2]{{carParts.b, 0, VK_WHOLE_SIZE}, {carBuf.b, 0, VK_WHOLE_SIZE}}; for (int i = 0; i < 2; i++) { wr[47 + i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wr[47 + i].pBufferInfo = &cb2[i]; } VkDescriptorImageInfo cs{skinS, carSkin.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}; wr[49].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wr[49].pImageInfo = &cs;
        VkDescriptorImageInfo gb[BODIES]; for (int i = 0; i < BODIES; i++) gb[i] = {globeS, globes[i].v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}; wr[50].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wr[50].descriptorCount = BODIES; wr[50].pImageInfo = gb;
        VkDescriptorImageInfo kl{0, tex[35].v, GEN}; wr[51].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; wr[51].pImageInfo = &kl;
        VkDescriptorImageInfo gii[4]; for (int i = 0; i < 4; i++) gii[i] = {0, tex[31 + i].v, GEN}; wr[41].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; wr[41].descriptorCount = 4; wr[41].pImageInfo = gii;
        VkWriteDescriptorSetAccelerationStructureKHR wa{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR}; wa.accelerationStructureCount = 1; wa.pAccelerationStructures = &rays.all.as; VkDescriptorBufferInfo rb[5]{{rays.pieceBuf.b, 0, VK_WHOLE_SIZE}, {rays.list.b, 0, VK_WHOLE_SIZE}, {cityIndex.b, 0, VK_WHOLE_SIZE}, {rays.pieceBuf.b, 0, VK_WHOLE_SIZE}, {rays.groveAt.b, 0, VK_WHOLE_SIZE}};
        for (int i = 0; i < 5; i++) if (i) { wr[41 + i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wr[41 + i].pBufferInfo = &rb[i]; } if (g.ray) { wr[40].descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR; wr[40].pNext = &wa; } else { wr[40].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wr[40].pBufferInfo = &rb[0]; }
        vkUpdateDescriptorSets(g.d, BIND, wr, 0, 0);
    }
    // Dodatkowe przebiegi scenariuszy (scenario.hpp): dorysowują się na gotowej klatce przed taa.comp. Bez nich lista jest pusta.
    struct Extra { VkPipeline pipe = 0; bool on = false; float data[64]{}; }; std::map<std::string, Extra> extras; VkPipelineLayout extraPl = 0; std::string home;
    bool extra(const std::string& id) { // po wait()
        std::ifstream f(home + "/build/scenariusz-" + id + ".spv", std::ios::binary); std::vector<char> code{std::istreambuf_iterator<char>(f), {}}; if (code.empty()) { std::fprintf(stderr, "Brak build/scenariusz-%s.spv, uruchom: make\n", id.c_str()); return false; }
        if (!extraPl) { VkPhysicalDeviceProperties q; vkGetPhysicalDeviceProperties(g.pd, &q); if (q.limits.maxPushConstantsSize < 256) { std::fprintf(stderr, "Karta przyjmuje za mało stałych dla scenariuszy\n"); return false; }
            const VkPushConstantRange pr{VK_SHADER_STAGE_COMPUTE_BIT, 0, 256}; VkPipelineLayoutCreateInfo pc{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; pc.setLayoutCount = 1; pc.pSetLayouts = &dsl; pc.pushConstantRangeCount = 1; pc.pPushConstantRanges = &pr; VKC(vkCreatePipelineLayout(g.d, &pc, 0, &extraPl)); }
        VkShaderModuleCreateInfo mc{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; mc.codeSize = code.size(); mc.pCode = reinterpret_cast<uint32_t*>(code.data()); VkShaderModule m; VKC(vkCreateShaderModule(g.d, &mc, 0, &m));
        VkComputePipelineCreateInfo cc{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO}; cc.layout = extraPl; cc.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, 0, 0, VK_SHADER_STAGE_COMPUTE_BIT, m, "main", 0}; Extra e; VKC(vkCreateComputePipelines(g.d, 0, 1, &cc, 0, &e.pipe)); vkDestroyShaderModule(g.d, m, 0); extras[id] = e; return true;
    }
    void drop(const std::string& id) { if (auto e = extras.find(id); e != extras.end()) { vkDeviceWaitIdle(g.d); vkDestroyPipeline(g.d, e->second.pipe, 0); extras.erase(e); } }
    void feed(const std::string& id, const float* data) { Extra& e = extras[id]; e.on = data; if (data) std::memcpy(e.data, data, sizeof e.data); }
    const AirTables* marsTables = nullptr; // ustaw przed init()
    // Dane czyta GPU, więc wolno je ruszać dopiero po wait().
    void upload(Uniforms u, const Text& t, const std::vector<Patch>& p) {
        if (const int a = u.world == 2 && marsTables ? 2 : 0; a != airWorld) { airWorld = a; vkDeviceWaitIdle(g.d); for (int i = 0; i < 4; i++) tex[i] = airs[a][i]; resize(W, H); } // inne powietrze: inne tablice; zdarza się raz na podróż, w pustce
        rw = std::max(64, int(W * scale / 2 + .5f) * 2); rh = std::max(64, int(H * scale / 2 + .5f) * 2); // bufory są pełne, zmienia się tylko używany fragment
        u.res[0] = rw; u.res[1] = rh; u.outRes[0] = W; u.outRes[1] = H; u.prevRes[0] = prevW ? prevW : rw; u.prevRes[1] = prevH ? prevH : rh; prevW = rw; prevH = rh;
        u.mapSlot = bringMaps(u); u.frame = ++frameNo; world = u.world; const bool giant = WORLDS[world]->giant(); const float deep = u.h * (world == 9 ? .5f : 1.f); cloudsNow = (cloudsOn && (world == 0 || world == 2 || (giant && deep < 7e5f))) || (giant && deep < -120e3f) || world == 8 || world == 16 || world == 17; if (world == 2 && dustNow >= 0) u.dust[1] = dustNow; gloom = world == 2 && cloudsNow ? std::exp(-.17f * u.dust[1]) : giant ? std::max(.62f * std::exp(std::min(deep + 45e3f, 0.f) / 34e3f), std::clamp((-deep - 29e4f) / 14e4f, 0.f, 1.f) * (.80f + .55f * std::clamp((-deep - 5e5f) / 6e5f, 0.f, 1.f)) * (1 - .72f * u.sense)) : world == 8 ? (u.h > 0 ? .42f : .50f) : world == 10 ? .32f : world == 13 ? .42f : world == 14 ? .30f : world == 20 ? .27f : world == 16 ? .55f : world == 17 ? .55f : world == 7 ? .30f : world > 3 ? .5f : 1; /* Kallisto jest najciemniejszy z czterech księżyców i ma tak wyglądać */ u.clouds = cloudsNow; u.reset = u.reset || fresh; fresh = false;
        if (world == 8) { const float x = std::clamp((u.h + 6.957e8f - 4e9f) / 1.9e10f, 0.f, 1.f); dimmest = .03f * std::pow(100.f, x * x * (3 - 2 * x)); } // z daleka Słońce jest znów tylko oślepiającą tarczą
        newWeather = cloudsOn && (world == 0 || world == 2) && std::abs(u.day - weatherDay) > 1. / 86400; if (newWeather) weatherDay = u.day; // co sekundę czasu gry: rzadziej cienie przeskakiwały
        pickCity(u); if (!housesOn) { for (auto& d : cityDraws) d.clear(); for (auto& d : propDraws) d.clear(); }
        housesNow = housesOn && u.h - u.groundH < 16000; treesNow = treesOn && world == 0 && u.h - u.groundH < 10000; u.trees = treesNow; // wyżej drzewa są mniejsze niż piksel
        u.taa = taa; u.prevJitter[0] = jit[0]; u.prevJitter[1] = jit[1];
        auto halton = [](uint32_t i, uint32_t b) { float f = 1, r = 0; for (; i; i /= b) { f /= float(b); r += f * float(i % b); } return r; };
        jit[0] = taa ? halton(frameNo % 16 + 1, 2) - .5f : 0; jit[1] = taa ? halton(frameNo % 16 + 1, 3) - .5f : 0; u.jitter[0] = jit[0]; u.jitter[1] = jit[1]; // siatka drga, a taa.comp uśrednia
        u.focus = focus; u.wet = wet * wetness; u.grime = grime; u.mist = look == 2 ? mist * .3f : mist; // między obiektywem a makietą nie ma kilometrów powietrza
        nearGround = u.h - u.groundH < 60 && world == 0; nearWalls = u.h - u.groundH < 220; airNow = mist > 0 && u.h < 60e3 && world == 0; if (world) u.mist = 0; u.exposure = exposure; pickCars(u); u.cars = !carModels.empty() && housesOn && u.h - u.groundH <= 180; if (raysOn && raysReady) rays.gather(g, u, cities, folk2.data(), people && peopleOn ? people : 0); else rays.on = false; u.rt = rays.on ? 1.f - std::clamp((u.h - u.groundH - 300) / 200, 0.f, 1.f) : 0; patches = uint32_t(p.size()); std::memcpy(patchBuf.p, p.data(), p.size() * sizeof(Patch)); std::memcpy(ub.p, &u, sizeof u);
        std::memcpy(atlas.p, t.px.data(), size_t(Text::W) * t.used); }
    struct Folk { float x, y, z, ax, ay, size; uint32_t kind, seed; }; bool raysReady = false; std::vector<Folk> folk2; // układ jak PersonGpu; kopia, bo czytanie z pamięci karty trwało kilka milisekund
    bool cloudsOn = true, newWeather = false, airNow = false;
    void run(VkPipeline p, int w, int h) { // przebieg compute 8x8 i czekanie na jego wynik
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, p); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, 0);
        vkCmdDispatch(cb, (w + 7) / 8, (h + 7) / 8, 1); Gpu::sync(cb);
    }
    void begin() {
        VkCommandBufferBeginInfo b{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; VKC(vkBeginCommandBuffer(cb, &b));
        vkCmdResetQueryPool(cb, qp, 0, 10); vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, qp, 0);
        vkCmdFillBuffer(cb, eyeGpu.b, 0, VK_WHOLE_SIZE, 0); if (people && peopleOn) { const VkBufferCopy a{0, 0, people * 32}, b{PEOPLE * 32, 0, boneBytes}; vkCmdCopyBuffer(cb, peopleIn.b, peopleBuf.b, 1, &a); vkCmdCopyBuffer(cb, peopleIn.b, boneBuf.b, 1, &b); } Gpu::sync(cb); if (newWeather) run(weather, 2048, 1024); vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, qp, 5); plantTrees(); vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, qp, 6); drawGround();
        if (cloudsNow) { run(cloud, (rw + 1) / 2, (rh + 1) / 2); run(cloudMix, (rw + 1) / 2, (rh + 1) / 2); }
        vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, qp, 3);
        if (airNow) { vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, airLight); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, 0); vkCmdDispatch(cb, AIR_W / 4, AIR_H / 4, AIR_D / 4); Gpu::sync(cb); run(airAdd, AIR_W, AIR_H); }
        vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, qp, 7);
        if (rays.on) { rays.record(g, cb, [&] { if (treesNow) { vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, rayTrees); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, 0); vkCmdDispatch(cb, Rays::TREES / 64, 1, 1); } else vkCmdFillBuffer(cb, rays.list.b, Rays::FIXED * 64, Rays::TREES * 64, 0); }); for (auto p : rayPass) run(p, (rw + 1) / 2, (rh + 1) / 2); }
        vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, qp, 9);
        run(pipe, rw, rh); for (auto& [id, e] : extras) if (e.on) { vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, e.pipe); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, extraPl, 0, 1, &ds, 0, 0); vkCmdPushConstants(cb, extraPl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 256, e.data); vkCmdDispatch(cb, uint32_t(rw + 7) / 8, uint32_t(rh + 7) / 8, 1); Gpu::sync(cb); }
        vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, qp, 8);
        run(calm, W, H);
        auto part = [](int n, int k) { return (n + (2 << k) - 1) >> (k + 1); };
        if (mist > 0) { for (int i = 0; i < 5; i++) run(glowDown[i], part(W, i), part(H, i)); for (int i = 3; i >= 0; i--) run(glowUp[i], part(W, i), part(H, i)); }
        run(film, W, H); run(hud, W, H);
        vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, qp, 1);
        Gpu::sync(cb); VkBufferCopy ec{0, 0, sizeof(Eye)}; vkCmdCopyBuffer(cb, eyeGpu.b, eye.b, 1, &ec); Gpu::sync(cb);
    }
    void submit(VkSemaphore wait = 0, VkSemaphore signal = 0) {
        VKC(vkEndCommandBuffer(cb));
        VkPipelineStageFlags st = VK_PIPELINE_STAGE_TRANSFER_BIT;
        VkSubmitInfo s{VK_STRUCTURE_TYPE_SUBMIT_INFO}; s.commandBufferCount = 1; s.pCommandBuffers = &cb;
        if (wait) { s.waitSemaphoreCount = 1; s.pWaitSemaphores = &wait; s.pWaitDstStageMask = &st; }
        if (signal) { s.signalSemaphoreCount = 1; s.pSignalSemaphores = &signal; }
        VKC(vkQueueSubmit(g.q, 1, &s, fence)); pending = true;
    }
    void wait() {
        if (!pending) return;
        VKC(vkWaitForFences(g.d, 1, &fence, 1, UINT64_MAX)); vkResetFences(g.d, 1, &fence); pending = false;
        uint64_t t[10]; vkGetQueryPoolResults(g.d, qp, 0, 10, sizeof t, t, 8, VK_QUERY_RESULT_64_BIT);
        gpuMs = float(t[1] - t[0]) * g.tsPeriod / 1e6f; groundMs = float(t[2] - t[0]) * g.tsPeriod / 1e6f; cloudMs = float(t[3] - t[2]) * g.tsPeriod / 1e6f; shadeMs = float(t[2] - t[4]) * g.tsPeriod / 1e6f; plantMs = float(t[6] - t[5]) * g.tsPeriod / 1e6f; airMs = float(t[7] - t[3]) * g.tsPeriod / 1e6f; rayMs = float(t[9] - t[7]) * g.tsPeriod / 1e6f; lensMs = float(t[1] - t[8]) * g.tsPeriod / 1e6f;
    }
    // Klatka bez okna; zwraca piksele RGBA, jeśli read.
    const uint8_t* offscreen(bool read) {
        begin();
        if (read) {
            if (!shot.b) shot = g.buf(size_t(W) * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true, true);
            VkBufferImageCopy r{}; r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; r.imageExtent = {uint32_t(W), uint32_t(H), 1};
            vkCmdCopyImageToBuffer(cb, out.i, VK_IMAGE_LAYOUT_GENERAL, shot.b, 1, &r); Gpu::sync(cb);
        }
        submit(); wait();
        return static_cast<uint8_t*>(shot.p);
    }
};
