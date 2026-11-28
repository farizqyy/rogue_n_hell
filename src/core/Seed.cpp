#include "core/Seed.hpp"

#include <stdexcept>

namespace rogue {

std::uint32_t mixSeed(std::uint32_t seed, std::uint32_t salt) {
  std::uint32_t x = seed + salt + 0x9e3779b9u;
  x = (x ^ (x >> 16)) * 0x21f0aaadu;
  x = (x ^ (x >> 15)) * 0x735a2d97u;
  return x ^ (x >> 15);
}

std::uint32_t makeFloorSeed(std::uint32_t runSeed, int depth) {
  return mixSeed(runSeed, 0x165667b1u +
                              static_cast<std::uint32_t>(depth) * 0x85ebca6bu);
}

int seededRange(std::uint32_t seed, std::uint32_t salt, int lo, int hi) {
  if (lo > hi) {
    throw std::invalid_argument("Invalid seed range: lo > hi.");
  }
  const std::uint32_t span =
      static_cast<std::uint32_t>(hi - lo) + 1u;
  return lo + static_cast<int>(mixSeed(seed, salt) % span);
}

bool seededChance(std::uint32_t seed, std::uint32_t salt, int percent) {
  if (percent <= 0) return false;
  if (percent >= 100) return true;
  return static_cast<int>(mixSeed(seed, salt) % 100u) < percent;
}

}  // namespace rogue
