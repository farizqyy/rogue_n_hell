#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <vector>

#include "core/BulletField.hpp"
#include "core/Dungeon.hpp"
#include "core/DungeonGenerator.hpp"
#include "core/FortuneTeller.hpp"
#include "core/GameEvent.hpp"
#include "core/IGameObserver.hpp"
#include "core/ItemFactory.hpp"
#include "core/Rng.hpp"
#include "core/Types.hpp"

namespace rogue {

class BulletPattern;
class Chest;
class PetRock;
class Player;

enum class Difficulty { Mudah, Normal, Sulit };

// Ringkasan satu run. score = langkah + bonus lantai/item - penalti, dikali
// 1,25 di difficulty Hard.
struct RunSummary {
  int score = 0;
  int depth = 1;
  int steps = 0;
};

// Satu-satunya pintu masuk logika game bagi lapisan UI. Waktu berjalan nyata:
// update(dt, move) menggerakkan pemain, bullet, status, dan interaksi. Murni
// logika: tidak bergantung pada library tampilan.
class GameController {
 public:
  // Peluru memberi damage acak dalam rentang ini (50.000 +/- 30.000).
  static constexpr int kBulletDamageMin = 20'000;
  static constexpr int kBulletDamageMax = 80'000;
  // I-frame singkat setelah kena hit agar damage besar tetap terasa.
  static constexpr float kInvulnerableSeconds = 0.35f;

  GameController();
  ~GameController();

  GameController(const GameController&) = delete;
  GameController& operator=(const GameController&) = delete;

  // Pengamat tidak dimiliki controller; pemanggil menjaganya tetap hidup.
  void addObserver(IGameObserver* observer);

  // Validasi dulu (InvalidInputException, state lama tidak berubah), lalu
  // reset semua. Seed kosong berarti seed acak dari std::random_device.
  void startRun(const std::string& name, const std::string& seedText,
                Difficulty difficulty);

  // Satu frame permainan. move adalah vektor arah bebas (mis. {1,1}).
  // Melempar InvalidMoveException bila belum ada run atau run sudah selesai.
  void update(float dt, Vec2 move);

  void useItem(std::size_t index);

  // Mengakhiri run secara sukarela (Esc): pemain dianggap mati dan run tidak
  // bisa dilanjutkan. Tidak melakukan apa-apa bila run sudah selesai.
  void giveUp();

  // Dipakai tes dan injeksi terkontrol: menambah satu peluru.
  void spawnBullet(Vec2 pos, Vec2 vel);

  bool isOver() const;
  const Dungeon& dungeon() const;
  const std::deque<std::string>& log() const;
  const std::string& fortune() const;
  RunSummary summary() const;

  Pos playerPos() const;
  Vec2 playerBody() const;
  int playerHp() const;
  // Damage terakhir yang diterima pemain (0 bila belum pernah kena).
  int lastDamage() const;
  std::string playerName() const;
  int depth() const;
  std::uint32_t runSeed() const;
  std::uint32_t floorSeed() const;
  const std::vector<Bullet>& bullets() const;
  bool isInvulnerable() const;
  std::vector<std::string> inventoryNames() const;
  std::vector<std::string> statusNames() const;

  // Pet Rock di lantai ini, atau nullptr bila tidak ada. Dipakai UI untuk
  // menggambar batu di posisi body tanpa RTTI.
  const PetRock* petRock() const;

 private:
  void requireRunning() const;
  Player& player();
  const Player& player() const;

  void emit(EventType type, const std::string& detail = "", int value = 0);
  void pushLog(const std::string& line);

  void buildFloor(std::unique_ptr<Player> player);
  void placePetRock(Pos start);
  void placeChests();
  std::unique_ptr<Player> extractPlayer();
  void descend();

  void applyStatuses(float dt, Vec2& move);
  void moveBody(Vec2 move, float dt);
  void followWithPetRock(float dt);
  void openChestsOnContact();
  bool descendIfOnStairs();
  void damagePlayer();
  void openChest(Player& me, Chest& chest);
  void tickStatuses(float dt);

  Rng rng_;
  Rng damageRng_;
  FortuneTeller fortuneTeller_;
  DungeonGenerator generator_;
  ItemFactory items_;
  std::unique_ptr<Dungeon> dungeon_;
  std::unique_ptr<BulletPattern> pattern_;
  BulletField bullets_;
  std::vector<IGameObserver*> observers_;
  std::deque<std::string> log_;
  std::string fortune_;
  Difficulty difficulty_ = Difficulty::Normal;
  std::uint32_t runSeed_ = 0;
  std::uint32_t floorSeed_ = 0;
  int steps_ = 0;
  int score_ = 0;
  int lastDamage_ = 0;
  bool active_ = false;
  bool over_ = false;
  bool touchingWall_ = false;
  float invulnerable_ = 0.0f;
  float statusClock_ = 0.0f;
  Dir statusDir_ = Dir::None;
  bool statusOverride_ = false;
  const Chest* blockedChest_ = nullptr;
};

}  // namespace rogue
