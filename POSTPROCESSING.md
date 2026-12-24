# Jak sprawić, żeby obraz wyglądał jak nagranie

Kompilacja sztuczek z Bodycam, Unrecord, fotografii makiet i postprocessingu gier, przełożona na nasz silnik.
Bliźniak `SKALA.md`: tamten plik mówi, jak pokazać **wielkość**, ten, jak udawać **kamerę**.

**Skąd to jest.** Numer w nawiasie, np. [3], prowadzi do źródła na końcu. Pozycje bez numeru to ogólna wiedza o kamerach
albo nasze własne pomysły i pomiary. Twórcy Bodycam i Unrecord nie opublikowali dokładnego opisu swojego obrazu, więc to,
co o nich wiemy, pochodzi z artykułów i z patrzenia, a nie z ich kodu.

✔ działa u nas, ◐ działa częściowo, ○ do zrobienia.

## W jednym zdaniu

Oko nie pyta „czy ten dom ma dość trójkątów”, tylko **„czy tak wygląda film z kamery”**. Tanią kamerę znamy z tysięcy
prawdziwych nagrań. Gdy obraz ma jej wady, mózg uznaje go za prawdziwy i sam dopowiada to, czego nie widać.

Dlatego papierowy domek może wyglądać na dwa sposoby:

1. **jak prawdziwy dom na słabym nagraniu**: wady kamery zasłaniają braki modelu;
2. **jak prawdziwe zdjęcie makiety**: model może być papierowy, bo na zdjęciu makiety jest papierowy.

Oba są teraz pod klawiszem `K`.

## Co robią Bodycam i Unrecord

| Sztuczka | Dlaczego działa | U nas |
|---|---|---|
| **Rybie oko** [1][2][4] | gry mają idealnie proste linie, kamera na piersi nigdy | ✔ beczka; `K` |
| **Prześwietlone niebo** i skoki jasności [2][3] | mała matryca nie obejmuje naraz nieba i cienia | ✔ światła obcięte do bieli, szybka automatyka |
| **Szum taniej matrycy** [2] | zasłania zbyt gładkie powierzchnie i ożywia nieruchomy kadr | ✔ rośnie po ciemku |
| **Mocna poświata** wokół jasnych miejsc [2] | brudna szybka i tani obiektyw rozlewają światło | ✔ także smugi po palcach |
| **Ślady kompresji** [2]. Zwiastun w słabej jakości wyglądał prawdziwiej niż w dobrej | film z internetu zawsze jest skompresowany | ✔ rozmyta barwa, kwadraty 8x8 w gładkich polach |
| **Aberracja chromatyczna** [4] | różne barwy załamują się różnie | ✔ tylko przy brzegach |
| **Kołysanie kamery** osobno od rąk [1][4] | obraz przypięty do ciała, a nie do celownika | ✔ oddech, kroki, przechył w skręcie |
| **Stonowane światło** [1] | prawdziwe wnętrza i pochmurne dni są szare | ✔ barwy przygaszone, lekko zielonkawe |
| **Prawie bez napisów** [4] | celownik i liczniki od razu zdradzają grę | ✔ klawisz `H` |
| **Rozmyte twarze** jak w materiałach policyjnych [4] | ukrywa najtrudniejszą rzecz w grafice i pasuje do konwencji | ○ ludzie już są |
| **Kadr z nagrania**, a nie z gry [1] | rozpoznajemy sytuację, zanim zobaczymy szczegóły | ◐ wysokość oczu jest, brakuje rąk i rekwizytów |

## 1. Szkło

| Sztuczka | Szczegóły | Stan |
|---|---|---|
| **Beczka** | rysujemy szerzej (×1,3) i zginamy w ostatnim kroku, więc środek nie traci ostrości | ✔ |
| **Mniej rozciągnięte boki** | na ekranie 32:9 zwykła perspektywa naciąga brzegi; łagodna beczka to prostuje także w zwykłej kamerze | ✔ |
| **Winieta** | liczona do szerokości 16:9, dalej prawie stała, inaczej boki 32:9 są czarne | ✔ |
| **Miękkie brzegi** | tani obiektyw jest ostry tylko w środku | ✔ nasobna |
| **Brud na szybce** | nierówne plamy, widoczne dopiero pod światło | ✔ nasobna |
| **Halacja** | światło odbite od spodu kliszy wraca jako czerwona obwódka | ✔ lekko |
| **Poświata, która oddaje światło** | mieszać, nie dodawać: dodawana rozjaśnia cały obraz i pachnie grą | ✔ |
| **Odbicia w soczewkach** | duszki po drugiej stronie kadru, gdy Słońce jest w polu widzenia | ○ |
| **Krople i mgiełka na szkle** | po deszczu i przy wyjściu z zimna do ciepła | ○ |
| **Oddychanie ostrości** | przy zmianie ostrości kadr lekko się powiększa | ○ |

## 2. Matryca i film

| Sztuczka | Szczegóły | Stan |
|---|---|---|
| **Mały zakres jasności** | obciąć światła, podnieść czernie do ciemnej szarości; prawdziwe nagranie nie ma idealnej czerni | ✔ |
| **Szum zależny od czułości** | w dzień prawie żaden, w nocy gruby i kolorowy | ✔ |
| **Ziarno w cieniach**, nie w światłach | na kliszy i matrycy cień szumi bardziej | ✔ |
| **Barwa mniej dokładna niż jasność** | filmy zapisują kolor rzadziej; krawędzie barw lekko się rozlewają | ✔ nasobna |
| **Zbyt mocne wyostrzenie** z jasną obwódką | robi to elektronika tanich kamer | ✔ nasobna |
| **Migawka toczna** | wiersze czytane po kolei, przy obrocie piony się pochylają [6] | ✔ nasobna |
| **Rozmycie ruchu** z długości migawki | w dzień krótkie, po ciemku dłuższe | ✔ |
| **Dithering przed zapisem** | bez niego niebo ma schodki; opisał to zespół Inside [7] | ✔ |
| **Migotanie świetlówek** i niepełny błysk [6] | paski jasności przy lampach | ○ pasuje do wnętrz |
| **Gorące piksele** | kilka stałych punktów w długiej nocnej ekspozycji | ○ |
| **Automatyczny balans bieli** | po wejściu do wnętrza barwa zmienia się przez sekundę | ○ |

## 3. Ruch kamery

| Sztuczka | Szczegóły | Stan |
|---|---|---|
| **Oddech i krok** | suma kilku wolnych fal, nigdy losowe drgania | ✔ nasobna |
| **Przechył przy skręcie** | ciało pochyla się i wraca z opóźnieniem | ✔ nasobna |
| **Słabiej z wysoka** | z 300 m kołysanie wyglądałoby jak trzęsienie ziemi | ✔ |
| **Rusza się obraz, nie lot** | sterowanie i nagrania zostają dokładne | ✔ |
| **Spóźniona automatyka** ostrości i jasności | kamera reaguje, a nie przewiduje | ✔ |
| **Spóźnione ręce** względem tułowia [3] | osobny ruch przedmiotu i kadru | ○ gdy będzie co trzymać |
| **Stabilizacja, która się gubi** | obraz płynie, a potem przeskakuje | ○ ryzyko mdłości |

## 4. Spokojny obraz

Nic tak nie zdradza grafiki komputerowej jak migotanie. Prawdziwa kamera zbiera światło z całego piksela.

| Sztuczka | Szczegóły | Stan |
|---|---|---|
| **Uśrednianie klatek (TAA)** | siatka drga o ułamek piksela, a poprzedni obraz zbiera kolejne próbki | ✔ `taa.comp` |
| **Stary obraz w granicach barw sąsiadów** | bez tego za przedmiotami ciągną się smugi | ✔ |
| **Liście mniejsze niż piksel jako równa plama** | przy pomniejszaniu trzeba zachować średnie krycie, inaczej listowie znika albo iskrzy [8] | ✔ |
| **Płynna zmiana szczegółowości** | mieszać dwa poziomy zamiast skakać | ✔ listki, ○ całe drzewa |
| **Karty z kantu gasną** | wąska kreska zapala się i znika przy każdym kroku | ✔ |
| **Próg krycia z szumem** (hashed alpha) [9] | razem z TAA daje gładką przezroczystość | ○ gdyby 4 próbki nie wystarczyły |

Pomiar w marszu przez las, udział wyraźnie migoczących kwadratów 4x4: **1,64% → 0,20%**, na skraju lasu 2,23% → 0,65%.
Reszta to głównie prawdziwy ruch bliskich liści. Pilnuje tego `--bench`.

## 5. Zdjęcie makiety

Tu wolno robić wszystko to, czego zabrania `SKALA.md`.

| Sztuczka | Szczegóły | Stan |
|---|---|---|
| **Płytka ostrość** | ostra jest cienka warstwa, tło i przód rozmyte; rozmycie z odległości wygląda lepiej niż zwykły pasek góra–dół [5] | ✔ ostrzy na środek kadru |
| **Długi obiektyw** | węższe pole widzenia spłaszcza miasto do rozmiaru stołu | ✔ ×0,62 |
| **Mocniejszy kontrast i nasycenie** | malowany model [5] | ✔ |
| **Prawie bez mgły** | między obiektywem a makietą nie ma kilometrów powietrza | ✔ |
| **Widok z góry** [5] | makietę oglądamy z góry | sam lecisz wyżej |
| **Szybszy ruch** [5] | małe rzeczy ruszają się szybko; klawisze `[` `]` przyspieszają chmury i cienie | ◐ |
| **Kółka zamiast rozmycia** | nieostre światła mają kształt przysłony | ○ teraz są miękkie plamy |
| **Krawędź stołu, pędzelek, palec** w kadrze | jeden prawdziwy przedmiot ustala skalę | ○ |

Żeby było odwrotnie, czyli żeby model udawał prawdę: nisko nad ziemią, wszystko ostre, mgła zgodna ze skalą [10][11].
To właśnie robi zwykła kamera.

## 6. Światło i kolor

| Sztuczka | Szczegóły | Stan |
|---|---|---|
| **Krzywa jak na kliszy** | światła gasną łagodnie, zamiast się obcinać | ✔ |
| **Jaśniejsze i miększe dale** | patrz „Mgła i dal” w README | ✔ |
| **Pochmurny dzień** | najłatwiejszy fotorealizm: nie ma ostrych cieni, które trzeba policzyć dobrze | ✔ zależy od pogody |
| **Brak czystych barw** | trawa nie jest zielona jak farba, a czerń jak dziura | ◐ |
| **Lazurowe niebo** | trzy barwy zamiast pełnego widma dają fiolet; trochę zieleni w błękicie, szarości bez zmian | ✔ |
| **Porównanie z fotografią** | ten sam kadr obok zdjęcia i pomiar jasności, nasycenia i proporcji barw | ✔ Rynek |
| **Jedna dominanta na kadr** | nagranie ma wspólny odcień, gra koloruje każdy przedmiot osobno | ✔ nasobna |

## Umiar

- **Za dużo naraz wygląda jak filtr.** Poradnik Unity ostrzega przed obrazem jak po amatorskiej obróbce [12],
  a aberracja chromatyczna ma zagorzałych przeciwników [13]. Dlatego zwykła kamera ma wszystko ledwo widoczne.
- **Wady muszą wynikać z fizyki:** szum z ciemności, rozmycie z ruchu, plamy z brudu pod światło. Stały filtr oko odrzuca po minucie.
- **Zawsze można wyłączyć.** `K` ma czwartą pozycję: bez obiektywu.
- **Wady nie naprawią braku ludzi i kanciastych samochodów z bliska.** To dalej trzeba zrobić.

## Co dalej

| # | Zmiana | Dlaczego | Tokeny |
|---|---|---|---|
| 1 | **Kółka nieostrości** zamiast plam | nocna makieta z prawdziwym „bokeh” | 15–25 tys. |
| 2 | **Płynna wymiana całych drzew** z bliskich na dalekie | ostatnie skoki w lesie | 20–40 tys. |
| 3 | **Odbicia w soczewkach** i smuga od Słońca | tani efekt pod światło | 10–20 tys. |
| 4 | **Automatyczny balans bieli** | dodaje „żywą” automatykę | 5–10 tys. |
| 5 | **Mokre ulice i kałuże** ✔ | odbicia robią z nocnego miasta film; klawisz `O` | zrobione |
| 6 | **Krople na szkle** razem z deszczem | wymaga pogody z deszczem | 20–40 tys. |

## Jak to jest zbudowane

`scene.comp` (obraz liniowy) → `taa.comp` (uśrednianie) → `glow.comp` (rozmyte kopie) → `final.comp` (szkło i matryca)
→ `hud.comp` (powiększenie, kompresja, szum, napisy). Całość kosztuje 0,7–1,0 ms w 3840x1080.

## Źródła

Gwiazdka (*) oznacza, że znamy treść tylko z opisu w wynikach wyszukiwania.

1. [Creative Bloq: Unrecord jako złudzenie](https://www.creativebloq.com/news/unrecord-is-an-optical-illusion)
2. [Digital Trends o Unrecord](https://www.digitaltrends.com/computing/unrecord-took-internet-by-storm/)
3. [PC Gamer o Unrecord](https://www.pcgamer.com/unrecord-announcemen/)*
4. [Wikipedia: Bodycam](https://en.wikipedia.org/wiki/Bodycam_(video_game))
5. [Wikipedia: Miniature faking](https://en.wikipedia.org/wiki/Miniature_faking)
6. [Wikipedia: Rolling shutter](https://en.wikipedia.org/wiki/Rolling_shutter)
7. [80.lv o renderingu Inside](https://80.lv/articles/the-rendering-of-inside-low-complexity-high-fidelity)*
8. [lisyarus: pomniejszanie tekstur z wycięciami](https://lisyarus.github.io/blog/posts/exploring-ways-to-mipmap-alpha-tested-textures.html)
9. [Wyman i McGuire: Hashed Alpha Testing](https://research.nvidia.com/sites/default/files/pubs/2017-02_Hashed-Alpha-Testing/Wyman2017Hashed.pdf)*
10. [No Film School: filmowanie miniatur](https://nofilmschool.com/how-to-shoot-miniatures)*
11. [DIY Photography: wiarygodna makieta](https://www.diyphotography.net/?p=285831)*
12. [Unity: Making Believable Visuals](https://docs.unity3d.com/2021.1/Documentation/Manual/BestPracticeMakingBelievableVisuals8.html)*
13. [PC Gamer o aberracji chromatycznej](https://www.pcgamer.com/chromatic-aberration-is-the-actual-worst)*
