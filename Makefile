CXX ?= g++
R := third_party/root/usr
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra -Wno-missing-field-initializers -Wno-misleading-indentation -isystem $(R)/include -isystem third_party
GLSL := $(R)/bin/glslangValidator --target-env vulkan1.3 --quiet
SPV := build/scene.comp.spv build/terrain.vert.spv build/terrain.frag.spv build/moon.frag.spv build/mars.frag.spv build/galilean.frag.spv build/shade.comp.spv build/weather.comp.spv build/noise.comp.spv build/cloud.comp.spv build/cloudmix.comp.spv build/airlight.comp.spv build/airsum.comp.spv build/glow.comp.spv build/final.comp.spv build/taa.comp.spv build/hud.comp.spv build/trees.comp.spv build/tree.vert.spv build/tree.frag.spv build/houses.comp.spv build/house.vert.spv build/prop.vert.spv build/car.vert.spv build/car.frag.spv build/rays.comp.spv build/raytrees.comp.spv build/verge.comp.spv build/curb.vert.spv build/curb.frag.spv build/grass.vert.spv build/grass.frag.spv build/person.vert.spv build/person.frag.spv build/wall.tesc.spv build/wall.tese.spv build/building.vert.spv build/building.frag.spv
all: build/wszechswiat $(SPV)
build/wszechswiat: build/main.o build/starmap.o build/audio.o
	$(CXX) $^ -o $@ -l:libvulkan.so.1 -lX11 -l:libXi.so.6 -lpthread -ldl -lm
build/main.o: src/main.cpp shaders/height.glsl $(wildcard src/*.hpp) | build
	$(CXX) $(CXXFLAGS) -c $< -o $@
build/starmap.o: src/starmap.cpp src/starmap.hpp | build
	$(CXX) $(CXXFLAGS) -w -c $< -o $@
build/audio.o: src/audio.cpp src/sound.hpp | build
	$(CXX) $(CXXFLAGS) -w -c $< -o $@
build/%.spv: shaders/% $(wildcard shaders/*.glsl) | build
	$(GLSL) -V $< -o $@
build: ; mkdir -p build
run: all ; ./build/wszechswiat
test: all ; ./build/wszechswiat --selftest
clean: ; rm -rf build
.PHONY: all run test clean
