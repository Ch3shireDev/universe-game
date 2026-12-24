#pragma once
#include <cstdint>
#include <string>
#include <vector>
struct StarMap { int w = 1, h = 1; std::vector<uint32_t> px{0}; }; // RGB9E5; bez pliku jeden czarny piksel
StarMap loadStars(const std::string& path);
char* inflateZlib(const char* data, int size, int expected, int* got); // rozpakowuje dane zlib; wynik zwalnia się przez free
