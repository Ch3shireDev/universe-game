// Powietrze jako bryła komórek ułożonych wzdłuż wzroku: w airlight.comp trafia do nich światło i mgła, w airsum.comp są sumowane.
// Wymiary powtarzają się w render.hpp (AIR_W, AIR_H, AIR_D).
const ivec3 AIR = ivec3(240, 68, 80);
layout(set=0, binding=27) uniform sampler3D airT[3];   // dwie historie komórek i gotowa suma
// Komórki gęstnieją przy kamerze: każda jest o ok. 12% dłuższa od poprzedniej.
float airUnit() { return 6. + max(U.h - U.groundH, 0.) * .02; }
float airReach() { return 64e3 + 10. * max(U.h, 0.); }
float airDist(float z) { float a = airUnit(); return a * (exp(z * log(airReach() / a + 1.)) - 1.); }
float airSlice(float t) { float a = airUnit(); return log(t / a + 1.) / log(airReach() / a + 1.); }
float airStrength() { return U.mist > 0. ? 1. - smoothstep(25e3, 60e3, U.h) : 0.; }
// Przy samym Słońcu blask zmienia się szybciej niż komórki, więc odejmowany cień skracamy we wszystkich barwach naraz.
// Obcięcie do zera osobno w każdej barwie dawało fioletowe plamki.
vec3 haze(vec3 c, vec4 v, float part) {
    c *= v.a; vec3 lack = max(-v.rgb * part, 0.) / max(c, vec3(1e-9)); float k = min(1., .75 / max(max(lack.r, lack.g), max(lack.b, 1e-6)));
    return max(c + v.rgb * part * k, 0.);
}
// Poprawka do czystego, wszędzie oświetlonego powietrza: obraz * a + rgb.
vec4 airAt(vec2 uv, float t) {
    float z = airSlice(t) * float(AIR.z); vec4 v = textureLod(airT[2], vec3(uv, (z - .5) / float(AIR.z)), 0.);
    return mix(vec4(0, 0, 0, 1), v, min(z, 1.) * airStrength());
}
