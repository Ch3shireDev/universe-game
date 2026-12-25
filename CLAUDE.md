# CLAUDE.md

Część 1 przenoś do kolejnych projektów bez zmian. Część 2 przydaje się w projektach 3D i gamedev.
Część 3 dotyczy tylko tego repozytorium: w nowym projekcie zastąp ją własną.

---

## 1. Zasady współpracy (uniwersalne)

### Powiedziane wprost przez użytkownika
- Rozmowa po polsku.
- Pełna swoboda w terminalu i w doborze środków („zaszalej”). Wolno pobierać materiały z internetu albo
  generować je proceduralnie.
- Priorytetem gry jest **60 fps**, sterowanie i rozglądanie się. Efekty muszą się w tym zmieścić.
- Ekran docelowy: **3840x1080, 60 Hz**, jeden monitor.
- Kosztowne funkcje (np. ray tracing) mają się przełączać w trakcie działania; ustawienie kompilacji to
  dopiero plan B.
- Wydajność ma być mierzona i zapisywana, a program ma się do pomiarów dostosowywać.
- Treści: otwarte źródła, chętnie polskie.

### Wnioski z dotychczasowej pracy (popraw, jeśli nietrafne)
- Decyzje techniczne podejmuj sam i krótko je uzasadniaj. Pytaj tylko o to, czego nie da się rozstrzygnąć.
- Na pytania typu „czy to dobry wybór?” odpowiadaj wprost, z rekomendacją, także gdy brzmi „nie zmieniaj”.
- Kończ działającym programem uruchamianym jednym poleceniem, a nie szkicem.
- Interfejs, README i komentarze po polsku; komentarze tylko tam, gdzie wyjaśniają „dlaczego”.
- Mało zależności: jeden plik nagłówkowy zamiast frameworka, jeśli wystarczy.

### Sposób pracy
- Sprawdzaj na żywo, nie tylko benchmarkiem. Tu GPU liczyło klatkę w 13 ms, a gra i tak miała 30 fps.
- Obraz oceniaj na zrzutach, dźwięk analizą sygnału. Mów otwarcie, czego nie da się tak ocenić
  (np. czy muzyka jest przyjemna).
- Dodawaj tryby bez okna do testów i pomiarów: `--selftest`, `--bench`, `--shots`.
- Testy uruchamiane na maszynie użytkownika nie mogą nadpisać jego ustawień ani logów: kopia przed, powrót po.
- Pomiary GPU rób pojedynczo; niezależne testy CPU mogą iść równolegle.
- Nie używaj `sudo`. Brakujące narzędzia rozpakuj lokalnie (`apt-get download` + `dpkg-deb -x`).
- Nie commituj bez prośby. Pobrane zasoby trzymaj poza repozytorium, ze skryptem, który je odtwarza.
- Zasoby tylko z jasną licencją (CC0, domena publiczna, wolne licencje); źródła wpisz do README.
- Nie wysyłaj danych użytkownika do zewnętrznych usług; w pobieraniu używaj ogólnego User-Agenta.

### Maszyna (stan na grudzień 2026, sprawdź przed użyciem)
- Ubuntu 24.04, X11, RTX 5060 Ti 16 GB, 28 wątków, g++ 13, PipeWire (zgodny z PulseAudio).
- Brak w PATH: `cmake`, `ffmpeg`, `cargo`, `glslangValidator`.
- IPv6 nie działa: wymuszaj IPv4 (`curl -4`; w Pythonie sortuj `getaddrinfo`), inaczej pobieranie wisi.
- `python3 -I` nie widzi pakietów użytkownika (numpy, Pillow); do własnych skryptów `python3 -P`.

---

## 2. Wnioski dla projektów 3D

- **C++20 i Vulkan 1.3** sprawdziły się przy własnym rendererze. Jeśli celem jest pełna gra, a nie silnik,
  najpierw rozważ Godota lub Unreala.
- **Budżet klatki:** celuj w ok. 88% czasu (14,7 ms przy 60 Hz). Reszta to zapas na system i skoki.
- **Skala dynamiczna:** bufory w maksymalnym rozmiarze, zmienia się tylko używany fragment. Próbkowanie
  po uv musi uwzględniać tę różnicę, a reprojekcja rozdzielczość poprzedniej klatki.
- **CPU równolegle z GPU:** przygotuj następną klatkę, zanim zaczekasz na poprzednią. Dane czytane przez
  GPU ruszaj dopiero po oczekiwaniu albo trzymaj w dwóch kopiach.
- **Szeroki ekran:** stałe pionowe pole widzenia (Hor+); dystorsję i winietę licz najwyżej dla 16:9.
- **Dwa tryby renderowania** powinny pisać do tych samych buforów, wtedy odszumianie, TAA i efekty kamery
  są wspólne.
- **„Jak z kamery”:** głębia ostrości, automatyczna ekspozycja, ziarno, poświata, filmowa krzywa tonalna,
  kurz i mgła, drobna niedoskonałość materiałów. Światło robi więcej niż liczba trójkątów.
- Obrazy 16F zamiast 32F w postprocessingu skróciły tu klatkę z 15,4 do 11,4 ms.
- Nagłówki X11 definiują m.in. `Font`, `Window`, `None`, `Status`: nie używaj tych nazw.

---

## 3. Ten projekt: „Wszechświat” (tytuł roboczy)

Ziemia w skali 1:1, po której się lata: od ulicy po orbitę bez cięcia. Wizja, ramy, etapy i estymacje: `README.md`.

**Stan (25 grudnia 2026).** Ziemia: teren z prawdziwych wysokości, chmury, pogoda, pokrycie i drzewa na całym świecie, Warszawa i Nowy Jork z OpenStreetMap, Starówka według zdjęć, z ludźmi i ruchem, reszta miast wymyślona.
Inne światy, wszystkie z lotem bez cięcia: Księżyc (Apollo), Mars (łaziki, burze), Jowisz do środka i cztery księżyce, Słońce do jądra, Saturn z pierścieniami, Japetem, Enceladusem i Tytanem, Uran i Neptun do jądra, Tryton, Merkury, Wenus, Ceres, Pluton i Charon, dwa Monolity.
Moduły opcjonalne (klawisz `J`): winda kosmiczna, pierścień wokół Ziemi, zderzenie z Księżycem.
Lot na siłach, autopilot, mgła, obiektywy, ray tracing światła otoczenia. Nie ma jeszcze: kafelków wysokości i prawdziwego oceanu (etap 1), kopania (etap 5). Po każdym kroku aktualizuj ten akapit i README.

```bash
make && ./build/wszechswiat --selftest                      # bez GPU: lot, odległości, inna planeta
./build/wszechswiat --size 3840x1080 --bench                # czasy GPU i drżenie obrazu
./build/wszechswiat --size 3840x1080 --shots /tmp/klatki    # klatki kontrolne
./build/wszechswiat --shots /tmp/klatki --pose 27.72,86.925,7600,0,0,45   # szer, dł, m n.p.m., kierunek, pochylenie, minuty
./build/wszechswiat --demo 20                               # przelot w prawdziwym oknie z wynikiem FPS
```

#### Sprawdzanie
- Skille: `/sprzatanie`, `/artysta`, `/anti-slop` (`.claude/skills`). Ujęcia: `tools/ujecia.sh KATALOG [grupa]`, porównanie: `python3 -P tools/porownaj.py PRZED PO`.
- Błąd zgłoszony z lotu zaczynaj od `--replay ostatni --bench` (zaznaczone miejsca jako gotowe `--pose`) i `--replay ostatni --shots`. Najpierw skopiuj nagranie: „ostatni” zmienia się, gdy użytkownik znowu gra. Nie zgaduj przyczyny przed odtworzeniem.
- Migotanie: `--replay PLIK --tail 1.2 --still --shots K` (nic się nie rusza, więc każda zmiana to błąd; ma być poniżej 1% „wyraźnie”), w ruchu `--pure` (liczy też rozmycie). Ruch chmur i wiatr: `--tail 4 --span 4 --still`; zwykłe `--replay --shots` nie rusza zegara wiatru. Obiektyw `--look 3` wyłącza ziarno.
- W `--bench` „marsz” rośnie od drobiazgów tuż przed obiektywem (listki, trawa); prawdziwe mruganie pokazuje „wolny krok”. Pulsowanie w locie porównuj z `--mist 0`. `--bench --shots K` zapisuje mapę migoczących miejsc.
- `--pose`: szer, dł, m od umownego zera (na światach z `datum` odejmij go), kierunek, pochylenie, minuty od 21 czerwca 2026 11:30, przechył. Gra liczy od dziś; 23 grudnia to +266400 minut. Opcje `--moon`, `--mars` itd. przenoszą ujęcia. Na wolno obracających się światach łatwo trafić w noc: minuty licz z długości podsłonecznej.
- Dźwięk: `--sound PLIK.wav --pose ...`, Jowisz z burzą: `--jupiter --sound`, błyski: `--flash`. Lot: `--launch --shots K --every 30`, `--pilot 3 --shots K`.
- Spadek najgorszego 1% klatek: zanim uznasz go za swój błąd, uruchom poprzednią wersję w tych samych warunkach.
- Podobieństwo do zdjęć, barwy miast z daleka i granice miast mierz (rozkład jasności, nasycenie, R/B, pasma odległości, dzień i noc), nie oceniaj na oko. Barwę lasu porównuj z `--no-trees` i bez.
- „Wiszący dach” albo mur donikąd: sprawdź w `miasto-*.bin`, czy kamera nie stoi w środku budynku. Kolizji nie ma, a od środka widać ściany od spodu.

#### Zgodność C++ i shaderów
- Wszystkie nagłówki trafiają do jednej jednostki kompilacji (`main.cpp`), dlatego funkcje mogą być `static`. Kolejność: `options.hpp`, `ambient.hpp` (wspólne dla wszystkich trybów), a na tym `selftest.hpp`, `offscreen.hpp` i `game.hpp`.
- Ten sam układ (scalar): `Uniforms` w `render.hpp` i `UB` w `common.glsl`; `Patch` w `terrain.hpp` i `ground.glsl`; `Prop` w `city.hpp` i `props.glsl`.
- Te same liczby w dwóch miejscach: `SPLIT` (`terrain.hpp`, `terrain.vert`, musi być większy niż 1,5); wymiary tablic powietrza (`AirTables`, `lut(...)`); `AIR` w `air.glsl` i `AIR_W/H/D`; `CAP`/`START` w `trees.glsl` i `plantTrees`; `NEAR`, `FAR` i 20 odmian (`growth.hpp`, `trees.glsl`); pojemności `verge.glsl`; `HOUSES`/`HOUSE_SHADOWS`; `PROPS` i 162 wierzchołki; `SPOT`, `SPOT_SIZE` (`gas.glsl`, `jupiter.hpp`); `SPOTS` i `SUN_SPOTS`; temperatura Jowisza (`JOVE`, `joveKelvin`).
- `height.glsl` i `climate.glsl` kompilują się też jako C++: bez swizzli i `out`. Dzięki temu kolizje zgadzają się z obrazem.
- Shader liczy w osiach kamery (wschód, północ, góra). Położenie przeliczaj w `double` w `view.hpp`; nigdy nie wysyłaj na kartę współrzędnych od środka planety.
- Napisy, `Uniforms` i inne bufory czytane przez kartę zmieniaj dopiero po `Renderer::wait()`. Nowe obliczenia procesora dawaj przed nim, bo inaczej dodają się do czasu klatki (kosztowało to Rynek 8 kl/s).
- Nie czytaj z buforów mapowanych na kartę (kilka ms), trzymaj kopię. Bufory z atomikami i pozy ludzi trzymaj w pamięci karty i kopiuj (dały 10 ms).
- `//` wstawione skryptem w środek długiej linii shadera wycina jej resztę bez błędu. Nowy shader dopisz do `SPV` w `Makefile`.
- `%` z liczby ujemnej jest w GLSL nieokreślone (dawało szwy). Szum licz na liczbach całkowitych: `fract(sin(dot()))` dla dużych współrzędnych rozpada się na kwadraty.
- `discard` w `building.frag` wolno pisać tylko w gałęzi `WHO < 2u`: sam zapis wyłącza wczesny test głębi (3 ms).

#### Obraz
- Budżet to 80% klatki (`perf.hpp`), rozdzielczość reguluje `AutoRes`. Shadery liczą w `U.res`, bufory mają `U.outRes` (od `taa.comp` w górę cały obraz): przy próbkowaniu po uv dziel przez rozmiar tekstury. Skala zmienia się rzadko i nie mniej niż o 3%, ekspozycja ma ograniczoną szybkość: użytkownik odbiera jedno i drugie jako migotanie, tak samo ziarno i kwadraty kompresji.
- Wszystko, co należy do gruntu (cień, materiał), nie może zależeć od kąta patrzenia ani położenia kamery inaczej niż przez płynnie zanikający szczegół. Cienkie linie wygaszaj według ich własnej szerokości w pikselach.
- `terrain.frag` i inne shadery gruntu oddają osobno: `outDirect` (Słońce; alfa to siła lustra dla `reflection`, 0 = suche, każdy shader musi ją zapisać), `outAmb` (otoczenie, mnożą je promienie), `outColor` (odbicia i świecenie, inaczej promienie by je przygasiły). `shade.comp`: r cień gór (−1 nieznane), g zasłonięcie, b prześwit chmur; składa `scene.comp`. Ma działać też z `--no-rt`.
- Piksel na krawędzi ma uśrednioną odległość, której nie ma nic na scenie: `mixed` w `shade.comp` pomija go.
- Cień gór (`sunVisible`): krok krótszy niż najmniejsza sprawdzana góra (`t / 4`), inaczej brzeg ma zęby. Próbki zasłonięcia są stałe, bo losowe iskrzyły.
- TAA: siatka drga przez `jit`, `ray()` odejmuje `U.jitter`, `straight()` nie. Kto rzutuje na bufory klatki, dodaje `U.jitter`, a na historię, która drgała, `U.prevJitter` i `U.prevTan` (kadr zmienia szerokość przy ciągu). Po skoku kamery, czasu albo zmianie obiektywu ustaw `fresh`/`U.reset`. `LastView` pyta o wysokość nad `HERE`; z `EARTH` obraz kasował się co klatkę na mniejszych światach (objaw: ząbkowane krawędzie).
- Obiektywy: `LOOKS` w `view.hpp` i `U.look`. `bent()` w `final.comp` i `lensPoint` w `view.hpp` to ta sama krzywa, inaczej napisy odjeżdżają. Alfa `T_HDR` to ilość rozproszenia, w makiecie nieostrość. Kołysanie kamery nasobnej dotyczy tylko kopii lotu (`eye`), nagranie używa czystego `f`.
- Mgła: suma z `airsum.comp` to poprawka do czystego powietrza ze `scene.comp`: `obraz * a + rgb`, rgb = L1 − L0·a. Wzór w `atmosphere` i `airsum.comp` zmieniaj razem. Ujemnej poprawki nie obcinaj osobno w każdej barwie (`haze`).
- Gwiazdy są celowo podbite i gasną według jasności nieba; Droga Mleczna z Ziemi ma być ledwie widoczna (`stars` przygasza poświatę poniżej 90 km).
- Odbicia: promień, który ucieknie za kadr albo zginie za postacią, nie może pokazywać nieba (niebieskie obwódki).
- Jasny szum siatkowy z wartością bezwzględną widać w niskim świetle jako schodki; na zboczach używaj `gully`.
- Granic zależnych od szerokości geograficznej ani progów jasności nie rysuj wprost: z orbity wychodzą okręgi i czapy. Wyginaj je szumem, a cechy (np. żyły) wybieraj względem otoczenia.
- Mapy wypukłości mają zielony kanał w górę; odwrotny znak daje „jedną brew”.

#### Lot
- Gra używa `Ride` (`ride.hpp`), `Flight::step` to szybki podgląd (klawisz `G`), testy i odtwarzanie. Nie skracaj drogi do kosmosu; czasów pilnuje `--selftest`. Blisko planety ciąg nie może rosnąć z prędkością, bo gracz przekracza prędkość ucieczki i już nie spada.
- Opór liczony jest niejawnie (`1 / (1 + k v dt)`): zwykłe odejmowanie wybucha przy wejściu w atmosferę.
- Współrzędne są przyklejone do obracającego się ciała `HERE`. `Drift` (`voyage.hpp`) przenosi statek tak, żeby z dala od gruntu stał względem gwiazd, przy innym ciele płynął z nim, a w pierścieniach krążył z lodem. Prędkość w `Ride` liczy się względem tego ośrodka: nie dodawaj obrotu układu.
- W kosmosie i przy środku planety (`Flight::free` > 0) kamerą obraca `turn`/`pose`, a przechył zostaje w `roll`; nie blokuj tam pochylenia. Kierunek po zmianie miejsca przywraca `hold`.
- Mysz: tylko surowe zdarzenia XInput2 (`mouse.hpp`). Płynność oceniaj po ruchu kamery na klatkę, nie po samych FPS.
- `Ride::haste` to przyspieszony czas statku w głębi; prędkość na ekranie dziel przez niego.
- Punkt z listy ma leżeć nad tym, co obiecuje nazwa: 17 tys. km obok to dla gracza „nie da się dotrzeć”. Pod Jowiszem poranek nisko na wschodzie to zawsze zaćmienie, takie miejsce potrzebuje popołudnia (`dusk` w `game.hpp`).

#### Dźwięk
- `Sound::render` działa w wątku audio: bez alokacji, blokad i plików.
- Głosów, ptaków, klaksonów i syren nie syntezuj z tonów: użytkownik odebrał to jako „psychodeliczną muzykę”. Tło to nagrania z `fetch_sounds.py`, tło kosmosu (pętle 4–7) to nagrania NASA i ma być ciche. Ryk i trzaski tylko z filtrowanego szumu. Ptaki śpiewają tylko za dnia, w cieple i bez wichury.

#### Ziemia: teren, pogoda, rośliny
- Zasięg wysokości kawałka w `PatchPicker` musi obejmować szum, nie tylko mapę: inaczej znika grunt pod kamerą. Szum liczony jest w węzłach na sześcianie, więc ściany nie mają szwów.
- `cover.bin`: osiem udziałów po 4 bity na węzeł. Makro `PATCH` zamienia udział na płaty; szum musi mieć rozkład równomierny, inaczej rzadkie klasy znikają. Mapę poprawiają przy starcie `suburbs` i `surroundings` (rzeki i arterie z `fetch_around.py`), dlatego `coverData` ustaw przed `loadCities`.
- Pogoda: wzory w `climate.glsl`, `weather.comp` pisze z nich `T_CLIMATE`. Śnieg i liście bierz z trzeciego kanału minus `LAPSE * h`. `scene.comp` odsyła wartości spod kamery (`Eye::local`), `Conditions` w `view.hpp` robi z nich `U.sky1`, `U.sky2`, `U.fall`; opad rysuje `final.comp`, po TAA. Burza górska: `mountainStorm`, `U.chill`; zwykła zamieć (`blow`) to śnieg porwany z gruntu.
- Wizjer (`Conditions::visor`): woda, piach, szron, rysy, pęknięcia. Szron to zamarznięta szyba (ziarna z igiełkami), nie paprocie: te użytkownik odrzucił. Wymaga wymiany ciepła, więc powietrza. Środek kadru ma zostać czytelny.
- Chmury: szum powtarza się co potęgę dwójki metrów, a `U.drift` jest modulo 2^20 m; inna skala przesuwałaby wzór razem z kamerą. Wiatr musi być poziomy w miejscu kamery (`Sky::advance`).
- Drzewa sadzi co klatkę `trees.comp`. Do 380 m to siatki z `growth.hpp`, dalej bryły. Las gruntu i drzewa biorą maskę z tego samego `landAt`; średnią barwę trzyma `canopyColor`. Pień grubieje przez rozciągnięcie skali. Gałęzie świerka są prawie poziome, więc wygaszanie kart z kantu musi być dla nich słabsze. Krzaki to rodzaj 5.
- Bliskie rzeczy rysuj przed gruntem: jego kolor jest najdroższy. Najcięższe są doliny w Himalajach (ok. 34 ms w pełnej rozdzielczości).

#### Miasta
- Pliki: `fetch_city.py` pisze `miasto-*.bin`, `fetch_heights.py` `wysokosc-*.bin`; czyta je `city.hpp`. Samą mapę gruntu odświeża `fetch_city.py --grunt`, bez zmiany numerów budynków.
- Dokładny grunt: `City::level` i `cityGround` to ten sam rachunek, `City::step` i `cityStep` też; brzeg zieleni i jezdni wszyscy biorą z `cityPlan`. Kto bierze wysokość z `terrain()`, musi w mieście nałożyć `cityGround`. Woda jest płaska, bez szumu.
- `City::support` opuszcza bryły bez oparcia, `sink` wydłuża fundamenty, `gates` to wloty tunelu.
- Granice bez ostrych linii: `City::fray` strzępi brzeg mapy (zera w kanałach = `cityMap` zwraca false), `Land.skirt` i `Land.wild` sterują gęstością domów i drzew.
- Wymyślone miasta: domy, ulice i drzewa biorą działkę z tego samego `lotAt`.
- Elewacje (`facade.glsl`): wnęki i pokoje to przesunięcie promienia, nie geometria. Metry wzdłuż ściany to `uv.x * 3.2`; dzielenie przez skalę z pochodnych daje prążki. Styl okien zależy od budynku, części elewacji i lokalu. Napisy pisze `tools/szyldy.py`, żadnych liter z losowych kresek; `flipText`, gdy `uv` rośnie w lewo.
- Krzywizny murów trzymaj w centymetrach: przy 10–15 cm użytkownik widział „Hello Neighbor” i Tima Burtona. Krawędzie wygina `wall.tese`; wierzchołek, który kończy pracę wcześniej, musi wyzerować wyjścia, a normalną licz z `vFlat`. Promienie widzą proste mury.
- Starówka: `oldtown.hpp` przebudowuje `miasto-warszawa` przy starcie, numery budynków są z konkretnego pliku. Opis elewacji to 64 bity w `seed` i `low`, te same pola czyta `oldtown.glsl`. Miejsca okien są w `oldFacade` i `Maker::house`. Barwy w `HOUSES` są „jak na zdjęciu”, `unpack15` je przygasza. Materiały brył: `stuff` w `fabric.glsl` w metrach (`vIn`), nie z `vUv`. Gładkie rzeźby dodawaj jak Syrenkę, przez `car.vert/frag`.
- Kałuże liczy `terrain.frag` z szumu wysokości, ściany brudzi `grime.glsl`. Rynek kosztuje ok. 13,7 ms. Na bruku i w głębi miasta `terrain.frag` pomija góry, pokrycie i trawę: nowe warstwy przyrody licz za tym warunkiem (3 ms).
- Skany: `scan()` zwraca barwę względem średniej, odcień należy do generatora; kolejność `NAMES` w `fetch_materials.py` i `S_*`.
- Ludzie: modele i ruchy z Microsoft Rocketbox (MIT). Twarze liczone wzorem użytkownik odrzucił, nie wracaj do nich. `fetch_people.py` pisze `ludzie.bin`, czyta go `body.hpp`; kości: 22 ciała, potem 30 palców. Faza kroku wynika z przebytych metrów (`Agent::phase`). Po zmianie postaci obejrzyj `--lineup 1`, `11`, `21`, `31`. OpenCV nie czyta TGA i nie zgłasza błędu.
- Ruch: `Traffic` nie ma grafu dróg, kierowca czyta mapę odległości; `Crowd::wander` to przechodnie. Miarki od rodzaju 4 leżą w kratkach 96 m; nowy rodzaj: `props.glsl`, `prop.vert`, `building.frag` (`vKind` + 100).

#### Inne światy
- `HERE` to ciało, w którego układzie jest kamera, w shaderach `U.world`. W grze pisz `HERE`, nie `EARTH`. Zmienia je `settle`: wygrywa najmniejszy zasięg (`reachOf`), w którym jest statek.
- Nowy świat: `WORLDS` i `WORLD_COUNT`, `WORLD_FILES` w `moon.hpp` (pliki, opcja wiersza poleceń, barwa zastępcza), orbita i osie w `Sky::place`/`axes`, `SLOT` i `plotCell` w `ground.glsl`, lista map w `render.hpp`, `faceLong` i gałąź w `bareGround`, shader gruntu, `body` w `scene.comp`. Rosną też `OTHERS` i `BODIES` w `common.glsl` (z nimi `Renderer::BODIES`), `reachOf`, a obrót i orbita to wiersze w `SPINS`, `TIDES` w `sky.hpp`.
- Wysokości czyta z dysku system (`MapFile`, mmap), barwy rozpakowują wątki (`paintWorlds`). Na karcie są trzy mapy gruntu: Ziemia, bieżący świat i następny; dosyła je po 8 MB na klatkę `Renderer::bringMaps`, a miejsce niesie `U.mapSlot`.
- Każdą nową mapę sprawdź liczbą: środek (0 czy 180) i skalę wysokości najłatwiej poznać po znanym szczycie albo kraterze (Merkury był w półmetrach i obrócony o 180 stopni, a wyglądał wiarygodnie). Test zostaje w `--selftest`.
- Pytaj o rodzaj, nie o numer: `gas()`, `star()`, `moonlet()`, `hostOf`, `open()`, w shaderach `giant()`. Liczby gazu bierz przez `gasAt`, `gasFall`, `gasShield`, `gasHaste`, `gasSensors`.
- `Planet::datum`: kula odniesienia leży pod umownym zerem, bo reszta kodu obcina ujemne wysokości. Na gazowych olbrzymach wysokość bywa ujemna, a poziom zero zależy od szerokości: pisz `level(p)`, nie `radius`, a w tabelach `column(p)`.
- Szum do map globu licz na kuli (`cloud` w `fetch_galilean.py`), bieguny rozmywa `poles`; na prostokątnej mapie robi się gwiazda. Mapy USGS miewają pośrodku 180. południk. Przy stromych mapach `save(..., exact=True)`, bo OpenCV zaokrągla położenie i robi prążki. Dokładne kwadraty (`plots`) idą w pliku od zgrubnych do dokładnych.
- Podłoga z bliska: gładkie pasy barwy na gładkim gruncie użytkownik odrzucił. Brzegi plam strzęp szumem (`rag`), dawaj rzeźbę i szczeliny, sprawdzaj też widok prosto w dół przy wysokim Słońcu. Ocieniony stok bez powietrza musi dostać światło odbite, inaczej wgłębienia wyglądają jak plamy dalmatyńczyka.
- Skala: jezioro z 6 km wyglądało jak kałuża; pomogły wyspy, droga światła, mgiełka i punkt widokowy 400 m nad taflą. Lód oceniaj przy niskim Słońcu.
- Księżyc: rzeczy na lądowiskach to `RELICS` w `apollo.hpp`, materiały w `car.frag` od rodzaju 16.
- Mars: `MarsWeather` w `dust.hpp` i `dust.glsl` to ten sam kształt burz; ile pyłu jest nad kamerą, mówi `Renderer::dustNow`. Zmieniając `depth` albo `share`, zmień też `dustStorms`. Barwę gruntu daje rampa z jasności mapy, bo mozaika Vikingów ma podbite kolory.
- Io, Europa, Ganimedes, Kallisto: `sulfurGround`, `iceGround`, `furrows`, `spires` w `height.glsl`, barwa w `galilean.frag`. Wysokości są odtworzone, nie zmierzone. Opary nad kalderami (`thinair.glsl`) są celowo gęstsze niż w naturze.
- Japet (10): grunt od poziomu 9 do 23, bo świat jest mały. Monolit (`MONOLITHS`): bryła przez `U.box` z ujemną barwą, rysuje go `monolith`, cień dokłada `shade.comp`. Nie dodawaj go do list ani podpisów.
- Wenus (16) i Tytan (17), `veiled()`: tablice powietrza są wyłączone, wszystko liczy `veil.glsl` i `veilRay` w `cloud.comp`. Grunt nie dostaje `outDirect`. Barwę daje prawdziwa grubość gazu (`veilAbove`), a zasięg widzenia osobno `veilPath`. Jeziora Tytana leżą na −520 m i muszą być płaskie co do pół metra.
- Pluton (11) i Charon (12): wysokości prawdziwe tam, gdzie sonda przeleciała blisko. Lód azotowy rozpoznają osobno `nitrogen` w `height.glsl` i alfa mapy (ten sam próg, ok. −700 m). Mgła `plutohaze.glsl` działa też z daleka. Słońce świeci tam z północy, więc widoki patrzą na południe.

#### Scenariusze (`scenariusze/`, `src/scenario.hpp`, `shaders/stage.glsl`)
- Moduły opcjonalne, na życzenie użytkownika poza grą: nic z nich nie może trafić do zwykłych shaderów ani list miejsc. Wyjątek: `Scenario::stop` dopisuje cel autopilota pod `Tab`, tylko przy włączonym module (życzenie użytkownika). Gra ma się budować bez katalogu, a bez włączonego modułu obraz ma być co do piksela taki sam (`tools/ujecia.sh`, `porownaj.py`).
- Moduł rysuje osobny przebieg na `T_HDR` po `scene.comp`; dane to stałe wpychane (256 B). Barwa musi przejść przez `finish`, a jasność wraca do histogramu w `put`, inaczej oko nie zauważy błysku.
- Chmury przy krawędzi dachu są przetarte przez `cloudmix.comp`: `cloudAt` bierze je kawałek dalej, bo inaczej dachy mają świecące obwódki.
- Winda ma być wielka, majestatyczna i zajmować istotną część nieba (słowa użytkownika). Kształt trzonu liczą tak samo `body`/`reach` w `modul.hpp` i `body`/`flare` w `obraz.comp`. W `map` ograniczenie kroku dawaj do `lim`, nie do odległości: inaczej granice kratek udają ściany.
- Winda i pierścień mają być widoczne i z Ziemi, i z Księżyca (słowa użytkownika). W układzie innego ciała położenie daje `Scenario::Home`, światło `sunHome`, a zasłanianie przez Ziemię `homeHit`; `U.R`, `U.h` i `U.sun.z` dotyczą wtedy Księżyca. Seria odległych `--pose` w jednym uruchomieniu zostawia w kadrze resztki poprzedniego: takie ujęcia rób osobno.
- Winda stoi pod Stanisławowem, 36 km na wschód od Starówki, żeby ze Starego Miasta było widać jej podnóże (życzenie użytkownika, mimo że fizyka chce równika). Start jest nad dachami Starówki, 5 lipca 2026, bo wtedy jest pogodnie. Wysokości windy liczą się od `base()` (`GROUND` nad morzem), nie od `EARTH.radius`. Mgiełkę skraca parametr `air` w `through`. W scenariuszach start z ziemi sam włącza zawis (`game.hpp`), poza nimi puszczona Spacja ma dalej spadać.
- `Sky::moonPath` podmienia tor Księżyca. Spadający Księżyc ma zasięg obejmujący Warszawę, dlatego `anchored` wyłącza wtedy `settle`.
- Pogoda zależy od `Sky::blown`: `Scenarios::go` zeruje wiatr, więc terminy wybieraj na `--scenario` z `--pose`, a nie na zwykłych ujęciach.
- Spis `build/scenariusze.hpp` pisze Makefile przy czytaniu; plik tymczasowy ma numer procesu, bo `make -q` bywa uruchamiane równolegle.

#### Olbrzymy i Słońce
- Jowisza rysuje `gas.glsl` w `scene.comp`, bez siatki i tablic powietrza (`U.air == 0`). Odległości licz z `U.gas.x` od kamery, bo `float` ma tam ziarno 8 m. Z daleka elipsoida, z bliska kula (`U.gas.y`).
- `U.h` bywa ujemne: każde `exp(-U.h / x)` musi mieć `max(U.h, 0.)`.
- Chmury (`jovecloud.glsl`) zastępują płaski pokład płynnie między 420 a 110 km (`joveNear`); barwę obu daje `joveTint`, inaczej z orbity widać wyspę. Ruch liczy zegar `days + ahead`; `Sky::jump` przesuwa datę o całe obroty planety. Drobne wiry licz w tych samych przesuniętych współrzędnych co mapę.
- Wielka Czerwona Plama: `spotWall`. Obwód ma całkowitą liczbę kafli szumu, a prędkości to całe wielokrotności 36,409 m/s, bo `U.wind` wraca do zera co godzinę. `U.swirl` mówi `cloudmix.comp`, o ile przesunąć historię.
- Żar (`joveglow.glsl`): sam gaz to jednolita mgła, rysunek dają chłodne nieprzezroczyste smugi; wielkość wzoru idzie z zasięgu widzenia, potęgami dwójki.
- Wnętrze (`jovecore.glsl`, jednostka 1000 km, `U.core` od środka, `U.sense` = ile czujników zamiast oka): kadr robią linie pola, bo wszystko symetryczne wygląda jak mgła. Błony i rurki muszą blednąć z długością kroku.
- Saturn (9): wzory Jowisza w połowie skali. W `gas.glsl`, `jovecloud.glsl`, `joveglow.glsl` pisz `GH`, `GR`, a nie `U.h`, `U.R`; każda długość z `U.` razy `GK`, każda wychodząca dzielona przez `GK`. `ringed` wybiera mapę i wiatry Saturna, także gdy rysuje go `body`.
- Pierścienie (`rings.glsl`, przed `gas.glsl`): przed planetą albo za nią zależnie od odległości, także tuż obok brzegu tarczy. Do 600 m zamiast powierzchni są bryły, położenie wśród nich niesie `U.walk`. W punktach olbrzymów `height` to przechył kadru.
- Uran (18) i Neptun (19): `ice` w `gas.glsl` (1, 2; wtedy także `ringed`, żeby wyłączyć Plamę i cyklony), liczby w `ice.hpp`, wnętrze w `icecore.glsl` zamiast `joveSense`. W C++ pytaj `giant()` i `icy()`. Pierścienie wszystkich planet rysuje `rings.glsl`: przed użyciem wybierz planetę przez `ringOf(id)`, a po pętli przywróć `ringOf(U.world)`. Lodowe olbrzymy nie świecą na głębokości 100-450 km (za zimno), dlatego czujniki włączają się wcześniej.
- Tryton (20): bieguny Neptuna i Trytona mają własną gałąź w `Sky::axes`. Gejzery (`geysers` w `plume.glsl`) są liczone wprost, bo słup jest cieńszy niż krok marszu.
- Słońce (8): `solar.hpp`, `sun.glsl` (`sol` w `scene.comp`, `solFire` i `solDeep` w `cloud.comp`). Poniżej 9 tys. km statkiem steruje samo pole. Z daleka przechodzi w zwykłą tarczę: `solFar` i `dimmest` mają te same progi. `U.sun` nie ma tam sensu, planety oświetla `sunward`.
- Użytkownik pyta o zgodność z nauką: przy nowych zjawiskach sprawdź źródła przed modelowaniem i zapisz w README, co jest z danych, a co podkręcone.

### Kiedy używać skilli
- Po zmianie tego, co widać: `/anti-slop tylko lista` dla zmienionych miejsc, przed oddaniem do oceny. Znaleziska wagi 3 popraw od razu.
- Na koniec etapu: `/artysta tylko ocena`, trzy najsłabsze rzeczy w podsumowaniu.
- Po akceptacji etapu przez użytkownika: zaproponuj `/sprzatanie`, ale nie zaczynaj bez zgody.
- Przy pytaniach, opisach i drobnych poprawkach: żadnego.
- `--selftest` po zmianie kodu uruchamia sam hook (`tools/hook_testy.sh`, wpisany w `.claude/settings.json`).

### Git i GitHub (powiedziane wprost przez użytkownika, zastępuje „nie commituj bez prośby” z części 1)
- Wolno samodzielnie robić commity i push, ale **w imieniu użytkownika, nie jako Claude**: autor z konfiguracji repozytorium, bez `Co-Authored-By`, „Generated with” i podobnych dopisków.
- Bądź przejrzysty: projekt jest w całości „vibe codowany”. README i strona mówią to wprost.
- Repozytorium jest publiczne: `Ch3shireDev/universe-game`. Adres autora to noreply GitHuba (`git config --local`), prawdziwego e-maila nie publikuj. Przed push sprawdź, czy nie ma w nim danych prywatnych.
- `assets/`, `logs/` i `ustawienia.cfg` są poza gitem (GitHub nie przyjmuje plików ponad 100 MB). `miasto-warszawa.bin` nie da się odtworzyć co do numeru budynku, a od nich zależy Starówka: nie kasuj go.
- Strona GitHub Pages to `docs/`. Opisuj na niej tylko to, co działa.

### Powiedziane wprost przez użytkownika
- Skala 1:1, nie pomniejszona i nie udawana.
- Podstawą są istniejące mapy świata, a proceduralny generator zamienia je w 3D. Nie generować Ziemi od zera.
- Powierzchnią Ziemi nie mogą być po prostu tekstury.
- Rozpoznawalne miejsca (warszawska Starówka, Nowy Jork, ujście Amazonki) i lot między nimi.
- Tło kosmosu z prawdziwych zdjęć lub map nieba; powietrze o gęstości i przejrzystości właściwej dla wysokości.
- Miasto ma żyć: śmieci, dźwięki, ruch, żadnych pustych przestrzeni ani powtarzalnych okien. Okna różnią się między budynkami i piętrami, szyby brudem.
- Las to nie płaski teren z wystającymi drzewami, a miasto nie może kończyć się kwadratem. Granice miasta, przedmieść i lasu mają się zacierać, a nie urywać „jak ucięte brzytwą”.
- Budynki bez idealnie prostych krawędzi: ubytki, wystające rzeczy, a krzywizny ledwo widoczne (pierwsza wersja była przesadzona).
- Żadnych lewitujących ścian; układ ulic i tuneli ma się zgadzać z rzeczywistością, najlepiej z danych geodezyjnych.
- Rzeczy mają wyglądać na ogromne, jak spadający Księżyc, a nie jak plastikowe modele. Triki i kolejność: `SKALA.md`.
- Obraz ma wyglądać jak prawdziwe nagranie (wzór: gra Bodycam) albo jak prawdziwe zdjęcie makiety, nawet gdy modele są proste. Sztuczki: `POSTPROCESSING.md`.
- Gałęzie i liście nie mogą migotać.
- Domyślna jest kamera nasobna.
- Skali nie da się przeskoczyć: do kosmosu nie wolno dolecieć w 10 sekund. Powolne rozpędzanie z efektami.
- Bariera dźwięku ma być naprawdę ciężka do przekroczenia, a bez ciągu w górę spada się zgodnie z prawem ciążenia.
- Klawisze 1–5 to prawdziwy przelot autopilotem, nie przeskok.
- Chmury generowane i dynamiczne; z daleka widok jak z kosmosu; fotorealizm.
- Gracz sam kopie tunel przez Ziemię, w dowolnym miejscu i kierunku (nie gotowa dziura), z widocznym przekrojem;
  tu wolno złamać realizm (styl Minecrafta).
- Do odwiedzenia także dzikie miejsca: dno Rowu Mariańskiego, wnętrze wulkanu itp.
- Księżyc we właściwym miejscu, według map NASA, z istniejącymi kraterami, do odwiedzenia, z miejscami misji Apollo.
- Tłem kosmosu, Księżyca i Marsa mają być „sounds of planets” na wolnej licencji.
- Jowisz z księżycami i najbardziej fascynującym zejściem do jądra (zrobione). Analiza, tabela warstw i etapy J1–J6: `JOWISZ.md` (wzór użytkownika: „Falling Into Jupiter” kanału Stargaze).
- Pogoda ma być realistyczna i słyszalna: Everest i bieguny groźne, Polska zwykle chłodna i ponura, letnie krajobrazy są wyjątkiem. Mars ma burze pyłowe.
- Inne planety i gwiazdy mogą pojawić się wkrótce: żaden kod nie może zakładać, że jest tylko Ziemia.
- C++ i Vulkan lub inna niskopoziomowa biblioteka graficzna.
- Z `../3d-game` przenosić, ile się da.
- Praca krok po kroku: po każdym kroku działający program, potem stop i czekanie na ocenę użytkownika.
- Oszczędnie z czasem i tokenami; najpierw atrapy, upiększanie później.
- Estymacje w tokenach i czasie Claude'a, nie w osobomiesiącach.
- Później: Układ Słoneczny w skali, galaktyka, efekty relatywistyczne.

### Przyjęte założenia (propozycje Claude'a, uzasadnienie w README)
- Mapa daje położenie i kształt, generator wygląd. Ten sam kafelek daje zawsze ten sam wynik.
- Źródła: ETOPO 2022 (zgrubne wysokości globu, z lodem), Terrain Tiles (dokładniejsze kafelki, później), OpenStreetMap przez Protomaps (budynki, ulice, woda), ESA WorldCover
  (pokrycie terenu), Overture (luki w budynkach). Nie pobieraj całych plików (120–140 GB): czytaj fragmenty (HTTP Range).
- Protomaps odradza używanie ich adresów jako serwera aplikacji: rób wycinki, a źródło kafelków trzymaj wymienne.
- Terrain Tiles mają błędne piksele (Nowy Jork: −1612 m), kończą się na 85° szerokości i pod lądolodami podają skałę,
  nie lód. Dlatego glob bierzemy z ETOPO.
- Granic zależnych od szerokości geograficznej nie rysuj wprost: wychodzą okręgi. Wyginaj je szumem (`terrain.frag`).
- W grze musi być widoczny podpis OpenStreetMap (ODbL).
- Pozycje w `double`, na GPU tylko względem kamery; zagnieżdżone układy odniesienia; odwrócony bufor głębi.
- Każde ciało niebieskie to opis (promień, dane, warstwy, atmosfera, woda), a miejsce zna swoją planetę. Powierzchnia
  jest opcjonalna (gwiazdy, gazowe olbrzymy).
- Wykopy i wnętrza (tunel, wulkan, jaskinia) to lokalne bryły odejmowane od terenu, jeden wspólny mechanizm.
- Prędkość lotu: nad ziemią z wysokości, pod wodą i w jaskini z odległości do ścian, w tunelu z odległości do
  wylotu (ściany nie mogą hamować). `flight.hpp` zna na razie tylko wysokość
  i nie wpuszcza pod powierzchnię; do zmiany najpóźniej przy kopaniu i oceanie.
- Teren: sześcian rzutowany na kulę, płytki dzielone do ok. 20 poziomów, generowane w tle z limitem czasu.
- Dysk: wolne ok. 100 GB, zajmujemy do 50: zgrubny glob 5, miejsca 10, pamięć podręczna 25, inne planety 10.
  Sprawdź `df` przed każdym większym pobieraniem.
- Etapy po kolei, każdy zakończony działającym programem. Nowe pomysły trafiają na koniec listy w README.

### Przenoszenie z `../3d-game`
Kopiuj pliki, a oryginału nie zmieniaj. Pełna lista jest w README. Na co uważać:
- Przeniesione: `vk.hpp` (z ray tracingiem jako opcją), `font.hpp`, `perf.hpp`. Ray tracing ma wrócić jako opcja, nie warunek startu.
- `taa.comp` i `temporal.comp` liczą reprojekcję tylko z ruchu kamery i pozycji w `float`. Chmury i fale
  potrzebują wektorów ruchu, a poprzednia kamera pozycji względem bieżącej.
- `final.comp` przycina pomiar jasności i ekspozycję do zakresu dobranego dla wnętrza.
- Struktura `UBO` w `main.cpp` musi mieć ten sam układ co `UB` w `common.glsl`; tak samo indeksy `I_*` i flagi `FL_*`.
- `Music::render` działa w wątku audio: bez alokacji, blokad i operacji na plikach.
- Nie przenoś `scene.cpp`, czytania książek ani mapy cieni i sond liczonych raz przy starcie.
