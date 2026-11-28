#include "core/TitleGenerator.hpp"

#include <cstddef>
#include <random>
#include <vector>

namespace rogue {

namespace {

// Hanya ASCII supaya aman di konsol Windows.
const std::vector<std::string>& tier(int index) {
  static const std::vector<std::string> kTiers[4] = {
      // skor < 50
      {"Sidewalk Explorer", "Lost Dungeon Guest", "Hopeful Beginner"},
      // skor < 150
      {"Part-Time Bullet Dodger", "Energy-Saving Adventurer",
       "Experienced Wall Bumper"},
      // skor < 400
      {"Tunnel Knight", "Amateur Bullet Weaver", "Emergency Stair Warrior"},
      // skor >= 400
      {"Coffee Shop Legend", "Discount Dungeon King",
       "Ruler of the Endless Stairs"},
  };
  return kTiers[index];
}

int tierIndexFor(int score) {
  if (score < 50) return 0;  // termasuk skor negatif
  if (score < 150) return 1;
  if (score < 400) return 2;
  return 3;
}

}  // namespace

std::string TitleGenerator::titleFor(int score, Rng& rng) const {
  const std::vector<std::string>& titles = tier(tierIndexFor(score));
  std::uniform_int_distribution<std::size_t> pick(0, titles.size() - 1);
  return titles[pick(rng)];
}

}  // namespace rogue
