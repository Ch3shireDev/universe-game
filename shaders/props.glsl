// Miarki: rzeczy, których rozmiar każdy zna. Układ jak Prop w src/city.hpp.
struct Prop { vec3 pos; vec2 ax; vec3 size; uint kind; uint seed; };   // size: połowa długości, połowa szerokości, wysokość; kind: 0 komin, 1 klimatyzator, 2 samochód, 3 latarnia, 4 rynna, 5 balkon, 6 klimatyzator na ścianie, 7 antena satelitarna, 8 kabel między domami, 9 lampa albo skrzynka na murze,
// śmieci: 10 papier, 11 puszka, 12 kubek, 13 worek, 14 karton, 15 butelka; las: 16 kłoda, 17 pniak, 18 głaz, 19 gałąź;
// ulica: 20 kosz, 21 ławka, 22 słupek, 23 szafka, 24 wiata, 25 słup ogłoszeniowy, 26 znak, 27 sygnalizator, 28 kontener, 29 pachołek
const uint PROPS = 24000u;                                             // jak w render.hpp
