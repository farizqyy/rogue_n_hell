#pragma once

#include <memory>
#include <string>
#include <vector>

#include "core/Color.hpp"
#include "core/StatusEffect.hpp"
#include "core/Types.hpp"

namespace rogue {

// Kelas dasar untuk semua makhluk di peta (pemain, Pet Rock, peti).
// Menyimpan state umum: nama, HP, posisi, dan status.
class Entity {
 public:
  Entity(std::string name, int hp, Pos pos);
  virtual ~Entity();

  Entity(const Entity&) = delete;
  Entity& operator=(const Entity&) = delete;

  // Mengurangi hp (tidak di bawah 0). Damage negatif diabaikan.
  virtual void takeDamage(int amount);

  const std::string& name() const;
  int hp() const;
  bool isAlive() const;
  Pos pos() const;
  virtual void setPos(Pos pos);

  void addStatus(std::unique_ptr<StatusEffect> status);
  std::vector<std::unique_ptr<StatusEffect>>& statuses();
  const std::vector<std::unique_ptr<StatusEffect>>& statuses() const;

  // Tampilan entity di peta. Subkelas wajib menentukan glyph dan warnanya
  // sehingga lapisan UI tidak perlu mengenali tipe konkret (tanpa RTTI).
  virtual char glyph() const = 0;
  virtual ColorId color() const = 0;

  // True bila entity digambar terpisah di posisi body (gerak halus), bukan
  // sebagai satu petak pada grid viewport.
  virtual bool drawnAtBody() const { return false; }

 protected:
  void setHp(int hp);

 private:
  std::string name_;
  int hp_;
  Pos pos_;
  std::vector<std::unique_ptr<StatusEffect>> statuses_;
};

}  // namespace rogue
