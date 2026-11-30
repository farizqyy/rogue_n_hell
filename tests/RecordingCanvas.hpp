// Canvas palsu untuk tes layar: mencatat semua panggilan gambar.
#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "ui/ICanvas.hpp"

namespace rogue {

class RecordingCanvas : public ICanvas {
 public:
  enum class Kind {
    Fill,
    Stroke,
    RoundFill,
    RoundStroke,
    CircleFill,
    CircleStroke,
    Line,
    Text,
    Gradient,
    Bevel,
    RoundGradient
  };

  struct Call {
    Kind kind;
    int x, y, w, h;  // untuk Text: w = textWidth, h = size
    std::string text;
    Rgb color;   // Gradient/RoundGradient: warna atas; Bevel: warna muka
    Rgb color2;  // Gradient/RoundGradient: warna bawah; Bevel: warna sisi gelap
    float radius = 0.0f;
  };

  void fillRect(int x, int y, int w, int h, Rgb c) override {
    calls.push_back({Kind::Fill, x, y, w, h, "", c, c});
  }
  void strokeRect(int x, int y, int w, int h, Rgb c) override {
    calls.push_back({Kind::Stroke, x, y, w, h, "", c, c});
  }
  void fillRoundRect(int x, int y, int w, int h, float radius,
                     Rgb c) override {
    calls.push_back({Kind::RoundFill, x, y, w, h, "", c, c, radius});
  }
  void strokeRoundRect(int x, int y, int w, int h, float radius,
                       Rgb c) override {
    calls.push_back({Kind::RoundStroke, x, y, w, h, "", c, c, radius});
  }
  void fillCircle(int cx, int cy, float radius, Rgb c) override {
    const int r = static_cast<int>(std::ceil(radius));
    calls.push_back({Kind::CircleFill, cx - r, cy - r, 2 * r, 2 * r, "", c, c,
                     radius});
  }
  void strokeCircle(int cx, int cy, float radius, Rgb c) override {
    const int r = static_cast<int>(std::ceil(radius));
    calls.push_back({Kind::CircleStroke, cx - r, cy - r, 2 * r, 2 * r, "", c, c,
                     radius});
  }
  void line(int x1, int y1, int x2, int y2, float thick, Rgb c) override {
    const int pad = static_cast<int>(std::ceil(std::max(0.0f, thick) / 2.0f));
    const int left = std::min(x1, x2) - pad;
    const int top = std::min(y1, y2) - pad;
    const int w = std::abs(x2 - x1) + 2 * pad;
    const int h = std::abs(y2 - y1) + 2 * pad;
    calls.push_back({Kind::Line, left, top, w, h, "", c, c, thick});
  }
  void text(const std::string& s, int x, int y, int size, Rgb c) override {
    calls.push_back({Kind::Text, x, y, textWidth(s, size), size, s, c, c});
  }
  void gradientRect(int x, int y, int w, int h, Rgb top, Rgb bottom) override {
    calls.push_back({Kind::Gradient, x, y, w, h, "", top, bottom});
  }
  void gradientRoundRect(int x, int y, int w, int h, float radius, Rgb top,
                         Rgb bottom) override {
    calls.push_back({Kind::RoundGradient, x, y, w, h, "", top, bottom, radius});
  }
  void bevelRect(int x, int y, int w, int h, Rgb face, Rgb light,
                 Rgb dark) override {
    (void)light;
    calls.push_back({Kind::Bevel, x, y, w, h, "", face, dark});
  }
  int textWidth(const std::string& s, int) const override {
    return charWidth * static_cast<int>(s.size());
  }
  // Jam palsu: tes bisa mengatur waktu untuk memeriksa animasi.
  float time() const override { return timeValue; }

  bool hasText(const std::string& s) const {
    return std::any_of(calls.begin(), calls.end(), [&](const Call& c) {
      return c.kind == Kind::Text && c.text.find(s) != std::string::npos;
    });
  }
  std::vector<Call> rects(Rgb color) const {
    std::vector<Call> out;
    for (const Call& c : calls)
      if (c.kind == Kind::Fill && c.color == color) out.push_back(c);
    return out;
  }
  std::vector<Call> roundFills(Rgb color) const {
    std::vector<Call> out;
    for (const Call& c : calls)
      if (c.kind == Kind::RoundFill && c.color == color) out.push_back(c);
    return out;
  }
  std::vector<Call> roundStrokes(Rgb color) const {
    std::vector<Call> out;
    for (const Call& c : calls)
      if (c.kind == Kind::RoundStroke && c.color == color) out.push_back(c);
    return out;
  }
  // Gradasi pada bentuk bersudut tumpul: satu call = satu gradasi utuh.
  std::vector<Call> roundGradients() const {
    std::vector<Call> out;
    for (const Call& c : calls)
      if (c.kind == Kind::RoundGradient) out.push_back(c);
    return out;
  }
  std::vector<Call> circles(Rgb color) const {
    std::vector<Call> out;
    for (const Call& c : calls)
      if (c.kind == Kind::CircleFill && c.color == color) out.push_back(c);
    return out;
  }
  std::vector<Call> texts() const {
    std::vector<Call> out;
    for (const Call& c : calls)
      if (c.kind == Kind::Text) out.push_back(c);
    return out;
  }
  // Semua gambar berada di dalam jendela w x h.
  bool allInside(int w, int h) const {
    return std::all_of(calls.begin(), calls.end(), [&](const Call& c) {
      return c.x >= 0 && c.y >= 0 && c.x + c.w <= w && c.y + c.h <= h;
    });
  }

  std::vector<Call> calls;
  // Lebar per karakter; raylib asli sekitar 12-16 px pada ukuran 20.
  int charWidth = 8;
  // Waktu simulasi (detik) untuk kanvas uji.
  float timeValue = 0.0f;
};

}  // namespace rogue
