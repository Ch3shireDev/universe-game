---
name: sprzatanie
description: Sprzątanie i refaktoryzacja gry „Wszechświat” bez zmiany działania i obrazu. Używaj, gdy użytkownik prosi o posprzątanie, refaktor, usunięcie martwego kodu lub powtórzeń, podział dużych plików albo odchudzenie CLAUDE.md i README. Nie używaj przy dodawaniu funkcji.
argument-hint: "[plik lub obszar; puste = sam znajdź najgorsze miejsce]"
---

# Sprzątanie

Zakres: $ARGUMENTS (puste: zrób przegląd i wybierz sam).

Jedna zasada: po sprzątaniu gra wygląda, działa i chodzi tak samo szybko. Jeśli przy okazji znajdziesz błąd, zgłoś go osobno, a nie poprawiaj po cichu w ramach porządków.

## 1. Zabezpiecz się
- Projekt może nie być repozytorium git. Jeśli nie jest, skopiuj do katalogu roboczego sesji `src shaders tools .claude Makefile CLAUDE.md README.md` i podaj użytkownikowi, gdzie leży kopia. Gita nie zakładaj i niczego nie commituj bez prośby.
- Zrób wzorzec: `make`, `./build/wszechswiat --selftest` (zapisz liczbę „ok”), `tools/ujecia.sh KATALOG/przed`. Zanotuj czasy GPU.
- `pgrep -a wszechswiat`: jeśli gra użytkownika działa, poczekaj z pomiarami i jej nie zamykaj.

## 2. Znajdź i wybierz
Szukaj po kolei: martwy kod (funkcje, stałe, opcje, shadery spoza `Makefile`), ten sam rachunek w kilku miejscach, liczby wpisane w C++ i w shaderze, funkcje robiące kilka rzeczy, długie wiersze, nieaktualne komentarze i opisy.

Pokaż krótką listę: co, gdzie, jaki zysk, jakie ryzyko. Zacznij od dużego zysku przy małym ryzyku. Duży podział pliku (np. `render.hpp`, `view.hpp`) uzgodnij z użytkownikiem, resztę decyduj sam.

## 3. Zmieniaj po jednym kroku
Po każdym kroku:
1. `make` bez błędów i nowych ostrzeżeń.
2. `--selftest`: tyle samo „ok”, zero „BŁĄD”.
3. `tools/ujecia.sh KATALOG/po GRUPA`, potem `python3 -P tools/porownaj.py`. Na końcu całej pracy pełny zestaw, wszystkie grupy.
4. Czas GPU w granicach 3% wzorca.

Coś się zmieniło? Cofnij ten krok i znajdź przyczynę. Nie podnoś progu, żeby test przeszedł.

## Pułapki tego projektu
- Przed usunięciem „nieużywanego” sprawdź też shadery, skrypty Pythona i wywołania z wiersza poleceń. `height.glsl` i `climate.glsl` kompilują się również jako C++.
- `Uniforms` i `UB`, `Patch`, `Prop` oraz pojemności buforów muszą zgadzać się po obu stronach. Zmieniaj obie naraz.
- `//` wstawione w środek długiej linii wycina jej resztę bez błędu. Po zmianie skryptem przejrzyj zmienione wiersze.
- Kolejność działań na `float` i liczba rozgałęzień w shaderze potrafią zmienić obraz albo kosztować milisekundy. Dziwny zapis bywa celowy: najpierw szukaj wyjaśnienia w CLAUDE.md.
- Nie formatuj całych plików przy okazji: różnic nie da się wtedy przejrzeć.
- Nie ruszaj `assets/`, `logs/` ani ustawień użytkownika, a `../3d-game` tylko czytaj.

## CLAUDE.md
Ładuje się w każdej sesji, więc jego długość kosztuje. Części 1 i 2 zostają bez zmian. W części 3 łącz powtórzenia i usuwaj to, co widać wprost w kodzie. Zostaw pułapki, decyzje i słowa użytkownika.

## Na koniec
Napisz: co usunięto lub połączono, ile wierszy mniej, wynik testów i porównania obrazu, czas przed i po, co zostało na później.
