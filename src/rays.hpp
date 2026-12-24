#pragma once
// Scena dla promieni: budynki i grunt miast (kawałki 768 m), drzewa z growth.hpp, a ludzie i auta jako pudełka. Struktury kawałków powstają raz,
// lista obiektów co klatkę. Czyta to rays.comp: zasłonięcie nieba i światło odbite. Bez sprzętowego ray tracingu gra działa po staremu.
#include "city.hpp"
#include "growth.hpp"
#include "vk.hpp"

struct F3 { float x, y, z; };
struct Rays {
    struct Accel { VkAccelerationStructureKHR as = 0; Buf buf; VkDeviceAddress at = 0; };
    struct Piece { uint32_t first, base; };                     // skąd w buforze miast wziąć trójkąt; układ jak w rays.comp
    struct Chunk { int city; double x, y, top; uint32_t id; };
    struct Car { float x, y, z, ax, ay, sx, sy, sz; int city; uint32_t seed; };
    static constexpr uint32_t FIXED = 3000, TREES = 2048; static constexpr float REACH = 1500;
    std::vector<Accel> pieces, groves; std::vector<Chunk> chunks; std::vector<Piece> table; std::vector<Car> cars; std::vector<uint32_t> carCell; Accel box, all; Buf list, listIn, pieceBuf, groveAt, scratch; bool on = false; uint32_t used = 0;

    static VkAccelerationStructureGeometryKHR shape(VkDeviceAddress v, uint32_t stride, uint32_t verts, VkDeviceAddress ix, bool opaque) {
        VkAccelerationStructureGeometryKHR g{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR}; g.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR; g.flags = opaque ? VK_GEOMETRY_OPAQUE_BIT_KHR : VK_GEOMETRY_NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR; auto& t = g.geometry.triangles; t = {VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR};
        t.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT; t.vertexData.deviceAddress = v; t.vertexStride = stride; t.maxVertex = verts - 1; t.indexType = ix ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_NONE_KHR; t.indexData.deviceAddress = ix; return g;
    }
    Accel make(Gpu& g, VkDeviceSize n, VkAccelerationStructureTypeKHR type) { Accel a; a.buf = g.buf(n, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR); VkAccelerationStructureCreateInfoKHR c{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR}; c.buffer = a.buf.b; c.size = n; c.type = type; VKC(g.asCreate(g.d, &c, 0, &a.as)); VkAccelerationStructureDeviceAddressInfoKHR i{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR}; i.accelerationStructure = a.as; a.at = g.asAddr(g.d, &i); return a; }
    // Buduje po jednej i od razu ściska: bez tego dwa miasta zajmowały ponad gigabajt.
    Accel bottom(Gpu& g, const std::vector<VkAccelerationStructureGeometryKHR>& geo, const std::vector<VkAccelerationStructureBuildRangeInfoKHR>& range, VkQueryPool pool) {
        VkAccelerationStructureBuildGeometryInfoKHR b{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR}; b.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR; b.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR | VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_COMPACTION_BIT_KHR; b.geometryCount = uint32_t(geo.size()); b.pGeometries = geo.data(); std::vector<uint32_t> n; for (auto& r : range) n.push_back(r.primitiveCount);
        VkAccelerationStructureBuildSizesInfoKHR s{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR}; g.asSizes(g.d, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &b, n.data(), &s); if (scratch.n < s.buildScratchSize + 256) { if (scratch.b) g.free(scratch); scratch = g.buf(s.buildScratchSize * 3 / 2 + 256, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); }
        Accel big = make(g, s.accelerationStructureSize, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR); b.dstAccelerationStructure = big.as; b.scratchData.deviceAddress = (scratch.a + 255) & ~VkDeviceAddress(255); const auto* r = range.data();
        g.once([&](VkCommandBuffer c) { vkCmdResetQueryPool(c, pool, 0, 1); g.asBuild(c, 1, &b, &r); Gpu::sync(c); g.asWrite(c, 1, &big.as, VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR, pool, 0); });
        VkDeviceSize small = 0; VKC(vkGetQueryPoolResults(g.d, pool, 0, 1, 8, &small, 8, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT)); Accel a = make(g, small, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR); g.once([&](VkCommandBuffer c) { VkCopyAccelerationStructureInfoKHR k{VK_STRUCTURE_TYPE_COPY_ACCELERATION_STRUCTURE_INFO_KHR}; k.src = big.as; k.dst = a.as; k.mode = VK_COPY_ACCELERATION_STRUCTURE_MODE_COMPACT_KHR; g.asCopy(c, &k); }); g.asFree(g.d, big.as, 0); g.free(big.buf); return a;
    }
    // Wywołaj, zanim Renderer odda pamięć siatek miast.
    void build(Gpu& g, const std::vector<City>& cities, const std::vector<growth::Vertex>& grove) {
        constexpr VkBufferUsageFlags IN = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR; list = g.buf((FIXED + TREES) * 64, IN | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); listIn = g.buf(FIXED * 64, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); for (size_t n = 0; n < cities.size(); n++) for (auto& q : cities[n].props) if ((q.kind & 255u) == 2u) cars.push_back({q.x, q.y, q.z, q.ax, q.ay, q.sx, q.sy, q.sz, int(n), q.seed}); if (!g.ray) { pieceBuf = g.buf(64, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); groveAt = g.buf(256, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); return; }
        VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO}; qi.queryType = VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR; qi.queryCount = 1; VkQueryPool pool; VKC(vkCreateQueryPool(g.d, &qi, 0, &pool)); constexpr int G = 97; const double R = EARTH.radius;
        std::vector<uint32_t> net; for (int j = 0; j + 1 < G; j++) for (int i = 0; i + 1 < G; i++) for (int k : {0, 1, G + 1, 0, G + 1, G}) net.push_back(uint32_t(j * G + i + k)); Buf netBuf = g.upload(net.data(), net.size() * 4, IN);
        for (size_t n = 0; n < cities.size(); n++) {
            const City& c = cities[n]; std::vector<float> p(c.verts.size() * 3); for (size_t i = 0; i < c.verts.size(); i++) { const auto& v = c.verts[i]; const double H = c.info[(v.id & 0xFFFFFFF) - c.idBase].base + (v.z < .01f ? std::min(v.z, -5.f) : v.z), k = 1 + H / R; p[i * 3] = float(v.x * k); p[i * 3 + 1] = float(v.y * k); p[i * 3 + 2] = float(H - (double(v.x) * v.x + double(v.y) * v.y) / (2 * R)); }
            Buf pos = g.upload(p.data(), p.size() * 4, IN), ix = g.upload(c.index.data(), c.index.size() * 4, IN);
            for (int k = 0; k < City::GRID * City::GRID; k++) {
                const double x0 = (k % City::GRID) * City::CHUNK - c.half, y0 = (k / City::GRID) * City::CHUNK - c.half; std::vector<float> q; q.reserve(G * G * 3); double mean = 0;
                for (int j = 0; j < G; j++) for (int i = 0; i < G; i++) { const double x = std::clamp(x0 + i * 8., -c.half * .995, c.half * .995), y = std::clamp(y0 + j * 8., -c.half * .995, c.half * .995), H = c.cells ? c.level(x, y, 0) : 0; mean += H / (G * G); q.push_back(float(x)); q.push_back(float(y)); q.push_back(float(H - (x * x + y * y) / (2 * R))); }
                Buf soil = g.upload(q.data(), q.size() * 4, IN); std::vector<VkAccelerationStructureGeometryKHR> geo{shape(soil.a, 12, G * G, netBuf.a, true)}; std::vector<VkAccelerationStructureBuildRangeInfoKHR> range{{(G - 1) * (G - 1) * 2, 0, 0, 0}};
                if (const uint32_t m = c.first[k + 1] - c.first[k]) { geo.push_back(shape(pos.a, 12, uint32_t(c.verts.size()), ix.a, true)); range.push_back({m / 3, c.first[k] * 4, 0, 0}); }
                chunks.push_back({int(n), x0 + City::CHUNK / 2, y0 + City::CHUNK / 2, mean + c.top[k], uint32_t(table.size())}); table.push_back({c.indexBase + c.first[k], c.vertexBase}); pieces.push_back(bottom(g, geo, range, pool)); g.free(soil);
            }
            g.free(pos); g.free(ix);
        }
        const float unit[8][3]{{-1, -1, 0}, {1, -1, 0}, {1, 1, 0}, {-1, 1, 0}, {-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}}; const uint32_t cube[36]{0, 1, 5, 0, 5, 4, 1, 2, 6, 1, 6, 5, 2, 3, 7, 2, 7, 6, 3, 0, 4, 3, 4, 7, 4, 5, 6, 4, 6, 7, 0, 2, 1, 0, 3, 2};
        Buf uv = g.upload(unit, sizeof unit, IN), ui = g.upload(cube, sizeof cube, IN); box = bottom(g, {shape(uv.a, 12, 8, ui.a, true)}, {{12, 0, 0, 0}}, pool); g.free(uv); g.free(ui); g.free(netBuf);
        Buf gv = g.upload(grove.data() + size_t(growth::VARIANTS) * growth::NEAR, size_t(growth::VARIANTS) * growth::FAR * sizeof(growth::Vertex), IN); std::vector<VkDeviceAddress> at; for (int k = 0; k < growth::VARIANTS; k++) { groves.push_back(bottom(g, {shape(gv.a + VkDeviceSize(k) * growth::FAR * sizeof(growth::Vertex), sizeof(growth::Vertex), growth::FAR, 0, false)}, {{growth::FAR / 3, 0, 0, 0}}, pool)); at.push_back(groves.back().at); } g.free(gv); groveAt = g.upload(at.data(), at.size() * 8, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); vkDestroyQueryPool(g.d, pool, 0);
        if (table.empty()) table.push_back({}); pieceBuf = g.upload(table.data(), table.size() * sizeof(Piece), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        VkAccelerationStructureGeometryKHR t{}; auto b = top(t); const uint32_t most = FIXED + TREES; VkAccelerationStructureBuildSizesInfoKHR s{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR}; g.asSizes(g.d, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &b, &most, &s); all = make(g, s.accelerationStructureSize, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR);
        g.free(scratch); scratch = g.buf(s.buildScratchSize + 256, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); double sum = 0; for (auto& q : pieces) sum += double(q.buf.n); std::printf("Promienie: %zu kawałków miast, %.0f MB\n", pieces.size(), sum / 1e6);
    }
    VkAccelerationStructureBuildGeometryInfoKHR top(VkAccelerationStructureGeometryKHR& t) {
        t = {VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR}; t.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR; t.geometry.instances = {VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR}; t.geometry.instances.data.deviceAddress = list.a;
        VkAccelerationStructureBuildGeometryInfoKHR b{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR}; b.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR; b.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR; b.geometryCount = 1; b.pGeometries = &t; return b;
    }
    // Lista obiektów wokół kamery; wołaj po wait(). city: osie miast względem kamery, folk: x, y, z, ax, ay, wielkość, rodzaj, numer.
    template <class U, class P> void gather(const Gpu& g, const U& u, const std::vector<City>& cities, const P* folk, uint32_t people) {
        on = false; used = 0; if (!g.ray || u.h - u.groundH > 500) return; auto* o = static_cast<VkAccelerationStructureInstanceKHR*>(listIn.p); auto put = [&](const F3& x, const F3& y, const F3& z, const F3& at, uint32_t id, uint32_t mask, VkDeviceAddress as) { if (used >= FIXED) return; o[used++] = {{{{x.x, y.x, z.x, at.x}, {x.y, y.y, z.y, at.y}, {x.z, y.z, z.z, at.z}}}, id, mask, 0, VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR, as}; };
        auto dot3 = [](const F3& a, const F3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }; std::vector<P2d> eye(cities.size()); for (int i = 0; i < u.cities; i++) eye[size_t(i)] = {-dot3(u.city[i].pos, u.city[i].ax), -dot3(u.city[i].pos, u.city[i].ay)};
        for (auto& c : chunks) { if (c.city >= u.cities) continue; const auto& e = eye[size_t(c.city)]; if (std::max(std::abs(c.x - e.x), std::abs(c.y - e.y)) > REACH + City::CHUNK / 2) continue; const auto& f = u.city[c.city]; put(f.ax, f.ay, f.az, f.pos, c.id, 1, pieces[c.id].at); on = true; } if (!on) return;
        for (uint32_t i = 0; i < people; i++) { const auto& q = folk[i]; if (q.x * q.x + q.y * q.y > 90 * 90) continue; const float w = .23f * q.size, d = .15f * q.size; put({q.ay * w, -q.ax * w, 0}, {q.ax * d, q.ay * d, 0}, {0, 0, 1.70f * q.size}, {q.x, q.y, q.z + .03f}, 1u << 20, 2, box.at); }
        nearby(u); for (uint32_t ci : close) { const auto& q = cars[ci]; const auto& e = eye[size_t(q.city)]; const double dx = q.x - e.x, dy = q.y - e.y; if (dx * dx + dy * dy > 130 * 130) continue; const auto& f = u.city[q.city]; const double z = q.z - (double(q.x) * q.x + double(q.y) * q.y) / (2 * EARTH.radius); auto mix = [&](double a, double b, double c2) { return F3{float(f.ax.x * a + f.ay.x * b + f.az.x * c2), float(f.ax.y * a + f.ay.y * b + f.az.y * c2), float(f.ax.z * a + f.ay.z * b + f.az.z * c2)}; };
            const F3 at = mix(q.x, q.y, z + .28); put(mix(q.ax * q.sx * .96, q.ay * q.sx * .96, 0), mix(-q.ay * q.sy * .95, q.ax * q.sy * .95, 0), mix(0, 0, q.sz - .34), {f.pos.x + at.x, f.pos.y + at.y, f.pos.z + at.z}, 2u << 20, 4, box.at); }
    }
    // Auta w promieniu 230 m; lista zmienia się dopiero, gdy kamera przeleci 20 m, bo aut w mieście są dziesiątki tysięcy.
    std::vector<uint32_t> close; double wasX = 1e18, wasY = 0; int wasCity = -1;
    template <class U> void nearby(const U& u) {
        auto dot3 = [](const F3& a, const F3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }; int in = -1; double x = 0, y = 0; for (int i = 0; i < u.cities; i++) { const double a = -dot3(u.city[i].pos, u.city[i].ax), b = -dot3(u.city[i].pos, u.city[i].ay); if (std::max(std::abs(a), std::abs(b)) < u.city[i].extent + 300) in = i, x = a, y = b; }
        if (in == wasCity && std::hypot(x - wasX, y - wasY) < 20) return; wasCity = in; wasX = x; wasY = y; close.clear(); if (in >= 0) for (size_t i = 0; i < cars.size(); i++) if (cars[i].city == in && std::abs(cars[i].x - x) < 230 && std::abs(cars[i].y - y) < 230) close.push_back(uint32_t(i));
    }
    struct P2d { double x = 0, y = 0; };
    void record(Gpu& g, VkCommandBuffer c, const std::function<void()>& trees) { // trees: przebieg, który dopisuje drzewa za stałą częścią listy
        vkCmdFillBuffer(c, list.b, VkDeviceSize(used) * 64, VkDeviceSize(FIXED - used) * 64, 0); if (used) { VkBufferCopy r{0, 0, VkDeviceSize(used) * 64}; vkCmdCopyBuffer(c, listIn.b, list.b, 1, &r); } trees(); Gpu::sync(c);
        VkAccelerationStructureGeometryKHR t{}; auto b = top(t); b.dstAccelerationStructure = all.as; b.scratchData.deviceAddress = (scratch.a + 255) & ~VkDeviceAddress(255); const VkAccelerationStructureBuildRangeInfoKHR r{FIXED + TREES, 0, 0, 0}; const auto* p = &r; g.asBuild(c, 1, &b, &p); Gpu::sync(c);
    }
};
