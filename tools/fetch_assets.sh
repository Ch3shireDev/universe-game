#!/bin/sh
# Mapa nieba NASA (ok. 130 MB) i czytnik formatu EXR. -4: na tej maszynie IPv6 nie działa.
set -e
cd "$(dirname "$0")/.."; mkdir -p assets/sky third_party
get() { [ -s "$2" ] || { curl -4 -fL --retry 3 -A "Mozilla/5.0" "$1" -o "$2.part" && mv "$2.part" "$2"; }; }
get https://svs.gsfc.nasa.gov/vis/a000000/a004800/a004851/starmap_2020_8k.exr assets/sky/starmap_2020_8k.exr
get https://raw.githubusercontent.com/syoyo/tinyexr/v1.0.9/tinyexr.h third_party/tinyexr.h
