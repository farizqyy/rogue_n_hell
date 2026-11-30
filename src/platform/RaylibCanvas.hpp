#pragma once

#include <string>

#include <raylib.h>

#include "ui/ICanvas.hpp"

namespace rogue {

// Implementasi ICanvas memakai raylib. Hanya boleh dipanggil di antara
// BeginDrawing() dan EndDrawing().
class RaylibCanvas : public ICanvas {
 public:
  RaylibCanvas();
  ~RaylibCanvas() override;
  // Kanvas memegang Font (GPU texture) yang di-unload di destruktor; copy
  // akan membuat dua pemilik dan unload ganda.
  RaylibCanvas(const RaylibCanvas&) = delete;
  RaylibCanvas& operator=(const RaylibCanvas&) = delete;
  // true bila font TTF bundel berhasil dimuat (bukan font bawaan raylib).
  bool usingBundledFont() const { return fontLoaded_; }

  void fillRect(int x, int y, int w, int h, Rgb color) override;
  void strokeRect(int x, int y, int w, int h, Rgb color) override;
  void fillRoundRect(int x, int y, int w, int h, float radius,
                     Rgb color) override;
  void strokeRoundRect(int x, int y, int w, int h, float radius,
                       Rgb color) override;
  void fillCircle(int cx, int cy, float radius, Rgb color) override;
  void strokeCircle(int cx, int cy, float radius, Rgb color) override;
  void line(int x1, int y1, int x2, int y2, float thick, Rgb color) override;
  void gradientRect(int x, int y, int w, int h, Rgb top, Rgb bottom) override;
  void gradientRoundRect(int x, int y, int w, int h, float radius, Rgb top,
                         Rgb bottom) override;
  void bevelRect(int x, int y, int w, int h, Rgb face, Rgb light, Rgb dark) override;
  void text(const std::string& s, int x, int y, int size, Rgb color) override;
  int textWidth(const std::string& s, int size) const override;
  // Waktu sejak aplikasi mulai (raylib), dipakai animasi gelembung.
  float time() const override;

 private:
  float spacingFor(int size) const;

  Font font_{};        // font TTF; texture.id == 0 berarti gagal/tidak ada
  bool fontLoaded_ = false;
};

}  // namespace rogue
