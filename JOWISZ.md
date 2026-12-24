# Jowisz: jak pokazać zejście do jądra

Analiza przed budową: co naprawdę jest w środku, co by się tam widziało, co z tego da się pokazać w naszym silniku
i w jakiej kolejności to robić. Numer w nawiasie prowadzi do źródła na końcu.

**Skąd liczby.** Oznaczenie *pomiar* to sonda Galileo albo Juno, *model* to publikacje, *rachunek* to nasze obliczenie:
równowaga hydrostatyczna, gaz doskonały przechodzący w politropę n = 1, temperatura prowadzona przez znane punkty.
Rachunek daje 22 bary na 120 km, a sonda zmierzyła je na 132 km [1][2], więc traktuj go z dokładnością ok. 10% na górze i gorszą w głębi.

**Czego nie widziałem.** Film „Falling Into Jupiter (Simulation)” kanału Stargaze jest na YouTube, a ta strona jest zablokowana
w ustawieniach przeglądarki, z której korzystam. Nie opisuję więc jego ujęć. Z opisów innych osób wiem tylko, że wejście prowadzi przez
Wielką Czerwoną Plamę, potem są chmury, błyskawice i metaliczny wodór.

## W jednym zdaniu

Zejście jest fascynujące nie przez to, co się widzi, tylko przez **zmianę źródła światła**: najpierw świeci Słońce, potem
błyskawice, potem nic, a na końcu zaczyna świecić **sam gaz**.

## Najważniejsze odkrycie: ciemność, a po niej żar

Potocznie: im głębiej, tym ciemniej, aż do końca. To nieprawda. Gaz rozgrzewa się od ściskania i mniej więcej od 800 K widać jego żar.

| Głębokość pod 1 barem | Ciśnienie | Temperatura | Gęstość | Co świeci | Jasność żaru |
|---|---|---|---|---|---|
| −50 km | 0,1 bar | 110 K | | Słońce, czyste niebo | |
| 0 | 1 bar | 166 K | 0,17 kg/m³ | Słońce przez mgłę | |
| 50 km | 5 bar | 270 K | 0,5 | resztki dnia, błyskawice | |
| 120 km (sonda: 132) | 22 bar | 425 K | 1,4 | prawie nic | |
| 230 km | 100 bar | 650 K | 4 | **całkowita ciemność** | 0,00001 cd/m² |
| 310 km | 200 bar | 800 K | 7 | pierwszy, ledwo widoczny żar | 0,006 |
| 430 km | 500 bar | 1030 K | 12 | ciemna czerwień | 5 |
| 560 km | 1 kbar | 1250 K | 19 | czerwień żaru w piecu | 300 (jak ekran monitora) |
| 850 km | 3 kbar | 1700 K | 36 | pomarańcz | 40 tys. |
| 1360 km | 10 kbar | 2300 K | 68 | biel, jak włókno żarówki | 2 mln |
| 10 100 km | 1 Mbar | 6000 K | 700 | jak powierzchnia Słońca | 2 mld |
| ok. 70 000 km | dziesiątki Mbar | ok. 20 000 K | ok. 4000 | błękitna biel | |

Wiersze 0–22 bar opierają się na pomiarach [1][2][3], reszta to rachunek. Temperatury od 1 kbar w dół są przybliżone, bo modele wnętrza różnią się między sobą.

Trzy wnioski dla gry:

1. **Ciemność trwa krótko:** od ok. 100 do 300 km. To czas na dźwięk, błyskawice daleko w górze i niepokój. Nie wolno jej przeciągnąć.
2. **Od ok. 300 km robi się jasno od dołu.** Światło idzie z głębi, więc wszystko jest oświetlone „na odwrót”. Tego nie ma nigdzie indziej w grze.
3. **Od ok. 1500 km uczciwy obraz to biała mgła** w każdą stronę. Wierne oddanie byłoby nudne. Dalej trzeba pokazywać różnice, a nie jasność (niżej: „Uczciwość”).

## Drugie odkrycie: widoczność jest ogromna, a potem znika

Czysty wodór prawie nie rozprasza światła. Przy 1 barze widać przez niego 900 km, przy 22 barach 100 km, przy 1 kbar 8 km, przy 10 kbar 2 km (rachunek,
samo rozpraszanie Rayleigha; chmury i zamglenia skracają to lokalnie).

- **Między warstwami chmur otwierają się puste przestrzenie wielkości krajów.** Podłoga i sufit z chmur, między nimi czyste powietrze i kolumny burz. To będzie najmocniejszy kadr całej podróży.
- Sonda Galileo trafiła w suchą dziurę i **nie znalazła** trzech wyraźnych pięter chmur, których się spodziewano [1]. Gęstość chmur ma więc zależeć od miejsca: w jasnych pasach grube, w ciemnych i w „gorących plamach” dziury aż do dna.

## Podróż w siedmiu aktach

| Akt | Gdzie | Co się dzieje | Skąd wiadomo |
|---|---|---|---|
| **1. Tarcza** | z kosmosu | pasy, Czerwona Plama szeroka na 24–40 tys. km [3], obrót w niecałe 10 godzin, spłaszczenie widoczne gołym okiem (71 492 wobec 66 854 km) | mapa z sondy Cassini [4] |
| **2. Morze chmur** | 0,2–1 bar | białe chmury amoniaku, wieże i cienie: małe obłoki wyrastają 10–20 km ponad pokład, a cień pada na chmury 20–30 km niżej [5]. Wiatr ponad 100 m/s | Juno, Galileo |
| **3. Brązowe piętro** | 1–2 bar | wodorosiarczek amonu: rdza, ochra, brąz; światło żółknie | *model* [3] |
| **4. Burze** | 3–7 bar | chmury wodne, kowadła wysokie na dziesiątki kilometrów, płytkie błyskawice w kroplach amoniaku z wodą, a zamiast gradu „mushballs”: kule z wodno-amoniakalnej brei w lodowej skorupie [6] | Juno |
| **5. Ciemność** | 20–200 bar | gaśnie ostatnie światło, zostają odległe błyski z góry, ciśnienie i huk | *rachunek* |
| **6. Żar** | 200 bar – 100 kbar | czerwień, pomarańcz, biel. Gaz gęstnieje w ciecz bez żadnej powierzchni: nie ma chwili, w której się „ląduje” w oceanie | *rachunek* |
| **7. Metal i jądro** | od ok. 1 Mbar | wodór staje się nieprzezroczysty, a potem lustrzany jak rtęć [7]; deszcz helu mniej więcej między 0,9 a 4–6 Mbar [8]; w środku rozmyte jądro bez brzegu, które może sięgać nawet 60% promienia [8] | *model*, doświadczenia laserowe |

**Jądro nie jest kulą, na której można stanąć.** Według danych z Juno jest rozpuszczone w otoczeniu. Finałem nie powinno być więc lądowanie, tylko **środek planety**:
miejsce, w którym ciążenie spada do zera i nie ma już kierunku „w dół”.

## Uczciwość: gdzie kończy się oko

Prawdziwe światło prowadzi nas do ok. 1500 km, a planeta ma 70 000 km. Są trzy drogi:

| Pomysł | Za | Przeciw |
|---|---|---|
| Biała mgła do końca | prawda | 98% drogi bez obrazu |
| Barwna wyobraźnia (kryształy, ocean z horyzontem) | ładne | nieprawda, a gra ma trzymać się nauki |
| **Wizjer przełącza się na czujniki** (polecam) | prawda i widowisko | trzeba wymyślić czytelny język obrazu |

Polecam trzecią. Przy ok. 10 kbar przyciemnia się szyba (jak maska spawalnicza) i widać **różnice temperatury**: komórki konwekcji, chłodne smugi opadające i gorące słupy wznoszące się.
Przy 1 Mbar światło przestaje przechodzić w ogóle, więc napis mówi wprost: `światło: 0, obraz z przewodności`. Barwę daje wtedy przewodność i pole magnetyczne: linie pola, prądy, krople helu.
Gracz cały czas wie, co jest obrazem, a co pomiarem.

## Tempo

Swobodny spadek nie wystarczy: przy 100 m/s do 22 barów leci się 22 minuty, a do środka 8 dni. Zasada „nie skracaj drogi” też obowiązuje. Rozwiązanie wynika z fizyki:

**Prędkość rośnie razem z wysokością skali**, czyli drogą, na której ciśnienie rośnie *e* razy. Od 0,1 bara do środka jest ok. 20 takich kroków.
Dwa kroki na minutę dają **ok. 10 minut**: mniej więcej 3 na chmury i burze, 2 na ciemność i pierwszy żar, 5 na resztę. Autopilot trzyma to tempo, ręcznie leci się, jak się chce.
Kilometry na liczniku są prawdziwe.

Ciążenie to 25 m/s², a nasz silnik ma 22 (z dopalaczem 38). **Na Jowiszu bez dopalacza się spada.** Nie zmieniałbym tego: to najlepsze możliwe wprowadzenie.

## Jak to narysować

| Co | Technika | Co już mamy | Koszt (szacunek) |
|---|---|---|---|
| Tarcza z kosmosu | mapa Cassini (3601 × 1801, szczegół ok. 120 km [4]) plus wiry z generatora poniżej tej skali; pasy przesuwają się z własnymi prędkościami | mapy ciał, zawijany szum pogody | 1 ms |
| Wiry i pasy | szum przesuwany bezźródłowym polem prędkości, dwie fazy na zmianę | dokładnie tak działa pogoda Ziemi (`weather.comp`) | raz na sekundę |
| Trzy piętra chmur | jeden marsz promienia, trzy gęstości i barwy | `cloud.comp`, burze pyłowe z Marsa | 2–4 ms |
| Puste sale między piętrami | duży krok w czystym gazie, mały w chmurze | przeskakiwanie pustych próbek | wliczone |
| Światło w głębi | tablice powietrza dla Jowisza: H₂ i He, metan i amoniak pochłaniają czerwień (sonda zmierzyła mocne pochłanianie powyżej 600 nm poniżej 3 barów [9]), więc dzień gaśnie w brudną zieleń | `AirTables`, trzecia planeta | bez zmian |
| Błyskawice | punktowe światło wewnątrz chmury, rozbłysk całej bryły, grom z opóźnieniem | brak: nowe, przyda się też na Ziemi | 0,3 ms |
| Żar | ciało doskonale czarne z tablicy barw, gradient dół–góra, adaptacja oka | ekspozycja, AgX | 0,5 ms |
| Komórki konwekcji | szum 3D w skali wysokości skali, próbkowany wzdłuż promienia | tekstura `shapeT` | 1–2 ms |
| Ciekły metal | odbicia od pofalowanych powierzchni o różnej przewodności | odbicia z ekranu | 1–2 ms |
| Wizjer | szron z amoniaku na górze, potem krople, potem żar na krawędziach i **pęknięcia od ciśnienia** | cały mechanizm szyby już działa | 1 ms |
| Dźwięk | wiatr niski i gęsty, grom, trzeszczenie kadłuba, fale radiowe Jowisza z Juno | wicher, piasek, pętle kosmosu | |

Koszt mieści się w budżecie, bo w Jowiszu **nie ma gruntu**: odpada teren, drzewa, miasta i cienie, czyli zwykle 7–9 ms.

## Co w silniku trzeba zmienić

| Przeszkoda | Dlaczego | Rozwiązanie |
|---|---|---|
| Planeta musi mieć mapę wysokości | podróże, etykiety i lista miejsc sprawdzają `terrain` | osobna cecha „da się tam lecieć” |
| Wysokość obcinana do zera | `max(U.h, 0)` w shaderach i `std::max(altitude, 0)` w locie | dla Jowisza głębokość ze znakiem; ciśnienie z tablicy, nie z wykładnika |
| Trzy światy na sztywno | pętle `k < 3`, `other[2]`, `bodies[3]`, `globes[3]`, mapy w jednym buforze | tablice o zmiennej długości: 3 → 8 ciał |
| `float` ma ziarno 8 m przy promieniu 71 000 km | na Ziemi 0,5 m; obraz by drżał | wysokość licz różnicą względem kamery, nie długością wektora od środka |
| Spłaszczona planeta | różnica 4600 km jest widoczna | elipsoida przy rysowaniu tarczy; blisko chmur wystarczy lokalna kula |
| Ciążenie `1/r²` | w środku planety by wybuchło | masa wewnątrz promienia z tablicy: rośnie do ok. 36 m/s², potem spada do zera |
| Zakaz wchodzenia pod powierzchnię | `Ride` stawia statek na gruncie | brak gruntu; granicą jest środek planety |

Pierwsze trzy przydadzą się każdej następnej planecie. Zejście bez dna to też połowa drogi do tunelu przez Ziemię.

## Księżyce

Wszystkie cztery mają gotowe mapy z sond Voyager i Galileo w serwisie USGS [10]: Io, Ganimedes i Kallisto ok. 1 km na piksel, Europa 500 m. Większość jest oznaczona jako domena publiczna
albo bez ograniczeń; warunki trzeba potwierdzić przy pobieraniu każdego pliku. **Pełnych map wysokości nie mają**, więc rzeźbę generujemy z typu terenu.

| Księżyc | Co go wyróżnia | Co budujemy |
|---|---|---|
| **Io** | najbardziej wulkaniczne ciało w Układzie, ponad 200 kalder większych niż 20 km [11] | siarkowe równiny, jeziora lawy, pióropusze widoczne z orbity, Jowisz na pół nieba |
| **Europa** | lód nad oceanem, możliwe gejzery do 160 km [11] | pęknięcia i grzbiety lodu, później nurkowanie pod lód |
| **Ganimedes** | największy księżyc w Układzie, własne pole magnetyczne | bruzdy, stare i młode płaty, zorze; dźwięk z Juno już mamy |
| **Kallisto** | najgęściej pokryta kraterami | kratery z generatora księżycowego |

Pozycje: elementy orbity JPL dla Jowisza (jak przy Marsie), uproszczone wzory Meeusa dla księżyców. Dzięki temu zaćmienia i cienie księżyców na chmurach wypadną wtedy, kiedy naprawdę.

## Etapy

Każdy kończy się działającą grą. Szacunki to tokeny Claude'a i czas pracy razem z testami; bez Twojego sprawdzania.

| Etap | Zawartość | Tokeny | Czas |
|---|---|---|---|
| **J1. Jowisz na niebie** (zrobione) | orbita, tarcza z mapy i wirów, spłaszczenie, przelot, więcej niż trzy światy, głębokość ze znakiem | 80–120 tys. | 35–50 min |
| **J2. Trzy piętra chmur** (zrobione) | akty 2–4: chmury, burze, błyskawice, światło, wiatr, spadanie | 80–110 tys. | 35–50 min |
| **J3. Ciemność i żar** (zrobione) | akty 5–6, pęknięcia i żar na szybie, tempo zejścia | 50–70 tys. | 25–35 min |
| **J4. Metal i środek** (zrobione) | akt 7, obraz z czujników, nieważkość, powrót | 50–80 tys. | 25–40 min |
| **J5. Io i Europa** (zrobione) | dwa księżyce z lądowaniem | 80–110 tys. | 35–50 min |
| **J6. Ganimedes i Kallisto** (zrobione) | dwa następne, prościej, bo mechanizmy już będą | 40–60 tys. | 20–30 min |

Polecam tę kolejność. J1 jest potrzebny do wszystkiego, a J2 to najmocniejszy obraz. Księżyce (J5) nie zależą od J2–J4, więc można je przesunąć zaraz po J1.

## Ryzyka

- **Chmury z bliska.** Mapa ma szczegół 120 km, a statek jest wielkości auta. Sześć rzędów wielkości musi dopisać generator; to najtrudniejsza część J2.
- **Skala.** Na Jowiszu nie ma nic znajomego: ani domu, ani drzewa. Miarką będą cienie, błyskawice, tempo mijania warstw i licznik. Patrz `SKALA.md`.
- **Jednostajność żaru.** Jeśli komórki konwekcji nie zagrają, akt 6 będzie kolorową mgłą. Dlatego J3 jest osobno i łatwo go poprawić.

## Co doszło w J3

Według modeli równowagi chemicznej w głębi są chmury soli: chlorek potasu skrapla się przy ok. 352 barach (967 K), siarczek sodu przy ok. 796 barach (1234 K) [13]. Krzemiany leżą głębiej; ich położenie w grze (ok. 1100 km) jest przybliżone.

## Co doszło w J4

Granice metalu są niepewne: jedne prace podają początek przewodzenia przy ok. 0,5 mln barów (0,9 promienia) [14], inne przejście przy ok. 1 mln barów [15]. W grze lustra leżą na 0,86 promienia (ok. 1 mln barów) i jest ich kilka, bo przejście jest stopniowe. Rozmyte jądro sięga w modelach 60–70% promienia [15]. Tabela wnętrza zsumowana po objętości daje 1,05 masy Jowisza, choć nie była do niej dopasowywana.

## Źródła

1. NASA/JPL, [Galileo Probe suggests planetary science reappraisal](https://www.jpl.nasa.gov/news/galileo-probe-suggests-planetary-science-reappraisal/): koniec pomiarów przy ok. 23 barach i 152 °C, brak trzech pięter chmur.
2. Wikipedia, [Atmosphere of Jupiter](https://en.wikipedia.org/wiki/Atmosphere_of_Jupiter): 132 km pod poziomem 1 bara, 10 barów na 90 km przy ok. 340 K, tropopauza 110 K.
3. Tamże: piętra chmur (amoniak 0,6–0,9 bar, wodorosiarczek 1–2, woda 3–7), wymiary Czerwonej Plamy.
4. NASA, [Cassini's Best Maps of Jupiter, PIA07782](https://science.nasa.gov/photojournal/cassinis-best-maps-of-jupiter-cylindrical-map/).
5. EGU 2024, [How high are Jupiter's clouds?](https://meetingorganizer.copernicus.org/EGU24/EGU24-17351.html), tylko z wyników wyszukiwania.
6. NASA/JPL, [Shallow lightning and mushballs](https://www.jpl.nasa.gov/news/shallow-lightning-and-mushballs-reveal-ammonia-to-nasas-juno-scientists/), tylko z wyników wyszukiwania.
7. LLNL, [NIF reveals how hydrogen becomes metallic](https://lasers.llnl.gov/news/nif-reveals-how-hydrogen-becomes-metallic-giant-planets), tylko z wyników wyszukiwania: próbka najpierw przezroczysta, potem nieprzezroczysta, na końcu lśniąca.
8. Militzer, Hubbard 2024, [Study of Jupiter's Interior](https://arxiv.org/pdf/2401.12166): modele z rozmytym jądrem i warstwą deszczu helu.
9. Sromovsky i in. 1996, [Solar and thermal radiation in Jupiter's atmosphere](https://experts.arizona.edu/en/publications/solar-and-thermal-radiation-in-jupiters-atmosphere-initial-result/), tylko z wyników wyszukiwania.
10. USGS Astrogeology: [Io](https://astrogeology.usgs.gov/search/map/io_voyager_galileo_ssi_global_mosaic_1km), [Europa](https://astrogeology.usgs.gov/search/map/europa_voyager_galileo_ssi_global_mosaic_500m), [Ganimedes](https://astrogeology.usgs.gov/search/map/ganymede_controlled_color_photomosaic_map), [Kallisto](https://astrogeology.usgs.gov/search/map/callisto_galileo_voyager_global_mosaic_1km).
11. NASA: [Jupiter Moons](https://science.nasa.gov/jupiter/jupiter-moons/), [Europa: Facts](https://science.nasa.gov/jupiter/jupiter-moons/europa/europa-facts/), tylko z wyników wyszukiwania.

Rozmiary i masa Jowisza, własności wodoru i wzory promieniowania to wiedza podręcznikowa.
13. [Highly depleted alkali metals in Jupiter's deep atmosphere](https://arxiv.org/pdf/2306.12546), wartości dla składu słonecznego; tylko z wyników wyszukiwania.
14. [Dynamo Jowisza, prezentacja SEDI 2018](https://www.mas.ncl.ac.uk/~nyt27/conference/presentation/sedi18.pdf), tylko z wyników wyszukiwania.
15. [Study of Jupiter's Interior: Comparison of 2, 3, 4, 5, and 6 Layer Models](https://arxiv.org/pdf/2401.12166), tylko z wyników wyszukiwania.
