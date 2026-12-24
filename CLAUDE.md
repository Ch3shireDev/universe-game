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

**Stan (24 grudnia 2026):** Pluton i Charon z pomiarów New Horizons; Saturn z pierścieniami i Japet, dwa Monolity; Słońce od korony po jądro; Jowisz, wszystkie etapy J1–J6 z `JOWISZ.md` (tarcza, wiry, chmury, burze, żar, metaliczny wodór i środek planety; Io, Europa, Ganimedes i Kallisto z lądowaniem); Księżyc i Mars z map NASA na prawdziwych orbitach, z przelotem, lądowiskami Apollo i łazikami; Starówka odtworzona według zdjęć, z ludźmi z gotowych modeli, kałużami, błotem i sadzą; trawniki ze źdźbeł za murkiem; ray tracing światła otoczenia, skany powierzchni, auta z modeli i AgX, przeniesione z `3d-game`; miasta mają dokładny grunt i płaską wodę, różne okna, krzywe mury, ruch uliczny, przechodniów, śmieci i dźwięki; las ma runo i nierówne dno. etap 0 działa: teren z prawdziwych wysokości, proceduralny piasek, woda, atmosfera, gwiazdy,
czas, adaptacja oka, atrapy, cienie gór, żleby i warstwy skał. Do tego chmury z etapu 2, automat rozdzielczości i pokrycie
terenu z mapy (etap 3). Drzewa rosną na całym świecie. Budynki: Warszawa i Nowy Jork z OpenStreetMap, reszta świata wymyślona; nocne światła, okna z głębią, dachówki, kominy, latarnie, samochody i zasłonięcie otoczenia. Mgła wolumetryczna, snopy światła i rozmycie dali (klawisz `M`). Uśrednianie klatek i obiektywy (klawisz `K`: zwykła, nasobna – domyślna, makieta). Lot na siłach (ciąg, opór, ciążenie), autopilot, efekty prędkości i dźwięk (`ride.hpp`, `sound.hpp`). Następny jest etap 1 z README, po ocenie użytkownika. Po każdym kroku aktualizuj ten
akapit i README.

```bash
make && ./build/wszechswiat --selftest                      # bez GPU: lot, odległości, inna planeta
./build/wszechswiat --size 3840x1080 --bench                # czasy GPU i drżenie obrazu
./build/wszechswiat --size 3840x1080 --shots /tmp/klatki    # klatki kontrolne
./build/wszechswiat --shots /tmp/klatki --pose 27.72,86.925,7600,0,0,45   # szer, dł, m n.p.m., kierunek, pochylenie, minuty
./build/wszechswiat --demo 20                               # przelot w prawdziwym oknie z wynikiem FPS
```

- Skille projektu: `/sprzatanie`, `/artysta`, `/anti-slop` (`.claude/skills`). Wspólny zestaw ujęć: `tools/ujecia.sh KATALOG [grupa]`, porównanie wersji: `python3 -P tools/porownaj.py PRZED PO`.
- `Uniforms` w `src/render.hpp` musi mieć ten sam układ co `UB` w `shaders/common.glsl` (scalar); tak samo `Patch` w `src/terrain.hpp` i `shaders/ground.glsl`.
- Shader liczy w osiach kamery (wschód, północ, góra). Położenie kamery przeliczaj w `double` w `src/view.hpp`,
  nigdy nie wysyłaj na GPU współrzędnych od środka planety.
- Wymiary tablic powietrza są w dwóch miejscach: stałe w `AirTables` i liczby w `lut(...)` w shaderze.
- Powietrze należy do planety (`Planet::air`, może go nie być). Kierunki i czas licz przez `Sky::sun(planeta)`, `toStars(v, planeta)`, `carry`.
- Światy: `HERE` to ciało, w którego układzie jest kamera; zmienia je `settle` w `voyage.hpp` (zasięgi: `reachOf`). W grze pisz `HERE`, nie `EARTH`. W shaderach to `U.world`.
- Współrzędne są przyklejone do obracającego się ciała `HERE`. `Drift` (`voyage.hpp`) co klatkę przenosi statek tak, żeby z dala od gruntu stał względem gwiazd, a przy innym ciele płynął z nim. Prędkość w `Ride` liczy się względem tego ośrodka, więc nie dodawaj do niej obrotu układu.
- W kosmosie (`Flight::free` > 0) kamerą obraca `turn`/`pose`, a przechył zostaje w `roll`; nie blokuj tam pochylenia, bo lecąc od planety patrzy się dokładnie w zenit. Kierunek po zmianie miejsca przywraca `hold`.
- Pogoda Ziemi: wzory w `climate.glsl` (GLSL i C++, bez swizzli), `weather.comp` pisze z nich `T_CLIMATE` (temperatura przy morzu, opad, temperatura z ostatnich dni, mgła). Śnieg i liście bierz z trzeciego kanału minus `LAPSE * h`. `scene.comp` odsyła wartości spod kamery (`Eye::local`), `Conditions` w `view.hpp` robi z nich `U.sky1`, `U.sky2`, `U.fall`; opad rysuje `final.comp`, po TAA. Ujęcia `--pose` liczą od czerwca (`Sky::START`), gra od dziś; 23 grudnia to +266400 minut.
- Pogoda Marsa: `MarsWeather` w `dust.hpp` i `dust.glsl` to ten sam kształt burz; kłęby są tylko na karcie, dlatego ile pyłu jest nad kamerą, mówi `Renderer::dustNow`. Pył liczy `cloud.comp`. Zmieniając `depth` albo `share`, zmień też `dustStorms`.
- Wizjer: `Conditions::visor` (`view.hpp`) trzyma wodę, piach, szron i rysy z czasem narastania i schodzenia, rysują je `waterGlass`, `sandGlass`, `frostGlass` w `final.comp`. Szron wymaga wymiany ciepła, więc zależy od gęstości powietrza. Środek kadru ma zostać czytelny.
- W pętli gry `r.wait()` stoi tuż przed zapisami dla karty (`crowd`, `upload`, `adapt`). Nowe obliczenia procesora dawaj przed nim, bo inaczej dodają się do czasu klatki (kosztowało to Rynek 8 kl/s).
- Gazowy olbrzym: `Planet::gas()`, bez `terrain`. Poziom zero to 1 bar i zależy od szerokości, więc pisz `level(p)`, nie `radius`; wysokość bywa ujemna. „Da się tam lecieć” to `open()`. Ciśnienie i temperaturę daje `joveAt` (`jupiter.hpp`).
- Jowisza rysuje `gas.glsl` w `scene.comp`, bez siatki i bez tablic powietrza (`U.air == 0`). Odległości licz z `U.gas.x` od kamery, bo `float` ma tam ziarno 8 m. Z daleka elipsoida, z bliska kula (`U.gas.y`), żeby chmury nie były pochylone.
- Io (4) i Europa (5): grunt `sulfurGround` i `iceGround` w `height.glsl`, barwa w `galilean.frag`, pióropusze w `plume.glsl`. Położenie liczy `jovianStars` (długości według Meeusa), osobno od obrotu (`jovianAxes`): Jowisz leży do 2,4 stopnia od osi x. Mapa gruntu w buforze: `SLOT` w `ground.glsl`, bo Jowisz jej nie ma. Dane robi `fetch_galilean.py`; wysokości są odtworzone, nie zmierzone.
- Ganimedes (6) i Kallisto (7): grunt to `bareGround` z `furrows` (bruzdy) i `spires` (iglice), barwa w `galilean.frag`; `Ground::mount` niesie tam głębokość bruzdy albo udział iglicy. Ocieniony stok dostaje światło odbite od gruntu, bez niego wgłębienia wyglądały jak czarne plamy na dalmatyńczyku. Mapy USGS mają pośrodku 180. południk (`level` w `fetch_galilean.py` je przesuwa).
- Szum do map całego globu licz na kuli (`cloud` w `fetch_galilean.py`), nie na prostokątnej mapie: na biegunach robiła się z niego gwiazda. Zdjęcia przy biegunach rozmywa `poles`; `--selftest` sprawdza bieguny czterech księżyców.
- Szyldy: słowa i litery są w `tools/szyldy.py`, który pisze `shaders/signs.glsl`; język wybiera `signTongue` w `facade.glsl` z położenia kamery. Żadnych liter z losowych kresek.
- Zanim zgłosisz „wiszący dach” albo mur donikąd, sprawdź w `miasto-*.bin`, czy kamera nie stoi w środku budynku: kolizji nie ma, a od środka widać ściany i dach od spodu.
- `LastView` musi pytać o wysokość nad `HERE`: z `EARTH` obraz uśredniony kasował się co klatkę na wszystkich mniejszych światach. Nowy świat sprawdź przez `--replay PLIK --tail 1.2 --still --shots KATALOG`; ma być poniżej 1% „wyraźnie”, a ząbkowane krawędzie znaczą, że TAA nie działa.
- Poranek pod Jowiszem nisko na wschodzie to zawsze zaćmienie; takie miejsce potrzebuje popołudnia (`dusk` w `main.cpp`).
- Skala na Io i Europie: `thinair.glsl` (zorza, opary nad kalderami, celowo gęstsze niż w naturze), wyspy Loki `isles` w `height.glsl` (położenie wpisane w kratki ściany 3), odblask Słońca i płyty skorupy w `galilean.frag`, urwiska w `iceGround`. Jezioro z 6 km wyglądało jak kałuża; pomogły wyspy, droga światła, mgiełka i punkt widokowy 400 m nad taflą. Europę oceniaj przy niskim Słońcu.
- Burza górska: `mountainStorm` w `climate.hpp` (zimowy prąd strumieniowy i szczyt powyżej 4,2 km w promieniu 40 km); wychłodzenie idzie do `U.chill`, z niego grunt bierze śnieg, a `cloudShadow` gasi słońce. Zwykła zamieć (`blow`) to tylko śnieg porwany z gruntu, do 250 m.
- Droga Mleczna z Ziemi ma być ledwie widoczna: `stars` w `scene.comp` odróżnia gwiazdy (punkty) od poświaty i przygasza poświatę poniżej 90 km.
- Ptaki (`calm` w `listen`) śpiewają tylko za dnia, w cieple i bez wichury.
- Szron to zamarznięta szyba (ziarna z igiełkami i rozmyty widok), nie paprocie: te użytkownik odrzucił.
- Zasięgi światów się zagnieżdżają: `settle` wybiera najmniejszy, w którym jest statek.
- Podłoga z bliska: gładkie pasy barwy na gładkim gruncie użytkownik odrzucił. Brzegi plam strzęp szumem (`rag`), dawaj rzeźbę i szczeliny, a sprawdzaj też widok prosto w dół przy wysokim Słońcu, bo tam cienie nic nie ukryją.
- Cienkie linie wygaszaj według ich własnej szerokości w pikselach, nie według kratki szumu, bo inaczej migoczą.
- Komentarz `//` wstawiony skryptem w środek długiej linii shadera wycina jej resztę bez błędu kompilacji. Nowy shader dopisz do `SPV` w `Makefile`.
- Bryłowate chmury Jowisza: `jovecloud.glsl` w `cloud.comp` (gęstość `joveDensity`, światło w głębi `joveLight` w `gas.glsl`). Płaski pokład z mapy zastępują płynnie między 420 a 110 km (`joveNear`) i do 1000 km w dal; barwę obu daje `joveTint`, inaczej z orbity widać wyspę.
- Wielka Czerwona Plama z bliska: `spotWall` w `jovecloud.glsl`; położenie ściany daje `SPOT`, `SPOT_SIZE` w `gas.glsl` i `spotRim` w `jupiter.hpp` (te same liczby). `Site` niesie odległość i gradienty, bo liczy się je co czwarty krok. Obwód ma całkowitą liczbę kafli szumu, inaczej widać szew. Wiatr i ryk: `spotWind`, `spotMaw`, `Sound::maw` (sam szum, bez tonów). Prędkości wzoru to całe wielokrotności 36,409 m/s, bo `U.wind` wraca do zera co godzinę; `U.swirl` mówi `cloudmix.comp`, o ile przesunąć historię. Ruch mierz przez `--replay PLIK --tail 4 --span 4 --still --shots K` (zwykłe `--replay --shots` nie rusza zegara wiatru).
- Użytkownik pyta o zgodność z nauką: przy nowych zjawiskach sprawdź źródła przed modelowaniem i zapisz w README, co jest z danych, a co podkręcone.
- Burze Jowisza: `Conditions::jove` (`view.hpp`) losuje błyski do `U.bolt` i odlicza grom; gęstość chmury przy kamerze odsyła karta (`dustNow`). Ujęcia z błyskiem: `--flash`, dźwięk: `--jupiter --sound`.
- Żar Jowisza: `joveglow.glsl` w `cloud.comp` poniżej −120 km (działa też z wyłączonymi chmurami). Temperatura jest w dwóch miejscach: tabela `JOVE` i `joveKelvin` (zgodność pilnuje `--selftest`). Sam gaz to jednolita mgła, rysunek dają nieprzezroczyste chłodne smugi; wielkość wzoru idzie z zasięgu widzenia, potęgami dwójki z przenikaniem, a w piętrach soli jest stała.
- Wnętrze Jowisza od 1500 km: `jovecore.glsl` (obraz z czujników, jednostka 1000 km, `U.core` = położenie od środka w osiach planety, `U.sense` = na ile czujniki zastąpiły oko). W środku wszystko symetryczne wygląda jak jednolita mgła, więc kadr robią linie pola wzdłuż osi. Błony i rurki muszą blednąć z długością kroku, inaczej migoczą.
- W tabelach wnętrza używaj `Planet::column(p)`, nie `altitude`: przez spłaszczenie „głębokość środka” zależałaby od kierunku. Ciążenie daje `Planet::pull(r)`. Przy środku kamera jest wolna (`Drift::carry` ustawia `free`), bo pion przeskakuje tam o 180 stopni.
- Słońce (`SUN`, świat 8, `Planet::star()`): też nie ma gruntu, więc `gas()` jest prawdą, ale liczby biorą się z `solar.hpp`. Wspólny kod woła `gasAt`, `gasFall`, `gasShield`, `gasHaste` (`world.hpp`), nie `joveAt` itd. Poniżej 9 tys. km statkiem steruje samo pole (`Ride::step`), bo ciąg nie znaczy nic przy 274 m/s².
- Obraz Słońca: `sun.glsl`, jednostka 1000 km, `U.core` od środka. `sol` (powierzchnia, korona) w `scene.comp`, `solFire` (łuki) i `solDeep` (wnętrze) w `cloud.comp`. `SPOTS` to `SUN_SPOTS` z `solar.hpp` przeliczone na wektory. Granule to przekrój przez trójwymiarowe komórki przesuwany w głąb: dlatego rodzą się i pękają. `solClock` idzie tam i z powrotem, bo `U.wind` zeruje się co godzinę.
- Słońce z daleka (ponad 4 mln km) przechodzi w białą tarczę ze zwykłego nieba: `solFar` w shaderze i `dimmest` w `render.hpp` muszą mieć te same progi. W świecie 8 `U.sun` nie ma sensu; planety na jego niebie oświetla `sunward` w `body`.
- Saturn (`SATURN`, świat 9): `saturn.hpp` (tabela, pierścienie), obraz to wzory Jowisza w połowie skali. W `gas.glsl`, `jovecloud.glsl`, `joveglow.glsl` pisz `GH`, `GR`, a nie `U.h`, `U.R`; każda długość z `U.` razy `GK`, każda wychodząca (odległość chmury) dzielona przez `GK`. Połowa, bo `U.drift` i kafle szumu to potęgi dwójki. `ringed` wybiera mapę i wiatry Saturna, także gdy rysuje go `body` z innego świata.
- Pierścienie: `rings.glsl` przed `gas.glsl`. Rysowane przed planetą albo za nią zależnie od odległości, także tuż obok brzegu tarczy (inaczej nocny brzeg zostawia kreskę). Do 600 m zamiast powierzchni są bryły (`boulders`), a położenie wśród nich niesie `U.walk`. `Drift::spin` obraca statek razem z pierścieniem, `ringHold` mówi, na ile. W punktach przy pierścieniach `height` to przechył kadru, `--pose` ma na to siódmą liczbę.
- Japet (świat 10): grunt to `bareGround` od poziomu 9 do 23. Księżyc olbrzyma poznasz po `moonlet()`, jego planetę po `hostOf`; nie pisz `id > 3`. Przy bardzo stromych mapach używaj `save(..., exact=True)`, bo OpenCV zaokrągla położenie i robi prążki.
- Monolit: `MONOLITHS` w `world.hpp`, bryła przez `U.box` z ujemną barwą, rysuje go `monolith` w `scene.comp`, cień dokłada `shade.comp`. Nie dodawaj go do list ani podpisów.
- Pluton (11) i Charon (12): dane robi `fetch_pluto.py` (ok. 80 s), wysokości są prawdziwe tam, gdzie sonda przeleciała blisko. Każdy jest „olbrzymem” drugiego w `hostOf`. Lód azotowy rozpoznają osobno `nitrogen` w `height.glsl` i alfa mapy (ten sam próg wysokości, ok. −700 m). Ciemne żyły to miejsca ciemniejsze od otoczenia, nie próg jasności: próg dawał z orbity szarą czapę na stałej szerokości.
- Mgła Plutona: `plutohaze.glsl`, bez tablic powietrza (`air` jest puste), działa też z daleka i z Charona. Słońce świeci tam z północy, więc punkty widokowe patrzą na południe.
- Nowy świat powiększa też tablice `other[12]`, `otherAx[36]`, `bodies[13]`, `globes`, `gb` i przesunięcie `plotCell` w `ground.glsl`. `plotFrom` i `plotMany` biorą rozmiar z `WORLD_COUNT`: stałe 9 pisało poza tablicę i wywracało grę.
- `Ride::haste` to przyspieszony czas statku w głębi; prędkość na ekranie dziel przez niego.
- Tempo spadania w głębi: `joveFall` i `joveShield` w `jupiter.hpp`. Pęknięcia i żar szyby: `U.crush`, `U.ember`, `crackGlass`; trzaski w `sound.hpp` tylko z filtrowanego szumu.
- `U.h` na Jowiszu bywa ujemne: każde `exp(-U.h / x)` w shaderach musi mieć `max(U.h, 0.)`. Bez tego balans bieli w `scene.comp` barwił głębię na czerwono.
- Zanim uznasz spadek najgorszego 1% klatek za swój błąd, uruchom poprzednią wersję w tych samych warunkach: programy w tle dają to samo.
- Ruch chmur Jowisza liczy zegar `days + ahead`; `Sky::jump` przesuwa datę o całe obroty planety. Wnętrze Plamy obraca się ciągle (`U.spotTurn`), reszta dwiema fazami. Drobne wiry (`swirl`) licz w tych samych przesuniętych współrzędnych co mapę, inaczej stoją w miejscu.
- Punkt z listy ma leżeć nad tym, co obiecuje nazwa: blisko planety statek rozpędza się powoli, więc 17 tys. km obok to dla gracza „nie da się dotrzeć”.
- Świat ma numer w `WORLDS`, a rozmiary tablic w shaderach (`other[12]`, `otherAx[36]`, `bodies[13]`) zależą od `WORLD_COUNT`. Tarcze na niebie są posortowane od najdalszej.
- Kula odniesienia Księżyca leży 9,5 km pod umownym zerem (`Planet::datum`), bo reszta kodu obcina ujemne wysokości. Do napisów i `--pose` odejmuj `datum`.
- Mapy obu światów i lądowiska leżą w jednym buforze (`MAP_LONG` w `ground.glsl`). W C++ mapę wybiera `Terrain::use()`, osobno w każdym wątku.
- Nowy świat: wpis w `WORLDS`, orbita i osie w `Sky::place`/`axes`, mapa jako kolejna w buforze, gałąź w `bareGround` i shader gruntu. Tablice powietrza podmienia `Renderer::upload` przy zmianie świata.
- Mars: pora dnia zależy od `Sky::days`; większość ujęć wypada w nocy, więc minuty dla `--pose` licz z długości podsłonecznej (0,2433° na minutę). Barwę gruntu daje rampa z jasności mapy, bo mozaika Vikingów ma podbite kolory.
- Dokładne kwadraty (`plots`) mają własny poziom i jednostkę; w pliku idą od zgrubnych do dokładnych, bo późniejszy przykrywa wcześniejszy.
- Teren Księżyca i Marsa: `bareGround` w `height.glsl` (mapa, `plotAt` = lądowisko, `pits` = drobne kratery), barwa w `moon.frag`. Nowe rzeczy na lądowiskach: `RELICS` w `apollo.hpp`, modele w `fetch_apollo.py`, materiały w `car.frag` (rodzaj od 16).
- `--moon` i `--mars` przenoszą ujęcia `--pose`, `--pilot 6 --shots K` pokazuje całą podróż. `--selftest` porównuje orbitę z Meeusem, a wysokości z tabelą LROC.
- Piksel na krawędzi ma uśrednioną odległość, której nie ma nic na scenie: `mixed` w `shade.comp` pomija go przy liczeniu cienia.
- `shaders/height.glsl` kompiluje się też jako C++: bez swizzli i `out`. Dzięki temu kolizje zgadzają się z obrazem;
  `--bench` to sprawdza. Szum liczony jest w węzłach na sześcianie, więc ściany nie mają szwów (test w `--selftest`).
- Cienie terenu (`shade.comp`) idą po funkcji wysokości w stronę Słońca, w połowie rozdzielczości. Dlatego `terrain.frag`
  oddaje światło Słońca osobno (`outDirect`), a łączy je `scene.comp`. Wartość −1 znaczy „nieznane”.
- Wszystko, co należy do gruntu (cień, materiał), nie może zależeć od kąta patrzenia ani od położenia kamery inaczej niż przez
  płynnie zanikający szczegół. Kroki zależne od kamery dawały cienie skaczące przy każdym ruchu.
- Budżet jest pełny (do 15 ms). Rozdzielczość reguluje `AutoRes`: shadery liczą w `U.res`, bufory mają `U.outRes`, więc przy
  próbkowaniu po uv dziel przez rozmiar tekstury, nie przez `U.res`.
- `cover.bin`: osiem udziałów po 4 bity na węzeł, układ jak `relief.bin`. W `terrain.frag` makro `PATCH` zamienia udział na płaty;
  szum musi mieć rozkład równomierny (dystrybuanta), inaczej rzadkie klasy znikają, a częste zajmują wszystko.
- Drzewa: `trees.comp` co klatkę sadzi je od nowa w buforze na karcie, rysowanie idzie przez polecenia pośrednie. Pojemności są
  w dwóch miejscach: `CAP`/`START` w `trees.glsl` i `plantTrees` w `render.hpp`, tak samo liczba kart i boków z `tree.vert`.
- Grunt w miastach: `fetch_heights.py` pisze `wysokosc-*.bin` (Warszawa z GUGiK co 4 m, Nowy Jork co 8 m). Samą mapę gruntu odświeża `fetch_city.py --grunt`, bez zmiany numerów budynków.
- `City::support` opuszcza do ziemi bryły bez oparcia, `sink` wydłuża fundamenty na skarpach, `gates` to wloty tunelu (auta w nich znikają). Wnętrze tunelu to rysunek w `building.frag` (materiał 12).
- Grunt w miastach, dalej: `City::level` w `city.hpp` i `cityGround` w `cityground.glsl` to ten sam
  rachunek; kto bierze wysokość z `terrain()`, musi w mieście nałożyć `cityGround`. Woda jest płaska, bez szumu.
- Starówka: `oldtown.hpp` przebudowuje `miasto-warszawa` przy starcie (`remodel`). Numery budynków są z konkretnego pliku: po ponownym
  `fetch_city.py` trzeba je sprawdzić, inaczej wrócą zwykłe domy z komunikatem. Opis elewacji to 64 bity w `seed` i `low`; te same pola
  czyta `oldtown.glsl`. Rodzaje ścian: 12 front, 13 bok, 14 nadbudówka, 15 bryła z materiałem.
- Ludzie: modele i ruchy z Microsoft Rocketbox (MIT), nie ze wzorów: twarze liczone wzorem użytkownik odrzucił, nie wracaj do nich. `fetch_people.py`
  (z `people_blender.py`) pisze `assets/people/ludzie.bin`, czyta go `body.hpp`; zmiana formatu wymaga obu. `crowd.hpp` decyduje, co kto robi.
- Kości: 22 ciała, potem 30 palców; w dali liczone są tylko pierwsze 22. Numery `HEAD` i `HAND_R` zależą od tej kolejności. Obroty są z nagrania,
  długości kości z postaci. `PersonGpu::kind` pakuje postać, znaczniki (telefon, aparat) i numer pierwszej kości.
- Mapy wypukłości mają zielony kanał w górę; odwrotny znak daje „jedną brew”. Alfa tekstury ciała to maska ubrań do przebarwiania.
- OpenCV nie czyta TGA i nie zgłasza błędu. Po zmianie postaci obejrzyj `--lineup 1`, `11`, `21`, `31` z bliska.
- Brud i woda: `U.wet`, `U.grime`. Kałuże liczy `terrain.frag` z szumu wysokości (`bed` poniżej `line`), ściany `grime.glsl`. Alfa `outDirect` to siła
  lustra dla `reflection` w `scene.comp`, więc każdy shader rysujący w tym przebiegu musi ją zapisać (0 = suche). Promień, który ucieknie za kadr
  albo zginie za postacią, nie może pokazywać nieba: robiło to niebieskie obwódki. Rynek kosztuje ok. 13,7 ms.
- Promienie: `rays.hpp` buduje kawałki miast raz, a listę obiektów co klatkę; `rays.comp` zapisuje stosunek do niezasłoniętego nieba. Shadery rysujące oddają światło
  otoczenia osobno w `outAmb` (4. bufor), mnoży je `scene.comp`. Odbicia i świecenie zostają w `outColor`, inaczej promienie je przygaszą. Ma działać też z `--no-rt`.
- Od `taa.comp` w górę obraz ma `U.outRes`, wcześniej `U.res`. Skala startowa to `Renderer::SCALE`; budżet w `perf.hpp` to 80%, bo rozdzielczość jest teraz tania, a zgubiona klatka nie.
- `scan()` zwraca barwę względem średniej skanu (`rel`), więc odcień należy do generatora. Kolejność skanów: `NAMES` w `fetch_materials.py` i stałe `S_*`.
- Nie czytaj z buforów mapowanych na kartę (`peopleIn.p` itp.): czytanie trwało kilka ms. Trzymaj kopię.
- Migotanie zgłoszone z lotu: `--replay ostatni --tail N --still` (nic się nie rusza, więc każda zmiana to błąd), potem `--pure` (klatka lotu wobec tej samej uśrednionej;
  uwaga, liczy też rozmycie w ruchu). Najpierw skopiuj nagranie: „ostatni” zmienia się, gdy użytkownik znowu włączy grę. Obiektyw `--look 3` wyłącza ziarno.
- Piksel `i` pokazuje kierunek `straight(i + .5 - U.jitter)`. Kto rzutuje punkt na bufory klatki (`T_DIST`, `T_SOLID`), dodaje `U.jitter`; bez tego odbicia gasły co trzecią klatkę.
- Ziarno i kwadraty kompresji mają być ledwo widoczne: użytkownik odbiera je jako migotanie. Ekspozycja ma ograniczoną szybkość, a skala zmienia się rzadko i nie mniej niż o 3%.
- Syrenkę rysuje `car.vert/frag` (rodzaj 9), bo kamienice i bryły `Maker` nie mają normalnych, tylko płaskie ściany. Gładkie rzeźby dodawaj tą drogą.
- Krzywizny murów trzymaj w centymetrach: przy 10–15 cm użytkownik widział „Hello Neighbor” i Tima Burtona.
- Krzywe krawędzie: `wall.tesc` dzieli, `wall.tese` wygina polem zależnym tylko od miejsca. Wierzchołek, który kończy pracę wcześniej (`return`), musi wyzerować wyjścia,
  bo teselacja czyta je mimo `gl_Position`. Normalną licz z `vFlat` (przed wygięciem). Promienie widzą proste mury, stąd odsunięcie startu w `rays.comp`.
- `discard` w `building.frag` wolno pisać tylko w gałęzi `WHO < 2u` (miarki): sam zapis wyłącza wczesny test głębi i kosztował 3 ms.
- Okna: styl w `facade.glsl` zależy od budynku, części elewacji i lokalu (`fk`, `own`). Napisy na szyldach odbija `flipText`, gdy `uv` rośnie w lewo.
- Mapa pokrycia jest poprawiana przy starcie: `suburbs` dodaje przedmieścia, `surroundings` dopisuje na końcu rzeki i arterie z `fetch_around.py` (czyta je `around` w `cover.glsl`).
  `woodAt` bierze z niej garby w lesie, więc `coverData` ustaw przed `loadCities`.
- Granice bez ostrych linii: `City::fray` strzępi brzeg mapy miasta (zera w kanałach jezdni, zieleni i budynków = `cityMap` zwraca false, woda zostaje) i zazielenia puste podwórza.
  `Land.skirt` to głębokość w zabudowie, `Land.wild` gęstość drzew; `denseAt` i `vacant` w `cover.glsl` rozrzedzają domy, a czytają je domy, ulice, drzewa i trawa. Barwy po obu stronach porównuj pomiarem z 9 km.
- Ruch: `Traffic` (`life.hpp`) nie ma grafu dróg, kierowca czyta mapę odległości. `Crowd::wander` to przechodnie. Oba żyją tylko wokół gracza, pilnuje ich `--selftest`.
- Miarki od rodzaju 4 leżą w kratkach 96 m (`firstSmall`), rysowane są tylko najbliższe. Nowy rodzaj: `props.glsl` (opis), `prop.vert` (bryła), `building.frag` (materiał, `vKind` + 100).
- Dźwięk miejsca sprawdzisz przez `--sound PLIK.wav --pose ...`; źródła i pomysły na ożywianie świata są w `OZYWIANIE.md`.
- Pobocza: `verge.comp` co klatkę sadzi trawę (tryby 0, 1, 3) i krawężniki (tryb 2) do 60 m wysokości. Pojemności i liczba wierzchołków powtarzają się
  w `verge.glsl` i `plantTrees`. Brzeg zieleni i jezdni biorą wszyscy z `cityPlan`; stopień to `cityStep` w `cityground.glsl` i `City::step` w `city.hpp`.
- Na samym bruku (`bare3`) i w głębi miasta (`exact == 1`) `terrain.frag` pomija góry, pokrycie i trawę. To dało 3 ms: nowe warstwy przyrody licz za tym warunkiem.
- Miejsca okien są w dwóch miejscach: `oldFacade` w `oldtown.glsl` (rysunek) i `Maker::house` (parapety, opaski).
- Krzaki to drzewa rodzaju 5; te w donicach przychodzą listą `cityBushes`. Trawa psuje wynik „w lesie, marsz” w `--bench` (źdźbło mija kwadrat), miarodajny jest wolny krok.
- Pozy jadą przez bufor pośredni do pamięci karty (wierzchołki czytają je tysiące razy). `Agent::phase` to przebyte metry i z nich wynika faza kroku: nie rozłączaj ich.
- Podobieństwo do zdjęć mierz, nie zgaduj: ten sam kadr obok fotografii i rozkład jasności, nasycenie, R/B. Barwy domów w `HOUSES` są
  „jak na zdjęciu” (0–255), a `unpack15` je przygasza.
- Miasta z mapy: `fetch_city.py` pisze `miasto-*.bin`, czyta je `src/city.hpp` (najwyżej 4 naraz). Zmiana formatu wymaga obu.
- Wymyślone miasta: domy (`houses.comp`), ulice (`terrain.frag`) i drzewa (`trees.comp`) biorą działkę z tego samego `lotAt`
  w `cover.glsl`. `HOUSES`/`HOUSE_SHADOWS` z `houses.glsl` powtarzają się w `render.hpp` (bufor i polecenia rysowania).
- Elewacje (`facade.glsl`): wnęki i pokoje to przesunięcie promienia, nie geometria. Metry wzdłuż ściany licz jako `uv.x * 3.2`;
  dzielenie przez skalę z pochodnych drży i daje prążki na tynku.
- Miarki: `Prop` w `src/city.hpp` i `props.glsl` mają ten sam układ; `PROPS` i 162 wierzchołki powtarzają się w `render.hpp`.
  Miejsca w miastach z mapy wybiera `placeProps` przy starcie, w wymyślonych `houses.comp` co klatkę.
- `shade.comp` zapisuje: r cień gór, g zasłonięcie otoczenia, b prześwit chmur. Próbki zasłonięcia są stałe, bo losowe iskrzyłyby
  w ruchu. `scene.comp` mnoży przez g i b tylko światło rozproszone (`outColor`), nie `outDirect`.
- Mgła: `airlight.comp` zapisuje w komórkach światło i gęstość (uśredniane w czasie), `airsum.comp` je sumuje. Wymiary są w `AIR`
  w `air.glsl` i `AIR_W/H/D` w `render.hpp`. Suma jest poprawką do czystego powietrza ze `scene.comp`: `obraz * a + rgb`, gdzie
  rgb = L1 − L0·a. Zmieniając wzór w `atmosphere`, zmień go też w `airsum.comp`, inaczej przy horyzoncie wyjdą barwne pasy.
- Ujemnej poprawki nie obcinaj osobno w każdej barwie (fioletowe plamki przy Słońcu), tylko skracaj wspólnie: `haze` w `air.glsl`.
- `scene.comp` pisze do `T_HDR` obraz po ekspozycji, a w alfie ilość rozproszenia; z niej `final.comp` bierze rozmycie dali.
- Obiektywy: `LOOKS` w `view.hpp` (szerokość kadru, wygięcie) i `U.look` w `final.comp`, `hud.comp`, `scene.comp`. `bent()` w `final.comp`
  i `lensPoint` w `view.hpp` to ta sama krzywa: bez tego napisy odjeżdżają od miejsc. W trybie makiety alfa `T_HDR` niesie nieostrość.
- TAA: siatka drga przez `jit` (widok w `drawGround`), więc `ray()` odejmuje `U.jitter`, a `straight()` nie. Kto rzutuje na obraz z poprzedniej
  klatki, który drgał, dodaje `U.prevJitter` (`cloudmix.comp`). Po zmianie obiektywu ustaw `fresh`.
- Lot: gra używa `Ride` (`ride.hpp`), a `Flight::step` to szybki podgląd (klawisz `G`), testy i odtwarzanie. Czasów lotu pilnuje `--selftest`,
  cały start pokazuje `--launch --shots KATALOG --every 30`, autopilota `--pilot 3 --shots KATALOG`. Nie skracaj drogi do kosmosu.
- Opór w `Ride::step` jest liczony niejawnie (`1 / (1 + k v dt)`): zwykłe odejmowanie wybucha przy wejściu w atmosferę.
- Blisko planety ciąg nie może rosnąć z prędkością: przekracza prędkość ucieczki i gracz już nie spada.
- Kadr zmienia szerokość przy ciągu, więc poprzednią klatkę rzutuj przez `U.prevTan`, nie `U.tx`/`U.ty`.
- Szum w shaderach licz na liczbach całkowitych. `fract(sin(dot()))` dla dużych współrzędnych rozpada się na kwadraty.
- Głosów, ptaków, klaksonów i syren nie syntezuj z tonów: użytkownik odebrał to jako „psychodeliczną muzykę”. Tło to nagrania z `fetch_sounds.py`; poza Ziemią `listen` je wycisza. Tło kosmosu (`Sound::cosmos`, pętle 4–7) to nagrania NASA i gra też w próżni; ma być ciche.
- `Sound::render` działa w wątku audio: bez alokacji, blokad i plików. Brzmienie sprawdzaj przez `--sound PLIK.wav`.
- Kołysanie kamery nasobnej dotyczy tylko kopii lotu (`eye` w `play`). Nagranie i sterowanie używają czystego `f`.
- Gałęzie świerka są prawie poziome: wygaszanie kart z kantu musi być dla nich dużo słabsze, inaczej drzewa stają się przezroczyste.
- Migotanie mierz w `--bench` na kwadratach 4x4 w marszu; `--bench --shots KATALOG` zapisuje mapę migoczących miejsc.
- `--bench` mierzy też pulsowanie w locie. Porównuj z `--mist 0` i pamiętaj, że jaśniejszy obraz ma proporcjonalnie większy wynik.
- Drzewa do 380 m to siatki z `growth.hpp` (kolonizacja przestrzeni). `NEAR`, `FAR` i 20 odmian powtarzają się w `trees.glsl` i `tree.vert` (`FIRST`, `MANY`, `SIZE`);
  gatunek wybiera `speciesOf`. Dalej są bryły z `tree.vert`. Pień grubieje przez rozciągnięcie skali, bo z samej sumy przekrojów wychodził patyk.
- Materiały brył Starówki: `stuff` w `fabric.glsl` w metrach od środka bryły (`vIn`). Nie licz wzorów z `vUv`: na skosach i lathe rozciągają się w pasy.
- W `--bench` „marsz” rośnie, gdy coś drobnego jest tuż przed obiektywem (listki, trawa, ziarno granitu). Prawdziwe mruganie pokazuje „wolny krok”.
- Najcięższe miejsca to doliny w Himalajach: ok. 34 ms w pełnej rozdzielczości (teren 25, w tym cień 10).
- Barwę i światła miast z daleka sprawdzaj pomiarem jasności w pasmach odległości, w dzień i w nocy: na oko umyka przejście
  dom → kwartał (4–5 km) → grunt (16 km).
- Las gruntu i drzewa muszą brać maskę z tego samego `landAt`. Drzewa bliskie rysuj przed gruntem: jego kolor jest najdroższy.
- Gdy użytkownik zgłasza błąd z lotu, zacznij od `--replay ostatni --bench` (wypisuje zaznaczone miejsca jako gotowe `--pose`)
  i `--replay ostatni --shots`. Nie zgaduj przyczyny przed odtworzeniem: raz „cień zmienia się z odległością” był zmianą w czasie.
- Wiatr chmur musi być poziomy w miejscu kamery (`Sky::advance`). Stały wektor dla całej planety przewijał wzór pionowo.
- Średnią barwę lasu trzyma `canopyColor` w `common.glsl`. Po zmianie drzew porównaj ujęcia z `--no-trees` i bez.
- WorldCover: podglądy leżą na początku plików, wystarczy pierwsze 128 KB z każdego kafla.
- Szum chmur powtarza się co potęgę dwójki metrów, a `U.drift` jest liczony modulo 2^20 m. Inna skala albo mnożnik przesuwałyby
  wzór razem z kamerą. Pogoda zależy tylko od daty; `U.storms` liczy `addClouds` w `view.hpp`.
- Chmury są uśredniane w czasie. Po skoku kamery lub czasu trzeba ustawić `U.reset` (robi to `LastView`).
- Zwykły szum siatkowy z wartością bezwzględną widać w niskim świetle jako schodki i łuski. Na zboczach używaj `gully`
  (dziewięć węzłów, szerokie wagi), nie tańszych zamienników.
- `sunVisible` odtwarza prześwit między punktami z nachylenia gruntu. Krok musi być krótszy niż najmniejsza sprawdzana góra
  (`t / 4`), inaczej brzeg cienia ma zęby. Sprawdzaj wobec wzorca z krokami 1%.
- Zasięg wysokości kawałka terenu w `PatchPicker` musi obejmować szum, nie tylko mapę: inaczej znika grunt pod kamerą.
- W GLSL `%` z liczby ujemnej jest nieokreślone; dawało szwy w szumie.
- `SPLIT` jest w dwóch miejscach: `src/terrain.hpp` i `shaders/terrain.vert`. Musi być większy niż 1,5.
- Gwiazdy są celowo podbite i gasną według jasności nieba. Ekspozycję ustala `Renderer::adapt` z histogramu obrazu.
- Bufory, do których shader pisze często (atomiki), trzymaj w pamięci karty i kopiuj: w pamięci procesora kosztowały 10 ms.
- Mysz: tylko surowe zdarzenia XInput2 (`src/mouse.hpp`). Odczyt pozycji kursora z przestawianiem go na środek dawał
  obrót co drugą klatkę mimo 60 kl/s. Płynność oceniaj po ruchu kamery na klatkę, nie po samych FPS.
- Napisy i `Uniforms` wolno zmieniać dopiero po `Renderer::wait()`: GPU czyta je bezpośrednio.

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
- Następny duży krok: Jowisz z księżycami i najbardziej fascynującym zejściem do jądra. Analiza, tabela warstw i etapy J1–J6: `JOWISZ.md` (wzór użytkownika: „Falling Into Jupiter” kanału Stargaze).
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
