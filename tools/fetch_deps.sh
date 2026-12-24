#!/bin/sh
# miniaudio (dźwięk, domena publiczna) i nagłówki Vulkana, XInput, stb i kompilator GLSL z repozytorium Ubuntu, rozpakowane lokalnie (bez sudo).
set -e
cd "$(dirname "$0")/.."; mkdir -p third_party/deb; cd third_party/deb
apt-get download libvulkan-dev glslang-tools libstb-dev libxi-dev libxext-dev libxfixes-dev
for d in *.deb; do dpkg-deb -x "$d" ../root; done
cd ..; [ -f miniaudio.h ] || curl -4fsSL https://raw.githubusercontent.com/mackron/miniaudio/0.11.22/miniaudio.h -o miniaudio.h
