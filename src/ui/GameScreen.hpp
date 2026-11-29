#pragma once

#include <string>

#include "core/Types.hpp"
#include "ui/AppContext.hpp"
#include "ui/IScreen.hpp"

namespace rogue {

// Layar permainan: peta di kiri, HUD di kanan, log di bawah, legenda, dan
// baris bantuan tombol. update() meneruskan dt dan vektor gerak ke controller;
// semua aturan game ada di GameController.
class GameScreen : public IScreen {
 public:
  explicit GameScreen(AppContext& context);

  void update(const InputFrame& input) override;
  void draw(ICanvas& canvas) const override;

  // Esc saat bermain: skor disimpan lebih dulu, lalu kembali ke menu.
  bool onEscape() override;

 private:
  void triggerHit(int damage);
  Vec2 cameraForDraw() const;
  void drawHitOverlay(ICanvas& canvas) const;
  void drawMap(ICanvas& canvas) const;
  void drawBullets(ICanvas& canvas) const;
  void drawPetRock(ICanvas& canvas) const;
  void drawPlayer(ICanvas& canvas) const;
  void drawHud(ICanvas& canvas) const;
  void drawLog(ICanvas& canvas) const;
  void drawLegend(ICanvas& canvas) const;

  AppContext& context_;
  std::string message_;  // galat dari controller (mis. item tidak ada)
  bool finished_ = false;  // Game Over sudah dijadwalkan

  // Efek umpan balik saat kena damage.
  int lastHp_ = -1;          // -1 = belum ada pembanding
  float shake_ = 0.0f;       // sisa waktu camera shake
  float flash_ = 0.0f;       // sisa waktu border merah
  float popup_ = 0.0f;       // sisa waktu angka damage
  float shakeClock_ = 0.0f;  // fase gelombang shake
  Vec2 popupPos_{};          // posisi dunia saat hit
  int popupDamage_ = 0;
};

}  // namespace rogue
