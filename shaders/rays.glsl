// Promienie po scenie z src/rays.hpp i jasność tego, w co trafią.
#extension GL_EXT_ray_query : require
layout(set=0, binding=40) uniform accelerationStructureEXT world;
struct Vertex { float x, y, z, u; uint id; };
struct Piece { uint first, base; };
layout(set=0, binding=19, scalar) readonly buffer Verts { Vertex verts[]; };
layout(set=0, binding=20, scalar) readonly buffer Infos { Building infos[]; };
layout(set=0, binding=43, scalar) readonly buffer Index { uint corners[]; };
layout(set=0, binding=44, scalar) readonly buffer Pieces { Piece pieces[]; };
vec3 plain15(uint k) { vec3 c = vec3(k & 31u, (k >> 5) & 31u, (k >> 10) & 31u) / 31.; c *= c; return mix(vec3(dot(c, vec3(.30, .59, .11))), c, .60) * .80; }
uint hash(uint x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; return x ^ (x >> 16); }
float sunOnce(vec3 p) {   // cień z jednej próbki mapy: promień odbity i tak się uśrednia
    vec2 a = (vec2(dot(p, U.lightX), dot(p, U.lightY)) - U.lightOff) / U.lightSpan; float z = dot(p, U.sun);
    if (max(abs(a.x), abs(a.y)) < .97 && U.h - U.groundH < 170.) return textureLod(tex[T_TREES], a * .5 + .5, 0.).r > z / 1200. + .5008 ? 0. : 1.;
    a = (vec2(dot(p, U.lightX), dot(p, U.lightY)) - U.farOff) / U.farSpan; if (max(abs(a.x), abs(a.y)) < .97) return textureLod(tex[T_FARSHADE], a * .5 + .5, 0.).r > z / 12000. + .5 + 2.5 / 12000. ? 0. : 1.; return 1.;
}
vec3 lit(ivec2 q) { return texelFetch(tex[T_SOLID], q, 0).rgb + texelFetch(tex[T_AMB], q, 0).rgb + texelFetch(tex[T_DIRECT], q, 0).rgb * max(texelFetch(tex[T_SHADE], q >> 1, 0).r, 0.); }
struct Sky { vec3 sky, sun; };   // światło nieba i Słońca na poziomie ulicy
vec3 heaven(Sky s, vec3 d) { return d.z > 0. ? s.sky * (.55 + .675 * d.z) / PI : vec3(.17, .165, .155) * (s.sun * max(U.sun.z, 0.) + s.sky) / PI; }
// Jasność widziana z o w kierunku d. t: odległość trafienia, ujemna, gdy w nic.
vec3 look(Sky s, vec3 o, vec3 d, float reach, uint seed, out float t) {
    rayQueryEXT q; rayQueryInitializeEXT(q, world, 0, 0xFF, o, .0, d, reach);
    while (rayQueryProceedEXT(q)) if ((hash(seed + uint(rayQueryGetIntersectionPrimitiveIndexEXT(q, false)) * 31u) & 255u) < 120u) rayQueryConfirmIntersectionEXT(q);   // korony są w połowie dziurawe
    if (rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionNoneEXT) { t = -1.; return heaven(s, d); }
    t = rayQueryGetIntersectionTEXT(q, true); uint id = rayQueryGetIntersectionInstanceCustomIndexEXT(q, true), kind = id >> 20, prim = rayQueryGetIntersectionPrimitiveIndexEXT(q, true); vec3 p = o + d * t, n = -d, c = vec3(.2);
    if (kind == 0u) {
        if (rayQueryGetIntersectionGeometryIndexEXT(q, true) == 0) { n = vec3(0, 0, 1); c = vec3(.165, .158, .145); }
        else {
            Piece e = pieces[id & 0xFFFFFu]; uint k = e.first + prim * 3u; Vertex a = verts[corners[k] + e.base], b = verts[corners[k + 1u] + e.base], f = verts[corners[k + 2u] + e.base]; vec3 m = cross(vec3(b.x - a.x, b.y - a.y, b.z - a.z), vec3(f.x - a.x, f.y - a.y, f.z - a.z)); mat4x3 M = rayQueryGetIntersectionObjectToWorldEXT(q, true); n = normalize(mat3(M) * m);
            uint face = a.id >> 28, seed2 = infos[a.id & 0xFFFFFFFu].seed; float r = float(hash(seed2) >> 8) / 16777216., r2 = float(hash(seed2 + 1u) >> 8) / 16777216.; c = face >= 12u ? plain15(seed2) * .85 : face == 1u ? vec3(.15) : face == 2u ? mix(vec3(.20, .085, .055), vec3(.13), step(.62, r)) : mix(vec3(.46, .42, .34), vec3(.36, .27, .20), r2 * r) * .85;
        }
    } else if (kind == 1u) c = vec3(.10, .09, .09) + .10 * float(hash(uint(rayQueryGetIntersectionInstanceIdEXT(q, true))) & 3u) / 3.; else if (kind == 2u) c = vec3(.14); else c = vec3(.050, .085, .026);
    if (dot(n, d) > 0.) n = -n; vec3 e = p + n * .06; float z = dot(p, U.fwd); vec2 uv = vec2(dot(p, U.right) / U.tx, -dot(p, U.up) / U.ty) / max(z, 1e-3) * .5 + .5;
    if (z > .1 && all(greaterThan(uv, vec2(.003))) && all(lessThan(uv, vec2(.997)))) {   // to miejsce widać w kadrze: znamy jego prawdziwą jasność
        ivec2 i = clamp(ivec2(uv * vec2(U.res) + U.jitter), ivec2(0), U.res - 1); vec2 g = texelFetch(tex[T_DIST], i, 0).xy; float seen = g.y > .9 ? g.x / g.y : 1e9, far = length(p); if (abs(seen - far) < .012 * far + .06) return min(lit(i), vec3(4.) * (s.sun + s.sky));
    }
    return c * (s.sun * max(dot(n, U.sun), 0.) * sunOnce(e) + s.sky * (.55 + .45 * n.z) * (kind == 3u ? .6 : .42) + s.sun * max(U.sun.z, 0.) * .05 * (1. - n.z)) / PI;
}
