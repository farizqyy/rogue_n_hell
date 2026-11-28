#include "core/ItemFactory.hpp"

#include <utility>

#include "core/Exceptions.hpp"
#include "core/Potion.hpp"
#include "core/Scroll.hpp"

namespace rogue {

ItemFactory::ItemFactory() {
  registerItem("potion", [] { return std::make_shared<Potion>(); });
  registerItem("scroll", [] { return std::make_shared<Scroll>(); });
}

void ItemFactory::registerItem(const std::string& id, Creator creator) {
  creators_[id] = std::move(creator);
}

std::shared_ptr<Item> ItemFactory::create(const std::string& id) const {
  const auto found = creators_.find(id);
  if (found == creators_.end() || !found->second) {
    throw InvalidMoveException("Unknown item id: " + id);
  }
  return found->second();
}

}  // namespace rogue
