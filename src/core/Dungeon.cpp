#include "core/Dungeon.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "core/Chest.hpp"
#include "core/Entity.hpp"
#include "core/Exceptions.hpp"
#include "core/PetRock.hpp"
#include "core/Player.hpp"

namespace rogue {

Dungeon::Dungeon(int width, int height) : width_(width), height_(height) {
  if (width <= 0 || height <= 0) {
    throw std::invalid_argument("Map size must be greater than zero.");
  }
  tiles_.resize(static_cast<size_t>(width) * static_cast<size_t>(height));
}

// Destruktor dan move didefinisikan di .cpp agar tipe Entity yang lengkap
// cukup dibutuhkan di sini, bukan di header.
Dungeon::~Dungeon() = default;

// Move memindahkan entity beserta handle bertipe, lalu mengosongkan handle
// milik source agar tidak ada pointer basi.
Dungeon::Dungeon(Dungeon&& other) noexcept
    : width_(other.width_),
      height_(other.height_),
      tiles_(std::move(other.tiles_)),
      start_(other.start_),
      stairs_(other.stairs_),
      lootCenter_(other.lootCenter_),
      player_(std::exchange(other.player_, nullptr)),
      petRock_(std::exchange(other.petRock_, nullptr)),
      chests_(std::move(other.chests_)),
      entities_(std::move(other.entities_)) {
  other.chests_.clear();
}

Dungeon& Dungeon::operator=(Dungeon&& other) noexcept {
  if (this == &other) return *this;
  width_ = other.width_;
  height_ = other.height_;
  tiles_ = std::move(other.tiles_);
  start_ = other.start_;
  stairs_ = other.stairs_;
  lootCenter_ = other.lootCenter_;
  player_ = std::exchange(other.player_, nullptr);
  petRock_ = std::exchange(other.petRock_, nullptr);
  chests_ = std::move(other.chests_);
  entities_ = std::move(other.entities_);
  other.chests_.clear();
  return *this;
}

void Dungeon::setLootCenter(Pos p) { lootCenter_ = p; }

std::optional<Pos> Dungeon::lootCenter() const { return lootCenter_; }

int Dungeon::width() const { return width_; }
int Dungeon::height() const { return height_; }

bool Dungeon::inBounds(Pos p) const {
  return p.x >= 0 && p.y >= 0 && p.x < width_ && p.y < height_;
}

size_t Dungeon::indexOf(Pos p) const {
  if (!inBounds(p)) {
    throw InvalidMoveException("Tile is outside the map.");
  }
  return static_cast<size_t>(p.y) * static_cast<size_t>(width_) +
         static_cast<size_t>(p.x);
}

Tile& Dungeon::tile(Pos p) { return tiles_[indexOf(p)]; }
const Tile& Dungeon::tile(Pos p) const { return tiles_[indexOf(p)]; }

Pos Dungeon::start() const { return start_; }
void Dungeon::setStart(Pos p) { start_ = p; }
Pos Dungeon::stairs() const { return stairs_; }
void Dungeon::setStairs(Pos p) { stairs_ = p; }

Entity& Dungeon::add(std::unique_ptr<Entity> entity) {
  if (!entity) {
    throw std::invalid_argument("Entity must not be empty.");
  }
  entities_.push_back(std::move(entity));
  return *entities_.back();
}

Player& Dungeon::addPlayer(std::unique_ptr<Player> player) {
  if (!player) {
    throw std::invalid_argument("Player must not be empty.");
  }
  Player* raw = player.get();
  add(std::move(player));
  player_ = raw;
  return *raw;
}

std::unique_ptr<Player> Dungeon::releasePlayer() {
  if (player_ == nullptr) {
    throw InvalidMoveException("Player is not on the map.");
  }
  const auto found = std::find_if(
      entities_.begin(), entities_.end(),
      [this](const std::unique_ptr<Entity>& entity) {
        return entity.get() == player_;
      });
  if (found == entities_.end()) {
    player_ = nullptr;
    throw InvalidMoveException("Player is not on the map.");
  }
  std::unique_ptr<Player> released(static_cast<Player*>(found->release()));
  entities_.erase(found);
  player_ = nullptr;
  return released;
}

Chest& Dungeon::addChest(std::unique_ptr<Chest> chest) {
  if (!chest) {
    throw std::invalid_argument("Chest must not be empty.");
  }
  Chest* raw = chest.get();
  add(std::move(chest));
  chests_.push_back(raw);
  return *raw;
}

PetRock& Dungeon::addPetRock(std::unique_ptr<PetRock> rock) {
  if (!rock) {
    throw std::invalid_argument("Pet Rock must not be empty.");
  }
  PetRock* raw = rock.get();
  add(std::move(rock));
  petRock_ = raw;
  return *raw;
}

const Entity* Dungeon::entityAt(Pos p) const {
  for (const auto& entity : entities_) {
    if (entity->isAlive() && entity->pos() == p) return entity.get();
  }
  return nullptr;
}

Entity* Dungeon::entityAt(Pos p) {
  return const_cast<Entity*>(std::as_const(*this).entityAt(p));
}

const Player* Dungeon::player() const { return player_; }

Player* Dungeon::player() { return player_; }

const PetRock* Dungeon::petRock() const { return petRock_; }

PetRock* Dungeon::petRock() { return petRock_; }

std::vector<Chest*>& Dungeon::chests() { return chests_; }

const std::vector<Chest*>& Dungeon::chests() const { return chests_; }

void Dungeon::removeEntity(Entity& target) {
  if (player_ == &target) player_ = nullptr;
  if (petRock_ == &target) petRock_ = nullptr;
  chests_.erase(std::remove_if(chests_.begin(), chests_.end(),
                               [&target](Chest* chest) {
                                 return chest == &target;
                               }),
                chests_.end());
  entities_.erase(std::remove_if(entities_.begin(), entities_.end(),
                                 [&target](const std::unique_ptr<Entity>& e) {
                                   return e.get() == &target;
                                 }),
                  entities_.end());
}

const std::vector<std::unique_ptr<Entity>>& Dungeon::entities() const {
  return entities_;
}

}  // namespace rogue
