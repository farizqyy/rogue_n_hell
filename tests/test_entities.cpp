// Tes Entity, Player, PetRock, Chest, dan query entity pada Dungeon.
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "check.hpp"
#include "core/Chest.hpp"
#include "core/Dungeon.hpp"
#include "core/Entity.hpp"
#include "core/PetRock.hpp"
#include "core/Potion.hpp"
#include "core/Player.hpp"
#include "core/Scroll.hpp"
#include "core/Tile.hpp"
#include "core/Types.hpp"

using namespace rogue;

namespace {

// Entity minimal untuk menguji perilaku bawaan kelas dasar.
class Dummy : public Entity {
 public:
  Dummy(int hp, Pos pos) : Entity("Dummy", hp, pos) {}

  char glyph() const override { return '?'; }
  ColorId color() const override { return ColorId::Default; }
};

// Ruang terbuka 12x10: bagian dalam (1..10, 1..8) adalah lantai.
Dungeon openRoom() {
  Dungeon d(12, 10);
  for (int y = 1; y <= 8; ++y) {
    for (int x = 1; x <= 10; ++x) d.tile(Pos{x, y}).setType(Floor);
  }
  return d;
}

Player& putPlayer(Dungeon& d, Pos p) {
  return d.addPlayer(std::make_unique<Player>("Tes", p));
}

void testEntityBase() {
  Dummy dummy(5, Pos{1, 1});
  CHECK_EQ(dummy.name(), std::string("Dummy"));
  CHECK_EQ(dummy.hp(), 5);
  CHECK(dummy.isAlive());
  CHECK_EQ(dummy.pos(), (Pos{1, 1}));

  dummy.setPos(Pos{3, 4});
  CHECK_EQ(dummy.pos(), (Pos{3, 4}));

  dummy.takeDamage(2);
  CHECK_EQ(dummy.hp(), 3);
  dummy.takeDamage(-4);  // damage negatif tidak menyembuhkan
  CHECK_EQ(dummy.hp(), 3);
  dummy.takeDamage(10);  // hp tidak di bawah 0
  CHECK_EQ(dummy.hp(), 0);
  CHECK(!dummy.isAlive());
}

void testPlayer() {
  Player player("Budi", Pos{2, 2});
  CHECK_EQ(player.name(), std::string("Budi"));
  CHECK_EQ(Player::kMaxHp, 1'000'000);
  CHECK_EQ(player.hp(), Player::kMaxHp);
  CHECK_EQ(player.depth(), 1);
  CHECK(player.inventory().empty());

  player.setDepth(3);
  CHECK_EQ(player.depth(), 3);

  player.takeDamage(12);
  CHECK_EQ(player.hp(), Player::kMaxHp - 12);
  player.heal(5);
  CHECK_EQ(player.hp(), Player::kMaxHp - 7);
  player.heal(100);  // dibatasi kMaxHp
  CHECK_EQ(player.hp(), Player::kMaxHp);
}

void testPetRockIsInvincible() {
  PetRock rock(Pos{8, 5});
  CHECK_EQ(rock.name(), std::string("Pet Rock"));
  CHECK_EQ(rock.hp(), 1);
  CHECK_EQ(rock.body().x, 8.5f);
  CHECK_EQ(rock.body().y, 5.5f);

  rock.takeDamage(5);
  CHECK_EQ(rock.hp(), 1);
  CHECK(rock.isAlive());
  rock.takeDamage(1000);
  CHECK(rock.isAlive());

  rock.setBody(Vec2{9.25f, 6.75f});
  CHECK_EQ(rock.pos(), (Pos{9, 6}));
  CHECK_EQ(rock.body().x, 9.25f);
  CHECK_EQ(rock.body().y, 6.75f);
}

void testEntityVisuals() {
  Player player("Budi", Pos{2, 2});
  CHECK_EQ(player.glyph(), '@');
  CHECK(player.color() == ColorId::Cyan);
  CHECK(player.drawnAtBody());

  PetRock rock(Pos{3, 3});
  CHECK_EQ(rock.glyph(), 'o');
  CHECK(rock.color() == ColorId::Brown);
  CHECK(rock.drawnAtBody());

  Chest chest(Pos{4, 4}, {});
  CHECK_EQ(chest.glyph(), 'C');
  CHECK(chest.color() == ColorId::LightGreen);
  CHECK(!chest.drawnAtBody());

  Dummy dummy(1, Pos{5, 5});
  CHECK_EQ(dummy.glyph(), '?');
  CHECK(dummy.color() == ColorId::Default);
  CHECK(!dummy.drawnAtBody());
}

void testDungeonEntityQueries() {
  Dungeon d = openRoom();
  CHECK(d.entities().empty());
  CHECK(d.player() == nullptr);
  CHECK(d.entityAt(Pos{3, 3}) == nullptr);

  // addChest() mengembalikan referensi ke objek yang sama.
  auto chestPtr = std::make_unique<Chest>(
      Pos{3, 3}, std::vector<std::shared_ptr<Item>>{std::make_shared<Potion>()});
  Chest* raw = chestPtr.get();
  Chest& added = d.addChest(std::move(chestPtr));
  CHECK(&added == raw);
  CHECK_EQ(d.entities().size(), static_cast<std::size_t>(1));
  CHECK(d.entityAt(Pos{3, 3}) == raw);
  CHECK(d.entityAt(Pos{4, 3}) == nullptr);
  CHECK(d.player() == nullptr);  // Chest bukan Player

  Player& player = putPlayer(d, Pos{5, 5});
  CHECK(d.player() == &player);
  CHECK_EQ(d.entities().size(), static_cast<std::size_t>(2));

  // Versi const.
  const Dungeon& view = d;
  CHECK(view.entityAt(Pos{3, 3}) == raw);
  CHECK(view.player() == &player);
  CHECK_EQ(view.entities().size(), static_cast<std::size_t>(2));

  // entityAt hanya mengembalikan entity hidup; entity mati tetap di daftar.
  raw->takeDamage(100);
  CHECK(d.entityAt(Pos{3, 3}) == nullptr);
  CHECK_EQ(d.entities().size(), static_cast<std::size_t>(2));
}

void testChest() {
  Chest chest(Pos{2, 2}, {std::make_shared<Potion>(), std::make_shared<Scroll>()});
  CHECK_EQ(chest.name(), std::string("Chest"));
  CHECK_EQ(chest.hp(), 1);
  CHECK_EQ(Chest::kHp, 1);
  CHECK(chest.isAlive());
  CHECK_EQ(chest.loot().size(), static_cast<std::size_t>(2));

  // takeLoot() menyerahkan isi dan mengosongkan peti.
  auto taken = chest.takeLoot();
  CHECK_EQ(taken.size(), static_cast<std::size_t>(2));
  CHECK(chest.loot().empty());

  // Satu serangan cukup untuk menghancurkannya sebagai Entity biasa.
  chest.takeDamage(3);
  CHECK(!chest.isAlive());
}

}  // namespace

int main() {
  testEntityBase();
  testPlayer();
  testPetRockIsInvincible();
  testEntityVisuals();
  testDungeonEntityQueries();
  testChest();
  return check_summary();
}
