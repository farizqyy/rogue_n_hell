#include "core/Hiccups.hpp"

#include <random>

namespace rogue {

Hiccups::Hiccups(float seconds) : StatusEffect(seconds) {}

std::string Hiccups::name() const { return "Hiccups"; }

Dir Hiccups::modifyMove(Dir requested, Rng& rng) {
  const Dir all[] = {Dir::Up, Dir::Down, Dir::Left, Dir::Right};

  // Saat diam, cegukan tetap menggerakkan pemain sendiri ke arah acak.
  if (requested == Dir::None) {
    return all[std::uniform_int_distribution<int>(0, 3)(rng)];
  }

  // Lempar "dadu" 0..2; hanya hasil 0 (peluang 1/3) yang mengganti arah.
  if (std::uniform_int_distribution<int>(0, 2)(rng) != 0) return requested;

  Dir others[3];
  int count = 0;
  for (Dir candidate : all) {
    if (candidate != requested) others[count++] = candidate;
  }
  return others[std::uniform_int_distribution<int>(0, 2)(rng)];
}

}  // namespace rogue
