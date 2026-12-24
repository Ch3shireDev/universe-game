// Światło odbite od Jowisza: na Io ok. 1,5% słonecznego, tysiące razy więcej niż Księżyc daje Ziemi; tu podbite dwukrotnie, bo kamera widzi mniej niż oko. Wynik do pomnożenia przez albedo.
vec3 jupiterLight(vec3 n, vec3 up) {
    for (int i = 0; i < 12; i++) if (U.otherId[i] == (U.world == 10 ? 9 : U.world == 11 ? 12 : U.world == 12 ? 11 : 3)) {
        vec3 C = U.other[i]; float far = length(C), a = U.otherR[i] / far; vec3 J = C / far; float phase = pow(clamp(.5 - .5 * dot(J, U.sun), 0., 1.), 1.4);   // pełnia, gdy Słońce świeci nam zza pleców
        return vec3(1., .90, .76) * 1.0 * a * a * phase * max(dot(n, J), 0.) * smoothstep(-a, a, dot(up, J)) / PI; }
    return vec3(0);
}
