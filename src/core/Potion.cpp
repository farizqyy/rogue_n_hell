#include "core/Potion.hpp"

#include "core/Player.hpp"

namespace rogue {

Potion::Potion() : Item("Potion") {}

std::string Potion::use(Player& player) {
  const int before = player.hp();
  player.heal(kHealAmount);
  const int gained = player.hp() - before;
  return "You drank the Potion. It tastes weird, but it works. HP +" +
         std::to_string(gained) + ".";
}

}  // namespace rogue
