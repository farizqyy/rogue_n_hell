// Tes StatusEffect (Hiccups, Overconfident), IUsable/Item (Potion, Scroll).
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "check.hpp"
#include "core/Entity.hpp"
#include "core/Exceptions.hpp"
#include "core/Hiccups.hpp"
#include "core/IUsable.hpp"
#include "core/Item.hpp"
#include "core/ItemFactory.hpp"
#include "core/Overconfident.hpp"
#include "core/Player.hpp"
#include "core/Potion.hpp"
#include "core/Rng.hpp"
#include "core/Scroll.hpp"
#include "core/StatusEffect.hpp"
#include "core/Types.hpp"

using namespace rogue;

namespace {

void testHiccupsChangesAboutOneThird() {
  Hiccups hiccups(5.0f);
  CHECK_EQ(hiccups.name(), std::string("Hiccups"));

  Rng rng(7);
  const Dir inputs[] = {Dir::Up, Dir::Down, Dir::Left, Dir::Right};
  int changed = 0;
  bool producedNone = false;
  for (int i = 0; i < 300; ++i) {
    const Dir in = inputs[i % 4];
    const Dir out = hiccups.modifyMove(in, rng);
    if (out != in) {
      ++changed;
      if (out == Dir::None) producedNone = true;
    }
  }
  CHECK(changed >= 60 && changed <= 140);
  CHECK(!producedNone);
}

void testHiccupsPicksAnyOfThreeOtherDirections() {
  Hiccups hiccups(5.0f);
  Rng rng(11);
  bool seenDown = false;
  bool seenLeft = false;
  bool seenRight = false;
  bool seenUpWhenChanged = false;  // tidak boleh: "diganti" berarti beda arah
  for (int i = 0; i < 600; ++i) {
    const Dir out = hiccups.modifyMove(Dir::Up, rng);
    if (out == Dir::Down) seenDown = true;
    if (out == Dir::Left) seenLeft = true;
    if (out == Dir::Right) seenRight = true;
    if (out == Dir::None) seenUpWhenChanged = true;  // None tidak boleh muncul
  }
  CHECK(seenDown);
  CHECK(seenLeft);
  CHECK(seenRight);
  CHECK(!seenUpWhenChanged);
}

void testHiccupsMovesWhenIdle() {
  Hiccups hiccups(5.0f);
  Rng rng(3);
  bool seenUp = false;
  bool seenDown = false;
  bool seenLeft = false;
  bool seenRight = false;
  for (int i = 0; i < 200; ++i) {
    const Dir out = hiccups.modifyMove(Dir::None, rng);
    CHECK(out != Dir::None);
    if (out == Dir::Up) seenUp = true;
    if (out == Dir::Down) seenDown = true;
    if (out == Dir::Left) seenLeft = true;
    if (out == Dir::Right) seenRight = true;
  }
  CHECK(seenUp);
  CHECK(seenDown);
  CHECK(seenLeft);
  CHECK(seenRight);
}

void testOverconfidentRefusesToGoBack() {
  Overconfident status(5.0f);
  CHECK_EQ(status.name(), std::string("Overconfident"));
  Rng rng(1);

  // Belum ada gerak sebelumnya: semua arah boleh.
  CHECK(status.modifyMove(Dir::Right, rng) == Dir::Right);
  // Berlawanan dengan gerak terakhir: ditolak.
  CHECK(status.modifyMove(Dir::Left, rng) == Dir::None);
  // Gerak terakhir tetap Right, jadi Left masih ditolak, Right/Up/Down boleh.
  CHECK(status.modifyMove(Dir::Right, rng) == Dir::Right);
  CHECK(status.modifyMove(Dir::Left, rng) == Dir::None);
  CHECK(status.modifyMove(Dir::Up, rng) == Dir::Up);
  // Sekarang gerak terakhir Up, jadi Down ditolak.
  CHECK(status.modifyMove(Dir::Down, rng) == Dir::None);
  // Diam tidak mengubah apa pun.
  CHECK(status.modifyMove(Dir::None, rng) == Dir::None);
  CHECK(status.modifyMove(Dir::Down, rng) == Dir::None);
  CHECK(status.modifyMove(Dir::Left, rng) == Dir::Left);
}

void testStatusExpires() {
  Hiccups hiccups(2.0f);
  CHECK(!hiccups.expired());
  hiccups.tick(1.0f);
  CHECK(!hiccups.expired());
  hiccups.tick(1.0f);
  CHECK(hiccups.expired());
  hiccups.tick(5.0f);  // tidak jatuh ke negatif
  CHECK(hiccups.expired());

  Overconfident zero(0.0f);
  CHECK(zero.expired());
}

void testPlayerBodyTracksTile() {
  Player player("Tes", Pos{2, 3});
  CHECK_EQ(player.body().x, 2.5f);
  CHECK_EQ(player.body().y, 3.5f);
  player.setBody(Vec2{5.2f, 6.8f});
  CHECK_EQ(player.pos(), (Pos{5, 6}));
  player.setPos(Pos{7, 8});
  CHECK_EQ(player.body().x, 7.5f);
  CHECK_EQ(player.body().y, 8.5f);
}

void testStatusesOnEntityViaBasePointer() {
  Player player("Tes", Pos{1, 1});
  CHECK(player.statuses().empty());

  player.addStatus(std::make_unique<Hiccups>(3.0f));
  player.addStatus(std::make_unique<Overconfident>(2.0f));
  CHECK_EQ(player.statuses().size(), static_cast<std::size_t>(2));

  StatusEffect& first = *player.statuses()[0];
  StatusEffect& second = *player.statuses()[1];
  CHECK_EQ(first.name(), std::string("Hiccups"));
  CHECK_EQ(second.name(), std::string("Overconfident"));

  const Player& view = player;
  CHECK_EQ(view.statuses().size(), static_cast<std::size_t>(2));
}

void testPotionHealsCapped() {
  Player player("Tes", Pos{1, 1});
  Potion potion;
  CHECK_EQ(potion.name(), std::string("Potion"));

  player.takeDamage(500'000);
  IUsable& usable = potion;
  const std::string message = usable.use(player);
  CHECK(!message.empty());
  CHECK_EQ(player.hp(), Player::kMaxHp - 500'000 + Potion::kHealAmount);

  potion.use(player);  // heal berikutnya dibatasi kMaxHp
  CHECK_EQ(player.hp(), Player::kMaxHp);
}

void testScrollAddsHiccups() {
  Player player("Tes", Pos{1, 1});
  Scroll scroll;
  CHECK_EQ(scroll.name(), std::string("Wobbly Scroll"));

  const std::string message = scroll.use(player);
  CHECK(!message.empty());
  CHECK_EQ(player.statuses().size(), static_cast<std::size_t>(1));
  CHECK_EQ(player.statuses()[0]->name(), std::string("Hiccups"));
  CHECK(!player.statuses()[0]->expired());

  scroll.use(player);
  CHECK_EQ(player.statuses().size(), static_cast<std::size_t>(2));
}

void testItemFactoryDefaultsAndRegistration() {
  ItemFactory factory;
  CHECK_EQ(factory.create("potion")->name(), std::string("Potion"));
  CHECK_EQ(factory.create("scroll")->name(), std::string("Wobbly Scroll"));
  CHECK_THROWS(factory.create("missing"), InvalidMoveException);

  // Registrasi ulang id yang sudah ada menggantikan pembuat lamanya.
  factory.registerItem("potion", [] { return std::make_shared<Potion>(); });
  CHECK_EQ(factory.create("potion")->name(), std::string("Potion"));
}

void testInventoryPolymorphism() {
  Player player("Tes", Pos{1, 1});
  player.inventory().push_back(std::make_shared<Potion>());
  player.inventory().push_back(std::make_shared<Scroll>());
  CHECK_EQ(player.inventory().size(), static_cast<std::size_t>(2));
  CHECK_EQ(player.inventory()[0]->name(), std::string("Potion"));
  CHECK_EQ(player.inventory()[1]->name(), std::string("Wobbly Scroll"));

  // Pemanggilan lewat pointer basis memicu use() milik kelas turunan.
  player.takeDamage(500'000);
  player.inventory()[0]->use(player);
  CHECK_EQ(player.hp(), Player::kMaxHp - 500'000 + Potion::kHealAmount);
  player.inventory()[1]->use(player);
  CHECK_EQ(player.statuses().size(), static_cast<std::size_t>(1));
}

}  // namespace

int main() {
  testHiccupsChangesAboutOneThird();
  testHiccupsPicksAnyOfThreeOtherDirections();
  testHiccupsMovesWhenIdle();
  testOverconfidentRefusesToGoBack();
  testStatusExpires();
  testPlayerBodyTracksTile();
  testStatusesOnEntityViaBasePointer();
  testPotionHealsCapped();
  testScrollAddsHiccups();
  testItemFactoryDefaultsAndRegistration();
  testInventoryPolymorphism();
  return check_summary();
}
