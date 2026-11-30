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
  // Efek visual yang diskalakan dari besar damage yang diterima.
  struct HitEffect {
    float shakeX = 0.0f;
    float shakeY = 0.0f;
    int border = 0;
    int textSize = 0;
    int rise = 0;
  };

  // Lama pesan galat tetap tampil (detik).
  static constexpr float kMessageSeconds = 1.5f;

  // Geometri panel "Status" di kanan peta dan baris log di bawahnya.
  // Diekspos supaya tes memakai angka yang sama dengan yang digambar, bukan
  // salinan yang bisa basi.
  static constexpr int kHudPanelX = 584;
  static constexpr int kHudPanelY = 15;
  static constexpr int kHudPanelW = 360;
  static constexpr int kHudPanelH = 482;
  static constexpr int kLogTextY = 508;

  explicit GameScreen(AppContext& context);

  // Pemetaan damage (kBulletDamageMin..Max) ke intensitas efek. Murni agar
  // bisa diuji tanpa bergantung pada RNG.
  static HitEffect effectForDamage(int damage);

  void update(const InputFrame& input) override;
  void draw(ICanvas& canvas) const override;

  // Esc saat bermain: skor disimpan lebih dulu, lalu kembali ke menu.
  bool onEscape() override;

 private:
  void triggerHit(int damage);
  Vec2 cameraForDraw() const;
  void drawHitOverlay(ICanvas& canvas) const;
  void drawMap(ICanvas& canvas) const;
  void drawBubbles(ICanvas& canvas) const;
  void drawBullets(ICanvas& canvas) const;
  void drawPetRock(ICanvas& canvas) const;
  void drawPlayer(ICanvas& canvas) const;
  void drawHud(ICanvas& canvas) const;
  void drawRunStats(ICanvas& canvas, int x, int y, int w) const;
  void drawLog(ICanvas& canvas) const;
  void drawLegend(ICanvas& canvas) const;

  AppContext& context_;
  std::string message_;  // galat dari controller (mis. item tidak ada)
  float messageTimer_ = 0.0f;  // sisa waktu tampil message_
  bool finished_ = false;  // Game Over sudah dijadwalkan

  // Efek umpan balik saat kena damage.
  int lastHp_ = -1;          // -1 = belum ada pembanding
  float shake_ = 0.0f;       // sisa waktu camera shake
  float flash_ = 0.0f;       // sisa waktu border merah
  float popup_ = 0.0f;       // sisa waktu angka damage
  float shakeClock_ = 0.0f;  // fase gelombang shake
  Vec2 popupPos_{};          // posisi dunia saat hit
  int popupDamage_ = 0;
  float shakeAmpX_ = 0.0f;   // amplitudo sesuai damage terakhir
  float shakeAmpY_ = 0.0f;
  int flashThickness_ = 0;   // ketebalan border puncak
  int popupSize_ = 0;
  int popupRise_ = 0;
};

}  // namespace rogue
