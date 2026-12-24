#!/bin/bash
# Stały zestaw ujęć ze wszystkich światów: tools/ujecia.sh KATALOG [grupa]. Grupy: ziemia, miasto, ksiezyc, mars, jowisz, io, europa, ganimedes, kallisto, slonce, saturn, japet, pluton, charon, merkury, ceres, enceladus, wenus, tytan, uran, neptun, tryton.
# Te same miejsca i minuty za każdym razem, żeby dało się porównać wersje (tools/porownaj.py).
set -e; cd "$(dirname "$0")/.."; out=${1:?podaj katalog}; only=$2
make -q || { echo "Najpierw make: program jest starszy niż kod"; exit 1; }
pgrep -x wszechswiat >/dev/null && echo "Uwaga: gra jest włączona. Obrazy będą dobre, ale czasy GPU zawyżone, a gra może zwolnić." >&2
one() { # nazwa, świat, pozy...
    local name=$1 world=$2; shift 2; [ -n "$only" ] && [ "$only" != "$name" ] && return 0
    local a=(); for p in "$@"; do a+=(--pose "$p"); done; mkdir -p "$out/$name"; echo "== $name"
    ./build/wszechswiat --size "${ROZMIAR:-1920x540}" --look 3 --no-labels $world --shots "$out/$name" "${a[@]}" | grep -a poza | cut -c1-60
}
one miasto    ""         52.24975,21.01226,106,-41,6,0  52.2440,21.0150,800,-20,-35,0  40.7060,-74.0150,300,30,-10,240
one ziemia    ""         27.72,86.925,7600,0,0,45  52.33,20.62,110,40,5,60  0.5,-50.0,3000,270,-15,240  20,10,9000000,0,-88,0
one ksiezyc   --moon     26.1326,3.6330,-1920,130,0,2880  0,20,3000000,0,-80,0
one mars      --mars     18.4355,77.2326,-1900,60,0,700  -13.7,-59,5000,90,-20,1259
one jowisz    --jupiter  -22,0,30000,60,-5,300  -22,0,40000000,0,-80,300  10,0,-300000,60,0,0
one io        --io       12.2,50,400,60,-4,300
one europa    --europa   9,-87,300,60,-5,0
one ganimedes --ganymede 3.4,-160,300,320,-6,6700  9,-78,-300,90,3,5700
one slonce    --sun      6,-8,2.3e9,0,-88,0  13,3,3.5e7,88,1,0  2,-10,3.2e6,60,-16,0  2,-10,-6e7,60,-14,0  2,-10,-1.97e8,80,-4,0  2,-10,-6.3e8,60,-50,0
one saturn    --saturn   -17,-20,2.05e8,0,-88,0  -1.55,-30,5.2e7,84,-26,0,-90  -.0000032,-30,6.75e7,92,-8,0,-90  -24,-30,9e4,28,14,0  -24,-30,-9.5e5,80,-10,0  -24,-30,-2.7e7,80,-14,0
one japet     --iapetus  5,-5,2.6e6,0,-88,54350  -2.1,-118,9000,62,-4,60  8.4392,72.1013,1160,266,5,15415
one pluton    --pluto    28,175,2.4e6,0,-88,2400  40,169,1.6e5,200,-50,677  13,232,3500,205,-9,8600  -60,117,1.3e6,0,-88,0
one charon    --charon   25,5,1.2e6,0,-88,1500  13.2,-20.5,3500,58,-5,1112
one merkury   --mercury  18,162,9e5,0,-50,157000  -36.75,77.2,1.1e4,263,-12,74229
one ceres     --ceres    14,-124,1.2e6,0,-88,500  17.2,239.6,3e4,0,-34,393
one enceladus --enceladus -72,100,6e4,190,-34,1761  -52,0,3.2e4,180,2,1666
one wenus     --venus    12,40,7.6e4,90,-7,90204  -7.5,303,1.8,40,-14,80325  63.6,2.4,9500,12,3,108558
one tytan     --titan    15,100,8.5e6,0,-88,0  63.95,33.05,900,315,-6,4191  5.6,161,9000,0,-14,20229
one uran      --uranus   30,0,9.5e7,0,-88,0  38,0,7e4,30,-5,0  38,0,-8.5e6,80,-14,0
one neptun    --neptune  -22,0,9.2e7,0,-88,2082  -30,0,6e4,60,-8,2082  -30,0,-5.2e6,80,-14,0
one tryton    --triton   -20,-93,4.4e6,0,-88,0  -58.4,33.2,13000,36,-14,1200  12,350,16000,30,-20,1300
one kallisto  --callisto 25,-130.3,-440,60,-3,0
