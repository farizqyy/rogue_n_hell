// Tes InputValidator, FortuneTeller, dan GameController real-time.
//
// Beberapa skenario butuh situasi pasti (posisi pemain, peti di sebelahnya).
// Untuk itu tes mengubah Dungeon lewat const_cast pada controller.dungeon():
// objeknya sendiri tidak const, jadi legal, dan hanya dipakai di tes.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "check.hpp"
#include "controller/GameController.hpp"
#include "controller/InputValidator.hpp"
#include "core/Chest.hpp"
#include "core/Dungeon.hpp"
#include "core/Exceptions.hpp"
#include "core/FortuneTeller.hpp"
#include "core/GameEvent.hpp"
#include "core/Hiccups.hpp"
#include "core/IGameObserver.hpp"
#include "core/Overconfident.hpp"
#include "core/PetRock.hpp"
#include "core/Player.hpp"
#include "core/Potion.hpp"
#include "core/Rng.hpp"
#include "core/Scroll.hpp"
#include "core/Tile.hpp"
#include "core/Types.hpp"

using namespace rogue;

namespace {

const Vec2 kDirs[4] = {Vec2{0, -1}, Vec2{0, 1}, Vec2{-1, 0}, Vec2{1, 0}};

// Pengamat yang mencatat semua event.
class Recorder : public IGameObserver {
 public:
  void onEvent(const GameEvent& event) override { events.push_back(event); }

  int count(EventType type) const {
    int n = 0;
    for (const auto& e : events) {
      if (e.type == type) ++n;
    }
    return n;
  }

  std::vector<GameEvent> events;
};

Dungeon& mutableDungeon(GameController& c) {
  return const_cast<Dungeon&>(c.dungeon());
}

Player& playerOf(GameController& c) {
  return *mutableDungeon(c).player();
}

Pos petRockPos(const Dungeon& d) {
  const PetRock* rock = d.petRock();
  return rock != nullptr ? rock->pos() : Pos{-1, -1};
}

std::vector<Chest*> chestsOf(Dungeon& d) { return d.chests(); }

bool logContains(const GameController& c, const std::string& line) {
  const auto& log = c.log();
  return std::find(log.begin(), log.end(), line) != log.end();
}

// Majukan waktu dalam langkah kecil agar tidak terkena batas dt controller.
void advance(GameController& c, float seconds, Vec2 move) {
  const float step = 1.0f / 60.0f;
  float left = seconds;
  while (left > 0.0f && !c.isOver()) {
    const float dt = std::min(step, left);
    c.update(dt, move);
    left -= dt;
  }
}

bool bulletNear(const GameController& c, Vec2 at, float radius) {
  for (const Bullet& bullet : c.bullets()) {
    const float dx = bullet.pos.x - at.x;
    const float dy = bullet.pos.y - at.y;
    if (dx * dx + dy * dy < radius * radius) return true;
  }
  return false;
}

bool isFree(const Dungeon& d, Pos p) {
  return d.inBounds(p) && d.tile(p).isWalkable() && d.entityAt(p) == nullptr;
}

// Petak lantai dengan tembok di kiri dan lantai kosong di kanan.
bool findWallOnLeftOpenRight(const Dungeon& d, Pos& out) {
  const Pos rock = petRockPos(d);
  for (int y = 0; y < d.height(); ++y) {
    for (int x = 1; x < d.width() - 1; ++x) {
      const Pos p{x, y};
      if (d.tile(p).type() != Floor) continue;
      if (d.tile(step(p, Dir::Left)).isWalkable()) continue;
      if (!d.tile(step(p, Dir::Right)).isWalkable()) continue;
      if (manhattan(p, rock) < 4) continue;
      if (d.entityAt(p) != nullptr) continue;
      out = p;
      return true;
    }
  }
  return false;
}

// Membuka area uji dan memindahkan pemain ke tengahnya. Semua petak dibuat
// aman agar peluru tidak mengganggu skenario gerak.
void openArena(GameController& c, Pos center, int radius) {
  Dungeon& d = mutableDungeon(c);
  for (int y = center.y - radius; y <= center.y + radius; ++y) {
    for (int x = center.x - radius; x <= center.x + radius; ++x) {
      const Pos p{x, y};
      if (!d.inBounds(p)) continue;
      d.tile(p).setType(Floor);
      d.tile(p).setSafe(true);
    }
  }
  const Player* hero = d.player();
  std::vector<Entity*> toRemove;
  for (const auto& entity : d.entities()) {
    if (entity.get() != hero) toRemove.push_back(entity.get());
  }
  for (Entity* entity : toRemove) d.removeEntity(*entity);
  playerOf(c).setPos(center);
}

// Menaruh peti berisi loot di petak kosong sebelah pemain.
bool putChestBesidePlayer(GameController& c,
                          std::vector<std::shared_ptr<Item>> loot, Pos& out) {
  Dungeon& d = mutableDungeon(c);
  for (const Vec2& v : kDirs) {
    const Pos p{c.playerPos().x + static_cast<int>(v.x),
                c.playerPos().y + static_cast<int>(v.y)};
    if (!isFree(d, p)) continue;
    d.addChest(std::make_unique<Chest>(p, std::move(loot)));
    out = p;
    return true;
  }
  return false;
}

Vec2 towardPos(GameController& c, Pos target) {
  return Vec2{static_cast<float>(target.x - c.playerPos().x),
              static_cast<float>(target.y - c.playerPos().y)};
}

// ---------------------------------------------------------------------------
// InputValidator
// ---------------------------------------------------------------------------

void expectNameThrows(const std::string& raw) {
  CHECK_THROWS(InputValidator::validateName(raw), InvalidInputException);
}

void testNameValidation() {
  CHECK_EQ(InputValidator::trimName("  x  "), std::string("x"));
  CHECK_EQ(InputValidator::trimName("\t x\n"), std::string("x"));
  CHECK_EQ(InputValidator::trimName("   "), std::string(""));

  CHECK_EQ(InputValidator::validateName("abc"), std::string("abc"));
  CHECK_EQ(InputValidator::validateName("  Budi Santoso "),
           std::string("Budi Santoso"));
  CHECK_EQ(InputValidator::validateName("abcdefghijklmnop"),
           std::string("abcdefghijklmnop"));  // 16 karakter
  CHECK_EQ(InputValidator::validateName("123"), std::string("123"));

  expectNameThrows("");
  expectNameThrows("   ");
  expectNameThrows("ab");
  expectNameThrows("  ab  ");
  expectNameThrows("abcdefghijklmnopq");
  expectNameThrows("Budi!");
  expectNameThrows("Bud_i");
  expectNameThrows("Bu\tdi");
  expectNameThrows("Budi\xC3\xA9");

  std::string message;
  try {
    InputValidator::validateName("ab");
  } catch (const InvalidInputException& e) {
    message = e.what();
  }
  CHECK(!message.empty());
}

void expectSeed(const std::string& text, std::uint32_t expected) {
  const std::optional<std::uint32_t> seed = InputValidator::parseSeed(text);
  CHECK(seed.has_value());
  if (seed.has_value()) CHECK_EQ(*seed, expected);
}

void expectSeedThrows(const std::string& text) {
  CHECK_THROWS(InputValidator::parseSeed(text), InvalidInputException);
}

void testSeedParsing() {
  CHECK(!InputValidator::parseSeed("").has_value());
  CHECK(!InputValidator::parseSeed("   ").has_value());
  expectSeed("0", 0u);
  expectSeed("000000001", 1u);
  expectSeed("007", 7u);
  expectSeed(" 42 ", 42u);
  expectSeed("123456789", 123456789u);

  expectSeedThrows("12a");
  expectSeedThrows("-1");
  expectSeedThrows("+5");
  expectSeedThrows("1 2");
  expectSeedThrows("1234567890");
}

// ---------------------------------------------------------------------------
// FortuneTeller
// ---------------------------------------------------------------------------

void testFortuneTeller() {
  const FortuneTeller teller;

  Rng a(5);
  Rng b(5);
  CHECK_EQ(teller.fortune(a), teller.fortune(b));

  std::set<std::string> seen;
  bool allAsciiAndNonEmpty = true;
  for (std::uint32_t seed = 0; seed < 1000; ++seed) {
    Rng rng(seed);
    const std::string text = teller.fortune(rng);
    if (text.empty()) allAsciiAndNonEmpty = false;
    for (char ch : text) {
      if (static_cast<unsigned char>(ch) > 127) allAsciiAndNonEmpty = false;
    }
    seen.insert(text);
  }
  CHECK(allAsciiAndNonEmpty);
  CHECK(seen.size() >= 10);
}

// ---------------------------------------------------------------------------
// GameController: dasar
// ---------------------------------------------------------------------------

void testActionsBeforeStartThrow() {
  GameController c;
  CHECK(!c.isOver());
  CHECK(c.log().empty());
  CHECK_EQ(c.fortune(), std::string(""));
  CHECK_THROWS(c.update(0.016f, Vec2{}), InvalidMoveException);
  CHECK_THROWS(c.useItem(0), InvalidMoveException);
  CHECK_THROWS(c.dungeon(), InvalidMoveException);
  CHECK_THROWS(c.playerHp(), InvalidMoveException);
  CHECK_THROWS(c.summary(), InvalidMoveException);
}

void testStartRunRejectsBadInput() {
  GameController c;
  Recorder recorder;
  c.addObserver(&recorder);

  CHECK_THROWS(c.startRun("ab", "", Difficulty::Normal), InvalidInputException);
  CHECK_THROWS(c.startRun("Budi!", "", Difficulty::Normal),
               InvalidInputException);
  CHECK_THROWS(c.startRun("Budi", "12a", Difficulty::Normal),
               InvalidInputException);
  CHECK_THROWS(c.startRun("Budi", "1234567890", Difficulty::Normal),
               InvalidInputException);
  CHECK_EQ(recorder.events.size(), static_cast<std::size_t>(0));
  CHECK_THROWS(c.update(0.016f, Vec2{}), InvalidMoveException);

  c.startRun("Budi", "1", Difficulty::Normal);
  CHECK_THROWS(c.startRun("x", "", Difficulty::Normal), InvalidInputException);
  CHECK_EQ(c.playerName(), std::string("Budi"));
  CHECK(!c.isOver());
  CHECK_EQ(recorder.count(EventType::RunStarted), 1);
}

void testRunStartedEventAndPlayerName() {
  GameController c;
  Recorder recorder;
  c.addObserver(&recorder);

  c.startRun("  Budi  ", "", Difficulty::Normal);
  CHECK_EQ(c.playerName(), std::string("Budi"));
  CHECK_EQ(recorder.events.size(), static_cast<std::size_t>(1));
  CHECK(recorder.events[0].type == EventType::RunStarted);
  CHECK_EQ(recorder.events[0].detail, std::string("Budi"));

  c.startRun("Sari", "3", Difficulty::Mudah);
  CHECK_EQ(c.playerName(), std::string("Sari"));
  CHECK_EQ(recorder.count(EventType::RunStarted), 2);
}

void testFortuneComesRightAfterSeeding() {
  Rng rng(77);
  const std::string expected = FortuneTeller().fortune(rng);

  GameController c;
  c.startRun("Budi", "77", Difficulty::Normal);
  CHECK_EQ(c.fortune(), expected);
}

void testInitialFloorSetup() {
  for (std::uint32_t seed = 1; seed <= 20; ++seed) {
    GameController c;
    c.startRun("Budi", std::to_string(seed), Difficulty::Normal);
    const Dungeon& d = c.dungeon();
    CHECK_EQ(d.width(), 40);
    CHECK_EQ(d.height(), 25);
    CHECK_EQ(c.playerPos(), d.start());
    CHECK_EQ(c.playerBody().x, static_cast<float>(d.start().x) + 0.5f);
    CHECK_EQ(c.playerBody().y, static_cast<float>(d.start().y) + 0.5f);
    CHECK_EQ(c.playerHp(), Player::kMaxHp);
    CHECK_EQ(c.depth(), 1);
    CHECK(!c.isOver());
    CHECK_EQ(manhattan(petRockPos(d), d.start()), 1);
    CHECK_EQ(c.inventoryNames(),
             (std::vector<std::string>{"Potion", "Wobbly Scroll"}));
    CHECK(c.statusNames().empty());
  }
}

// ---------------------------------------------------------------------------
// Gerak real-time
// ---------------------------------------------------------------------------

void testContinuousMovement() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  const Vec2 before = c.playerBody();
  c.update(0.1f, Vec2{1.0f, 0.0f});
  CHECK(c.playerBody().x > before.x);
  CHECK_EQ(c.playerBody().y, before.y);
  CHECK_EQ(c.summary().steps, 0);  // belum melewati batas petak

  const Vec2 mid = c.playerBody();
  c.update(0.5f, Vec2{1.0f, 0.0f});  // dt dibatasi 0,1
  CHECK(c.playerBody().x > mid.x);
  CHECK(c.playerBody().x - mid.x <= 0.46f);
}

void testDiagonalIsNormalized() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  const Vec2 before = c.playerBody();
  c.update(0.1f, Vec2{1.0f, 1.0f});
  const float dx = c.playerBody().x - before.x;
  const float dy = c.playerBody().y - before.y;
  CHECK(std::fabs(dx - dy) < 0.0001f);
  CHECK(std::fabs(std::sqrt(dx * dx + dy * dy) - 0.45f) < 0.02f);
}

void testNeverEntersWall() {
  for (std::uint32_t seed : {8u, 9u, 10u}) {
    GameController c;
    c.startRun("Budi", std::to_string(seed), Difficulty::Mudah);
    bool inside = true;
    for (int i = 0; i < 60 && !c.isOver(); ++i) {
      c.update(0.1f, kDirs[i % 4]);
      const Vec2 b = c.playerBody();
      const Pos cell{static_cast<int>(std::floor(b.x)),
                     static_cast<int>(std::floor(b.y))};
      if (!c.dungeon().inBounds(cell) ||
          !c.dungeon().tile(cell).isWalkable()) {
        inside = false;
      }
    }
    CHECK(inside);
  }
}

void testWallBumpOncePerContact() {
  GameController c;
  Recorder recorder;
  c.addObserver(&recorder);
  c.startRun("Budi", "5", Difficulty::Mudah);

  Dungeon& d = mutableDungeon(c);
  Pos spot;
  CHECK(findWallOnLeftOpenRight(d, spot));
  d.tile(spot).setSafe(true);  // bullet tidak mengganggu skenario
  playerOf(c).setPos(spot);
  recorder.events.clear();

  for (int i = 0; i < 20; ++i) c.update(0.05f, Vec2{-1.0f, 0.0f});
  CHECK_EQ(recorder.count(EventType::WallBump), 1);

  for (int i = 0; i < 5; ++i) c.update(0.05f, Vec2{1.0f, 0.0f});
  for (int i = 0; i < 6; ++i) c.update(0.05f, Vec2{-1.0f, 0.0f});
  CHECK_EQ(recorder.count(EventType::WallBump), 2);
}

// ---------------------------------------------------------------------------
// Seed lantai, safe room, dan peti
// ---------------------------------------------------------------------------

void testFloorSeedDeterministic() {
  GameController a;
  GameController b;
  a.startRun("Budi", "123", Difficulty::Normal);
  b.startRun("Budi", "123", Difficulty::Normal);
  CHECK_EQ(a.runSeed(), 123u);
  CHECK_EQ(a.floorSeed(), b.floorSeed());
  CHECK_EQ(a.dungeon().start(), b.dungeon().start());
  CHECK_EQ(a.dungeon().stairs(), b.dungeon().stairs());
  CHECK_EQ(a.dungeon().lootCenter().has_value(),
           b.dungeon().lootCenter().has_value());
}

void testChestCountFollowsSeed() {
  for (unsigned seed = 1; seed <= 100; ++seed) {
    GameController a;
    GameController b;
    a.startRun("Budi", std::to_string(seed), Difficulty::Normal);
    b.startRun("Budi", std::to_string(seed), Difficulty::Normal);
    CHECK_EQ(chestsOf(mutableDungeon(a)).size(),
             chestsOf(mutableDungeon(b)).size());
  }

  std::set<std::size_t> counts;
  int withLoot = 0;
  int withoutLoot = 0;
  for (unsigned seed = 1; seed <= 300; ++seed) {
    GameController c;
    c.startRun("Budi", std::to_string(seed), Difficulty::Normal);
    const auto chests = chestsOf(mutableDungeon(c));
    if (!c.dungeon().lootCenter().has_value()) {
      ++withoutLoot;
      CHECK(chests.empty());
      continue;
    }
    ++withLoot;
    CHECK(chests.size() >= 1 && chests.size() <= 3);
    counts.insert(chests.size());
  }
  CHECK(withLoot > 0);
  CHECK(withoutLoot > 0);
  CHECK_EQ(counts.size(), static_cast<std::size_t>(3));
}

void testChestsPlacedInLootRoom() {
  int floorsWithLoot = 0;
  int floorsWithout = 0;
  for (unsigned seed = 1; seed <= 200; ++seed) {
    GameController c;
    c.startRun("Tester", std::to_string(seed), Difficulty::Normal);
    Dungeon& d = mutableDungeon(c);
    const auto chests = chestsOf(d);
    if (!d.lootCenter().has_value()) {
      ++floorsWithout;
      CHECK(chests.empty());
      continue;
    }
    ++floorsWithLoot;
    std::set<std::pair<int, int>> seen;
    for (const Chest* chest : chests) {
      CHECK(d.tile(chest->pos()).isSafe());
      CHECK(chest->pos() != *d.lootCenter());
      CHECK(seen.insert({chest->pos().x, chest->pos().y}).second);
      CHECK(!chest->loot().empty());
      CHECK_EQ(chest->loot()[0]->name(), std::string("Potion"));
      CHECK(chest->loot().size() <= 2);
    }
  }
  CHECK(floorsWithLoot > 0);
  CHECK(floorsWithout > 0);
}

void testScrollSometimesAccompaniesPotion() {
  int withScroll = 0;
  int total = 0;
  for (unsigned seed = 1; seed <= 300; ++seed) {
    GameController c;
    c.startRun("Tester", std::to_string(seed), Difficulty::Normal);
    for (Chest* chest : chestsOf(mutableDungeon(c))) {
      ++total;
      if (chest->loot().size() == 2) ++withScroll;
    }
  }
  CHECK(total > 0);
  CHECK(withScroll > 0);
  CHECK(withScroll < total);
}

void testOpeningChestGivesItemAndRemovesChest() {
  GameController c;
  Recorder recorder;
  c.addObserver(&recorder);
  c.startRun("Budi", "5", Difficulty::Mudah);
  Pos chest;
  CHECK(putChestBesidePlayer(c, {std::make_shared<Potion>()}, chest));
  const std::size_t before = c.inventoryNames().size();
  recorder.events.clear();

  const Vec2 toward = towardPos(c, chest);
  for (int i = 0; i < 20 && mutableDungeon(c).entityAt(chest) != nullptr; ++i) {
    c.update(0.1f, toward);
  }

  const std::vector<std::string> names = c.inventoryNames();
  CHECK_EQ(names.size(), before + 1);
  CHECK_EQ(names.back(), std::string("Potion"));
  CHECK(mutableDungeon(c).entityAt(chest) == nullptr);
  CHECK_EQ(recorder.count(EventType::ChestOpened), 1);
  CHECK(logContains(c, "You opened the Chest. It contained: Potion."));
}

void testChestWithTwoItemsGivesBoth() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  Pos chest;
  CHECK(putChestBesidePlayer(
      c, {std::make_shared<Potion>(), std::make_shared<Scroll>()}, chest));
  const Vec2 toward = towardPos(c, chest);
  for (int i = 0; i < 20 && mutableDungeon(c).entityAt(chest) != nullptr; ++i) {
    c.update(0.1f, toward);
  }
  CHECK_EQ(c.inventoryNames(),
           (std::vector<std::string>{"Potion", "Wobbly Scroll", "Potion",
                                     "Wobbly Scroll"}));
}

void testFullInventoryRejectsChest() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  Pos chest;
  CHECK(putChestBesidePlayer(c, {std::make_shared<Potion>()}, chest));
  Player& me = playerOf(c);
  while (me.inventory().size() < 9) {
    me.inventory().push_back(std::make_shared<Potion>());
  }
  const Vec2 toward = towardPos(c, chest);
  for (int i = 0; i < 10; ++i) c.update(0.1f, toward);

  CHECK(mutableDungeon(c).entityAt(chest) != nullptr);
  CHECK_EQ(me.inventory().size(), static_cast<std::size_t>(9));
  CHECK(logContains(c, "Inventory full. The chest cannot be opened."));
}

void testInventoryLimitCountsChestContents() {
  {
    GameController c;
    c.startRun("Budi", "5", Difficulty::Mudah);
    Pos chest;
    CHECK(putChestBesidePlayer(
        c, {std::make_shared<Potion>(), std::make_shared<Scroll>()}, chest));
    Player& me = playerOf(c);
    while (me.inventory().size() < 8) {
      me.inventory().push_back(std::make_shared<Potion>());
    }
    const Vec2 toward = towardPos(c, chest);
    for (int i = 0; i < 10; ++i) c.update(0.1f, toward);
    CHECK(mutableDungeon(c).entityAt(chest) != nullptr);
    CHECK_EQ(me.inventory().size(), static_cast<std::size_t>(8));
  }
  {
    GameController c;
    c.startRun("Budi", "5", Difficulty::Mudah);
    Pos chest;
    CHECK(putChestBesidePlayer(
        c, {std::make_shared<Potion>(), std::make_shared<Scroll>()}, chest));
    Player& me = playerOf(c);
    while (me.inventory().size() < 7) {
      me.inventory().push_back(std::make_shared<Potion>());
    }
    const Vec2 toward = towardPos(c, chest);
    for (int i = 0; i < 20 && mutableDungeon(c).entityAt(chest) != nullptr; ++i) {
      c.update(0.1f, toward);
    }
    CHECK(mutableDungeon(c).entityAt(chest) == nullptr);
    CHECK_EQ(me.inventory().size(), static_cast<std::size_t>(9));
  }
}

void testPetRockFollowsPlayer() {
  GameController c;
  c.startRun("Budi", "12", Difficulty::Mudah);
  Dungeon& d = mutableDungeon(c);

  const Player* hero = d.player();
  const PetRock* rock = d.petRock();
  std::vector<Entity*> toRemove;
  for (const auto& entity : d.entities()) {
    if (entity.get() != hero && entity.get() != rock) {
      toRemove.push_back(entity.get());
    }
  }
  for (Entity* entity : toRemove) d.removeEntity(*entity);

  const Pos rockStart = petRockPos(d);
  CHECK(rockStart != (Pos{-1, -1}));

  Pos target{-1, -1};
  for (int y = 0; y < d.height() && target.x < 0; ++y) {
    for (int x = 0; x < d.width(); ++x) {
      const Pos p{x, y};
      if (d.tile(p).type() != Floor) continue;
      if (d.entityAt(p) != nullptr) continue;
      if (manhattan(p, rockStart) < 8) continue;
      target = p;
      break;
    }
  }
  CHECK(target.x >= 0);
  if (target.x < 0) return;

  d.tile(target).setSafe(true);  // hindari kematian saat tes panjang
  playerOf(c).setPos(target);

  bool stayedOnFloor = true;
  for (int i = 0; i < 900 && manhattan(petRockPos(d), target) > 1; ++i) {
    c.update(1.0f / 60.0f, Vec2{});
    const Pos rock = petRockPos(d);
    if (!d.inBounds(rock) || !d.tile(rock).isWalkable()) stayedOnFloor = false;
  }

  CHECK(stayedOnFloor);
  CHECK(manhattan(petRockPos(d), target) <= 1);
  CHECK(petRockPos(d) != target);
}

void testCornerAssistPushesDownAwayFromUpperWall() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  openArena(c, Pos{20, 12}, 4);
  Dungeon& d = mutableDungeon(c);
  d.tile(Pos{19, 11}).setType(Wall);
  d.tile(Pos{19, 12}).setType(Wall);

  for (int i = 0; i < 120; ++i) c.update(1.0f / 60.0f, Vec2{-1.0f, 0.0f});
  CHECK(c.playerBody().y > 13.0f);
  CHECK(c.playerBody().x < 19.5f);
}

void testCornerAssistWorksWhenBodyStraddlesRows() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  openArena(c, Pos{20, 12}, 4);
  Dungeon& d = mutableDungeon(c);
  d.tile(Pos{19, 12}).setType(Wall);  // hanya baris atas badan yang tertutup
  playerOf(c).setBody(Vec2{20.5f, 12.7f});

  for (int i = 0; i < 120; ++i) c.update(1.0f / 60.0f, Vec2{-1.0f, 0.0f});
  CHECK(c.playerBody().y > 13.3f);
  CHECK(c.playerBody().x < 19.5f);
}

void testCornerAssistPushesUpAwayFromLowerWall() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  openArena(c, Pos{20, 12}, 4);
  Dungeon& d = mutableDungeon(c);
  d.tile(Pos{19, 12}).setType(Wall);
  d.tile(Pos{19, 13}).setType(Wall);

  for (int i = 0; i < 120; ++i) c.update(1.0f / 60.0f, Vec2{-1.0f, 0.0f});
  CHECK(c.playerBody().y < 12.0f);
  CHECK(c.playerBody().x < 19.5f);
}

void testCornerAssistKeepsCourseInStraightCorridor() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  openArena(c, Pos{20, 12}, 4);
  Dungeon& d = mutableDungeon(c);
  d.tile(Pos{19, 11}).setType(Wall);
  d.tile(Pos{19, 13}).setType(Wall);

  for (int i = 0; i < 60; ++i) c.update(1.0f / 60.0f, Vec2{-1.0f, 0.0f});
  CHECK(std::fabs(c.playerBody().y - 12.5f) < 0.0001f);
  CHECK(c.playerBody().x < 19.5f);
}

void testCornerAssistLooksOnlyOneTileAhead() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  openArena(c, Pos{20, 12}, 4);
  Dungeon& d = mutableDungeon(c);
  d.tile(Pos{19, 12}).setType(Wall);
  d.tile(Pos{18, 11}).setType(Wall);  // dua petak di depan, tidak boleh dipakai

  for (int i = 0; i < 60; ++i) c.update(1.0f / 60.0f, Vec2{-1.0f, 0.0f});
  CHECK(std::fabs(c.playerBody().y - 12.5f) < 0.0001f);
  CHECK(c.playerBody().x > 20.0f);  // tertahan, belum menembus dinding
}

void testCornerAssistPushesLeftAwayFromRightWall() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  openArena(c, Pos{20, 12}, 4);
  Dungeon& d = mutableDungeon(c);
  d.tile(Pos{20, 11}).setType(Wall);
  d.tile(Pos{21, 11}).setType(Wall);

  for (int i = 0; i < 120; ++i) c.update(1.0f / 60.0f, Vec2{0.0f, -1.0f});
  CHECK(c.playerBody().x < 19.9f);
  CHECK(c.playerBody().y < 11.5f);
}

// ---------------------------------------------------------------------------
// Bullet, damage, i-frame, kematian
// ---------------------------------------------------------------------------

void testBulletsAppearAndMove() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  advance(c, 1.0f, Vec2{});
  CHECK(!c.bullets().empty());

  const std::vector<Bullet> before = c.bullets();
  c.update(0.1f, Vec2{});
  bool moved = c.bullets().size() != before.size();
  for (std::size_t i = 0; !moved && i < before.size() && i < c.bullets().size();
       ++i) {
    if (std::fabs(before[i].pos.x - c.bullets()[i].pos.x) > 0.0001f ||
        std::fabs(before[i].pos.y - c.bullets()[i].pos.y) > 0.0001f) {
      moved = true;
    }
  }
  CHECK(moved);
}

void testBulletDamageAndInvulnerability() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  const Vec2 body = c.playerBody();

  c.spawnBullet(body, Vec2{});
  c.update(1.0f / 60.0f, Vec2{});
  const int lost = Player::kMaxHp - c.playerHp();
  CHECK(lost >= GameController::kBulletDamageMin);
  CHECK(lost <= GameController::kBulletDamageMax);
  CHECK_EQ(c.lastDamage(), lost);
  CHECK(c.isInvulnerable());

  const int hp = c.playerHp();
  c.spawnBullet(body, Vec2{20.0f, 0.0f});  // lewat saat kebal
  advance(c, 0.2f, Vec2{});
  CHECK_EQ(c.playerHp(), hp);
  CHECK(c.isInvulnerable());

  advance(c, 0.2f, Vec2{});
  CHECK(!c.isInvulnerable());

  c.spawnBullet(c.playerBody(), Vec2{});
  c.update(1.0f / 60.0f, Vec2{});
  const int lostAgain = hp - c.playerHp();
  CHECK(lostAgain >= GameController::kBulletDamageMin);
  CHECK(lostAgain <= GameController::kBulletDamageMax);
  CHECK_EQ(c.lastDamage(), lostAgain);
}

void testBulletDiesInSafeRoomWithoutDamage() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  Dungeon& d = mutableDungeon(c);
  const Pos p = c.playerPos();
  d.tile(p).setSafe(true);
  const int hp = c.playerHp();
  c.spawnBullet(c.playerBody(), Vec2{});
  c.update(1.0f / 60.0f, Vec2{});
  CHECK_EQ(c.playerHp(), hp);
  CHECK(!bulletNear(c, c.playerBody(), 0.2f));
}

void testDeathByBullet() {
  GameController c;
  Recorder recorder;
  c.addObserver(&recorder);
  c.startRun("Budi", "5", Difficulty::Mudah);
  playerOf(c).takeDamage(Player::kMaxHp - 1);
  c.spawnBullet(c.playerBody(), Vec2{});
  c.update(1.0f / 60.0f, Vec2{});
  CHECK(c.isOver());
  CHECK_EQ(recorder.count(EventType::PlayerDied), 1);
  CHECK_EQ(recorder.events.back().detail, std::string("Bullet"));
  CHECK_THROWS(c.update(0.016f, Vec2{}), InvalidMoveException);
}

void testGiveUpEndsRun() {
  GameController c;
  Recorder recorder;
  c.addObserver(&recorder);
  c.startRun("Budi", "5", Difficulty::Mudah);
  c.giveUp();
  CHECK(c.isOver());
  CHECK_EQ(c.playerHp(), 0);
  CHECK_EQ(recorder.count(EventType::PlayerDied), 1);
  CHECK_EQ(recorder.events.back().detail, std::string("Esc"));
  CHECK_THROWS(c.update(0.016f, Vec2{}), InvalidMoveException);
}

// ---------------------------------------------------------------------------
// Status real-time
// ---------------------------------------------------------------------------

void testStatusExpiresWithTime() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  playerOf(c).addStatus(std::make_unique<Hiccups>(0.5f));
  CHECK_EQ(c.statusNames().size(), static_cast<std::size_t>(1));
  advance(c, 0.3f, Vec2{});
  CHECK_EQ(c.statusNames().size(), static_cast<std::size_t>(1));
  advance(c, 0.3f, Vec2{});
  CHECK(c.statusNames().empty());
}

void testHiccupsMovesPlayerWithoutInput() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  playerOf(c).addStatus(std::make_unique<Hiccups>(5.0f));
  const Vec2 start = c.playerBody();
  float farthest = 0.0f;
  for (int i = 0; i < 120 && !c.isOver(); ++i) {
    c.update(1.0f / 60.0f, Vec2{});
    farthest = std::max(farthest, length(c.playerBody() - start));
  }
  CHECK(farthest > 0.3f);
}

// Status penghitung: setiap tick status memanggil modifyMove sekali, jadi
// jumlah panggilan = jumlah tick status yang terjadi.
class CountingStatus : public StatusEffect {
 public:
  CountingStatus() : StatusEffect(5.0f) {}
  std::string name() const override { return "Counting"; }
  Dir modifyMove(Dir requested, Rng& /*rng*/) override {
    ++ticks;
    return requested;
  }
  int ticks = 0;
};

// Sisa detik status tidak hilang: kadens status sama pada dt kecil dan besar.
void testStatusCadenceIndependentOfFrameRate() {
  // Empat detik simulasi: 240 frame @ 1/60 dan 40 frame @ 0,1 (dt maksimum).
  // Kadens 0,25 s berarti 16 tick; reset ke nol akan membuat frame 0,1 s
  // hanya mendapat 13 tick.
  GameController fine;
  fine.startRun("Budi", "5", Difficulty::Mudah);
  auto fineStatus = std::make_unique<CountingStatus>();
  CountingStatus* fineCount = fineStatus.get();
  playerOf(fine).addStatus(std::move(fineStatus));
  mutableDungeon(fine).tile(fine.playerPos()).setSafe(true);
  for (int i = 0; i < 240 && !fine.isOver(); ++i) fine.update(1.0f / 60.0f, Vec2{});

  GameController coarse;
  coarse.startRun("Budi", "5", Difficulty::Mudah);
  auto coarseStatus = std::make_unique<CountingStatus>();
  CountingStatus* coarseCount = coarseStatus.get();
  playerOf(coarse).addStatus(std::move(coarseStatus));
  mutableDungeon(coarse).tile(coarse.playerPos()).setSafe(true);
  for (int i = 0; i < 40 && !coarse.isOver(); ++i) coarse.update(0.1f, Vec2{});

  CHECK_EQ(fineCount->ticks, 16);
  CHECK_EQ(coarseCount->ticks, 16);
}

// Frame yang turun lantai tetap mengurangi status (tick sebelum descend).
void testDescendFrameStillTicksStatus() {
  GameController c;
  c.startRun("Budi", "3", Difficulty::Normal);
  playerOf(c).addStatus(std::make_unique<Hiccups>(0.05f));
  playerOf(c).setPos(mutableDungeon(c).stairs());
  c.update(0.1f, Vec2{});

  CHECK_EQ(c.depth(), 2);
  CHECK(c.statusNames().empty());
}

void testScrollUseAddsScore() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  const int before = c.summary().score;
  c.useItem(1);  // Gulungan Oleng
  CHECK_EQ(c.summary().score, before + 25);
  CHECK(logContains(c, "Score +25."));

  const int afterScroll = c.summary().score;
  c.useItem(0);  // Ramuan tidak memberi skor
  CHECK_EQ(c.summary().score, afterScroll);
}

void testBulletHitReducesScore() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  c.useItem(1);  // beri skor awal +25
  const int before = c.summary().score;
  c.spawnBullet(c.playerBody(), Vec2{});
  c.update(1.0f / 60.0f, Vec2{});
  const int lost = Player::kMaxHp - c.playerHp();
  CHECK(lost >= GameController::kBulletDamageMin);
  CHECK(lost <= GameController::kBulletDamageMax);
  CHECK_EQ(c.lastDamage(), lost);
  CHECK_EQ(c.summary().score, before - 10);
}

void testScoreNeverGoesNegative() {
  GameController c;
  c.startRun("Budi", "5", Difficulty::Mudah);
  CHECK_EQ(c.summary().score, 0);
  c.spawnBullet(c.playerBody(), Vec2{});
  c.update(1.0f / 60.0f, Vec2{});
  CHECK_EQ(c.summary().score, 0);
}

void testHiccupsCanChangeDirection() {
  bool changed = false;
  for (std::uint32_t seed = 1; seed <= 20 && !changed; ++seed) {
    GameController c;
    c.startRun("Budi", std::to_string(seed), Difficulty::Mudah);
    playerOf(c).addStatus(std::make_unique<Hiccups>(5.0f));
    const Vec2 before = c.playerBody();
    for (int i = 0; i < 10 && !changed; ++i) {
      c.update(0.1f, Vec2{1.0f, 0.0f});
      if (std::fabs(c.playerBody().y - before.y) > 0.01f) changed = true;
    }
  }
  CHECK(changed);
}

// ---------------------------------------------------------------------------
// Item, log, tangga, determinisme
// ---------------------------------------------------------------------------

void testUseItem() {
  GameController c;
  Recorder recorder;
  c.addObserver(&recorder);
  c.startRun("Budi", "21", Difficulty::Mudah);

  std::string message;
  try {
    c.useItem(5);
  } catch (const InvalidMoveException& e) {
    message = e.what();
  }
  CHECK_EQ(message, std::string("Item not found."));

  playerOf(c).takeDamage(500'000);
  recorder.events.clear();
  c.useItem(0);
  CHECK_EQ(c.playerHp(), Player::kMaxHp - 500'000 + Potion::kHealAmount);
  CHECK_EQ(c.inventoryNames(), (std::vector<std::string>{"Wobbly Scroll"}));
  CHECK_EQ(recorder.count(EventType::StatusApplied), 0);

  c.useItem(0);
  CHECK_EQ(recorder.count(EventType::StatusApplied), 1);
  CHECK_EQ(recorder.events.back().detail, std::string("Hiccups"));
  CHECK_EQ(c.statusNames(), (std::vector<std::string>{"Hiccups"}));
  CHECK(c.inventoryNames().empty());

  CHECK_THROWS(c.useItem(0), InvalidMoveException);
}

void testLogIsCappedAt100Lines() {
  GameController c;
  c.startRun("Budi", "4", Difficulty::Mudah);
  Dungeon& d = mutableDungeon(c);
  Pos spot;
  CHECK(findWallOnLeftOpenRight(d, spot));
  d.tile(spot).setSafe(true);  // hindari kematian saat tes panjang
  playerOf(c).setPos(spot);

  for (int i = 0; i < 200; ++i) {
    c.update(0.1f, Vec2{1.0f, 0.0f});
    c.update(0.1f, Vec2{-1.0f, 0.0f});
    c.update(0.1f, Vec2{-1.0f, 0.0f});
  }
  CHECK_EQ(c.log().size(), static_cast<std::size_t>(100));
}

void testDescendingStairsTriggersFloorChanged() {
  GameController c;
  Recorder recorder;
  c.addObserver(&recorder);
  c.startRun("Budi", "3", Difficulty::Normal);
  playerOf(c).takeDamage(5);
  playerOf(c).addStatus(std::make_unique<Overconfident>(10.0f));
  const std::uint32_t firstSeed = c.floorSeed();

  Dungeon& d = mutableDungeon(c);
  playerOf(c).setPos(d.stairs());
  recorder.events.clear();
  c.update(0.0f, Vec2{});

  CHECK_EQ(c.depth(), 2);
  CHECK_EQ(c.playerPos(), c.dungeon().start());
  CHECK_EQ(c.playerHp(), Player::kMaxHp - 5);
  CHECK_EQ(c.inventoryNames(),
           (std::vector<std::string>{"Potion", "Wobbly Scroll"}));
  CHECK_EQ(c.statusNames(),
           (std::vector<std::string>{"Overconfident"}));
  CHECK(c.floorSeed() != firstSeed);
  CHECK_EQ(recorder.count(EventType::FloorChanged), 1);
  CHECK_EQ(recorder.events.back().value, 2);
  CHECK_EQ(manhattan(petRockPos(c.dungeon()), c.dungeon().start()), 1);
}

struct Trace {
  std::deque<std::string> log;
  std::string fortune;
  int score = 0;
  int depth = 0;
  int steps = 0;
  int hp = 0;
  bool over = false;
  Vec2 body;
  Pos start;
  Pos stairs;
  std::size_t bulletCount = 0;
  std::vector<Vec2> bulletPositions;
  std::vector<EventType> types;
  std::vector<std::string> details;
};

Trace play(const std::string& seedText, Difficulty difficulty) {
  GameController c;
  Recorder recorder;
  c.addObserver(&recorder);
  c.startRun("Budi", seedText, difficulty);

  const Vec2 script[8] = {Vec2{1, 0},  Vec2{1, 0},  Vec2{0, 1}, Vec2{0, 1},
                          Vec2{-1, 0}, Vec2{0, 0},  Vec2{0, -1}, Vec2{1, 0}};
  for (int i = 0; i < 300 && !c.isOver(); ++i) {
    if (i % 41 == 40 && !c.inventoryNames().empty()) {
      c.useItem(0);
    } else {
      c.update(1.0f / 60.0f, script[(i * 5 + i / 7) % 8]);
    }
  }

  Trace t;
  t.log = c.log();
  t.fortune = c.fortune();
  const RunSummary s = c.summary();
  t.score = s.score;
  t.depth = s.depth;
  t.steps = s.steps;
  t.hp = c.playerHp();
  t.over = c.isOver();
  t.body = c.playerBody();
  t.start = c.dungeon().start();
  t.stairs = c.dungeon().stairs();
  t.bulletCount = c.bullets().size();
  for (const Bullet& b : c.bullets()) t.bulletPositions.push_back(b.pos);
  for (const auto& e : recorder.events) {
    t.types.push_back(e.type);
    t.details.push_back(e.detail);
  }
  return t;
}

void expectSameTrace(const Trace& a, const Trace& b) {
  CHECK(a.log == b.log);
  CHECK_EQ(a.fortune, b.fortune);
  CHECK_EQ(a.score, b.score);
  CHECK_EQ(a.depth, b.depth);
  CHECK_EQ(a.steps, b.steps);
  CHECK_EQ(a.hp, b.hp);
  CHECK_EQ(a.over, b.over);
  CHECK_EQ(a.body.x, b.body.x);
  CHECK_EQ(a.body.y, b.body.y);
  CHECK_EQ(a.start, b.start);
  CHECK_EQ(a.stairs, b.stairs);
  CHECK_EQ(a.bulletCount, b.bulletCount);
  CHECK(a.bulletPositions.size() == b.bulletPositions.size());
  for (std::size_t i = 0;
       i < a.bulletPositions.size() && i < b.bulletPositions.size(); ++i) {
    CHECK_EQ(a.bulletPositions[i].x, b.bulletPositions[i].x);
    CHECK_EQ(a.bulletPositions[i].y, b.bulletPositions[i].y);
  }
  CHECK(a.types == b.types);
  CHECK(a.details == b.details);
}

void testSameSeedGivesIdenticalRun() {
  for (std::uint32_t seed : {1u, 2u, 3u, 42u}) {
    const Trace a = play(std::to_string(seed), Difficulty::Normal);
    const Trace b = play(std::to_string(seed), Difficulty::Normal);
    expectSameTrace(a, b);
  }

  expectSameTrace(play("7", Difficulty::Sulit),
                  play("000000007", Difficulty::Sulit));

  std::set<std::pair<int, int>> layouts;
  for (std::uint32_t seed = 1; seed <= 10; ++seed) {
    const Trace t = play(std::to_string(seed), Difficulty::Mudah);
    layouts.insert({t.start.x * 100 + t.start.y,
                    t.stairs.x * 100 + t.stairs.y});
  }
  CHECK(layouts.size() >= 2);
}

bool stateIsConsistent(const GameController& c) {
  const Dungeon& d = c.dungeon();
  if (c.playerHp() < 0 || c.playerHp() > Player::kMaxHp) return false;
  const Vec2 b = c.playerBody();
  const Pos cell{static_cast<int>(std::floor(b.x)),
                 static_cast<int>(std::floor(b.y))};
  if (!d.inBounds(cell) || !d.tile(cell).isWalkable()) return false;
  if (c.log().size() > 100) return false;
  if (c.bullets().size() > 300) return false;
  if (c.inventoryNames().size() > 9) return false;

  const RunSummary s = c.summary();
  return s.score >= 0;
}

void testRandomPlayKeepsInvariants() {
  for (std::uint32_t seed = 1; seed <= 12; ++seed) {
    GameController c;
    c.startRun("Budi", std::to_string(seed), Difficulty::Normal);
    Rng picker(seed * 7919u);

    bool consistent = true;
    for (int i = 0; i < 250 && !c.isOver(); ++i) {
      const int roll = static_cast<int>(picker() % 6u);
      try {
        if (roll == 5 && !c.inventoryNames().empty()) {
          c.useItem(0);
        } else {
          c.update(1.0f / 60.0f, kDirs[static_cast<std::size_t>(roll % 4)]);
        }
      } catch (const GameException&) {
        consistent = false;
      }
      if (!stateIsConsistent(c)) consistent = false;
    }
    CHECK(consistent);
  }
}

}  // namespace

int main() {
  testNameValidation();
  testSeedParsing();
  testFortuneTeller();
  testActionsBeforeStartThrow();
  testStartRunRejectsBadInput();
  testRunStartedEventAndPlayerName();
  testFortuneComesRightAfterSeeding();
  testInitialFloorSetup();
  testContinuousMovement();
  testDiagonalIsNormalized();
  testNeverEntersWall();
  testWallBumpOncePerContact();
  testFloorSeedDeterministic();
  testChestCountFollowsSeed();
  testChestsPlacedInLootRoom();
  testScrollSometimesAccompaniesPotion();
  testOpeningChestGivesItemAndRemovesChest();
  testChestWithTwoItemsGivesBoth();
  testFullInventoryRejectsChest();
  testInventoryLimitCountsChestContents();
  testPetRockFollowsPlayer();
  testCornerAssistPushesDownAwayFromUpperWall();
  testCornerAssistWorksWhenBodyStraddlesRows();
  testCornerAssistPushesUpAwayFromLowerWall();
  testCornerAssistKeepsCourseInStraightCorridor();
  testCornerAssistLooksOnlyOneTileAhead();
  testCornerAssistPushesLeftAwayFromRightWall();
  testBulletsAppearAndMove();
  testBulletDamageAndInvulnerability();
  testBulletDiesInSafeRoomWithoutDamage();
  testDeathByBullet();
  testGiveUpEndsRun();
  testStatusExpiresWithTime();
  testStatusCadenceIndependentOfFrameRate();
  testDescendFrameStillTicksStatus();
  testHiccupsMovesPlayerWithoutInput();
  testScrollUseAddsScore();
  testBulletHitReducesScore();
  testScoreNeverGoesNegative();
  testHiccupsCanChangeDirection();
  testUseItem();
  testLogIsCappedAt100Lines();
  testDescendingStairsTriggersFloorChanged();
  testSameSeedGivesIdenticalRun();
  testRandomPlayKeepsInvariants();
  return check_summary();
}
