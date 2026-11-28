#pragma once

#include <string>

#include "core/Rng.hpp"
#include "core/Types.hpp"

namespace rogue {

// Kelas dasar ABSTRAK untuk efek status sementara (hiccups, dsb.).
// Setiap efek berlaku selama sejumlah detik lalu kedaluwarsa.
class StatusEffect {
 public:
  explicit StatusEffect(float seconds);
  virtual ~StatusEffect() = default;

  virtual std::string name() const = 0;

  // Boleh mengubah arah gerak yang diminta. Dir::None berarti diam.
  virtual Dir modifyMove(Dir requested, Rng& rng) = 0;

  bool expired() const;
  float remaining() const;
  void tick(float dt);  // mengurangi sisa detik (tidak di bawah 0)

 private:
  float remaining_;
};

}  // namespace rogue
