# Wszechświat (tytuł roboczy, skromny)

Poprzedni projekt był salą z 18 668 książkami. Naturalnym następnym krokiem była druga sala, więc robimy
planetę Ziemię w skali 1:1, z budynkami, lasami, chmurami i możliwością przewiercenia jej na wylot.

> **To projekt w całości „vibe codowany”.** Kod, shadery, testy i opisy pisze Claude (Anthropic) w rozmowie z człowiekiem, który
> mówi, czego chce, gra i ocenia wynik. Nikt nie sprawdzał kodu linijka po linijce. Traktuj to jak eksperyment, a nie wzór do naśladowania.

Strona ze zrzutami: <https://ch3shiredev.github.io/universe-game/>

**Stan:** Ziemia 1:1 z prawdziwymi kontynentami, górami, chmurami, pogodą, polami i lasami. Środek Warszawy i Nowego Jorku stoi
według mapy, reszta miast jest wymyślona tam, gdzie naprawdę jest zabudowa. Do tego Księżyc, Mars, Jowisz i Saturn aż do środka, pięć ich
księżyców, Słońce do jądra, Merkury, Ceres, Enceladus, Wenus, Tytan, Uran, Neptun, Tryton oraz Pluton z Charonem. Nie ma jeszcze oceanu, kafelków wysokości i kopania. Zakres zdążył urosnąć więcej razy, niż wypada liczyć.

    make run        # kompilacja i gra, pełny ekran
    make test       # testy bez karty graficznej

| Opcja `./build/wszechswiat` | Działanie                                                     |
|-----------------------------|---------------------------------------------------------------|
| `--window`, `--size 2560x720` | okno zamiast pełnego ekranu                                 |
| `--demo 25`                 | automatyczny przelot Rynek–orbita–Nowy Jork, na końcu wynik FPS |
| `--bench`                   | czasy GPU i pomiar drżenia obrazu, bez okna                   |
| `--shots KATALOG`           | klatki kontrolne, bez okna                                    |
| `--pose 27.72,86.925,7600,0,0,45` | własne ujęcie dla `--shots`: szerokość, długość, m n.p.m., kierunek, pochylenie, minuty od 11:30 |
| `--moon`, `--mars`, `--jupiter`, `--io`, `--europa`, `--ganymede`, `--callisto`, `--sun`, `--saturn`, `--iapetus`, `--pluto`, `--charon`, `--mercury`, `--ceres`, `--enceladus` | ujęcia `--pose` i `--shots` są na tym świecie; siódma liczba `--pose` to przechył kadru |
| `--rain 4`, `--gust 15`, `--flash`, `--list` | wymuszony opad (mm/h) i wiatr (m/s); błyskawice na olbrzymach; lista miejsc na zdjęciu |
| `--mist 1` | mgła i rozmycie dali: 0 brak, 1 zwykłe, 2.2 mocne (w grze klawisz `M`, wybór jest pamiętany) |
| `--look 0` | obiektyw: 0 zwykła kamera, 1 nasobna jak w Bodycam (domyślna w grze), 2 zdjęcie makiety, 3 bez obiektywu (w grze klawisz `K`, wybór jest pamiętany) |
| `--launch` | bez okna: start na 400 km i swobodny spadek; z `--shots` i `--every` zapisuje klatki |
| `--pilot 3` | bez okna: lot autopilota do miejsca 1–5, z `--shots` 12 klatek; z `--demo 40` leci w oknie w 40 s |
| `--replay PLIK --tail 4 --still --shots K` | migotanie: poza sprzed 4 s do końca trzymana nieruchomo; `--pure` w ruchu |
| `--no-rt`                          | bez promieni (światło otoczenia z dawnych przybliżeń)       |
| `--wet 0.7`, `--grime 1`          | kałuże (0 sucho, 1 po ulewie); brud, błoto i sadza (0–2) |
| `--no-people`, `--crowd 2`, `--lineup 5` | bez ludzi; gęstość tłumu 0–8; rząd postaci z bliska: jedności to poza 0–5, dziesiątki to strona (np. `21`) |
| `--no-sound`, `--sound PLIK.wav` | bez dźwięku; zapis brzmienia startu do pliku |
| `--no-labels`, `--no-taa` | bez napisów (w grze klawisz `H`); bez uśredniania klatek, do porównań |
| `--no-clouds`, `--no-trees`, `--no-houses`, `--scale 0.75`, `--auto` | bez chmur, drzew, budynków; stała rozdzielczość wewnętrzna; automat także w `--bench` |

Po świeżym pobraniu repozytorium najpierw `tools/fetch_deps.sh`, `tools/fetch_assets.sh` (mapa nieba, 130 MB)
i `python3 -P tools/fetch_relief.py` (wysokości, pobiera ok. 0,5 GB, zostawia 0,2 GB; wymaga numpy i Pillow)
oraz `python3 -P tools/fetch_cover.py` (pokrycie terenu, pobiera ok. 0,3 GB, zostawia 0,4 GB).
Prawdziwe miasta robi `python3 -P tools/fetch_city.py` (zostawia 0,36 GB; wymaga też scipy, shapely, mapbox_earcut
i opencv-python). Potem `python3 -P tools/fetch_heights.py` (dokładne wysokości gruntu i wody w tych miastach, zostawia 13 MB).
Ludzi robi `python3 -P tools/fetch_people.py` (ok. minuty; pobiera do 2,5 GB, zostawia 0,2 GB; wymaga Blendera, numpy, opencv-python i Pillow); bez nich Starówka jest pusta. Księżyce Jowisza (Io, Europa, Ganimedes, Kallisto): `python3 -P tools/fetch_galilean.py` (kilka minut; pobiera 0,7 GB, zostawia 1,1 GB). Skany powierzchni i auta: `python3 -P tools/fetch_materials.py` (47 MB) , `python3 -P tools/fetch_cars.py` (9 MB) Księżyc: `python3 -P tools/fetch_moon.py` (pobiera 1,1 GB, zostawia 290 MB) i `python3 -P tools/fetch_apollo.py` (4 MB), Mars: `python3 -P tools/fetch_mars.py` (pobiera 4,5 GB, zostawia 290 MB; ponowne uruchomienie odświeża położenie łazików) i `python3 -P tools/fetch_rovers.py` (60 MB, wymaga Blendera), Jowisz: `python3 -P tools/fetch_jupiter.py` (pobiera 19 MB, zostawia 9 MB), Saturn i Japet: `python3 -P tools/fetch_saturn.py` (pobiera 28 MB, zostawia 0,2 GB), Pluton i Charon: `python3 -P tools/fetch_pluto.py` (ok. 80 s; pobiera 1,2 GB, zostawia 0,5 GB), pozostałe planety i księżyce: `python3 -P tools/fetch_planets.py` (ok. minuty liczenia; pobiera 2,5 GB, zostawia 1,5 GB), Syrenka: `python3 -P tools/make_statue.py` (4 MB; oba wymagają Blendera); bez nich powierzchnie są gładkie, a auta to bryły. Bez miast gra działa, a Warszawa jest wymyślona jak reszta. Dziennik FPS trafia do `logs/`.

## Co to ma być

Latasz po Ziemi. Startujesz nad warszawską Starówką, wznosisz się, aż widać krzywiznę, potem całą kulę na tle
czarnego nieba, i schodzisz nad Nowy Jork. Bez ekranu ładowania, bez cięcia, w 60 fps.

Wymagania zamawiającego:

1. **Skala 1:1.** Promień 6371 km. Nie 100 razy mniej i nie „coś, co Ziemię udaje”.
2. **Cała planeta:** góry, oceany, rzeki, lasy, pustynie, miasta.
3. **Możliwie dużo proceduralnie.** Wierność 1:1 nie jest potrzebna, ale zdjęcie satelitarne naciągnięte
   na kulę nie przejdzie.
4. **Miejsca do odwiedzenia,** które da się rozpoznać: Starówka, Nowy Jork, ujście Amazonki i kolejne.
5. **Swobodny lot** między nimi.
6. **Chmury generowane i dynamiczne.**
7. **Widok z kosmosu,** który wygląda jak widok z kosmosu.
8. **Fotorealizm** i miliard efektów. Miliard rozpisano niżej, na razie jest ich kilkanaście.
9. **Kopanie tunelu przez Ziemię,** w dowolnym miejscu i kierunku, z widocznym przekrojem. Nie gotowa dziura,
   tylko możliwość jej zrobienia. Tu realizm wolno złamać, styl Minecrafta mile widziany.
10. **Dzikie miejsca:** dno Rowu Mariańskiego, wnętrze wulkanu i inne, do których rozsądni ludzie nie wchodzą.
11. **Gotowość na inne planety i gwiazdy.** Mogą pojawić się za chwilę, więc nic nie może zakładać, że jest tylko Ziemia.
12. **C++ i Vulkan.**

W kolejce, bo wszyscy wiemy, że to nadejdzie: Układ Słoneczny w skali, galaktyka, efekty relatywistyczne.

## Dlaczego to nie jest zwykły „duży poziom”

| Fakt                                                             | Skutek                                                           |
|------------------------------------------------------------------|------------------------------------------------------------------|
| Powierzchnia Ziemi to 510 mln km², z czego 149 mln km² lądu      | nikt tego nie wymodeluje ręcznie, nawet w weekend                |
| Same wysokości lądu co 1 m (2 bajty na próbkę) to ok. 300 TB     | na dysku jest wolne ok. 100 GB (22 grudnia 2026)                 |
| Te same dane co 30 m to nadal ok. 330 GB                         | wciąż nie, ale już mniej boleśnie                                |
| `float` w odległości promienia Ziemi ma krok 0,5 m               | bez zabezpieczeń Starówka tańczy, i to skokami                   |
| Z wysokości 2 m horyzont jest 5 km dalej, z 400 km ponad 2200 km | szczegółowość musi zmieniać się płynnie o wiele rzędów wielkości |
| Warszawa–Nowy Jork to 6850 km                                    | przy 900 km/h ponad 7,5 godziny lotu; realizm ma granice         |

Wniosek: **nie wymyślamy Ziemi, bo ktoś ją już zmierzył.** Istniejące mapy mówią, co gdzie stoi, a my
zamieniamy to na 3D dopiero tam, gdzie patrzy kamera. Ten sam kafelek mapy daje zawsze ten sam wynik.

## Skąd bierze się Ziemia

    mapa (kafelki)  →  generator (nasz kod)  →  geometria wokół kamery

Mapa daje **położenie i kształt**, generator **wygląd**: z obrysu i wysokości robi kamienicę z oknami i dachem,
z wielokąta „las” drzewa, z linii „ulica” jezdnię z krawężnikiem. Tekstur ze zdjęć satelitarnych nadal nie ma.

| Warstwa                             | Źródło                                                                        | Sprawdzone 22 grudnia 2026                                                    |
|-------------------------------------|-------------------------------------------------------------------------------|-------------------------------------------------------------------------------|
| Wysokości i dno morza               | [Terrain Tiles](https://registry.opendata.aws/terrain-tiles) (AWS)            | piramida kafelków od całego globu po zoom 15, 36–144 KB za kafelek, bez konta |
| Budynki, ulice, woda, parki, drzewa | OpenStreetMap jako [Protomaps](https://docs.protomaps.com/basemaps/downloads) | cały świat to jeden plik 140 GB, ale da się czytać z niego pojedyncze kafelki |
| Pokrycie terenu co 10 m             | [ESA WorldCover](https://worldcover2021.esa.int/download)                     | 11 klas (las, uprawy, śnieg, namorzyny…), ok. 120 GB, też czytane fragmentami |
| Budynki tam, gdzie OSM ma luki      | [Overture Maps](https://docs.overturemaps.org/guides/buildings)               | ponad 2 mld obrysów; najświeższe wydanie z 16 grudnia 2026                    |

Ile z tego wynika, na pojedynczych kafelkach wektorowych:

| Kafelek                                     | Budynki i ich części | Z podaną wysokością | Drzewa jako punkty         |
|---------------------------------------------|----------------------|---------------------|----------------------------|
| Starówka (ok. 750 m)                        | 702                  | 542                 | 1192                       |
| Manhattan, okolice Times Square (ok. 930 m) | 1435                 | 1347                | 625                        |
| Pola na Podlasiu                            | 3                    | 2                   | 0, za to 11 lasów i 25 pól |
| Ujście Amazonki                             | 0                    | 0                   | 0, tylko rzeka i woda      |

Czyli miasta dostajemy prawie za darmo, a dżunglę trzeba posadzić samemu, według pokrycia terenu.
Twój blok prawdopodobnie jednak będzie. Kolor elewacji może się nie zgadzać.

### Co zostaje dla generatora

- wygląd budynków: okna, dachy, materiały, styl zależny od regionu, wysokość, gdy mapa jej nie zna;
- roślinność: gatunki i gęstość według klimatu i pokrycia terenu;
- teren poniżej rozdzielczości danych: skały, wydmy, brzegi, trawa;
- chmury, ocean, światło i cała reszta, której na mapie nie ma.

### Pobieranie i dysk

Wolne jest ok. 100 GB. Zajmujemy najwyżej 50, bo dysk służy też do innych rzeczy:

- **Zgrubny glob, do 5 GB,** na stałe: wysokości, mapa wektorowa w małej skali, pokrycie terenu. Dzięki temu gra
  działa bez internetu, tylko mniej szczegółowo.
- **Wycinki miejsc, do 10 GB:** pełna szczegółowość wokół wybranych miejsc, pobrana raz skryptem.
- **Reszta świata w locie, do 25 GB:** kafelki dociągane w tle do pamięci podręcznej. Najdawniej oglądane
  znikają pierwsze.
- **Inne planety, do 10 GB:** rezerwa. Dopóki ich nie ma, zostaje wolna.

Cała mapa wektorowa (140 GB) i całe pokrycie terenu (120 GB) nadal się nie mieszczą, więc zasada czytania
fragmentami zostaje.

Przy szybkim locie i tak widać zgrubny glob, więc szczegóły pobieramy dopiero, gdy kamera zwalnia i schodzi.

### Haczyki, już znalezione

- **Dane mają błędy.** Kafelek Nowego Jorku ma piksel na wysokości −1612 m. Potrzebny filtr, inaczej tunel
  przez Ziemię powstanie sam i nie tam, gdzie trzeba.
- **Bieguny.** Kafelki kończą się na 85° szerokości. Czapy polarne trzeba wziąć z innego źródła (np. ETOPO).
- **Protomaps prosi, żeby nie używać ich adresów jako serwera dla aplikacji.** Wycinki są w porządku; źródło
  kafelków w locie musi być wymienne i trzeba je wybrać przed etapem 3 (własny plik, inny serwer, Overture).
- **Licencje.** OpenStreetMap i Overture (budynki): ODbL, z podpisem widocznym w grze. WorldCover: CC BY 4.0.
  Terrain Tiles: [lista podpisów](https://github.com/tilezen/joerd/blob/master/docs/attribution.md) zależna od regionu.
- **Modele 3D budynków GUGiK** są bezpłatne, ale dokładniejszy wariant obejmuje dziesięć województw i nie
  potwierdziłem, że jest wśród nich mazowieckie. Traktujemy je jako dodatek, nie podstawę.

## Miejsca

| Miejsce                | Co ma być rozpoznawalne                    | Czego nas nauczy                              |
|------------------------|--------------------------------------------|-----------------------------------------------|
| Warszawa, Stare Miasto | Rynek, Zamek Królewski, mury, Wisła obok   | gęsta, niska zabudowa i detal przy ziemi      |
| Nowy Jork, Manhattan   | siatka ulic, sylwetka miasta, Central Park | tysiące wysokich brył, szkło, światła w nocy  |
| Ujście Amazonki        | rozlewiska, wyspy, mętna woda w oceanie    | woda, dżungla po horyzont, wilgotne powietrze |

Dalsze propozycje, po jednej na nowy problem: Tatry (skały i śnieg), Sahara (wydmy), Islandia lub Svalbard
(lód i zorza). Nowe miejsce dodajemy dopiero wtedy, gdy poprzednie jest skończone. To zdanie będzie łamane.

### Dzikie miejsca

| Miejsce               | Co tam zobaczysz                                                              | Skąd kształt                            |
|-----------------------|-------------------------------------------------------------------------------|-----------------------------------------|
| Dno Rowu Mariańskiego | niemal 11 km wody nad głową, ciemność, światło tylko własne, osad i zawiesina | mapa: w sprawdzonym kafelku −10 836 m   |
| Wnętrze wulkanu       | krater z mapy, pod nim komin i komora z lawą, żar, dym                        | krater z mapy, reszta wymyślona         |
| Wielka jaskinia       | komora z podziemnym lasem i rzeką, wzorem Sơn Đoòng w Wietnamie               | wymyślone, wejście we właściwym miejscu |
| Oko cyklonu           | ściana chmur dookoła, spokój w środku                                         | nasz system pogody                      |
| Lodowiec od środka    | szczelina, niebieski lód, woda pod spodem                                     | powierzchnia z mapy, reszta wymyślona   |
| Środek Ziemi          | stan nieważkości i świadomość, że trzeba jeszcze wrócić                       | patrz: kopanie                          |

Mapa zna tylko powierzchnię. Wszystko pod nią jest generowane według ogólnej wiedzy, a nie pomiarów, i gra
nie będzie udawać, że jest inaczej. Nic też nie zgniata, nie parzy i nie topi: to wycieczka, nie symulator śmierci.

## Lot

- Prędkość rośnie z wysokością: przy ziemi spacer między kamienicami, z orbity kontynent w kilka sekund.
- Pod wodą i w jaskini liczy się odległość do dna i ścian, a w tunelu odległość do jego wylotu. Inaczej ściany
  hamowałyby lot i droga przez Ziemię w tempie 5 m/s trwałaby miesiąc.
- Szybka podróż to przelot, nie teleport: start, łuk nad atmosferą, zejście. Około minuty.
- Do wyboru także prędkość samolotu. Dla ludzi, którym brakowało w życiu siedmiu godzin nad Atlantykiem.
- Czas doby i prędkość jego upływu do ustawienia; Słońce świeci tam, gdzie powinno.

## Wygląd

Efekty, od których zależy, czy to Ziemia, czy globus z marketu:

- **Atmosfera:** rozpraszanie światła liczone fizycznie, jedno dla widoku z ziemi i z orbity. Niebieskie
  niebo, czerwony zachód, cienka świecąca krawędź planety i sinienie dali mają wynikać z tego samego modelu.
- **Chmury:** objętościowe, z cieniem rzucanym na ziemię. Można przez nie przelecieć. Duże układy (fronty,
  cyklony, pas równikowy) wędrują i ewoluują, a szum dodaje szczegół. To ma wyglądać jak pogoda,
  nie prognozować jej.
- **Ocean:** fale zależne od wiatru, odblask Słońca widoczny z orbity, kolor zależny od głębokości i osadu.
- **Noc:** terminator, światła miast, Księżyc, gwiazdy.
- **Ziemia:** mokre powierzchnie, śnieg zależny od wysokości i pory roku, mgły w dolinach, wiatr w drzewach.
- **Kamera:** automatyczna ekspozycja, filmowa krzywa tonalna, poświata, głębia ostrości, ziarno, rozmycie
  ruchu. W kosmosie bez kurzu i mgły, bo nie ma w czym wisieć.

Ray tracing działa najwyżej w pobliżu kamery i przełącza się w locie. Promienie na całą planetę zostawiamy
następnej karcie graficznej albo następnej dekadzie.

## Kopanie na wylot

Nie ma jednej gotowej dziury. Celujesz w dowolny punkt planety, wybierasz kierunek i wiercisz:

- **prosto w dół,** przez środek, na drugą stronę;
- **na skos,** dokąd patrzysz; tunel wychodzi tam, gdzie prosta przebije powierzchnię;
- **do celu:** wskazujesz drugie miejsce, a gra prowadzi do niego prosty tunel.

Średnicę ustawiasz, tuneli może być kilka, każdy da się zasypać i zapisuje się między uruchomieniami.
Wiercenie widać: głowica rusza, ściany odsłaniają kolejne warstwy, licznik pokazuje głębokość. Dla niecierpliwych
przycisk „gotowe”.

**Przekrój** jest z sześciennych bloków: skorupa, płaszcz do 2890 km, płynne jądro zewnętrzne do 5150 km, stałe
jądro wewnętrzne. Proporcje prawdziwe, reszta bezwstydnie umowna: nic nie topi, ściany świecą, bo tak ładniej.

- Tunel to zapisana linia i średnica, a bloki powstają tylko wokół kamery. Cała Ziemia z metrowych bloków
  to ok. 10²¹ sztuk.
- Skorupa to około pół procent promienia. Pierwsze wrażenie: „to już?”, a potem tysiące kilometrów płaszcza.
- Prosty tunel Warszawa–Nowy Jork ma ok. 6520 km i schodzi na 900 km pod powierzchnię. Do jądra nawet się nie
  zbliża, za to jest o 330 km krótszy niż droga górą.
- Opcjonalnie spadek swobodny. W modelu jednorodnej kuli każdy prosty tunel pokonuje się w 42 minuty, przez środek
  z prędkością do 7,9 km/s. Na końcu zatrzymujesz się dokładnie przy powierzchni.
- Prosto w dół z Warszawy wychodzi się na dnie południowego Pacyfiku, z Nowego Jorku w Oceanie Indyjskim. Woda
  udaje, że nie widzi dziury. Kto chce suchych butów po obu stronach, niech kopie z Hiszpanii do Nowej Zelandii.

Osobno widok „przekrój”: planeta przecięta na pół, oglądana z orbity. Mało roboty, duży efekt.

## Technika

**C++20 i Vulkan 1.3.** Gotowy silnik dałby szybszy start, ale najtrudniejsze części (planeta z map w locie,
precyzja, atmosfera od ziemi po orbitę) i tak byłyby nasze. Poza tym chodzi także o to, żeby napisać to samemu.

Decyzje, które trzeba podjąć od razu, bo później bolą:

- **Pozycje w `double`, na GPU tylko względem kamery.** Przy promieniu Ziemi daje to dokładność poniżej
  nanometra, a przy odległości Ziemia–Słońce ok. 0,03 mm.
- **Zagnieżdżone układy odniesienia** (galaktyka → układ → planeta → miejsce). Na skali galaktyki krok `double`
  to już kilkadziesiąt kilometrów, więc jeden globalny układ nie wystarczy.
- **Nic nie zakłada, że jest tylko Ziemia.** Każde ciało niebieskie to opis: promień, obrót, źródła danych,
  warstwy wnętrza, atmosfera, woda, generator. Lot, teren, kopanie i miejsca biorą ciało jako parametr, a każde miejsce
  zna swoją planetę. Mars to nowy opis i nowe dane, nie nowy silnik. Gwiazdy i gazowe olbrzymy nie mają twardej
  powierzchni, więc „grunt” jest cechą opcjonalną.
- **Wnętrza i wykopy jako lokalne objętości.** Mapa wysokości nie umie opisać jaskini ani tunelu, bo w jednym punkcie
  ma jedną wysokość. Dlatego od terenu odejmujemy bryły: tunel, komin wulkanu, komorę. Jeden mechanizm obsługuje
  kopanie i dzikie miejsca, na każdej planecie.
- **Teren:** sześcian rzutowany na kulę, każda ściana dzielona na coraz mniejsze płytki. Około 20 poziomów
  prowadzi od całej ściany (10 000 km) do siatki co kilkanaście centymetrów.
- **Generowanie na GPU, w tle,** z limitem czasu na klatkę. Gdy nie nadąża, przez chwilę widać mniej
  szczegółów, ale gra nie staje.
- **Odwrócony bufor głębi** w zmiennym przecinku, żeby drzewo i Księżyc zmieściły się w jednej klatce.

### Co bierzemy z „Biblioteki”

Ile się da. Pliki kopiujemy z `../3d-game` i dalej żyją tutaj; tamten projekt zostaje nietknięty.

| Skąd                                   | Co                                                               | Co trzeba zmienić                                                                                               |
|----------------------------------------|------------------------------------------------------------------|-----------------------------------------------------------------------------------------------------------------|
| `Makefile`, `tools/fetch_deps.sh`      | budowanie, lokalne zależności                                    | nazwy                                                                                                           |
| `vk.hpp`                               | start Vulkana, bufory, obrazy, tekstury                          | ładowanie w tle zamiast czekania na GPU; ray tracing jako opcja, a nie warunek startu                           |
| `perf.hpp`                             | automat skali, dziennik FPS, ustawienia                          | nic, najwyżej nowe kolumny                                                                                      |
| `math.hpp`                             | wektory, macierze, liczby losowe                                 | dołożyć wersje `double` dla pozycji                                                                             |
| z `main.cpp`                           | okno, wejście, pętla, zrzuty, `--selftest`, `--bench`, `--shots` | wydzielić z pliku, w którym siedzi też cała reszta gry                                                          |
| `taa`, `temporal`, `atrous`            | antyaliasing i odszumianie                                       | pozycje względem kamery oraz wektory ruchu: dziś zakładają, że rusza się tylko kamera, a tu płyną chmury i fale |
| `dof`, `bloom`, `final`                | głębia ostrości, poświata, ekspozycja, krzywa filmowa, ziarno    | szerszy zakres ekspozycji: od słońca nad chmurami po nocną stronę planety                                       |
| `font.hpp`, `audio.cpp`, `music.hpp`   | napisy, dźwięk, muzyka                                           | nastrój biblioteki na nastrój orbity                                                                            |
| `material.glsl`, `rt.glsl`, `geom.hpp` | szum, fragmenty materiałów, budowanie brył                       | wybiórczo, głównie do budynków z bliska                                                                         |

Zostają na półce: `scene.cpp` (jedna sala budowana w całości przy starcie), czytanie książek oraz mapa cieni
i sondy światła liczone raz. Planeta, na której Słońce wschodzi, się na to nie zgodzi.

## Ramy

**Twarde:**

- 3840x1080, 60 fps, budżet klatki 14,7 ms, na RTX 5060 Ti 16 GB. Najpierw płynność, potem miliard efektów.
- Każdy etap kończy się czymś, co da się uruchomić jednym poleceniem i obejrzeć.
- Tryby `--selftest`, `--bench` i `--shots` od pierwszego etapu, razem ze stałą trasą pomiarową
  orbita → Starówka.
- Zasoby tylko z jasną licencją, źródła wpisane tutaj.

**Poza zakresem pierwszej wersji:** wnętrza budynków, ludzie i ruch uliczny, zniszczenia, tryb wieloosobowy,
ręczne modelowanie całych miast, fabuła, kopanie czegokolwiek poza tunelami. Ziemia ma być do oglądania,
nie do zamieszkania.

**Zasada na nowe pomysły:** każdy jest świetny i każdy trafia na koniec listy. Do bieżącego etapu wchodzi
tylko w zamian za coś, co z niego wypada.

## Etap 0 małymi krokami (zrobiony)

Każdy krok kończy się programem, który da się uruchomić. Potem stop: oglądasz, mówisz, co nie gra, i dopiero
wtedy ruszamy dalej. Uwagi do bieżącego kroku mają pierwszeństwo przed następnym.

| Krok             | Co powstaje                                                         | Co sprawdzasz                           | Tokeny     | Samo pisanie |
|------------------|---------------------------------------------------------------------|-----------------------------------------|------------|--------------|
| 0.1 Prototyp ✔   | okno, kula 1:1 z siatką południków i równoleżników, latanie, atrapy | czy lata się wygodnie i czy czuć skalę  | 30–50 tys. | 4–6 min      |
| 0.2 Relief ✔     | prawdziwe zgrubne wysokości z map, piasek, skały, śnieg, woda       | czy poznajesz kontynenty                | 30–60 tys. | 4–7 min      |
| 0.3 Atmosfera ✔  | Słońce, niebo, świecąca krawędź planety, dzień i noc, gwiazdy       | czy to już wygląda jak Ziemia z kosmosu | 40–90 tys. | 5–11 min     |

### Krok 0.1: co dokładnie

**Ziemia:** gładka kula o promieniu 6371 km, siatka co 10°, z bliska coraz gęstsza, żeby było widać ruch.
Bez terenu, map, chmur, kopania i pobierania czegokolwiek.

**Latanie:**

| Klawisz            | Działanie                                      |
|--------------------|------------------------------------------------|
| WASD, mysz         | lot i rozglądanie się (kliknij, żeby zacząć)   |
| Spacja / lewy Ctrl | ciąg w górę (start z ziemi) / w dół            |
| F                  | zawis: silnik trzyma w miejscu                 |
| kółko myszy, Shift | przepustnica 5–100%; Shift: dopalacz           |
| G                  | lot z masą albo szybki podgląd                 |
| V                  | dźwięk włączony / wyłączony                    |
| O                  | grunt suchy, po deszczu, po ulewie             |
| R                  | światło z promieni albo przybliżone            |
| K, M, H, L         | obiektyw, mgła, napisy, ludzie                 |
| `-` `=`            | czułość myszy, zapamiętywana                   |
| C                  | chmury włączone / wyłączone                    |
| T                  | drzewa włączone / wyłączone                    |
| B                  | budynki włączone / wyłączone                   |
| P                  | zaznacz błąd w nagraniu lotu                   |
| 1–5, 6–9, F5–F9    | autopilot: Ziemia, Księżyc, Mars; z Shiftem przeskok od razu |
| Tab, potem cyfra    | lista miejsc każdego świata; na Marsie 0 to najbliższa burza |
| J, potem cyfra      | opcjonalne scenariusze: winda kosmiczna, pierścień wokół Ziemi, zderzenie z Księżycem ([scenariusze/README.md](scenariusze/README.md)); `,` i `.` zmieniają wtedy tempo czasu |
| Tab                | lista miejsc z cyframi; kolejne naciśnięcia zmieniają świat |
| `[` `]`, N         | cofnij / przyspiesz czas (godzina na sekundę); teraz |
| F3 / Esc           | licznik FPS / oddaj mysz, potem wyjście        |

Prędkość narasta powoli, patrz „Lot z masą”. Na ekranie: wysokość, prędkość, współrzędne. `G` przywraca pierwotny szybki
podgląd: metr na sekundę na każdy metr wysokości, z 400 km na ulicę w ok. 12 s.

**Atrapy,** czyli kolorowe klocki o prawdziwych wymiarach:

| # | Atrapa                              | Wysokość |
|---|-------------------------------------|----------|
| 1 | Rynek Starego Miasta, Syrenka       | 5 m      |
| 2 | Pałac Kultury i Nauki               | 237 m    |
| 3 | Empire State Building, z iglicą     | 443 m    |
| 4 | słup kontrolny przy ujściu Amazonki | 1 km     |
| 5 | Mount Everest                       | 8849 m   |

Gdzie jest już prawdziwe miasto, klocki 2 i 3 zastąpiły budynki z mapy.

**Gotowe, gdy:** da się przelecieć od człowieka na Rynku na orbitę i do Nowego Jorku, nic nie drży, jest 60 fps
w 3840x1080, a `--selftest` przechodzi.

**Zmierzone:** 60 kl/s w pełnym ekranie 3840x1080, GPU zajęte średnio przez 11,5 ms, nisko w górach ok. 20 ms w pełnej rozdzielczości, więc automat schodzi tam do ok. 65%.

**Żeby było tanio:** okno, Vulkan, dziennik FPS i napisy pochodzą z `../3d-game`. Kula i atrapy są liczone wprost
dla każdego piksela, bez trójkątów. Od kroku 0.2 kulę zastąpił teren z trójkątów.

### Krok 0.3: powietrze i niebo (zrobiony przed 0.2)

**Powietrze** ma gęstość według wzorca US Standard Atmosphere 1976, a wygląd z niej wynika:

| Wysokość | Gęstość względem morza | Co widać                                                   |
|----------|------------------------|------------------------------------------------------------|
| 0 km     | 100%                   | dal ginie w błękicie po ok. 50 km                          |
| 5 km     | 60%                    | pył zostaje w dole, widać na ponad 400 km                  |
| 12 km    | 25%                    | granatowe niebo, jasny pas nad horyzontem                  |
| 35 km    | 0,7%                   | czerń nad głową, świecąca krawędź planety, pierwsze gwiazdy |
| 100 km   | umowny koniec          | dalej próżnia                                              |

Rozpraszanie na cząsteczkach, pyle i ozonie jest liczone fizycznie, razem z wielokrotnym odbiciem światła. Czerwony
zachód i cień Ziemi wychodzą same. Tablice powstają przy starcie w ułamku sekundy.

**Niebo** to mapa 1,7 mld gwiazd w prawdziwych miejscach. Obraca się razem z godziną, a Słońce stoi tam, gdzie powinno
danego dnia. Gra zaczyna się 21 czerwca 2026 o 11:30 UTC, gdy dzień jest jednocześnie w Warszawie i w Nowym Jorku.

**Świadome oszustwo:** gwiazdy obok oświetlonej Ziemi są dużo jaśniejsze niż naprawdę. Na zdjęciach z orbity zwykle ich
nie widać, ale czarna pustka byłaby prawdziwa i nudna. Są już Księżyc i Mars, innych planet jeszcze nie ma.

### Krok 0.2: teren

**Z mapy** pochodzi kształt: wysokości i dna mórz co ok. 2,4 km dla całego globu. **Generator** dodaje resztę, aż do
60 cm: łagodne fale na równinach, ostre granie w górach. Szorstkość bierze się z nachylenia na mapie.

**Powierzchnia** jest w całości proceduralna: piasek ze zmarszczkami i wydmami, skały na stromiznach, śnieg według
wysokości i szerokości geograficznej, woda poniżej poziomu morza. Kratka zniknęła i nikt za nią nie tęskni.

**Góry** mają żleby biegnące w dół zboczy, warstwowaną skałę na ścianach, piarg pod nimi i osady w dolinach. Śnieg zsuwa się
ze stromizn. Rzucają **prawdziwe cienie**, także na dziesiątki kilometrów i z półcieniem, który rośnie z odległością.
Najlepiej widać je przy niskim Słońcu: klawisz `5`, potem przytrzymaj `]`.

**Bieguny.** Śnieg i lód morski mają poszarpane granice i zależą od pory roku: w grudniu śnieg schodzi na północy nisko,
latem cofa się w góry i na Grenlandię. To wzór, a nie pomiar pokrywy z konkretnego dnia.

**Oko** przyzwyczaja się do jasności. Dopóki w kadrze jest coś jasnego, niebo jest czarne; gdy patrzysz tylko w ciemność,
po ok. 2 sekundach wychodzą gwiazdy i Droga Mleczna. Do jasnego wracasz szybciej.

**Znane uproszczenia:**

- szczyty są niższe niż naprawdę (okolice Everestu: ok. 7700 m), bo mapa uśrednia kwadraty 2,4 km;
- lądy poniżej poziomu morza (np. Holandia) są płaskie, dokładnie na jego poziomie;
- są tylko duże jeziora i najszersze rzeki, a cień gór kładzie się na gruncie, ale nie w powietrzu;
- dno morza jest w danych, ale nie da się jeszcze zanurkować.

### Pokrycie terenu

Mapa ESA WorldCover mówi, ile w każdym kwadracie 2,4 km jest lasu, krzewów, trawy, upraw, zabudowy, wody, lodu i gołego
gruntu. Generator układa z tego płaty lasu, mozaikę pól z miedzami, łąki, sawannę, tundrę i jeziora. Udziały zgadzają się
z mapą, ale dokładny kształt konkretnego pola czy lasu jest wymyślony. Pustynia jest już tylko tam, gdzie jest naprawdę.

### Nagrywanie lotu

Gra zapisuje każdy lot do `logs/lot-*.bin`: położenie kamery, czas gry i czasy klatek, bez obrazu i bez klawiszy. Zostaje
ostatnich 10 lotów, tylko na tym dysku. Zobaczysz coś dziwnego: naciśnij `P`, a potem:

    ./build/wszechswiat --replay ostatni                            # obejrzyj lot jeszcze raz
    ./build/wszechswiat --replay ostatni --bench                    # zaznaczone błędy, zgubione klatki, czasy GPU na tej trasie
    ./build/wszechswiat --replay ostatni --shots /tmp/lot --every 2 # klatka co 2 s i każda zaznaczona

### Drzewa

Rosną na całym świecie tam, gdzie mapa pokazuje las, a pojedyncze także na łąkach, miedzach i w miastach. Nie ma ani
jednego gotowego modelu: pień, gałęzie, liście i kora powstają ze wzorów. W każdej kratce 9,5 m stoi najwyżej jedno drzewo,
wylosowane z jej numeru, więc ten sam las czeka na swoim miejscu, choć nigdzie nie jest zapisany.

- **Gatunki według klimatu:** świerki na północy i w górach, brzozy i inne liściaste w strefie umiarkowanej, wysoka dżungla
  i drzewa tropikalne, akacje na sawannie. Przy tundrze karłowacieją, na stromych ścianach nie rosną.
- **Budowa:** liściaste mają osobne konary z własnymi kopułami liści i prześwitami między nimi, świerki piętra gałęzi z igłami.
  Liście prześwitują pod słońce i lekko połyskują.
- **Bez widocznej granicy:** z bliska liście, dalej proste bryły, od 2 do 10 km kępy po kilkanaście drzew, a potem sam grunt
  w tej samej, zmierzonej barwie. Każde drzewo znika w innej odległości.
- **Czego brak:** krzewów i runa, pór roku, śniegu na gałęziach oraz kolizji, więc przez pień da się przelecieć. To typy drzew,
  a nie prawdziwy skład gatunkowy danego lasu.

### Budynki

| Gdzie | Skąd | Ile |
|---|---|---|
| Warszawa, 12 x 12 km | obrysy, wysokości, ulice, parki i woda z OpenStreetMap | 65 589 budynków |
| Nowy Jork, 12 x 12 km | to samo | 142 281 budynków |
| reszta świata | wymyślone tam, gdzie WorldCover pokazuje zabudowę | ile się zmieści do 16 km od kamery |

- **Z mapy** pochodzi bryła i jej miejsce. Okna, kolory, sklepy na parterze i kształt dachu dodaje generator. Wyjątkiem
  jest Starówka, zrobiona według zdjęć (niżej). Gdy mapa nie zna wysokości, też jest zgadywana.
- **Wymyślone miasta** mają kwartały, podwórza, ulice z chodnikami i wieżowce tylko w sercu największych; na przedmieściach
  i wsiach stoją domy z ogrodami. Układ ulic to siatka, wszędzie podobna: Paryż wygląda dziś jak jego kuzyn z Ohio.
- **Bez widocznej granicy:** do ok. 5 km pojedyncze domy, dalej do 16 km całe kwartały, a potem grunt w podobnej barwie.
- **Noc:** świecą okna, wystawy i latarnie, a z orbity całe miasta.
- **Koniec papieru:** okna są wgłębione, a za szybą widać pokój, zasłony i meble (liczone wzorem, bez dodatkowych trójkątów).
  Są cegły, dachówki, blacha, zacieki, loggie, gzymsy rzucające cień, kominy i klimatyzatory.
- **Miarki:** latarnie i zaparkowane samochody w prawdziwych wymiarach stoją przy krawężnikach, do ok. 0,5–0,8 km od kamery.
- **Starówka według zdjęć** (`src/oldtown.hpp`): 39 kamienic czterech stron Rynku po kolei, z prawdziwą liczbą osi i pięter, barwą,
  portalami, lukarnami i nadbudówkami. Do tego Syrenka, bruk w łukach, parasole, Kolumna Zygmunta, Zamek z zegarem, który
  chodzi, katedra, wieża jezuitów i Barbakan. Pozostałe kamienice Starego Miasta są tego samego typu, ale wymyślone.
- **Ludzie:** ok. 600 osób na Rynku, Placu Zamkowym i w uliczkach. Spacerują (często parami), rozmawiają w grupkach, siedzą
  w ogródkach, patrzą w telefony i fotografują Syrenkę. Omijają się nawzajem i Ciebie, czasem zerkną. Klawisz `L` ich chowa.
  - **Ciała i ruchy** to gotowe modele [Microsoft Rocketbox](https://github.com/microsoft/Microsoft-Rocketbox) (MIT): 33 dorosłych i 4 dzieci, 52 nagrane
    ruchy (chód, stanie, rozmowa, siedzenie, telefon, aparat). Każda postać ma 4 stopnie dokładności: od ok. 9 tys. trójkątów do 480.
    Ubrania dostają losowy odcień, żeby powtórki mniej rzucały się w oczy. Wcześniejsze ciała ze wzorów odpadły: twarze straszyły.
  - **Jak w Hitmanie:** zasady pochodzą z prezentacji o jego tłumach (źródła niżej): prosta symulacja dla wszystkich na siatce komórek,
    własna poza tylko dla widocznych, zwalnianie zamiast skręcania, drobne różnice wzrostu i podmienione barwy ubrań.
  - **Koszt:** 1200 osób to ok. 1,4 ms procesora i 0,4 ms karty.
- **Brud i woda** (`shaders/grime.glsl`, `terrain.frag`, `scene.comp`): kałuże stoją tam, gdzie grunt jest niżej, i odbijają gotowy obraz klatki:
  kamienice, ludzi, niebo z chmurami. Wokół nich jest osad, w fugach i przy krawężnikach błoto. Na murach sadza pod okapami, zacieki, wilgoć
  ciągnąca od ziemi, rozbryzgi błota i co czwarty dom z odpadającym tynkiem; do tego brudne auta, dachy, parasole i buty. Pustynie zostają suche.
  Koszt na Rynku: ok. 2 ms. Odbicie zna tylko to, co widać w kadrze, więc przy jego brzegach bywa niedokładne.
- **Trawniki i chodniki** (`shaders/verge.comp`): w miastach z mapy zieleń leży 14 cm nad chodnikiem za kamiennym murkiem, a jezdnia 12 cm pod nim,
  za krawężnikiem. Trawnik to ziemia z łysymi miejscami, a na niej prawdziwe źdźbła, babka i mniszki (do 48 m od kamery, także na dzikich łąkach).
  Płyty chodnikowe są pochylone każda po swojemu, mają stępione brzegi i pęknięcia. Miasta wymyślone murków jeszcze nie mają.
- **Drzewa** (`src/growth.hpp`) rosną przy starcie: 20 szkieletów w 8 gatunkach (dąb, lipa, brzoza, świerk, sosna, drzewo dżungli, akacja, krzak).
  Liściaste i sosny powstają przez kolonizację przestrzeni, świerki z okółków; liście siedzą na prawdziwych gałązkach. Każde drzewo
  w świecie to jeden z nich obrócony, odbity i przeskalowany po swojemu. Od ok. 35 m wchodzi uproszczona wersja tego samego szkieletu.
- **Materiały** (`shaders/fabric.glsl`): płótno ze szwami, fałdami, zaciekami i splotem, deski ze słojami i sękami, brąz z patyną, malowane żeliwo z rdzą,
  granit i piaskowiec. Wzór leży w bryle, więc się nie rozciąga, a każdy przedmiot ma własny.
- **Studzienki:** włazy na jezdniach i placach, kratki przy krawężnikach; w ich pobliżu woda spływa, więc kałuże są mniejsze.
- **Krzaki i elewacje:** doszły krzaki w parkach, lasach i donicach. Kamienice
  Starego Miasta mają prawdziwe parapety, opaski, gzymsy i ząbki zamiast samego rysunku.
- **Obraz jak w `3d-game`:** cztery rzeczy przeniesione z tamtego projektu.
  - **Światło z promieni** (`src/rays.hpp`, `rays.comp`): zasłonięcie nieba i światło odbite od ścian, bruku, drzew, ludzi i aut, z uśrednianiem i filtrem.
    Działa w miastach z mapy do 500 m wysokości i kosztuje ok. 1 ms. Liście i dzicz zostają przy przybliżeniu.
  - **Rekonstrukcja** (`taa.comp`): klatka liczy się w ok. 80% rozdzielczości, a brakujące piksele przychodzą z kolejnych klatek.
  - **Krzywa filmowa AgX** (`final.comp`) zamiast prostej krzywej z nasyceniem.
  - **Skany powierzchni** (`scan.glsl`): tynk, cegła, dachówka, beton, asfalt, ziemia, kora, deski. Dają mikrostrukturę; kształt, układ i barwę nadal liczy generator.
- **Auta** (`car.vert/frag`): hatchback, Prius i rzadko SUV z gotowych modeli, w dziesięciu lakierach. Dalej niż 200 m stoją dawne bryły.
- **Syrenka** (`tools/statue_blender.py`): wolnego skanu pomnika z Rynku nie ma, więc rzeźbi ją Blender według zdjęć: ciało z Rocketbox w pozie z pomnika,
  uda i ogon w łuskach, tarcza, szabla i fale, zlane w jedną bryłę.
- **Okna z reguł:** kształt, podział, stolarka, odcień i brud szyb zależą od budynku, piętra i lokalu; nad sklepami szyldy, na ścianach balkony, rynny, klimatyzatory i kable.
- **Krzywe mury:** karta dzieli bliskie ściany na odcinki po ok. pół metra i wygina je o kilka–kilkanaście centymetrów (`wall.tesc`, `wall.tese`).
- **Życie na ulicach:** do 90 aut w ruchu i 130 przechodniów wokół gracza, śmieci, kosze, znaki, wiaty, sygnalizatory; odgłosy miasta i lasu liczone na żywo. Skąd pomysły: `OZYWIANIE.md`.
- **Lot ręczny między planetami:** z dala od Ziemi statek nie kręci się razem z nią, więc wycelowany w Marsa naprawdę do niego dolatuje, a mysz obraca kamerę swobodnie, bez poziomu. Przy planecie kadr sam się prostuje.
- **Trasa W-Z:** biegnie tunelem pod placem Zamkowym, jak naprawdę; auta wjeżdżają do środka. Wnętrze jest na razie obrazem: przejść się przez nie nie da.
- **Budynki stoją na ziemi:** części opisane w mapie jako uniesione, a bez niczego pod spodem, sięgają teraz gruntu albo dachu niżej.
- **Okolice miast:** przedmieścia zamiast ściany lasu, a rzeki i arterie z OpenStreetMap biegną dalej (`python3 -P tools/fetch_around.py`, 15 MB, ok. 2 minuty).
- **Jowisz** (`Tab`, aż pokaże się Jowisz, potem cyfra): na prawdziwej orbicie, 1:1, spłaszczony, z obrotem w 9 h 55 min. Barwa z mapy sondy Cassini (szczegół 120 km), drobniejsze wiry dopisuje generator; pasy płyną z różnymi prędkościami, Plama obraca się raz na 6 dni, a na biegunach krążą cyklony jak na zdjęciach z Juno. Nad Jowiszem przytrzymane `]` włącza film poklatkowy, jedną klatkę na obrót planety: światło stoi, a chmury płyną, sekunda to pół doby. Bez dopalacza się spada. Pod chmury można zejść aż do środka planety; analiza jest w [JOWISZ.md](JOWISZ.md).
- **Chmury Jowisza** (najlepiej „Równik, nad morzem chmur” albo „Ściana Wielkiej Czerwonej Plamy”, potem lewy Ctrl): trzy piętra bryłowatych chmur. Od góry biały amoniak (ok. +1 do +20 km), rdzawy wodorosiarczek amonu (−13 do −25 km) i woda (−49 do −67 km), z której wyrastają kolosy burzowe wysokie na ponad 70 km. Między piętrami jest czysty wodór. Błyskawice biją co kilka sekund, a z nocnej strony widać je z orbity; grom dochodzi po czasie zależnym od odległości (950 m/s w wodorze). W górnych chmurach szron na wizjerze i śnieg amoniakowy, w wodnych deszcz i krople, w każdej chmurze wstrząsy. Światło gaśnie w brudną zieleń, od ok. 200 km pod poziomem 1 bara jest czarno. Napis mówi, w której warstwie jesteś. `--flash` pokazuje błyskawice na zdjęciach.
- **Głąb Jowisza** (lista miejsc 7 i 8 albo po prostu spadaj): pod chmurami gaśnie ostatnie światło, od ok. 300 km gaz rozgrzany ściskaniem zaczyna świecić sam: wiśniowo, pomarańczowo, a przy 10 tys. barów biało. Barwę daje wzór na promieniowanie ciała doskonale czarnego, rysunek chłodne smugi opadające między gorącymi słupami oraz mgły chlorku potasu, siarczku sodu i krzemianów. Od ok. 200 barów pęka szyba i trzeszczy kadłub, a ramka wizjera się rozżarza; po powrocie szyba się zrasta. Umowności: pole ochronne pozwala spadać kilka km/s (inaczej lot trwałby godziny), skala jasności żaru jest ściśnięta, a piętro krzemianów przybliżone.
- **Środek Jowisza** (lista miejsc 9 i 0): od 1500 km uczciwy widok to biała mgła, a potem nic, więc wizjer przechodzi na **obraz z czujników** i mówi o tym wprost. Barwy są umowne: bursztyn i błękit to gorące i chłodne prądy, rtęciowe lustro na ok. 10 tys. km to wodór stający się metalem, złote smugi to deszcz helu, seledynowe łuki to linie pola magnetycznego, a złoty pył to rozmyte jądro. Ciążenie rośnie do 34 m/s², a w środku znika: statek zawisa, a kamera obraca się swobodnie jak w kosmosie. Spada się naprawdę ponad pół godziny, dlatego głęboko zegar statku przyspiesza do dwunastu razy (napis „czas x12”). Wrócić można z dopalaczem. Ciśnienie, temperatura i ciążenie pochodzą z prostego modelu (politropa n = 1), a wzory prądów i linii pola są wymyślone na podstawie opisów, nie z symulacji.
- **Io i Europa** (`Tab` do właściwego świata, potem cyfra): dwa księżyce Jowisza z lądowaniem. Krążą po prawdziwych orbitach (zgodność z przykładem z książki Meeusa do 0,04 promienia Jowisza) i są zwrócone do niego zawsze tą samą stroną, więc Jowisz wisi na ich niebie nieruchomo i zmienia tylko fazę. Noc rozjaśnia jego odbite światło, a raz na obieg zdarza się zaćmienie. Na chmurach Jowisza widać cienie obu księżyców. **Io**: siarkowe równiny, góry do 17 km, jeziora i potoki lawy świecące w nocy, siedem pióropuszy o wysokości od 90 do 350 km. **Europa**: popękany lód, podwójne grzbiety, chaos Conamara, krater Pwyll i jeden niepotwierdzony gejzer. Barwa i położenia pochodzą z map USGS i spisu nazw IAU, ale **wysokości są odtworzone**, bo globalnych pomiarów w tych źródłach nie ma. Pióropusze czynne są w grze wszystkie naraz. Powietrza prawie tam nie ma (Io: miliardowe części ziemskiego, Europa jeszcze sto razy mniej), dlatego widać tylko zorzę na krawędzi tarczy, najsilniej w zaćmieniu, oraz opary nad kalderami; opary i lekka mgiełka są **celowo podbite**, bo bez nich nie czuć odległości. Jezioro Loki ma 200 km, wyspy po 2,5–4,5 km i skorupę gładką jak obsydian, zgodnie z pomiarami sondy Juno. `Shift` i cyfra przenosi na oba księżyce w najbliższy poranek (przesuwa datę do kilku dni).
- **Wielka Czerwona Plama z bliska** (Jowisz, miejsce 3): nie trąba powietrzna, tylko płaski wir wysokiego ciśnienia szerszy od Ziemi. Wokół leży rów z rzadszymi chmurami, a za nim wyrasta piętrowa, wirująca ściana; im bliżej, tym głośniejszy ryk i mocniejsze wstrząsy, w samym środku robi się cicho.
  Według danych: szerokość, kierunek obrotu, wiatr ok. 430 km/h, spokojny środek, głębokość do 500 km i piętra jak w torcie weselnym ([Juno](https://www.jpl.nasa.gov/news/nasas-juno-probes-the-depths-of-jupiters-great-red-spot/), [Hubble](https://science.nasa.gov/missions/hubble-space-telescope/hubble-shows-winds-in-jupiters-great-red-spot-are-speeding-up/)).
  Umowne: wysokość ok. 100 km zamiast kilku, chmury ściany pędzą ok. 45 razy za szybko (przy prawdziwych 430 km/h z tej odległości wyglądałyby na nieruchome), a brzmienie ryku jest wymyślone. Środek wysokiego piętra jest daleko za horyzontem i opada tam do zwykłych chmur, żeby dało się nad nim latać.
- **Merkury, Ceres i Enceladus.** Merkury: zmierzone wysokości z sondy MESSENGER, basen Caloris, „pająk” w kraterze Apollodorus i urwisko Enterprise, ślad po tym, że planeta się skurczyła. Ceres: wysokości i jasność z sondy Dawn, białe sole w Occatorze i Ahuna Mons.
  Enceladus: obraz z Cassini, ale wysokości są odtworzone. Z czterech szczelin przy biegunie („tygrysie pasy”) tryska woda z podlodowego oceanu; położenie i wysokość kurtyn są prawdziwe, gęstość podkręcona. Dane pobiera `tools/fetch_planets.py`. Położenia sprawdzone z JPL Horizons.
- **Uran, Neptun i Tryton.** Barwy planet z map Hubble'a (Uran 2025, Neptun 2026), blade i podobne do siebie, jak naprawdę; strony, której Hubble nie widział, dorysowuje równa barwa. Uran leży na boku i ma wąskie pierścienie, ciemne jak węgiel; pierścienie Neptuna są prawie niewidoczne.
  Wnętrza: wodór, pod nim gorący ocean wody z bezładnym polem magnetycznym, niżej spokojne warstwy węgla i małe skalne jądro, według [modelu z Berkeley (2024)](https://news.berkeley.edu/2024/11/25/a-clue-to-what-lies-beneath-the-bland-surfaces-of-uranus-and-neptune/). Deszcz diamentów to osobna hipoteza i tak jest podpisany. Granice i barwy pod chmurami są umowne, masa z tabel zgadza się z masą planet.
  Tryton: zdjęcia Voyagera 2, wysokości odtworzone, północna półkula wymyślona. „Skórka melona” z zagłębieniami jak na [zdjęciach](https://www.jpl.nasa.gov/images/pia12186-tritons-cantaloupe-terrain/) i ciemne [gejzery wysokie na 8 km](https://www.wikiwand.com/en/articles/Geology_of_Triton); dwa mają prawdziwe miejsca (Hili, Mahilani), dwa mniejsze i smugi na czapie są dodane.
- **Wenus i Tytan**: światy pod grubą atmosferą, bez cieni i bez Słońca na niebie. Wenus: wysokości z radaru sondy Magellan, trzy piętra chmur kwasu siarkowego, przy gruncie 92 bary i pomarańczowe 2–3% światła. Powietrze jest ok. 8 razy przejrzystsze niż naprawdę, inaczej nie byłoby widać gór.
  Tytan: obraz i zasięg metanowych mórz z Cassini, ale wysokości są odtworzone ze zdjęć i spisu nazw. Prawdziwe są płaskie morza Krakena i Ligeia, wydmy przy równiku i oderwana warstwa mgły; szczegóły wydm i kamieni są wymyślone. W gęstym powietrzu spada się tam kilka metrów na sekundę.
  Czy wulkany Wenus są dziś czynne, badacze znów się spierają ([Imperial College, kwiecień 2026](https://www.imperial.ac.uk/news/articles/engineering/earth-science/2026/research-casts-doubt-on-claims-of-present-day-volcanism-on-venus/)). Położenia sprawdzone z JPL Horizons.
- **Pluton i Charon** (`Tab`, na końcu listy światów), według sondy New Horizons i badań do sierpnia 2026 r.
  Zmierzone: zdjęcia i wysokości co 300 m dla półkuli widzianej z bliska ([USGS](https://astrogeology.usgs.gov/search/map/pluto_new_horizons_lorri_mvic_global_dem_300m), Schenk i in. 2018), orbity i obrót (błąd wobec JPL Horizons: 14 km dla Charona). Oba ciała pokazują sobie zawsze te same strony, a Słońce stoi teraz 60 stopni na północ od równika.
  Najnowsze badania w grze: ciemne żyły na północy lodowego serca, przez które mógł niedawno wypływać **ciekły azot** ([NASA, sierpień 2026](https://science.nasa.gov/blogs/science-news/2026/08/05/nasas-new-horizons-finds-evidence-of-recent-liquid-on-plutos-surface/); autorzy piszą „możliwe”, nie „odkryte”); **rzednąca atmosfera** ([2026](https://www.space.com/astronomy/pluto/plutos-atmosphere-is-collapsing-as-it-drifts-away-from-the-sun-into-a-deep-freeze), spadek ciśnienia wymaga jeszcze potwierdzenia); **mgła, która chłodzi powietrze**, i metan z Plutona barwiący biegun Charona ([teleskop Webba, 2025](https://www.space.com/astronomy/james-webb-space-telescope/plutos-hazy-skies-are-making-the-dwarf-planet-even-colder-james-webb-space-telescope-finds)). Na Charonie wykryto też [dwutlenek węgla i nadtlenek wodoru](https://www.nature.com/articles/s41467-024-51826-4), ale tego gołym okiem nie widać.
  Domysły: południe poniżej ok. 35 stopni (nikt go nie widział, trwa tam noc polarna), wysokości drugiej półkuli, barwy (mozaika jest czarno-biała), ostrza lodu na Tartarus Dorsa i warstwy mgły, które są podkręcone. Na Charonie są góry nazwane imionami Kubricka i Clarke'a. Dane pobiera `tools/fetch_pluto.py`.
- **Saturn z pierścieniami i Japet** (`Tab` do Saturna albo Japeta). Od całej tarczy przez lot nad pierścieniami i w środku pierścienia A, między bryłami lodu, po chmury z pierścieniami na niebie, żar, deszcz helu i środek planety.
  Z danych: pasy z map Hubble'a (program [OPAL](https://archive.stsci.edu/hlsp/opal), 2018 i 2025), przezroczystość pierścieni co 10 km z zakrycia gwiazdy przez Cassini ([PDS, COUVIS_8001](https://pds-rings.seti.org/holdings/volumes/COUVIS_8xxx/COUVIS_8001/)), orbity (sprawdzone z JPL Horizons), cienie planety i pierścieni. Od równonocy w 2025 r. Słońce świeci na pierścienie od południa, a na północy zaczęła się noc polarna.
  Umowne: barwy pierścieni i nieba nad chmurami, rowki drobniejsze niż 8 km, kształt brył. Statek krąży razem z pierścieniem, inaczej bryły mijałyby go z prędkością kilkunastu km/s. Wnętrze to przybliżenie modeli: warstwy są dwa razy grubsze niż na Jowiszu, bo ciążenie jest słabsze.
  Japet: mozaika [USGS](https://astrogeology.usgs.gov/search/map/iapetus_cassini_voyager_global_mosaic_803m); ciemna i jasna półkula, grań na równiku i głębokości kraterów są odtworzone, bo mapa ma wyrównaną jasność i nie zna wysokości. Dane pobiera `tools/fetch_saturn.py`.
- **Dwa Monolity** z „2001: Odysei kosmicznej”. W [powieści](https://en.wikipedia.org/wiki/2001:_A_Space_Odyssey_(novel)) stoi na Japecie (ok. 2 km wysokości, pośrodku białego owalu), a w filmie wykopano go w kraterze Tycho na Księżycu (3,4 m). Są oba. Na liście miejsc ich nie ma, ale „Oko Japeta” patrzy we właściwą stronę. Z bliska widać w nim gwiazdy.
- **Słońce** (`Tab` do Słońca, potem cyfra): prawdziwa wielkość (promień 695 700 km, 109 razy ziemski) i lot od korony aż do jądra. `Shift` z `4` stawia nad granulami, `F` wyłącza zawis i zaczyna się spadanie; do środka jest ok. 6 minut.
  Kolejno: korona, chromosfera ze spikulami, fotosfera z granulami i plamami, strefa konwekcji (do 200 tys. km), tachoklina, strefa promienista i jądro (ostatnia ćwiartka promienia).
  Według danych: wymiary, granice warstw, temperatura, gęstość, ciśnienie i ciążenie (najsilniejsze, ok. 240 razy ziemskie, w jednej piątej promienia); tabela waży 0,996 masy Słońca. Wartości to zaokrąglony standardowy model Słońca, opis warstw wg [NASA](https://solarscience.msfc.nasa.gov/interior.shtml) i [ESA](https://www.esa.int/ESA_Multimedia/Images/2019/10/Anatomy_of_our_Sun).
  Umowne: barwy (naprawdę wszystko byłoby oślepiająco białe), tempo (granula żyje ok. 10 sekund zamiast kilkunastu minut, rozbłysk co półtorej minuty), położenie plam, bardzo jasna korona oraz cały widok wnętrza: plazma jest nieprzezroczysta, więc to „obraz z czujników”. Iskry to błądzące fotony, a zielonkawe kreski w jądrze to neutrina. Dźwięk jest wymyślony, a statek chroni pole siłowe, bo nic innego by nie pomogło.
- **Szyldy sklepów** mają prawdziwe słowa zamiast losowych kresek: w Polsce polskie, w krajach anglojęzycznych angielskie, gdzie indziej takie, które rozumie się prawie wszędzie. Listę zmienia się w `tools/szyldy.py`.
- **Ganimedes i Kallisto** (`Tab` do właściwego świata, potem cyfra): dwa dalsze księżyce Jowisza, też z lądowaniem. Ganimedes ma jasny lód pocięty równoległymi bruzdami, stare ciemne pustkowia i jako jedyny księżyc własne pole magnetyczne, więc zorza układa się w owale wokół biegunów. Kallisto jest ciemna i podziurawiona kraterami, ma pierścienie Valhalli oraz pola lodowych iglic wysokich do ok. 100 m, które sfotografował Galileo. Barwy pochodzą z map USGS, a wysokości są **odtworzone** z mapy i spisu kraterów, bo globalnych pomiarów nie ma; drobne bruzdy i miejsca iglic są wymyślone. `Shift` z cyfrą trafia w niskie Słońce, a „Jowisz nad horyzontem” w popołudnie, bo poranek jest tam zawsze zaćmieniem. Położenie wszystkich czterech księżyców zgadza się z przykładem Meeusa do 0,04 promienia Jowisza.
- **Mars** (klawisze F5–F9): na prawdziwej orbicie, 1:1, z powietrzem pełnym pyłu (karmelowe niebo, niebieski zachód). Wysokości z sondy Mars Global Surveyor, dokładniej: Olympus Mons, Valles
  Marineris i krater Gale (200 m), Jezero (20 m), okolice Curiosity i częściowo Perseverance (1 m). Oba łaziki stoją tam, gdzie NASA podała ich położenie w dniu pobrania danych.
- **Księżyc** (klawisze 6–9): na prawdziwej orbicie, z fazami i libracją, 1:1. Wysokości z laserowego wysokościomierza sondy LRO (co 474 m), barwa z jej zdjęć, a na sześciu
  lądowiskach Apollo teren co 2–5 m. Kratery od ok. 1,5 km są prawdziwe, mniejsze (poza lądowiskami) wymyśla generator. Na miejscu stoją dolne człony lądowników, łaziki, flagi, stacje ALSEP i ślady stóp.
- **Zatarte granice:** brzeg mapy miasta jest postrzępiony, zabudowa przechodzi z kwartałów w domy z ogrodami i puste działki, a las zaczyna się od pojedynczych, niższych drzew.
- **Las:** garby i dołki, ściółka z liści, paprocie, jagodziny, powalone pnie i głazy.
- **Miękkie krawędzie:** bryły Starówki i auta mają fazę (bevel), a wypukłe krawędzie do 60 m od kamery są jaśniejsze, jak starte.
- **Dostrojenie do zdjęć:** te same kadry stały obok fotografii, z pomiarem jasności, nasycenia i proporcji barw. Stąd słoneczny
  dzień z obłokami na start, lazurowe zamiast fioletowego nieba, ciemne kręgi w bruku, ciemniejsze dachówki, zacieki i pęknięcia
  tynku, rynny, anteny, markizy, tablice z menu i gołębie.
- **Grunt w miastach** ma oczka 8 m zamiast 2,4 km: jest skarpa wiślana, a woda jest płaska i leży co najmniej 2,6 m pod brzegiem.
  Wcześniej szum robił na rzece pagórki, które zalewały domy i auta.
- **Czego brak:** kolizji (da się wlecieć w ścianę), mostów jako brył, a także
  światła latarni na drzewach. Maszty wieżowców bywają z osobnych kawałków, bo tak są opisane na mapie.

### Chmury

- **Burze w wysokich górach:** zimą zamieć obejmuje całe pasmo, także doliny powyżej ok. 2 km n.p.m., z wichurą, mrozem i świeżym śniegiem na zboczach. Ptaki milczą nocą, w mrozie i w wichurze, a Droga Mleczna widziana z Ziemi to tylko blada smuga.
- **Klimat i pory roku:** gra startuje w dzisiejszej dacie, w południe (`N`: prawdziwa godzina, `[` `]`: czas). Temperatura, wiatr, opad, śnieg i mgła zależą od miejsca, wysokości i daty; wzory zgadzają się ze średnimi z wielolecia do kilku stopni od Amazonii po biegun. Polska jest od jesieni do wiosny szara i mokra, drzewa żółkną i gubią liście, śnieg leży na polach, dachach, świerkach i zaparkowanych autach, a na Evereście zimą wieje 170 km/h. W napisie jest też temperatura odczuwalna. Do prób: `--rain 4 --gust 15`.
- **Pogoda na Marsie:** zapylenie i burze regionalne wynikają z daty i marsjańskiej pory roku. Burzę widać z orbity i z ziemi jako ścianę pyłu, w środku panuje rdzawy półmrok. `Tab` do Marsa i `0` prowadzi przed czoło najbliższej.
- **Wizjer:** w deszczu po szybie płyną zacieki, w burzy pyłowej osiada piach i przybywa rys (po wyjściu znikają), a na mrozie od ramki rośnie szron. Szron topi się od pędu powietrza przy szybkim locie, a w próżni nie powstaje. Obiektyw makiety i tryb bez obiektywu (`K`) mają szybę czystą.
- **Pogodę słychać:** deszcz, wicher, piasek bijący o kadłub, z rzadka trzask wyładowania; śnieg tłumi miasto, a zimą i w deszczu ptaki milkną.
- **Pogoda całego globu:** pas burz przy równiku, suche zwrotniki, fronty i 28 cyklonów, które rodzą się, wędrują i gasną.
  Układy pogody wynikają z samej daty, a pojedyncze obłoki płyną z wiatrem od początku lotu. Przytrzymaj `]` i patrz z orbity.
- **Z bliska** to objętość, nie obrazek: płaska podstawa ok. 1,3 km nad morzem, kłębiaste wierzchołki, burze do 10 km,
  a wyżej cienkie cirrusy. Można przez nie przelecieć, a ich cienie wędrują po ziemi.
- **To nie prognoza:** układy wyglądają wiarygodnie, ale nie odpowiadają prawdziwej pogodzie z danego dnia.
- **Czego brak:** deszczu i błyskawic.

**Automat rozdzielczości** zmniejsza obraz wewnętrzny (do 50%), gdy karta nie nadąża, a napisy zostają ostre. Bieżąca
skala jest obok licznika FPS.

### Światło i obraz

- **Zasłonięcie otoczenia:** kąty, wnęki, okapy i styk domu z ziemią są ciemniejsze, bo dociera tam mniej nieba.
- **Światło odbite** od ulicy ociepla dolne piętra. Pod chmurami światło jest białe, a nie niebieskie.
- **Krzywa jak na kliszy:** głębsze cienie i spokojniejsze kolory. Słońce schowane za domem już nie oślepia.
- **Celowo bez** głębi ostrości i wielkich poświat: robią z miasta makietę (patrz `SKALA.md`).

### Mgła i dal

Powietrze przed kamerą dzielimy na 240x68x80 komórek, coraz dłuższych w głąb, do ponad 60 km. Klawisz `M` przełącza: zwykłe, mocne, brak.

- **Pochłanianie i rozproszenie:** dalekie rzeczy tracą kontrast i jaśnieją do barwy powietrza. Mgła jest gęstsza w dolinach,
  pod chmurami i przy niskim Słońcu, a wiatr niesie ją w nierównych płatach.
- **Snopy i cienie w powietrzu** rzucają domy, drzewa, chmury i góry. Pod pełnym zachmurzeniem mgła świeci bielą.
- **Noc:** nad miastem widać łunę lamp.
- **Rozmycie dali** zależy od ilości powietrza po drodze, a nie od ustawienia ostrości, więc bliski plan jest zawsze ostry
  i miasto nie wygląda jak makieta. Bliskie przedmioty nie rozlewają się na tło. Z wysoka rozmycie zanika.
- **Koszt:** ok. 0,3 ms powietrze i 0,4 ms obiektyw. Klatka i tak jest krótsza niż wcześniej (śr. 10,3 zamiast 11,7 ms), bo
  bliskie piksele liczą powietrze w mniejszej liczbie kroków.

### Obiektyw i spokojny obraz

Klawisz `K` zmienia kamerę: zwykła, nasobna jak w Bodycam (rybie oko, prześwietlone niebo, szum, brudna szybka, kołysanie),
zdjęcie makiety (płytka ostrość na środku kadru) i bez obiektywu. Sztuczki, źródła i plany: `POSTPROCESSING.md`.

Kolejne klatki są uśredniane (`taa.comp`), a listki mniejsze niż piksel przechodzą w równą plamę. W marszu przez las wyraźnie
migocze 0,20% obrazu zamiast 1,64%.

### Lot z masą

Kosmos 10 sekund od ulicy przestaje być daleko. Dlatego działają tu tylko trzy siły: ciąg, opór powietrza i ciążenie.

| Droga                              | Czas                        |
|------------------------------------|-----------------------------|
| z ulicy do granicy kosmosu, 100 km | 186 s, z dopalaczem 130 s   |
| z ulicy na 400 km                  | 320 s                       |
| Warszawa – Nowy Jork autopilotem   | ok. 10 min, z Shiftem 2,5   |

- **Ciążenie:** bez ciągu w górę spadasz, 9,8 m/s w każdej sekundzie. Przy ziemi opór zatrzymuje to na ok. 55 m/s (200 km/h),
  jak u skoczka. Zderzenie z ziemią trzęsie kamerą, ale nie kończy gry.
- **Bariera dźwięku:** opór rośnie tuż przed nią ponad trzykrotnie. Nad morzem nie przebijesz jej nawet z dopalaczem
  (Mach 0,82, z dopalaczem 0,88). Trzeba się wspiąć tam, gdzie powietrze jest rzadkie, albo zanurkować.
- **Po ziemi się chodzi** (5,5 m/s, z Shiftem bieg). Startuje Spacja. `F` włącza zawis, gdy chcesz się rozejrzeć.
- **Daleko od planety** (powyżej 1000 km) ciąg rośnie z prędkością. Bliżej nie, bo wyrzucałby na zawsze poza ciążenie.
- **Autopilot (1–5)** leci łukiem do 400 km: w gęstym powietrzu pod barierą dźwięku, wyżej do ok. 40 km/s. Na szczycie jest
  więc szybszy niż prawdziwa rakieta, inaczej lot trwałby pół godziny. Myszą można się rozglądać, WASD przerywa.
- **Efekty z fizyki:** trzęsienie rosnące przy barierze i cisza za nią, obłok i grom, smugi, ogień przy wejściu w atmosferę.
- **Odgłosy miejsc** to prawdziwe nagrania w pętlach: gwar placu, ulica, ptaki, świerszcze (`python3 -P tools/fetch_sounds.py`, 99 MB, wymaga `gst-launch-1.0`).
- **Tło kosmosu** to nagrania NASA, zwolnione i ściszone: fale radiowe Saturna w pustce, chór pasów radiacyjnych między ok. 1500 a 60 000 km od Ziemi, fale przy Ganimedesie na Księżycu, wiatr z łazika Perseverance na Marsie. Poza wiatrem to fale zamienione na dźwięk.
- **Dźwięk** lotu liczony na żywo (`src/sound.hpp`): wiatr, silnik, grom, uderzenie; w próżni zostaje sam pomruk kadłuba.
- **Porównania** na ekranie: Everest, samoloty pasażerskie, skok Baumgartnera, granica kosmosu, stacja kosmiczna.
- `G` przełącza na dawny szybki podgląd bez fizyki.

### Płynność ruchu

Równe 60 kl/s nie wystarczyły: mysz obracała widok co drugą klatkę, czyli 30 razy na sekundę. Teraz ruch przychodzi
wprost z myszy (XInput2), z ułamkami i lekkim wygładzaniem na ok. 2 klatki. Przy równym ruchu kolejne klatki różnią się
średnio o 0,6 piksela. Klawisze i mysz są odczytywane tuż przed rysowaniem, a prędkość zmienia się płynnie.

### Kod

| Plik                              | Zawartość                                                     |
|-----------------------------------|---------------------------------------------------------------|
| `src/world.hpp`                   | planeta, współrzędne geograficzne, lista atrap                |
| `src/flight.hpp`, `src/ride.hpp`  | szybki podgląd; siły, autopilot, progi wysokości              |
| `src/oldtown.hpp`, `src/crowd.hpp` | Starówka według zdjęć; ludzie: dokąd idą i co robią            |
| `shaders/verge.*`, `grass.*`, `curb.*` | trawa i krawężniki stawiane co klatkę przez kartę         |
| `src/growth.hpp`                  | hodowla szkieletów drzew i ich siatek przy starcie            |
| `src/rays.hpp`, `shaders/rays.*`  | ray tracing: scena, promienie, odszumianie                    |
| `shaders/scan.glsl`, `car.*`      | skany powierzchni, auta                                       |
| `shaders/fabric.glsl`             | płótno, drewno, metal, kamień                                 |
| `shaders/grime.glsl`              | sadza, zacieki, błoto i nierówności tynku                     |
| `src/body.hpp`                    | wczytanie postaci z pliku, składanie póz z nagranych ruchów    |
| `shaders/person.vert`, `person.frag` | zginanie ciała, ubranie, skóra i włosy                      |
| `src/sound.hpp`, `src/audio.cpp`  | dźwięk lotu; odtwarzanie przez miniaudio                      |
| `src/voyage.hpp`, `src/track.hpp` | podróże między światami; nagrywanie i odtwarzanie lotu        |
| `src/moon.hpp`, `src/apollo.hpp`  | tabela światów i wczytywanie ich map; rzeczy na lądowiskach   |
| `src/jupiter.hpp`, `saturn.hpp`, `solar.hpp` | wnętrza olbrzymów i Słońca: ciśnienie, temperatura, ciążenie |
| `src/climate.hpp`, `src/dust.hpp`, `src/life.hpp`, `src/mouse.hpp` | pogoda Ziemi; burze Marsa; ruch uliczny; mysz |
| `shaders/moon.frag`, `mars.frag`, `galilean.frag` | grunt Księżyca, Marsa i pozostałych światów       |
| `shaders/gas.glsl`, `jovecloud.glsl`, `joveglow.glsl`, `jovecore.glsl` | Jowisz i Saturn: tarcza, chmury, żar, wnętrze |
| `shaders/rings.glsl`, `sun.glsl`, `plutohaze.glsl`, `thinair.glsl`, `plume.glsl` | pierścienie, Słońce, mgła Plutona, zorze i opary, pióropusze Io |
| `src/view.hpp`                    | przeliczenie lotu na dane shadera, napisy                     |
| `src/render.hpp`, `src/vk.hpp`    | Vulkan                                                        |
| `src/main.cpp`, `src/options.hpp` | wczytanie danych i wybór trybu; opcje wiersza poleceń         |
| `src/game.hpp`                    | gra w oknie: klawisze, lot, napisy, nagrywanie                |
| `src/offscreen.hpp`, `src/selftest.hpp` | ujęcia, pomiary i dźwięk bez okna; testy bez karty       |
| `src/ambient.hpp`                 | ludzie i auta wokół kamery, nastrój pogody, to, co słychać    |
| `src/font.hpp`, `src/perf.hpp`    | litery, statystyki FPS (z „Biblioteki”)                       |
| `src/atmosphere.hpp`              | gęstość powietrza i tablice rozpraszania                      |
| `src/sky.hpp`, `src/starmap.cpp`  | czas, Słońce, obrót nieba; wczytanie mapy gwiazd              |
| `src/terrain.hpp`                 | wysokość pod stopami, wybór kawałków terenu do narysowania    |
| `shaders/height.glsl`             | wzór na wysokość, wspólny dla C++ i shaderów                  |
| `shaders/terrain.vert`, `.frag`   | siatka terenu; piasek, skały, śnieg, woda                     |
| `shaders/shade.comp`              | cienie gór i zasłonięcie otoczenia, w połowie rozdzielczości  |
| `shaders/trees.comp`, `tree.vert`, `tree.frag` | sadzenie i rysowanie drzew                       |
| `shaders/cover.glsl`              | pokrycie terenu, wspólne dla gruntu i drzew                   |
| `src/city.hpp`                    | wczytanie miast z OpenStreetMap                               |
| `shaders/building.vert`, `.frag`, `facade.glsl` | budynki z mapy; elewacje, dachy, światła w oknach |
| `shaders/houses.comp`, `house.vert` | wymyślone miasta i wsie                                     |
| `shaders/prop.vert`, `props.glsl` | miarki: kominy, klimatyzatory, latarnie, samochody            |
| `shaders/weather.comp`, `noise.comp` | pogoda globu; powtarzalny szum chmur                       |
| `shaders/clouds.glsl`, `cloud.comp`, `cloudmix.comp` | gęstość, rysowanie i uśrednianie chmur     |
| `shaders/air.glsl`, `airlight.comp`, `airsum.comp` | mgła i światło w komórkach powietrza, suma w głąb |
| `shaders/taa.comp`                | uśrednianie klatek w czasie                                   |
| `shaders/glow.comp`, `final.comp` | rozmyte kopie obrazu; obiektyw, rozmycie dali i ruchu, krzywa tonalna |
| `shaders/hud.comp`                | powiększenie obrazu, szum, kompresja i napisy                          |
| `shaders/scene.comp`              | składanie: atrapy, powietrze, gwiazdy, oko, napisy            |

## Scenariusze (moduły opcjonalne)

Rzeczy, które nie należą do gry, siedzą w osobnych katalogach `scenariusze/NAZWA` i są domyślnie wyłączone: **winda kosmiczna** z obręczami na pół nieba i jazdą do 100 tys. km, **pierścień** na orbicie geostacjonarnej widoczny z Warszawy (jedno i drugie widać też z Księżyca) i **Księżyc spadający na Ziemię** oglądany z Rynku. Włącza je klawisz `J` albo `--scenario winda`. Skasowanie katalogu usuwa moduł bez zmian w kodzie. Opis, podział na fizykę i zmyślenie oraz przepis na własny moduł: [scenariusze/README.md](scenariusze/README.md).

## Etapy

| # | Etap                                                               | Gotowe, gdy                                                                                            |
|---|--------------------------------------------------------------------|--------------------------------------------------------------------------------------------------------|
| 0 | Kula w skali 1:1 z prawdziwym zgrubnym reliefem, kamera, atmosfera | lot z orbity na wysokość 2 m bez drgań obrazu i bez cięcia                                             |
| 1 | Kafelki wysokości w locie, ocean                                   | kontynenty poznasz z orbity, a Tatry z doliny; 60 fps na trasie pomiarowej                             |
| 2 | Chmury, pogoda, noc                                                | przelot przez chmurę wygląda dobrze, a zrzut z orbity da się pomylić ze zdjęciem                       |
| 3 | Budynki, ulice, lasy i pola z mapy                                 | lądujesz w dowolnym mieście i zgadza się układ ulic, a poza miastem nie ma pustej zielonej płaszczyzny |
| 4 | Starówka, potem Manhattan i Amazonka                               | ktoś, kto zna miejsce, rozpozna je bez podpisu                                                         |
| 5 | Kopanie, przekrój, dzikie miejsca                                  | przewiercasz się, skąd chcesz, i wracasz; stoisz na dnie rowu i w wulkanie                             |
| 6 | Układ Słoneczny                                                    | z Ziemi na Marsa bez ekranu ładowania                                                                  |
| 7 | Galaktyka                                                          | z Układu Słonecznego do innej gwiazdy; bliskie gwiazdy z katalogu, reszta generowana                   |
| 8 | Relatywistyka                                                      | patrz niżej                                                                                            |

**Etapy 0–5 to „Ziemia 1.0”.** Etapów 6–8 mieliśmy nie zaczynać wcześniej, choćby bardzo kusiło. Kusiło: etap 6 jest w dużej części
gotowy dla wszystkich planet (z większych księżyców brakuje m.in. Rei, Dione, Tetydy i księżyców Urana), a etapy 1 i 5 czekają. Kopanie jest dość niezależne i może wskoczyć wcześniej, w nagrodę.

## Ile to potrwa

W jednostkach Claude'a, bo osobomiesiące by nas zasmuciły. Tokeny obejmują kod, myślenie i poprawki;
przelicznik to ok. 7,25 s na 1000 tokenów.

| Etap                           | Tokeny              | Samo pisanie          |
|--------------------------------|---------------------|-----------------------|
| 0. Kula, kamera, atmosfera     | 100–200 tys.        | 12–24 min             |
| 1. Kafelki wysokości, ocean    | 200–400 tys.        | 24–48 min             |
| 2. Chmury, pogoda, noc         | 200–400 tys.        | 24–48 min             |
| 3. Budynki, ulice, lasy z mapy | 150–300 tys.        | 18–36 min             |
| 4. Trzy miejsca                | 150–300 tys.        | 18–36 min             |
| 5. Kopanie i dzikie miejsca    | 150–300 tys.        | 18–36 min             |
| **Ziemia 1.0**                 | **ok. 1–1,9 mln**   | **ok. 1,9–3,8 godz.** |
| 6. Układ Słoneczny             | 150–300 tys.        | 18–36 min             |
| 7. Galaktyka                   | 150–300 tys.        | 18–36 min             |
| 8. Relatywistyka               | 100–200 tys.        | 12–24 min             |
| **Wszystko**                   | **ok. 1,4–2,7 mln** | **ok. 2,7–5,4 godz.** |

Etapy 3 i 4 są o połowę tańsze niż w pierwszej wersji planu, bo układ miast bierzemy z map.

To zgrubny szacunek, nie obietnica. Jedyny punkt odniesienia: cała „Biblioteka” to ok. 200 KB kodu, a tu
będzie go więcej. Po etapie 0 porównamy tabelę z rzeczywistością i poprawimy to, co bardziej się skompromituje.

**Czego tabela nie liczy,** a co wydłuży prawdziwy czas: kompilacji, pobierania danych, pomiarów na GPU
oraz oglądania efektów przez człowieka i zdania „a może by jeszcze…”. To ostatnie jest nieograniczone z góry.

## Scope creep, edycja kosmiczna

Szkic, żeby nie zamknąć sobie drogi. Nie plan pracy.

- **Układ Słoneczny:** prawdziwe odległości, więc głównie pustka. Światło ze Słońca leci do Ziemi ponad
  8 minut, a prędkość lotu trzeba będzie skalować jeszcze bezczelniej niż nad Ziemią.
- **Galaktyka:** setki miliardów gwiazd, a mapa zna tylko ułamek. Resztę trzeba wymyślić. Każda gwiazda powstaje dopiero,
  gdy ktoś na nią spojrzy.
- **Relatywistyka:** aberracja, przesunięcie Dopplera, skupienie światła z przodu, dylatacja czasu. Efekty
  liczone z prawdziwych wzorów, włączane osobno od „magicznego” napędu, bo jedno wyklucza drugie.
  - Przy 0,99c Warszawa–Nowy Jork trwa 23 ms, półtorej klatki. Zwiedzanie będzie pobieżne.
  - Dlatego przyda się suwak **spowalniający światło**. Przy c = 100 km/h relatywistykę widać na rowerze.
  - Czarna dziura z soczewkowaniem grawitacyjnym. Nikt o nią nie prosił, ale wszyscy wiemy.
- **Obserwowalny Wszechświat:** nie. (Zobaczymy).

## Największe ryzyka

1. **Średnie odległości.** Z orbity i z bliska da się wyglądać dobrze; najtrudniej jest na 1–20 km, gdzie las
   to już nie drzewa, a jeszcze nie kolor.
2. **Widoczna powtarzalność.** Generator, który zna trzy rodzaje domów, zdradzi się w pierwszej minucie.
3. **Koszt chmur i atmosfery** przy 3840x1080. Objętości są drogie, a ekran szeroki.
4. **Rozpoznawalność miejsc.** Mapa daje obrys i wysokość, ale nie fasadę Zamku Królewskiego. Najważniejsze
   budowle trzeba dopracować osobno.
5. **Nierówne mapy.** Manhattan jest opisany co do hydrantu, a wiele miejsc świata wcale.
6. **Zakres.** Patrz: cały ten dokument.

Jak sprawić, żeby to wszystko wyglądało na ogromne, a nie na makietę: [SKALA.md](SKALA.md).
Jak powstało zejście do jądra Jowisza: analiza i etapy w [JOWISZ.md](JOWISZ.md).

## Do rozstrzygnięcia później

- Czym latamy: bezcielesną kamerą (na start tak), samolotem czy czymś z kokpitem?
- Czy można wylądować i chodzić?
- Czy jest to gra z celem, czy bardzo drogi wygaszacz ekranu?

## Źródła

**Starówka.** Obrysy: OpenStreetMap. Wysokości Warszawy: numeryczny model terenu GUGiK ([Geoportal](https://www.geoportal.gov.pl/pl/dane/numeryczny-model-terenu-nmt/), usługa WCS), Nowego Jorku: Terrain Tiles (wymagany podpis zależy od regionu: SRTM, USGS).
Barwy, okna, portale i dachy spisane ręcznie ze zdjęć z Wikimedia Commons. Samych zdjęć w grze ani w repozytorium nie ma:
„Rynek Starego Miasta w Warszawie strona Zakrzewskiego 2018”, „Rynek Starego Miasta w Warszawie Strona Barssa 2020”,
„Pomnik Syreny i strona Dekerta Rynek Starego Miasta w Warszawie”, „VarsaviaPiazzaMercatoCittàVecchiaLatoKollataj2”,
„Warsaw Old Town Market Square 10”, „Kolumna Zygmunta III Wazy 2020”, „Royal Castle Warsaw”, „Barbakan w Warszawie - 03”,
„Warszawa Ogrody Zamku Królewskiego (dron)”.

- Wysokości: [ETOPO 2022](https://www.ncei.noaa.gov/products/etopo-global-relief-model), NOAA National Centers for
  Environmental Information, DOI 10.25921/fd45-gt74; wersja z powierzchnią lądolodów, co 1 minutę kątową.
- Pokrycie terenu: © ESA WorldCover project 2021 / zawiera zmodyfikowane dane Copernicus Sentinel (2021), przetworzone przez
  konsorcjum ESA WorldCover; [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/),
  [strona projektu](https://worldcover2021.esa.int/download). Zmiany: pomniejszone i zamienione na udziały klas.
- Budynki, ulice, zieleń i woda w miastach: © autorzy [OpenStreetMap](https://www.openstreetmap.org/copyright), licencja ODbL;
  wycinki z map [Protomaps](https://docs.protomaps.com/basemaps/downloads). Podpis jest też na ekranie gry.
- Ludzie i ich ruchy: [Microsoft Rocketbox Avatar Library](https://github.com/microsoft/Microsoft-Rocketbox), © 2020 Microsoft, licencja MIT
  (treść obok danych: `assets/people/LICENCJA-Rocketbox.md`). M. Gonzalez-Franco i in., Frontiers in Virtual Reality 2020.
- Skany powierzchni: [Poly Haven](https://polyhaven.com) (CC0), lista w `tools/fetch_materials.py`.
- Io i Europa: mozaiki [Io](https://astrogeology.usgs.gov/search/map/io_voyager_galileo_ssi_global_mosaic_1km) i [Europy](https://astrogeology.usgs.gov/search/map/europa_voyager_galileo_ssi_global_mosaic_500m) z sond Voyager i Galileo (USGS Astrogeology) oraz [spis nazw IAU](https://planetarynames.wr.usgs.gov/);
- Ganimedes i Kallisto: mozaiki `Ganymede_Voyager_GalileoSSI_Global_ClrMosaic_1435m` i `Callisto_Voyager_GalileoSSI_global_mosaic_1km` z [USGS](https://planetarymaps.usgs.gov/mosaic/) oraz spis nazw IAU; stałe orbit według Meeusa sprawdzone z [PyMeeus](https://pymeeus.readthedocs.io/en/latest/_modules/pymeeus/JupiterMoons.html);
- Jowisz: [mapa PIA07782](https://science.nasa.gov/photojournal/cassinis-best-maps-of-jupiter-cylindrical-map/), NASA/JPL/Space Science Institute, bez ochrony prawami autorskimi;
- Tło kosmosu: NASA ([Sounds from Beyond](https://www.nasa.gov/sounds-from-beyond/), [Historical Sounds](https://www.nasa.gov/historical-sounds/)), materiały [bez ochrony prawami autorskimi](https://www.nasa.gov/nasa-brand-center/images-and-media/); dokładne pliki i zespoły: `assets/sound/autorzy.txt`;
- Odgłosy: Wikimedia Commons, CC BY-SA 4.0, przycięte i zapętlone (wynik na tej samej licencji): [plac św. Szczepana](https://commons.wikimedia.org/wiki/File:2023-Mai-20_15h35min_Stephansplatz_voller_Gemurmel.wav), [ulica w Wiedniu](https://commons.wikimedia.org/wiki/File:2023-Mai-20_14h34min_Wien_innerer_Lerchenfelder_G%C3%BCrtel_Thaliagasse_drei_Ampelphasen_Verkehr.wav) i [świerszcze](https://commons.wikimedia.org/wiki/File:Audio_H%C3%B6rbild_Grillenzirpen_-_nachts_um_3_im_F%C3%B6hrenwald_M%C3%B6dling.wav) – DrTrumpet, [ptaki](https://commons.wikimedia.org/wiki/File:Atmo_%E2%80%93_V%C3%B6gel,_Stadt.mp3) – Burkhard Mücke;
- Mars: wysokości [MOLA](https://astrogeology.usgs.gov/search/map/mars_mgs_mola_dem_463m) (NASA/USGS), HRSC i MOLA co 200 m (ESA/DLR/FU Berlin, USGS), [krater Gale co 1 m](https://astrogeology.usgs.gov/search/map/mars_msl_gale_merged_dem_1m) i krater Jezero (USGS, NASA/JPL/University of Arizona), barwa z sond Viking (NASA/USGS); położenie łazików: serwis map misji NASA/JPL;
- Łaziki i lądowniki na Marsie: [NASA 3D Resources](https://github.com/nasa/NASA-3D-Resources), domena publiczna.
- Księżyc: [CGI Moon Kit](https://svs.gsfc.nasa.gov/4720) (NASA, LOLA i LROC, domena publiczna); lądowiska: modele LROC NAC DTM i [współrzędne z 2016 r.](https://www.lroc.asu.edu/data/support/downloads/2016_LROC_Coordinates_of_Human_Features.pdf) (NASA/GSFC/Arizona State University);
- Lądownik Apollo: [NASA 3D Resources](https://github.com/nasa/NASA-3D-Resources), domena publiczna; łazik, flaga i aparatura złożone z brył w `tools/fetch_apollo.py`.
- Ciało Syrenki: Microsoft Rocketbox (MIT, jak ludzie); poza według zdjęć z Wikimedia Commons (samych zdjęć w grze nie ma).
- Auta: Open Robotics, [Gazebo Fuel](https://app.gazebosim.org/OpenRobotics/fuel/models) (Hatchback, Prius Hybrid, SUV; CC0).
- Drzewa: A. Runions, B. Lane, P. Prusinkiewicz, [Modeling Trees with a Space Colonization Algorithm](https://www.algorithmicbotany.org/papers/colonization.egwnp2007.pdf), 2007;
  J. Weber, J. Penn, [Creation and Rendering of Realistic Trees](https://courses.cs.duke.edu/fall02/cps124/resources/p119-weber.pdf), 1995; przegląd: Kuth i in., [Real-Time GPU Tree Generation](https://gpuopen.com/download/Real-Time_GPU_Tree_Generation.pdf), 2025.
- Tłumy: Kasper Fauerby (IO Interactive), [Crowds in Hitman: Absolution](https://media.gdcvault.com/gdceurope2012/Presentations/Programming/Kasper_Fauerby_Programming_CrowdsInHitman.pdf), GDC 2012.
- Mapa nieba: [Deep Star Maps 2020](https://svs.gsfc.nasa.gov/4851), NASA/Goddard Space Flight Center Scientific
  Visualization Studio; dane gwiazd: Hipparcos-2, Tycho-2 i Gaia DR2 (ESA/Gaia/DPAC). Strona mapy nie podaje osobnej
  licencji, tylko prośbę o podpis; materiały NASA co do zasady nie są objęte prawem autorskim.
- [tinyexr](https://github.com/syoyo/tinyexr) (BSD), [stb](https://github.com/nothings/stb) (domena publiczna lub MIT), [miniaudio](https://miniaud.io) (domena publiczna lub MIT-0).
- Metody: Bruneton i Neyret 2008, Hillaire 2020 (atmosfera), US Standard Atmosphere 1976 (gęstość).
