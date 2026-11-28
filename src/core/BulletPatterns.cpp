#include "core/BulletPattern.hpp"

#include <cmath>
#include <vector>

#include "core/BulletField.hpp"
#include "core/Dungeon.hpp"
#include "core/Seed.hpp"

namespace rogue {

namespace {

constexpr float kPi = 3.14159265358979323846f;

// Bilangan pecahan deterministik di [0, 1).
float fraction(std::uint32_t seed, std::uint32_t salt) {
  return static_cast<float>(mixSeed(seed, salt) % 1000u) / 1000.0f;
}

// Kecepatan radial dengan jaminan kedua komponen bukan nol. Peluru yang
// bergerak hanya di satu sumbu mudah menyusuri koridor tanpa bisa dihindari.
Vec2 radialVelocity(float angle, float speed) {
  float vx = std::cos(angle) * speed;
  float vy = std::sin(angle) * speed;
  const float minimum = speed * 0.12f;
  if (std::fabs(vx) < minimum) vx = (vx < 0.0f) ? -minimum : minimum;
  if (std::fabs(vy) < minimum) vy = (vy < 0.0f) ? -minimum : minimum;
  return Vec2{vx, vy};
}

// Hujan: kolom-kolom menembak ke bawah dengan jeda dan fase berbeda.
class RainPattern : public BulletPattern {
 public:
  explicit RainPattern(std::uint32_t seed, const BulletTuning& tuning)
      : columns_(6 + static_cast<int>(mixSeed(seed, 1u) % 5u)),
        interval_(tuning.intervalScale *
                  (0.55f + static_cast<float>(mixSeed(seed, 2u) % 3u) * 0.1f)),
        speed_(tuning.speedScale *
               (5.0f + static_cast<float>(mixSeed(seed, 3u) % 3u))),
        next_(static_cast<std::size_t>(columns_)),
        drift_(static_cast<std::size_t>(columns_)) {
    const float phase = fraction(seed, 4u) * interval_;
    for (int i = 0; i < columns_; ++i) {
      const std::size_t index = static_cast<std::size_t>(i);
      next_[index] =
          phase + static_cast<float>(i) * interval_ /
                      static_cast<float>(columns_);
      const float sign = (mixSeed(seed, 20u + static_cast<std::uint32_t>(i)) % 2u) == 0u
                             ? 1.0f
                             : -1.0f;
      drift_[index] = sign * speed_ * 0.35f;
    }
  }

  void update(float dt, BulletField& field, const Dungeon& dungeon) override {
    elapsed_ += dt;
    for (int i = 0; i < columns_; ++i) {
      const std::size_t index = static_cast<std::size_t>(i);
      while (elapsed_ >= next_[index]) {
        const float x = (static_cast<float>(i) + 0.5f) *
                        static_cast<float>(dungeon.width()) /
                        static_cast<float>(columns_);
        field.spawn(Vec2{x, -0.5f}, Vec2{drift_[index], speed_});
        next_[index] += interval_;
      }
    }
  }

 private:
  int columns_;
  float interval_;
  float speed_;
  float elapsed_ = 0.0f;
  std::vector<float> next_;
  std::vector<float> drift_;
};

// Sapuan: jalur horizontal, arah bergantian kiri/kanan.
class SweepPattern : public BulletPattern {
 public:
  explicit SweepPattern(std::uint32_t seed, const BulletTuning& tuning)
      : rows_(5 + static_cast<int>(mixSeed(seed, 4u) % 4u)),
        speed_(5.0f * tuning.speedScale),
        interval_(0.5f * tuning.intervalScale),
        next_(static_cast<std::size_t>(rows_)),
        fromRight_(static_cast<std::size_t>(rows_)),
        drift_(static_cast<std::size_t>(rows_)) {
    const float phase = fraction(seed, 5u) * interval_;
    for (int i = 0; i < rows_; ++i) {
      const std::size_t index = static_cast<std::size_t>(i);
      next_[index] =
          phase + static_cast<float>(i) * interval_ / static_cast<float>(rows_);
      fromRight_[index] = (mixSeed(seed, 6u + static_cast<std::uint32_t>(i)) % 2u) == 0u;
      const float sign = (mixSeed(seed, 40u + static_cast<std::uint32_t>(i)) % 2u) == 0u
                             ? 1.0f
                             : -1.0f;
      drift_[index] = sign * speed_ * 0.25f;
    }
  }

  void update(float dt, BulletField& field, const Dungeon& dungeon) override {
    elapsed_ += dt;
    for (int i = 0; i < rows_; ++i) {
      const std::size_t index = static_cast<std::size_t>(i);
      while (elapsed_ >= next_[index]) {
        const float y = (static_cast<float>(i) + 0.5f) *
                        static_cast<float>(dungeon.height()) /
                        static_cast<float>(rows_);
        if (fromRight_[index]) {
          field.spawn(Vec2{static_cast<float>(dungeon.width()) + 0.5f, y},
                      Vec2{-speed_, drift_[index]});
        } else {
          field.spawn(Vec2{-0.5f, y}, Vec2{speed_, drift_[index]});
        }
        fromRight_[index] = !fromRight_[index];
        next_[index] += interval_;
      }
    }
  }

 private:
  int rows_;
  float speed_;
  float interval_;
  float elapsed_ = 0.0f;
  std::vector<float> next_;
  std::vector<bool> fromRight_;
  std::vector<float> drift_;
};

// Pusaran: satu atau beberapa pusat menembak lengan radial berputar.
class SpiralPattern : public BulletPattern {
 public:
  explicit SpiralPattern(std::uint32_t seed, const BulletTuning& tuning)
      : centers_(1 + static_cast<int>(mixSeed(seed, 5u) % 3u)),
        arms_(6 + static_cast<int>(mixSeed(seed, 6u) % 5u)),
        speed_(4.5f * tuning.speedScale),
        interval_(0.35f * tuning.intervalScale),
        baseAngle_(fraction(seed, 7u) * kPi * 2.0f),
        next_(0.0f) {}

  void update(float dt, BulletField& field, const Dungeon& dungeon) override {
    elapsed_ += dt;
    while (elapsed_ >= next_) {
      const float angleBase =
          baseAngle_ + static_cast<float>(volley_) * 0.4f;
      for (int c = 0; c < centers_; ++c) {
        const float fx = (c == 0) ? 0.33f : (c == 1 ? 0.5f : 0.67f);
        const float fy = (c == 0) ? 0.5f : (c == 1 ? 0.33f : 0.67f);
        const Vec2 center{
            static_cast<float>(dungeon.width()) * fx,
            static_cast<float>(dungeon.height()) * fy};
        for (int arm = 0; arm < arms_; ++arm) {
          const float angle =
              angleBase + 2.0f * kPi * static_cast<float>(arm) /
                              static_cast<float>(arms_);
          field.spawn(center, radialVelocity(angle, speed_));
        }
      }
      ++volley_;
      next_ += interval_;
    }
  }

 private:
  int centers_;
  int arms_;
  float speed_;
  float interval_;
  float baseAngle_;
  float elapsed_ = 0.0f;
  float next_;
  int volley_ = 0;
};

// Silang: kisi emitter menembak empat arah diagonal.
class CrossPattern : public BulletPattern {
 public:
  explicit CrossPattern(std::uint32_t seed, const BulletTuning& tuning)
      : speed_(4.0f * tuning.speedScale),
        interval_(0.9f * tuning.intervalScale),
        next_(fraction(seed, 8u) * interval_) {}

  void update(float dt, BulletField& field, const Dungeon& dungeon) override {
    elapsed_ += dt;
    while (elapsed_ >= next_) {
      const float diagonal = speed_ * 0.70710678f;
      for (int y = 6; y < dungeon.height() - 2; y += 6) {
        for (int x = 8; x < dungeon.width() - 2; x += 7) {
          const Vec2 at{static_cast<float>(x), static_cast<float>(y)};
          field.spawn(at, Vec2{diagonal, diagonal});
          field.spawn(at, Vec2{-diagonal, diagonal});
          field.spawn(at, Vec2{diagonal, -diagonal});
          field.spawn(at, Vec2{-diagonal, -diagonal});
        }
      }
      next_ += interval_;
    }
  }

 private:
  float speed_;
  float interval_;
  float elapsed_ = 0.0f;
  float next_;
};

using PatternCreator = std::unique_ptr<BulletPattern> (*)(
    std::uint32_t, const BulletTuning&);

std::unique_ptr<BulletPattern> makeRain(std::uint32_t seed,
                                        const BulletTuning& tuning) {
  return std::make_unique<RainPattern>(seed, tuning);
}

std::unique_ptr<BulletPattern> makeSweep(std::uint32_t seed,
                                         const BulletTuning& tuning) {
  return std::make_unique<SweepPattern>(seed, tuning);
}

std::unique_ptr<BulletPattern> makeSpiral(std::uint32_t seed,
                                          const BulletTuning& tuning) {
  return std::make_unique<SpiralPattern>(seed, tuning);
}

std::unique_ptr<BulletPattern> makeCross(std::uint32_t seed,
                                         const BulletTuning& tuning) {
  return std::make_unique<CrossPattern>(seed, tuning);
}

// Registry pola: menambah pola baru cukup menambah satu entri di sini.
constexpr PatternCreator kPatternCreators[] = {makeRain, makeSweep, makeSpiral,
                                               makeCross};
constexpr std::uint32_t kPatternCount =
    sizeof(kPatternCreators) / sizeof(kPatternCreators[0]);

}  // namespace

std::unique_ptr<BulletPattern> makeBulletPattern(
    std::uint32_t runSeed, int depth, const BulletTuning& tuning) {
  const std::uint32_t family =
      (mixSeed(runSeed, 0xB17E7u) + static_cast<std::uint32_t>(depth)) %
      kPatternCount;
  return kPatternCreators[family](makeFloorSeed(runSeed, depth), tuning);
}

}  // namespace rogue
