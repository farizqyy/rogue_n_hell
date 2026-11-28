// Tes Tile dan Dungeon (geometri peta; query entity diuji di test_entities).
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

#include "check.hpp"
#include "core/Chest.hpp"
#include "core/Dungeon.hpp"
#include "core/Exceptions.hpp"
#include "core/PetRock.hpp"
#include "core/Player.hpp"
#include "core/Tile.hpp"
#include "core/Types.hpp"

using namespace rogue;

int main() {
  // --- Tile: default Wall, isWalkable per jenis ---
  Tile defaultTile;
  CHECK_EQ(defaultTile.type(), Wall);
  CHECK(!defaultTile.isWalkable());

  Tile floorTile(Floor);
  CHECK(floorTile.isWalkable());

  Tile stairsTile(Stairs);
  CHECK(stairsTile.isWalkable());

  floorTile.setType(Wall);
  CHECK_EQ(floorTile.type(), Wall);
  CHECK(!floorTile.isWalkable());

  // --- Dungeon: ukuran dan inBounds ---
  Dungeon dungeon(12, 10);
  CHECK_EQ(dungeon.width(), 12);
  CHECK_EQ(dungeon.height(), 10);

  CHECK(dungeon.inBounds({0, 0}));
  CHECK(dungeon.inBounds({11, 9}));
  CHECK(!dungeon.inBounds({-1, 0}));
  CHECK(!dungeon.inBounds({0, -1}));
  CHECK(!dungeon.inBounds({12, 0}));
  CHECK(!dungeon.inBounds({0, 10}));

  // --- Semua petak awal adalah Wall dan tidak walkable ---
  bool allWall = true;
  for (int y = 0; y < dungeon.height(); ++y) {
    for (int x = 0; x < dungeon.width(); ++x) {
      if (dungeon.tile({x, y}).type() != Wall) allWall = false;
      if (dungeon.tile({x, y}).isWalkable()) allWall = false;
    }
  }
  CHECK(allWall);

  // --- Mengubah satu petak lewat referensi ---
  dungeon.tile({3, 4}).setType(Floor);
  CHECK_EQ(dungeon.tile({3, 4}).type(), Floor);
  CHECK(dungeon.tile({3, 4}).isWalkable());
  CHECK_EQ(dungeon.tile({4, 3}).type(), Wall);  // petak lain tidak ikut berubah

  // --- Versi const ---
  const Dungeon& view = dungeon;
  CHECK_EQ(view.tile({3, 4}).type(), Floor);

  // --- Di luar peta melempar InvalidMoveException (versi biasa dan const) ---
  CHECK_THROWS(dungeon.tile({-1, 0}), InvalidMoveException);
  CHECK_THROWS(dungeon.tile({12, 0}), InvalidMoveException);
  CHECK_THROWS(dungeon.tile({0, 10}), InvalidMoveException);
  CHECK_THROWS(view.tile({0, -1}), InvalidMoveException);
  CHECK_THROWS(view.tile({100, 100}), InvalidMoveException);

  // --- start dan stairs ---
  dungeon.setStart({2, 2});
  dungeon.setStairs({9, 7});
  CHECK_EQ(dungeon.start(), (Pos{2, 2}));
  CHECK_EQ(dungeon.stairs(), (Pos{9, 7}));

  // --- Ukuran tidak valid ---
  CHECK_THROWS(Dungeon(0, 5), std::invalid_argument);
  CHECK_THROWS(Dungeon(5, -1), std::invalid_argument);

  // --- Dungeon bisa dipindahkan (move), isinya ikut ---
  Dungeon moved(std::move(dungeon));
  CHECK_EQ(moved.width(), 12);
  CHECK_EQ(moved.tile({3, 4}).type(), Floor);
  CHECK_EQ(moved.stairs(), (Pos{9, 7}));

  // --- Tile.safe dan Dungeon.lootCenter ---
  Dungeon loot(12, 10);
  CHECK(!loot.tile({3, 3}).isSafe());
  loot.tile({3, 3}).setSafe(true);
  CHECK(loot.tile({3, 3}).isSafe());
  CHECK(!loot.tile({3, 4}).isSafe());
  CHECK(!loot.lootCenter().has_value());
  loot.setLootCenter({4, 4});
  CHECK(loot.lootCenter().has_value());
  CHECK(loot.lootCenter().has_value() && *loot.lootCenter() == (Pos{4, 4}));
  Dungeon lootMoved(std::move(loot));
  CHECK(lootMoved.lootCenter().has_value());
  CHECK(lootMoved.tile({3, 3}).isSafe());

  // --- Kepemilikan pemain bertipe: addPlayer/releasePlayer ---
  Dungeon arena(12, 10);
  CHECK(arena.player() == nullptr);
  auto hero = std::make_unique<Player>("Budi", Pos{2, 2});
  Player* raw = hero.get();
  Player& added = arena.addPlayer(std::move(hero));
  CHECK(&added == raw);
  CHECK(arena.player() == raw);

  const Dungeon& arenaView = arena;
  CHECK(arenaView.player() == raw);

  std::unique_ptr<Player> released = arena.releasePlayer();
  CHECK(released.get() == raw);
  CHECK(arena.player() == nullptr);
  CHECK(arena.entities().empty());
  CHECK_THROWS(arena.releasePlayer(), InvalidMoveException);

  // --- Daftar bertipe ikut dibersihkan saat entity dihapus ---
  Dungeon typed(12, 10);
  auto chestPtr = std::make_unique<Chest>(Pos{1, 1}, std::vector<std::shared_ptr<Item>>{});
  Chest& chest = typed.addChest(std::move(chestPtr));
  CHECK_EQ(typed.chests().size(), static_cast<std::size_t>(1));
  CHECK(typed.chests()[0] == &chest);
  typed.removeEntity(chest);
  CHECK(typed.chests().empty());
  CHECK(typed.entities().empty());

  auto rockPtr = std::make_unique<PetRock>(Pos{3, 3});
  PetRock& rock = typed.addPetRock(std::move(rockPtr));
  CHECK(typed.petRock() == &rock);
  typed.removeEntity(rock);
  CHECK(typed.petRock() == nullptr);

  // --- Move memindahkan entity beserta handle bertipe ---
  Dungeon source(12, 10);
  auto heroPtr = std::make_unique<Player>("Move", Pos{2, 2});
  Player* heroRaw = heroPtr.get();
  source.addPlayer(std::move(heroPtr));
  auto chestPtr2 =
      std::make_unique<Chest>(Pos{3, 3}, std::vector<std::shared_ptr<Item>>{});
  Chest* chestRaw = chestPtr2.get();
  source.addChest(std::move(chestPtr2));
  auto rockPtr2 = std::make_unique<PetRock>(Pos{4, 4});
  PetRock* rockRaw = rockPtr2.get();
  source.addPetRock(std::move(rockPtr2));

  Dungeon movedDungeon(std::move(source));
  CHECK(movedDungeon.player() == heroRaw);
  CHECK_EQ(movedDungeon.chests().size(), static_cast<std::size_t>(1));
  CHECK(movedDungeon.chests()[0] == chestRaw);
  CHECK(movedDungeon.petRock() == rockRaw);
  CHECK(source.player() == nullptr);
  CHECK(source.petRock() == nullptr);
  CHECK(source.chests().empty());

  Dungeon assigned(12, 10);
  assigned = std::move(movedDungeon);
  CHECK(assigned.player() == heroRaw);
  CHECK(assigned.petRock() == rockRaw);
  CHECK_EQ(assigned.chests().size(), static_cast<std::size_t>(1));
  CHECK(movedDungeon.player() == nullptr);
  CHECK(movedDungeon.petRock() == nullptr);
  CHECK(movedDungeon.chests().empty());

  return check_summary();
}
