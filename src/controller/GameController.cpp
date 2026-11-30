#include "controller/GameController.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <queue>
#include <random>
#include <utility>
#include <vector>

#include "controller/InputValidator.hpp"
#include "core/BulletPattern.hpp"
#include "core/Chest.hpp"
#include "core/Exceptions.hpp"
#include "core/Item.hpp"
#include "core/ItemFactory.hpp"
#include "core/PetRock.hpp"
#include "core/Player.hpp"
#include "core/Seed.hpp"
#include "core/Tile.hpp"

namespace rogue {

namespace {

constexpr int kMapWidth = 40;
constexpr int kMapHeight = 25;
constexpr std::size_t kMaxLogLines = 100;
constexpr std::size_t kMaxInventory = 9;  // hanya tombol 1-9 yang bisa memakai item
constexpr int kChestScrollChance = 30;    // persen
constexpr int kMaxChestsPerRoom = 3;
constexpr float kPlayerSpeed = 4.5f;      // petak per detik
constexpr float kPlayerRadius = 0.32f;
constexpr float kPlayerHitRadius = 0.25f;
constexpr float kMaxDt = 0.1f;
constexpr float kStatusInterval = 0.25f;
constexpr float kPetSpeed = 4.0f;           // petak per detik (sedikit di bawah player)
constexpr float kCornerAssistSpeed = 2.0f;  // petak per detik
constexpr int kDifficultyRampFloors = 3;
constexpr float kDifficultyRampSpeed = 0.04f;
constexpr float kDifficultyRampInterval = 0.04f;
constexpr float kMaxSpeedScale = 1.6f;
constexpr float kMinIntervalScale = 0.6f;

bool circleHitsWall(const Dungeon& dungeon, Vec2 center, float radius) {
  const int minX = static_cast<int>(std::floor(center.x - radius));
  const int maxX = static_cast<int>(std::floor(center.x + radius));
  const int minY = static_cast<int>(std::floor(center.y - radius));
  const int maxY = static_cast<int>(std::floor(center.y + radius));
  for (int y = minY; y <= maxY; ++y) {
    for (int x = minX; x <= maxX; ++x) {
      const Pos p{x, y};
      if (!dungeon.inBounds(p)) return true;
      if (!dungeon.tile(p).isWalkable()) return true;
    }
  }
  return false;
}

// Satu langkah pertama dari `from` menuju `to` lewat lorong, menghindari
// tembok dan entity lain (peti). Bila tidak ada jalur, tetap di tempat.
Pos firstStepToward(const Dungeon& dungeon, Pos from, Pos to) {
  if (from == to) return from;
  const int width = dungeon.width();
  const int height = dungeon.height();
  const auto index = [width](Pos p) { return p.y * width + p.x; };

  std::vector<int> previous(static_cast<std::size_t>(width * height), -1);
  std::vector<char> seen(static_cast<std::size_t>(width * height), 0);
  std::queue<Pos> queue;
  seen[static_cast<std::size_t>(index(from))] = 1;
  queue.push(from);

  const Pos directions[4] = {Pos{0, -1}, Pos{0, 1}, Pos{-1, 0}, Pos{1, 0}};
  while (!queue.empty()) {
    const Pos current = queue.front();
    queue.pop();
    if (current == to) break;
    for (Pos direction : directions) {
      const Pos next{current.x + direction.x, current.y + direction.y};
      if (!dungeon.inBounds(next)) continue;
      const std::size_t nextIndex = static_cast<std::size_t>(index(next));
      if (seen[nextIndex] != 0) continue;
      if (!dungeon.tile(next).isWalkable()) continue;
      if (next != to && dungeon.entityAt(next) != nullptr) continue;
      seen[nextIndex] = 1;
      previous[nextIndex] = index(current);
      queue.push(next);
    }
  }

  const std::size_t target = static_cast<std::size_t>(index(to));
  if (seen[target] == 0) return from;
  int current = index(to);
  while (previous[static_cast<std::size_t>(current)] != index(from)) {
    current = previous[static_cast<std::size_t>(current)];
    if (current < 0) return from;
  }
  return Pos{current % width, current / width};
}

bool wallAt(const Dungeon& dungeon, Pos p) {
  if (!dungeon.inBounds(p)) return true;
  return !dungeon.tile(p).isWalkable();
}

// Saat gerak horizontal tertahan sudut, lihat petak di depan pada baris yang
// benar-benar ditempati lingkaran badan. Bila satu sisi tertutup, geser ke sisi
// terbuka. Bila kedua sisi tertutup, cek satu baris lagi di atas/bawah.
float verticalAssist(const Dungeon& dungeon, Vec2 body, float dirX, float dt) {
  if (dirX == 0.0f) return 0.0f;
  const int aheadX = static_cast<int>(std::floor(body.x)) + (dirX > 0.0f ? 1 : -1);
  const int top = static_cast<int>(std::floor(body.y - kPlayerRadius + 0.001f));
  const int bottom = static_cast<int>(std::floor(body.y + kPlayerRadius - 0.001f));
  const bool topWall = wallAt(dungeon, Pos{aheadX, top});
  const bool bottomWall = wallAt(dungeon, Pos{aheadX, bottom});

  int direction = 0;
  if (topWall != bottomWall) {
    direction = topWall ? 1 : -1;
  } else if (topWall) {
    const bool openAbove = !wallAt(dungeon, Pos{aheadX, top - 1});
    const bool openBelow = !wallAt(dungeon, Pos{aheadX, bottom + 1});
    if (openBelow && !openAbove) direction = 1;
    if (openAbove && !openBelow) direction = -1;
  }
  return static_cast<float>(direction) * kCornerAssistSpeed * dt;
}

// Versi vertikal: lihat kolom kiri/kanan yang ditempati badan.
float horizontalAssist(const Dungeon& dungeon, Vec2 body, float dirY, float dt) {
  if (dirY == 0.0f) return 0.0f;
  const int aheadY = static_cast<int>(std::floor(body.y)) + (dirY > 0.0f ? 1 : -1);
  const int left = static_cast<int>(std::floor(body.x - kPlayerRadius + 0.001f));
  const int right = static_cast<int>(std::floor(body.x + kPlayerRadius - 0.001f));
  const bool leftWall = wallAt(dungeon, Pos{left, aheadY});
  const bool rightWall = wallAt(dungeon, Pos{right, aheadY});

  int direction = 0;
  if (leftWall != rightWall) {
    direction = leftWall ? 1 : -1;
  } else if (leftWall) {
    const bool openLeft = !wallAt(dungeon, Pos{left - 1, aheadY});
    const bool openRight = !wallAt(dungeon, Pos{right + 1, aheadY});
    if (openRight && !openLeft) direction = 1;
    if (openLeft && !openRight) direction = -1;
  }
  return static_cast<float>(direction) * kCornerAssistSpeed * dt;
}

BulletTuning tuningFor(Difficulty difficulty, int depth) {
  float speed = 1.0f;
  float interval = 1.0f;
  if (difficulty == Difficulty::Mudah) {
    speed = 0.85f;
    interval = 1.15f;
  } else if (difficulty == Difficulty::Sulit) {
    speed = 1.15f;
    interval = 0.85f;
  }
  const int ramps = std::max(0, (depth - 1) / kDifficultyRampFloors);
  speed = std::min(kMaxSpeedScale,
                   speed * (1.0f + kDifficultyRampSpeed * static_cast<float>(ramps)));
  interval = std::max(kMinIntervalScale,
                      interval * (1.0f - kDifficultyRampInterval * static_cast<float>(ramps)));
  return BulletTuning{speed, interval};
}

Dir dominantDir(Vec2 move) {
  if (std::fabs(move.x) >= std::fabs(move.y)) {
    if (move.x > 0.0f) return Dir::Right;
    if (move.x < 0.0f) return Dir::Left;
  }
  if (move.y > 0.0f) return Dir::Down;
  if (move.y < 0.0f) return Dir::Up;
  return Dir::None;
}

Vec2 dirVector(Dir dir) {
  switch (dir) {
    case Dir::Up:
      return Vec2{0.0f, -1.0f};
    case Dir::Down:
      return Vec2{0.0f, 1.0f};
    case Dir::Left:
      return Vec2{-1.0f, 0.0f};
    case Dir::Right:
      return Vec2{1.0f, 0.0f};
    case Dir::None:
      break;
  }
  return Vec2{};
}

}  // namespace

GameController::GameController() = default;
GameController::~GameController() = default;

void GameController::addObserver(IGameObserver* observer) {
  if (observer != nullptr) observers_.push_back(observer);
}

// ---------------------------------------------------------------------------
// Memulai run
// ---------------------------------------------------------------------------

void GameController::startRun(const std::string& name,
                              const std::string& seedText,
                              Difficulty difficulty) {
  // Validasi lebih dulu: bila gagal, state lama tidak tersentuh.
  const std::string cleanName = InputValidator::validateName(name);
  const std::optional<std::uint32_t> seed = InputValidator::parseSeed(seedText);

  if (seed.has_value()) {
    runSeed_ = *seed;
  } else {
    std::random_device device;
    runSeed_ = device();
  }
  rng_.seed(runSeed_);
  // RNG khusus damage: urutan acak status effect tidak ikut tergeser.
  damageRng_.seed(mixSeed(runSeed_, 0x3001u));

  active_ = false;
  over_ = false;
  steps_ = 0;
  score_ = 0;
  lastDamage_ = 0;
  difficulty_ = difficulty;
  log_.clear();
  touchingWall_ = false;
  invulnerable_ = 0.0f;
  statusClock_ = 0.0f;
  statusDir_ = Dir::None;
  statusOverride_ = false;
  blockedChest_ = nullptr;
  fortune_ = fortuneTeller_.fortune(rng_);  // tepat setelah seed

  auto hero = std::make_unique<Player>(cleanName, Pos{});
  hero->inventory().push_back(items_.create("potion"));
  hero->inventory().push_back(items_.create("scroll"));
  buildFloor(std::move(hero));

  active_ = true;
  pushLog("Welcome, " + cleanName + "! Floor 1 awaits.");
  pushLog("Fortune: " + fortune_);
  emit(EventType::RunStarted, cleanName);
}

void GameController::buildFloor(std::unique_ptr<Player> hero) {
  floorSeed_ = makeFloorSeed(runSeed_, hero->depth());
  Rng floorRng(floorSeed_);
  dungeon_ = std::make_unique<Dungeon>(
      generator_.generate(kMapWidth, kMapHeight, floorRng, floorSeed_));
  const Pos start = dungeon_->start();
  hero->setPos(start);
  dungeon_->addPlayer(std::move(hero));
  placePetRock(start);
  placeChests();

  bullets_.clear();
  pattern_ = makeBulletPattern(runSeed_, depth(), tuningFor(difficulty_, depth()));
  invulnerable_ = 0.0f;
  touchingWall_ = false;
  statusClock_ = 0.0f;
  statusDir_ = Dir::None;
  statusOverride_ = false;
  blockedChest_ = nullptr;
}

void GameController::placePetRock(Pos start) {
  const Dir order[4] = {Dir::Up, Dir::Down, Dir::Left, Dir::Right};
  for (Dir dir : order) {
    const Pos p = step(start, dir);
    if (dungeon_->inBounds(p) && dungeon_->tile(p).isWalkable() &&
        dungeon_->entityAt(p) == nullptr) {
      dungeon_->addPetRock(std::make_unique<PetRock>(p));
      return;
    }
  }
}

void GameController::placeChests() {
  const std::optional<Pos> center = dungeon_->lootCenter();
  if (!center.has_value()) return;

  // Kandidat: petak lantai di zona aman, bukan titik tengah.
  std::vector<Pos> candidates;
  for (int y = 0; y < dungeon_->height(); ++y) {
    for (int x = 0; x < dungeon_->width(); ++x) {
      const Pos p{x, y};
      if (!dungeon_->tile(p).isSafe() || dungeon_->tile(p).type() != Floor) continue;
      if (p == *center || dungeon_->entityAt(p) != nullptr) continue;
      candidates.push_back(p);
    }
  }

  const int wanted =
      seededRange(floorSeed_, 0x2001u, 1, kMaxChestsPerRoom);
  Rng pick(mixSeed(floorSeed_, 0x2002u));
  for (int i = 0; i < wanted && !candidates.empty(); ++i) {
    const std::size_t chosen = static_cast<std::size_t>(
        std::uniform_int_distribution<int>(
            0, static_cast<int>(candidates.size()) - 1)(pick));
    const Pos p = candidates[chosen];
    candidates.erase(candidates.begin() + static_cast<std::ptrdiff_t>(chosen));

    std::vector<std::shared_ptr<Item>> loot;
    loot.push_back(items_.create("potion"));
    if (seededChance(floorSeed_, 0x2003u + static_cast<std::uint32_t>(i),
                     kChestScrollChance)) {
      loot.push_back(items_.create("scroll"));
    }
    dungeon_->addChest(std::make_unique<Chest>(p, std::move(loot)));
  }
}

// ---------------------------------------------------------------------------
// Frame permainan
// ---------------------------------------------------------------------------

void GameController::requireRunning() const {
  if (!active_ || !dungeon_) {
    throw InvalidMoveException(
        "No game is running. Start one from the menu.");
  }
  if (over_) {
    throw InvalidMoveException("The game is already over.");
  }
}

void GameController::update(float dt, Vec2 move) {
  requireRunning();
  dt = std::clamp(dt, 0.0f, kMaxDt);

  applyStatuses(dt, move);
  moveBody(move, dt);
  followWithPetRock(dt);
  openChestsOnContact();

  // I-frame dan status tetap berkurang pada frame yang turun lantai.
  if (invulnerable_ > 0.0f) {
    invulnerable_ = std::max(0.0f, invulnerable_ - dt);
  }
  tickStatuses(dt);

  if (descendIfOnStairs()) return;  // lantai baru: mulai bersih

  pattern_->update(dt, bullets_, *dungeon_);
  bullets_.advance(dt, *dungeon_);

  // Uji tabrakan tetap setelah advance, jadi tidak ada perubahan perilaku hit.
  if (invulnerable_ <= 0.0f) {
    if (bullets_.removeHits(player().body(), kPlayerHitRadius) > 0) {
      damagePlayer();
    }
  }
}

void GameController::applyStatuses(float dt, Vec2& move) {
  Player& me = player();
  if (me.statuses().empty()) {
    statusOverride_ = false;
    statusDir_ = Dir::None;
  }

  auto applyOverride = [&]() {
    if (statusOverride_) move = dirVector(statusDir_);
  };
  applyOverride();

  statusClock_ += dt;
  if (statusClock_ < kStatusInterval) return;
  // Kurangi, bukan reset: sisa detik tidak hilang, jadi kadens status sama
  // di 20 fps maupun 144 fps.
  statusClock_ -= kStatusInterval;

  const Dir dominant = dominantDir(move);
  Dir dir = dominant;
  for (auto& status : me.statuses()) dir = status->modifyMove(dir, rng_);

  if (dir != dominant) {
    statusOverride_ = true;
    statusDir_ = dir;
  } else {
    statusOverride_ = false;
    statusDir_ = Dir::None;
  }
  applyOverride();
}

void GameController::moveBody(Vec2 move, float dt) {
  Player& me = player();
  const Vec2 delta = normalized(move) * (kPlayerSpeed * dt);
  const Pos tileBefore = me.pos();
  Vec2 body = me.body();

  bool blocked = false;
  const Vec2 tryX{body.x + delta.x, body.y};
  if (circleHitsWall(*dungeon_, tryX, kPlayerRadius)) {
    blocked = true;
    const float shift = verticalAssist(*dungeon_, body, delta.x, dt);
    if (shift != 0.0f) {
      const Vec2 nudged{body.x, body.y + shift};
      if (!circleHitsWall(*dungeon_, nudged, kPlayerRadius)) body.y = nudged.y;
    }
  } else {
    body.x = tryX.x;
  }
  const Vec2 tryY{body.x, body.y + delta.y};
  if (circleHitsWall(*dungeon_, tryY, kPlayerRadius)) {
    blocked = true;
    const float shift = horizontalAssist(*dungeon_, body, delta.y, dt);
    if (shift != 0.0f) {
      const Vec2 nudged{body.x + shift, body.y};
      if (!circleHitsWall(*dungeon_, nudged, kPlayerRadius)) body.x = nudged.x;
    }
  } else {
    body.y = tryY.y;
  }
  me.setBody(body);

  if (blocked) {
    if (!touchingWall_) {
      touchingWall_ = true;
      emit(EventType::WallBump);
      pushLog("You hit a wall. The wall does not apologize.");
    }
  } else {
    touchingWall_ = false;
  }

  if (me.pos() != tileBefore) {
    ++steps_;
    ++score_;
    emit(EventType::Moved);
  }
}

void GameController::followWithPetRock(float dt) {
  Player& me = player();
  PetRock* rock = dungeon_->petRock();
  if (rock == nullptr) return;
  if (manhattan(rock->pos(), me.pos()) <= 1) return;

  const Pos next = firstStepToward(*dungeon_, rock->pos(), me.pos());
  if (next == rock->pos()) return;

  const Vec2 target{static_cast<float>(next.x) + 0.5f,
                    static_cast<float>(next.y) + 0.5f};
  const Vec2 delta = target - rock->body();
  const float distance = length(delta);
  if (distance <= 0.0001f) return;

  const float step = kPetSpeed * dt;
  if (step >= distance) {
    rock->setBody(target);
  } else {
    rock->setBody(rock->body() + normalized(delta) * step);
  }
}

void GameController::openChestsOnContact() {
  Player& me = player();
  Chest* touched = nullptr;
  for (Chest* chest : dungeon_->chests()) {
    if (chest == nullptr || !chest->isAlive()) continue;
    const Vec2 center{static_cast<float>(chest->pos().x) + 0.5f,
                      static_cast<float>(chest->pos().y) + 0.5f};
    const Vec2 body = me.body();
    if (std::fabs(body.x - center.x) < 0.5f + kPlayerRadius &&
        std::fabs(body.y - center.y) < 0.5f + kPlayerRadius) {
      touched = chest;
      break;
    }
  }

  if (touched == nullptr) {
    blockedChest_ = nullptr;
    return;
  }

  if (me.inventory().size() + touched->loot().size() > kMaxInventory) {
    if (blockedChest_ != touched) {
      blockedChest_ = touched;
      pushLog("Inventory full. The chest cannot be opened.");
    }
    return;
  }

  blockedChest_ = nullptr;
  openChest(me, *touched);
}

bool GameController::descendIfOnStairs() {
  if (dungeon_->tile(player().pos()).type() != Stairs) return false;
  descend();
  return true;
}

void GameController::damagePlayer() {
  Player& me = player();
  const int damage = std::uniform_int_distribution<int>(
      kBulletDamageMin, kBulletDamageMax)(damageRng_);
  lastDamage_ = damage;
  me.takeDamage(damage);
  score_ = std::max(0, score_ - 10);
  invulnerable_ = kInvulnerableSeconds;
  emit(EventType::Attacked, "Bullet", damage);
  pushLog("You were hit by a bullet (-" + std::to_string(damage) + " HP).");
  if (!me.isAlive()) {
    over_ = true;
    pushLog("You died to a bullet. At least you became a funny story.");
    emit(EventType::PlayerDied, "Bullet");
  }
}

void GameController::giveUp() {
  if (!active_ || !dungeon_ || over_) return;
  Player& me = player();
  me.takeDamage(me.hp());  // pemain dianggap mati
  over_ = true;
  pushLog("You gave up. The dungeon will remember that.");
  emit(EventType::PlayerDied, "Esc");
}

void GameController::openChest(Player& me, Chest& chest) {
  const std::vector<std::shared_ptr<Item>> loot = chest.takeLoot();

  std::string names;
  for (const auto& item : loot) {
    if (!names.empty()) names += ", ";
    names += item->name();
    me.inventory().push_back(item);
  }

  if (blockedChest_ == &chest) blockedChest_ = nullptr;
  dungeon_->removeEntity(chest);

  emit(EventType::ChestOpened, names, static_cast<int>(loot.size()));
  pushLog("You opened the Chest. It contained: " + names + ".");
}

void GameController::useItem(std::size_t index) {
  requireRunning();
  Player& me = player();
  if (index >= me.inventory().size()) {
    throw InvalidMoveException("Item not found.");
  }

  const std::shared_ptr<Item> item = me.inventory()[index];
  const std::size_t statusesBefore = me.statuses().size();
  const std::string message = item->use(me);
  me.inventory().erase(me.inventory().begin() +
                       static_cast<std::ptrdiff_t>(index));
  pushLog(message);

  const int bonus = item->scoreBonus();
  if (bonus > 0) {
    score_ += bonus;
    pushLog("Score +" + std::to_string(bonus) + ".");
  }

  if (me.statuses().size() > statusesBefore) {
    emit(EventType::StatusApplied, me.statuses().back()->name());
  }
}

void GameController::tickStatuses(float dt) {
  auto& statuses = player().statuses();
  for (auto& status : statuses) status->tick(dt);
  statuses.erase(std::remove_if(statuses.begin(), statuses.end(),
                                [](const std::unique_ptr<StatusEffect>& s) {
                                  return s->expired();
                                }),
                 statuses.end());
}

// ---------------------------------------------------------------------------
// Turun lantai
// ---------------------------------------------------------------------------

std::unique_ptr<Player> GameController::extractPlayer() {
  if (!dungeon_) throw InvalidMoveException("Player not found on the map.");
  return dungeon_->releasePlayer();
}

void GameController::descend() {
  std::unique_ptr<Player> hero = extractPlayer();  // hp, inventaris, status ikut
  hero->setDepth(hero->depth() + 1);
  score_ += 100;
  const int newDepth = hero->depth();
  buildFloor(std::move(hero));
  emit(EventType::FloorChanged, "", newDepth);
  pushLog("You descended to floor " + std::to_string(newDepth) +
          ". The stairs have no handrail.");
}

// ---------------------------------------------------------------------------
// Query
// ---------------------------------------------------------------------------

bool GameController::isOver() const { return over_; }

const Dungeon& GameController::dungeon() const {
  if (!dungeon_) {
    throw InvalidMoveException("No game is running.");
  }
  return *dungeon_;
}

const std::deque<std::string>& GameController::log() const { return log_; }
const std::string& GameController::fortune() const { return fortune_; }

RunSummary GameController::summary() const {
  RunSummary s;
  s.depth = player().depth();
  s.steps = steps_;
  s.score = (difficulty_ == Difficulty::Sulit) ? score_ * 5 / 4 : score_;
  return s;
}

Pos GameController::playerPos() const { return player().pos(); }
Vec2 GameController::playerBody() const { return player().body(); }
int GameController::playerHp() const { return player().hp(); }
int GameController::lastDamage() const { return lastDamage_; }
std::string GameController::playerName() const { return player().name(); }
int GameController::depth() const { return player().depth(); }
std::uint32_t GameController::runSeed() const { return runSeed_; }
std::uint32_t GameController::floorSeed() const { return floorSeed_; }
const std::vector<Bullet>& GameController::bullets() const {
  return bullets_.bullets();
}
bool GameController::isInvulnerable() const { return invulnerable_ > 0.0f; }

void GameController::spawnBullet(Vec2 pos, Vec2 vel) {
  bullets_.spawn(pos, vel);
}

std::vector<std::string> GameController::inventoryNames() const {
  std::vector<std::string> names;
  for (const auto& item : player().inventory()) names.push_back(item->name());
  return names;
}

std::vector<std::string> GameController::statusNames() const {
  std::vector<std::string> names;
  for (const auto& status : player().statuses()) names.push_back(status->name());
  return names;
}

// ---------------------------------------------------------------------------
// Pembantu privat
// ---------------------------------------------------------------------------

Player& GameController::player() {
  Player* hero = dungeon_ ? dungeon_->player() : nullptr;
  if (hero == nullptr) {
    throw InvalidMoveException("No game is running.");
  }
  return *hero;
}

const Player& GameController::player() const {
  const Player* hero = dungeon_ ? std::as_const(*dungeon_).player() : nullptr;
  if (hero == nullptr) {
    throw InvalidMoveException("No game is running.");
  }
  return *hero;
}

const PetRock* GameController::petRock() const {
  return dungeon_ ? dungeon_->petRock() : nullptr;
}

void GameController::emit(EventType type, const std::string& detail, int value) {
  const GameEvent event{type, detail, value};
  for (IGameObserver* observer : observers_) observer->onEvent(event);
}

void GameController::pushLog(const std::string& line) {
  log_.push_back(line);
  while (log_.size() > kMaxLogLines) log_.pop_front();
}

}  // namespace rogue
