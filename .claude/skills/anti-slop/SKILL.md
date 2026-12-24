---
name: anti-slop
description: Wykrywa i usuwa typowe ślady „AI slopu” w tym, co widać i słychać w grze „Wszechświat” – niespójne budynki i planety, powtórzone wzory, plastikowe powierzchnie, rzeczy bez skali, podparcia lub sensu, a także puste teksty. Używaj, gdy użytkownik mówi o slopie, sztuczności, niekonsekwencji, powtarzalności albo że „coś tu nie pasuje”. Ogólne upiększanie to zadanie artysty.
argument-hint: "[miejsce lub świat, „tylko lista”; puste = cała gra]"
---

# Anti-slop

Zakres: $ARGUMENTS (puste: cała gra). „Tylko lista” oznacza raport bez zmian.

Slop to coś, co z daleka wygląda dobrze, a po chwili patrzenia nie ma sensu. Szukaj miejsc, w których świat sam sobie przeczy.

## 1. Zbierz dowody
- `make`, potem `tools/ujecia.sh KATALOG/przed [grupa]`.
- Dla podejrzanego miejsca zrób serię: z 2 m, 100 m, 2 km i z orbity, w dzień i w nocy, plus dwa sąsiednie miejsca tego samego rodzaju. Niespójność widać dopiero w porównaniu.
- Obejrzyj wycinki w pełnym rozmiarze.

## 2. Lista podejrzeń
**Budynki i miasta**
- Okna, drzwi i piętra o złej wysokości; okna przecięte narożnikiem; drzwi donikąd; piętra nie po kolei.
- Dach, elewacja i detal z różnych epok lub krajów w jednym domu; wieżowiec na wsi.
- Ta sama fasada, barwa, szyld lub auto kilka razy w kadrze. Ściany lewitujące, wbite w grunt, bez podparcia.
- Ulica urwana, niezgodna z mapą, sprzęty na środku jezdni, wejście do budynku z powietrza.

**Planety i teren**
- To samo miejsce zmienia barwę, jasność lub kształt między orbitą a gruntem.
- Szwy mapy, okręgi na stałej szerokości, siatka, kwadraty, równe odstępy, smugi przy biegunach.
- Kratery, skały lub drzewa jednej wielkości albo z jednego stempla. Woda pod górę, śnieg nie tam, gdzie zimno.
- Światło i cienie z różnych stron, pył lub powietrze w próżni, zły rozmiar tarczy na niebie.
- Dwa światy, które różnią się tylko kolorem.

**Materiał, ludzie, dźwięk, słowa**
- Wszystko równie gładkie i czyste albo ten sam szum użyty jako kamień, lód i tynk. Szczegół większy lub mniejszy, niż powinien.
- Ludzie w tej samej pozie, patrzący w pustkę, przenikający przez rzeczy.
- Pętla, którą słychać; dźwięk bez źródła w obrazie.
- Napisy i README: ogólniki, przymiotniki bez liczb, obietnice, których gra nie spełnia, udawana dokładność.

## 3. Oceń
Dla każdego znaleziska: miejsce (gotowe `--pose`), co widać, dlaczego to nie ma sensu, przyczyna w kodzie, waga. Waga 3: psuje wiarygodność od razu, 2: widać po chwili, 1: drobiazg.

Sprawdź, zanim oskarżysz: dziwna rzecz może być prawdziwa (iglice na Kallisto, zielony dach). Rozstrzyga mapa, zdjęcie lub liczba, a nie „wydaje mi się”. Gdy nie wiesz, napisz, że nie wiesz.

## 4. Popraw
- Od wagi 3 w dół. Usuń przyczynę dla **całej klasy** przypadków w generatorze lub danych, a nie jeden dom w jednym kadrze.
- Powtarzalność lecz sensownymi różnicami (wiek, funkcja, położenie, pogoda), nie samą losowością: losowe wszystko też jest slopem.
- Lepiej usunąć zbędny detal, niż dołożyć kolejny.
- Ta sama liczba musi obowiązywać z bliska, z daleka, w cieniu i w kolizjach.
- Dopisz kontrolę do `--selftest`, jeśli błąd da się wyrazić liczbą.

## 5. Sprawdź
Ta sama seria ujęć po zmianie, `python3 -P tools/porownaj.py` dla grup, których nie miało to dotknąć, `--selftest`, czas GPU przy 3840x1080 (60 kl/s), brak nowego migotania. Granice i wcześniejsze decyzje użytkownika: CLAUDE.md.

## Na koniec
Tabela znalezisk (waga, miejsce, stan), pary przed i po dla poprawionych, lista nierozstrzygniętych. Nie pisz, że slopu nie ma: napisz, co zostało sprawdzone.
