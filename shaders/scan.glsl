// Skany prawdziwych powierzchni (tools/fetch_materials.py). rel: barwa względem średniej skanu, więc odcień nadaje generator; n: pochylenie; rough: szorstkość.
layout(set=0, binding=46) uniform sampler2DArray scans[2];
const float S_PLASTER = 0., S_DAMAGED = 1., S_OLDBRICK = 2., S_BRICK = 3., S_ROOF = 4., S_SETT = 5., S_ASPHALT = 6., S_CONCRETE = 7., S_BARK = 8., S_PINE = 9., S_PLANKS = 10., S_MUD = 11., S_FOREST = 12., S_LAWN = 13., S_LINEN = 14., S_METAL = 15., S_RUST = 16.;
struct Scan { vec3 rel, col; vec2 n; float rough; };
float scanNoise(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f); uvec2 u = uvec2(ivec2(i) + 65536);
    #define SH(a, b) (float(((((u.x + a) * 73856093u) ^ ((u.y + b) * 19349663u)) * 2654435761u) >> 8) / 16777216.)
    return mix(mix(SH(0u, 0u), SH(1u, 0u), f.x), mix(SH(0u, 1u), SH(1u, 1u), f.x), f.y); }
// m: metry na powierzchni, size: ile metrów ma skan. Dwa przesunięte wycinki mieszane szumem: nie widać powtórek.
Scan scan(float layer, vec2 m, float size) {
    vec2 uv = m / size, dx = dFdx(uv) * 1.45, dy = dFdy(uv) * 1.45;   // odrobinę miększe niż piksel: ostrzejsze iskrzyły w ruchu
    float k = scanNoise(uv * .63) * 7., i = floor(k), f = smoothstep(.35, .65, fract(k)); vec2 a = uv + fract(vec2(.37, .71) * i) * 3.1, b = uv + fract(vec2(.37, .71) * (i + 1.)) * 3.1;
    vec4 c = mix(textureGrad(scans[0], vec3(a, layer), dx, dy), textureGrad(scans[0], vec3(b, layer), dx, dy), f), mean = textureLod(scans[0], vec3(.5, .5, layer), 8.); Scan s; s.col = c.rgb; s.rel = c.rgb / max(mean.rgb, vec3(.004)); s.rough = c.a; s.n = mix(textureGrad(scans[1], vec3(a, layer), dx, dy).rg, textureGrad(scans[1], vec3(b, layer), dx, dy).rg, f) * 2. - 1.; return s;
}
