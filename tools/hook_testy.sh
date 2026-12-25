#!/bin/bash
# Hook Stop (.claude/settings.json): gdy kod zmienił się od ostatniego udanego testu, kompiluje i uruchamia --selftest.
# Kod wyjścia 2 każe Claude'owi poprawić błąd. Druga próba z rzędu tylko ostrzega, żeby nie wpaść w pętlę.
cd "$(dirname "$0")/.." || exit 0; input=$(cat); ok=build/.selftest-ok
[ -f "$ok" ] && [ -z "$(find src shaders scenariusze Makefile -newer "$ok" -type f -print -quit)" ] && exit 0
stamp=$(mktemp); trap 'rm -f "$stamp"' EXIT   # czas sprzed testu: zmiana zrobiona w jego trakcie też się liczy
if ! log=$(make -j14 2>&1); then why="Kompilacja nie przechodzi:"; log=$(grep -iE -A3 "error|błąd" <<< "$log" | cut -c1-300 | head -20)
else
    log=$(./build/wszechswiat --selftest 2>&1); code=$?
    if [ $code = 0 ] && ! grep -q "BŁĄD" <<< "$log" && grep -q "^ok" <<< "$log"; then touch -r "$stamp" "$ok"; exit 0; fi
    why="--selftest nie przechodzi (kod $code):"; log=$(grep "BŁĄD" <<< "$log" | head -20)
fi
if grep -q '"stop_hook_active": *true' <<< "$input"; then echo '{"systemMessage": "Uwaga: testy gry nadal nie przechodzą (make lub --selftest)."}'; exit 0; fi
printf '%s\n%s\n' "$why" "$log" >&2; exit 2
