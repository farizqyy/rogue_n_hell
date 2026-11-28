#pragma once

#include <cstdint>

namespace rogue {

// Mencampur seed dengan salt memakai splitmix32. Deterministik lintas platform.
std::uint32_t mixSeed(std::uint32_t seed, std::uint32_t salt);

// Seed khusus satu lantai: turunan stabil dari seed run dan kedalaman.
std::uint32_t makeFloorSeed(std::uint32_t runSeed, int depth);

// Angka bulat dalam [lo, hi] dari seed + salt. Melempar std::invalid_argument
// bila lo > hi.
int seededRange(std::uint32_t seed, std::uint32_t salt, int lo, int hi);

// Peluang persen (0..100). percent <= 0 selalu false, >= 100 selalu true.
bool seededChance(std::uint32_t seed, std::uint32_t salt, int percent);

}  // namespace rogue
