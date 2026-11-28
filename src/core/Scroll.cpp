#include "core/Scroll.hpp"

#include <memory>

#include "core/Hiccups.hpp"
#include "core/Player.hpp"

namespace rogue {

Scroll::Scroll() : Item("Wobbly Scroll") {}

std::string Scroll::use(Player& player) {
  player.addStatus(std::make_unique<Hiccups>(kHiccupSeconds));
  return "You read the Wobbly Scroll. Hic! You suddenly got the hiccups.";
}

int Scroll::scoreBonus() const { return kScoreBonus; }

}  // namespace rogue
