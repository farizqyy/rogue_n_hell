#include "platform/RaylibCanvas.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include <raylib.h>

namespace rogue {

namespace {
Color toColor(Rgb c) { return Color{c.r, c.g, c.b, c.a}; }

// Raylib memakai roundness relatif 0..1, bukan radius piksel.
float roundnessFor(int w, int h, float radius) {
  const float minDim = static_cast<float>(std::min(w, h));
  if (minDim <= 0.0f) return 0.0f;
  return std::clamp(2.0f * std::max(0.0f, radius) / minDim, 0.0f, 1.0f);
}

constexpr int kFontRasterSize = 64;

// Cari font dari direktori kerja (repo root atau build/), lalu dari direktori
// executable (raylib 5.5) supaya paket distribusi tetap menemukannya.
Font loadBundledFont() {
  if (!IsWindowReady()) return Font{};
  // Kandidat: direktori kerja, lalu direktori aplikasi (raylib 5.5).
  std::vector<std::string> candidates{"assets/fonts/Lato-Regular.ttf",
                                      "../assets/fonts/Lato-Regular.ttf",
                                      "../../assets/fonts/Lato-Regular.ttf"};
  const char* appDir = GetApplicationDirectory();
  if (appDir != nullptr) {
    candidates.emplace_back(std::string(appDir) + "assets/fonts/Lato-Regular.ttf");
  }
  const Font fallback = GetFontDefault();
  for (const std::string& path : candidates) {
    if (!FileExists(path.c_str())) continue;
    Font font = LoadFontEx(path.c_str(), kFontRasterSize, nullptr, 0);
    // TTF yang gagal diparse mengembalikan font bawaan; bedakan dari font
    // yang benar-benar termuat.
    if (font.texture.id != 0 && font.texture.id != fallback.texture.id) {
      GenTextureMipmaps(&font.texture);
      SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);
      return font;
    }
  }
  return Font{};
}
}  // namespace

RaylibCanvas::RaylibCanvas() : font_(loadBundledFont()) {
  fontLoaded_ = IsWindowReady() && font_.texture.id != 0;
}

RaylibCanvas::~RaylibCanvas() {
  // Saat jendela sudah ditutup (mis. akhir test_platform), jangan sentuh GPU.
  if (fontLoaded_ && IsWindowReady()) UnloadFont(font_);
}

float RaylibCanvas::spacingFor(int size) const {
  return static_cast<float>(size) * 0.02f;
}

void RaylibCanvas::fillRect(int x, int y, int w, int h, Rgb color) {
  DrawRectangle(x, y, w, h, toColor(color));
}

void RaylibCanvas::strokeRect(int x, int y, int w, int h, Rgb color) {
  DrawRectangleLines(x, y, w, h, toColor(color));
}

void RaylibCanvas::fillRoundRect(int x, int y, int w, int h, float radius,
                                 Rgb color) {
  if (w <= 0 || h <= 0) return;
  const Rectangle rect{static_cast<float>(x), static_cast<float>(y),
                       static_cast<float>(w), static_cast<float>(h)};
  DrawRectangleRounded(rect, roundnessFor(w, h, radius), 12, toColor(color));
}

void RaylibCanvas::strokeRoundRect(int x, int y, int w, int h, float radius,
                                   Rgb color) {
  if (w <= 2 || h <= 2) return;
  // DrawRectangleRoundedLinesEx menggambar outline 1 px di luar rect, jadi
  // inset 1 px agar hasilnya tetap di dalam kotak yang diminta.
  const Rectangle rect{static_cast<float>(x + 1), static_cast<float>(y + 1),
                       static_cast<float>(w - 2), static_cast<float>(h - 2)};
  DrawRectangleRoundedLinesEx(rect, roundnessFor(w - 2, h - 2, radius), 12,
                              1.0f, toColor(color));
}

void RaylibCanvas::fillCircle(int cx, int cy, float radius, Rgb color) {
  DrawCircle(cx, cy, radius, toColor(color));
}

void RaylibCanvas::strokeCircle(int cx, int cy, float radius, Rgb color) {
  DrawCircleLines(cx, cy, radius, toColor(color));
}

void RaylibCanvas::line(int x1, int y1, int x2, int y2, float thick,
                        Rgb color) {
  DrawLineEx(Vector2{static_cast<float>(x1), static_cast<float>(y1)},
             Vector2{static_cast<float>(x2), static_cast<float>(y2)},
             std::max(1.0f, thick), toColor(color));
}

void RaylibCanvas::gradientRect(int x, int y, int w, int h, Rgb top, Rgb bottom) {
  DrawRectangleGradientV(x, y, w, h, toColor(top), toColor(bottom));
}

void RaylibCanvas::gradientRoundRect(int x, int y, int w, int h, float radius,
                                     Rgb top, Rgb bottom) {
  if (w <= 0 || h <= 0) return;
  const Rectangle rec{static_cast<float>(x), static_cast<float>(y),
                      static_cast<float>(w), static_cast<float>(h)};
  const float roundness = roundnessFor(w, h, radius);
  // Pita horizontal: tiap pita digambar sebagai rounded rect yang dipotong
  // scissor, sehingga gradasi mengikuti kurva sudut. Batas pita dibagi rata
  // supaya tidak ada sambungan di tengah pil.
  constexpr int kBands = 16;
  for (int i = 0; i < kBands; ++i) {
    const int by = y + (h * i) / kBands;
    const int bh = (h * (i + 1)) / kBands - (h * i) / kBands;
    if (bh <= 0) continue;
    // Pita pertama persis warna atas, pita terakhir persis warna bawah;
    // alfa ikut diinterpolasi seperti kanal RGB.
    const float t = static_cast<float>(i) / static_cast<float>(kBands - 1);
    const auto mix = [t](std::uint8_t a, std::uint8_t b) {
      return static_cast<std::uint8_t>(std::lround(
          static_cast<float>(a) + (static_cast<float>(b) - static_cast<float>(a)) * t));
    };
    const Rgb c{mix(top.r, bottom.r), mix(top.g, bottom.g), mix(top.b, bottom.b),
                mix(top.a, bottom.a)};
    BeginScissorMode(x, by, w, bh);
    DrawRectangleRounded(rec, roundness, 12, toColor(c));
    EndScissorMode();
  }
}

void RaylibCanvas::bevelRect(int x, int y, int w, int h, Rgb face, Rgb light, Rgb dark) {
  DrawRectangle(x, y, w, h, toColor(face));
  DrawRectangle(x, y, w, 1, toColor(light));
  DrawRectangle(x, y, 1, h, toColor(light));
  DrawRectangle(x, y + h - 1, w, 1, toColor(dark));
  DrawRectangle(x + w - 1, y, 1, h, toColor(dark));
}

void RaylibCanvas::text(const std::string& s, int x, int y, int size, Rgb color) {
  if (fontLoaded_) {
    DrawTextEx(font_, s.c_str(),
               Vector2{static_cast<float>(x), static_cast<float>(y)},
               static_cast<float>(size), spacingFor(size), toColor(color));
    return;
  }
  DrawText(s.c_str(), x, y, size, toColor(color));
}

int RaylibCanvas::textWidth(const std::string& s, int size) const {
  if (fontLoaded_) {
    return static_cast<int>(std::lround(
        MeasureTextEx(font_, s.c_str(), static_cast<float>(size),
                      spacingFor(size))
            .x));
  }
  return MeasureText(s.c_str(), size);
}

float RaylibCanvas::time() const { return GetTime(); }

}  // namespace rogue
