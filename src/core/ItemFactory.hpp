#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>

#include "core/Item.hpp"

namespace rogue {

// Pabrik item berbasis id. GameController membuat item lewat pabrik ini,
// sehingga penambahan jenis item baru tidak mengubah logika controller (OCP).
class ItemFactory {
 public:
  using Creator = std::function<std::shared_ptr<Item>()>;

  // Mendaftarkan item bawaan: "potion" dan "scroll".
  ItemFactory();

  // Menimpa pembuat untuk id tertentu bila sudah ada.
  void registerItem(const std::string& id, Creator creator);

  // Melempar InvalidMoveException bila id tidak dikenal.
  std::shared_ptr<Item> create(const std::string& id) const;

 private:
  std::map<std::string, Creator> creators_;
};

}  // namespace rogue
