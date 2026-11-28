#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

#include "core/Tile.hpp"
#include "core/Types.hpp"

namespace rogue {

class Chest;
class Entity;
class PetRock;
class Player;

// Peta satu lantai: grid Tile, posisi awal, posisi tangga, dan daftar entity
// yang dimiliki (composition: entity ikut hancur bersama Dungeon).
class Dungeon {
 public:
  Dungeon(int width, int height);
  ~Dungeon();

  // Tidak bisa disalin, tetapi bisa dipindahkan.
  Dungeon(const Dungeon&) = delete;
  Dungeon& operator=(const Dungeon&) = delete;
  Dungeon(Dungeon&&) noexcept;
  Dungeon& operator=(Dungeon&&) noexcept;

  int width() const;
  int height() const;
  bool inBounds(Pos p) const;

  // Di luar peta melempar InvalidMoveException.
  Tile& tile(Pos p);
  const Tile& tile(Pos p) const;

  Pos start() const;
  void setStart(Pos p);
  Pos stairs() const;
  void setStairs(Pos p);

  // Titik tengah ruang loot (zona aman); kosong bila lantai tanpa ruang loot.
  void setLootCenter(Pos p);
  std::optional<Pos> lootCenter() const;

  // Pemain ditambahkan lewat pintu khusus agar query player() bertipe dan
  // tidak perlu RTTI. Mengembalikan referensi ke objek yang sama.
  Player& addPlayer(std::unique_ptr<Player> player);

  // Melepas pemain dari peta (dipakai saat turun lantai). Melempar
  // InvalidMoveException bila tidak ada pemain.
  std::unique_ptr<Player> releasePlayer();

  // Entity bertipe ditambahkan lewat pintu khusus agar Dungeon bisa menyimpan
  // daftar bertipe tanpa RTTI. add() tetap untuk entity generik.
  Chest& addChest(std::unique_ptr<Chest> chest);
  PetRock& addPetRock(std::unique_ptr<PetRock> rock);

  // Pemain di peta, atau nullptr.
  Player* player();
  const Player* player() const;

  // Pet Rock dan peti di peta (tanpa RTTI).
  PetRock* petRock();
  const PetRock* petRock() const;
  std::vector<Chest*>& chests();
  const std::vector<Chest*>& chests() const;

  // Menghapus entity dari peta sekaligus membersihkan daftar bertipe.
  void removeEntity(Entity& entity);

  // Hanya entity yang masih hidup. nullptr bila petak kosong.
  Entity* entityAt(Pos p);
  const Entity* entityAt(Pos p) const;

  // Termasuk entity yang sudah mati. Hanya-baca: penghapusan wajib lewat
  // removeEntity() agar daftar bertipe ikut bersih.
  const std::vector<std::unique_ptr<Entity>>& entities() const;

 private:
  // Jalur internal untuk addPlayer/addChest/addPetRock.
  Entity& add(std::unique_ptr<Entity> entity);

  std::size_t indexOf(Pos p) const;

  int width_;
  int height_;
  std::vector<Tile> tiles_;
  Pos start_;
  Pos stairs_;
  std::optional<Pos> lootCenter_;
  Player* player_ = nullptr;
  PetRock* petRock_ = nullptr;
  std::vector<Chest*> chests_;
  std::vector<std::unique_ptr<Entity>> entities_;
};

}  // namespace rogue
