# Scenariusze

Opcjonalne moduły „co by było, gdyby”. Nie należą do gry: wyłączone nie ładują nawet shadera, a skasowany katalog znika z gry po `make`, bez zmian w kodzie.

- **W grze:** `J` otwiera listę, cyfra włącza albo wyłącza moduł i przenosi do jego miejsc, kolejne `J` pokazuje dalsze miejsca. `,` i `.` zwalniają i przyspieszają czas (do 120 razy). Po wyłączeniu ostatniego wraca dawna data.
- **Z wiersza poleceń:** `./build/wszechswiat --scenario winda` (kilka po przecinku). Z `--shots KATALOG` zapisuje ujęcia ze wszystkich miejsc, a z `--pose` minuty liczą się od chwili `zero()` modułu.

| Moduł | Co to jest | Co jest z fizyki, a co wymyślone |
|---|---|---|
| `winda` | Trzon gruby na 5 km, z płyty z miastem pod Stanisławowem na Mazowszu, 36 km na wschód od Starówki, do przeciwwagi 100 tys. km nad Ziemią. Zaczyna się nad dachami Starówki. `Tab` i `6` to przelot autopilotem pod windę (ok. 1,5 minuty). `E` wsiada do kabiny, `W` i `S` zmieniają kierunek, `Shift` przyspiesza czterokrotnie | Prawdziwe: wysokość orbity geostacjonarnej (35 793 km), malejący ciężar w kabinie, naciąg liny. Równo naprężona lina naprawdę musi grubieć ku orbicie geostacjonarnej: tu z 5 do 300 km. Wymyślone: miejsce (prawdziwa winda musi stać na równiku, w Polsce naciąg ciągnąłby ją na południe), sama grubość, prędkość do 25 km/s, miasto u podnóża i dziewięć obręczy, od 23 km średnicy na wysokości 12 km do 18 tys. km na orbicie geostacjonarnej . Podkręcone: powietrze przed windą jest przejrzystsze niż wokół, żeby z Warszawy było widać podnóże; w dzień obręcz widziana z ziemi jest ok. 4 razy jaśniejsza niż powinna, a trzon oglądany z Księżyca nie cieńszy niż piksel, inaczej jedno i drugie by zginęło. Prawdziwa lina miałaby najwyżej metry szerokości, a materiału na nią dziś nie ma |
| `pierscien` | Pierścień o szerokości 3000 km na orbicie geostacjonarnej, widoczny z Warszawy 30° nad horyzontem | Prawdziwe: położenie na niebie, cień Ziemi na pierścieniu i pierścienia na Ziemi (tylko w okolicy równonocy). Wymyślone: wszystko inne; taki pierścień wymagałby czynnego utrzymywania położenia |
| `zderzenie` | Ktoś zatrzymuje Księżyc 23 września 2027. Spada 4,6 doby i 28 września o świcie uderza w Saharę, 2890 km od Rynku | Prawdziwe: tor swobodnego spadku z ruchomego nieba, 9,9 km/s przy uderzeniu, wielkość na niebie, oświetlenie. Przybliżone: czasy dotarcia wstrząsu (5 min), deszczu skał (7 min) i ognia (ok. 8,5 min). Wymyślone: wygląd zasłony i żaru. Domy i ludzie na nic nie reagują |

## Jak dodać własny

1. Załóż katalog `scenariusze/nazwa/` z plikami `modul.hpp` i `obraz.comp`. Makefile znajdzie go sam.
2. W `modul.hpp` zrób klasę po `Scenario` (`src/scenario.hpp`) z `id` takim jak nazwa katalogu i dopisz ją do spisu: `inline const Scenarios::Join mojJoin(&mojScenariusz);`. Potrzebne są tylko `spots()` i `draw()`; reszta (`stop` dopisuje cel autopilota do listy pod `Tab`, `drive`, `key`, `shake`, `listen`, `say`, `test`) jest dowolna.
3. `obraz.comp` dostaje gotową klatkę i coś na niej dorysowuje. `stage.glsl` daje odległość tego, co już stoi (`solidAt`), powietrze, mgłę i chmury przed przedmiotem (`through`) oraz zapis (`put`). Dane z `draw()` to 16 wektorów `S.v`. Jeśli rzecz ma być widoczna także z Księżyca, licz położenie przez `Home` (`src/scenario.hpp`), a w shaderze użyj `sunHome` i `homeHit`: Ziemi nie ma wtedy w `solidAt`. Miejsce na innym świecie podaje pole `world` w `Spot`.
4. Miejsca wybieraj w pogodny dzień: pogoda zależy od daty i Warszawa zwykle jest pochmurna. Kilka dni naraz pokaże `--pose` z minutami co 1440.
