#include "ui/Theme.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace rogue {
namespace theme {

const Rgb kSkyTop{110, 193, 234};        // #6EC1EA
const Rgb kSkyBottom{233, 250, 255};     // #E9FAFF
const Rgb kGrassTop{207, 246, 166};      // #CFF6A6
const Rgb kGrassBottom{143, 224, 106};   // #8FE06A
const Rgb kAquaTop{37, 120, 165};        // #2578A5
const Rgb kAquaBottom{13, 79, 112};      // #0D4F70
const Rgb kTitleShine{150, 215, 240};    // #96D7F0
const Rgb kTitleText{247, 253, 255};     // #F7FDFF
const Rgb kAquaDeep{7, 55, 80};          // #073750
const Rgb kGlass{234, 248, 255};         // #EAF8FF
const Rgb kGlassShine{255, 255, 255};    // #FFFFFF
const Rgb kGlassBottom{205, 234, 245};   // #CDEAF5
const Rgb kEdge{127, 168, 188};          // #7FA8BC
const Rgb kSilver{214, 231, 239};        // #D6E7EF
const Rgb kSilverLight{255, 255, 255};   // #FFFFFF
const Rgb kSilverDark{124, 157, 175};    // #7C9DAF
const Rgb kLeaf{123, 214, 90};           // #7BD65A
const Rgb kInk{15, 59, 87};              // #0F3B57
const Rgb kShadow{10, 60, 90, 45};
const Rgb kSpecular{255, 255, 255, 210};

// Token teks UI, terpisah dari warna entitas (lihat ui/Palette.hpp).
// Jaminan kontras per permukaan:
//   - kTextMuted/kTextDanger/kTextAccent >= 4,5:1 di atas kGlass (kaca);
//   - kTextDanger/kTextAccent juga >= 4,5:1 di atas kSilver (muka tombol),
//     kTextMuted hanya 4,06:1 di kSilver jadi jangan dipakai di atas perak;
//   - kTextDisabled >= 4,5:1 di kSilver (label tombol nonaktif).
const Rgb kTextMuted{85, 113, 131};     // #557183 teks redup
const Rgb kTextDanger{168, 66, 57};     // #A84239 pesan galat
const Rgb kTextAccent{125, 97, 13};     // #7D610D label aksen
const Rgb kTextDisabled{74, 102, 117};  // #4A6675 label nonaktif

// Token dinding peta: blok Aero, bukan abu-batu.
const Rgb kWall{31, 92, 122};        // #1F5C7A muka dinding
const Rgb kWallLight{109, 149, 169};  // #6D95A9 kilau atas
const Rgb kWallDark{23, 69, 91};      // #17455B bayangan bawah

// Token lantai peta: dasar akuarium dan garis grid-nya.
const Rgb kFloor{228, 244, 252};      // #E4F4FC dasar lantai
const Rgb kFloorLine{195, 220, 238};  // #C3DCEE garis grid

// Putih translusen untuk gelembung ambient peta dan kilau peluru.
const Rgb kGameBubbleFill{255, 255, 255, 40};
const Rgb kBulletShine{255, 255, 255, 190};

namespace {
constexpr int kCaptionSize = 16;
constexpr int kTitleSize = 16;
const Rgb kGlossClear{255, 255, 255, 0};
const Rgb kTextShadow{0, 40, 60, 120};
const Rgb kInnerShadow{23, 96, 130, 45};
const Rgb kBubbleFill{255, 255, 255, 38};
const Rgb kBubbleEdge{255, 255, 255, 120};
const Rgb kBubbleShine{255, 255, 255, 170};
}  // namespace

bool inRect(int px, int py, int x, int y, int w, int h) {
  return px >= x && px < x + w && py >= y && py < y + h;
}

std::string fit(const ICanvas& canvas, std::string s, int size, int maxWidth) {
  if (canvas.textWidth(s, size) <= maxWidth) return s;
  const std::string ellipsis = "...";
  // Kalau ellipsis sendiri tidak muat, hasil dipotong jadi string kosong;
  // tidak boleh mengembalikan "..." yang lebih lebar dari maxWidth.
  if (canvas.textWidth(ellipsis, size) > maxWidth) return std::string();
  while (!s.empty() && canvas.textWidth(s + ellipsis, size) > maxWidth) s.pop_back();
  return s + ellipsis;
}

Rgb lighten(Rgb color, float amount) {
  const float t = std::clamp(amount, 0.0f, 1.0f);
  const auto up = [t](std::uint8_t v) {
    return static_cast<std::uint8_t>(
        std::lround(static_cast<float>(v) + (255.0f - static_cast<float>(v)) * t));
  };
  return Rgb{up(color.r), up(color.g), up(color.b), color.a};
}

Rgb darken(Rgb color, float amount) {
  const float t = std::clamp(amount, 0.0f, 1.0f);
  const auto down = [t](std::uint8_t v) {
    return static_cast<std::uint8_t>(std::lround(static_cast<float>(v) * (1.0f - t)));
  };
  return Rgb{down(color.r), down(color.g), down(color.b), color.a};
}

void background(ICanvas& canvas, int w, int h) {
  canvas.gradientRect(0, 0, w, h, kSkyTop, kSkyBottom);

  const int band = std::min(96, std::max(0, h / 4));
  if (band > 0) {
    canvas.gradientRect(0, h - band, w, band, kGrassTop, kGrassBottom);
  }

  // Bubble kaca di margin; digambar setelah langit/rumput, sebelum panel.
  struct Bubble {
    int x;
    int y;
    int r;
  };
  const Bubble bubbles[] = {
      {48, 108, 26},
      {w - 48, 78, 18},
      {70, h - 80, 14},
      {w - 54, h - 60, 22},
      {w / 2, 28, 10},
  };
  for (const Bubble& b : bubbles) {
    if (b.x - b.r < 0 || b.y - b.r < 0 || b.x + b.r > w || b.y + b.r > h) continue;
    canvas.fillCircle(b.x, b.y, static_cast<float>(b.r), kBubbleFill);
    canvas.strokeCircle(b.x, b.y, static_cast<float>(b.r), kBubbleEdge);
    const int shineR = std::max(2, b.r / 4);
    canvas.fillCircle(b.x - b.r / 3, b.y - b.r / 3,
                      static_cast<float>(shineR), kBubbleShine);
  }
}

void panel(ICanvas& canvas, int x, int y, int w, int h) {
  const float radius = static_cast<float>(kPanelRadius);
  canvas.fillRoundRect(x, y, w, h, radius, kGlass);

  const int inset = kPanelRadius;
  const int innerW = w - 2 * inset;
  const int glossH = std::min(26, std::max(0, h / 3));
  if (innerW > 0 && glossH > 0) {
    canvas.gradientRect(x + inset, y + 1, innerW, glossH, kSpecular, kGlossClear);
    canvas.fillRoundRect(x + inset, y + 1, innerW, 2, 1.0f, kSpecular);
  }
  if (innerW > 0) {
    canvas.line(x + inset, y + h - 2, x + w - inset, y + h - 2, 1.0f,
                kInnerShadow);
  }
  canvas.strokeRoundRect(x, y, w, h, radius, kEdge);
}

void viewport(ICanvas& canvas, int x, int y, int w, int h) {
  canvas.fillRect(x, y, w, h, kFloor);
  const int glossH = std::min(24, std::max(0, h / 4));
  if (w > 2 && glossH > 0) {
    canvas.gradientRect(x + 1, y + 1, w - 2, glossH, kSpecular, kGlossClear);
  }
  canvas.fillRect(x, y, w, 1, kSpecular);
  canvas.fillRect(x, y, 1, h, kSpecular);
  canvas.strokeRect(x, y, w, h, kEdge);
}

void window(ICanvas& canvas, int x, int y, int w, int h, const std::string& title) {
  panel(canvas, x, y, w, h);

  const int r = kPanelRadius;
  const float radius = static_cast<float>(r);
  // Bar judul: sudut atas tumpul, sudut bawah siku. Pita dasar gelap melintang
  // penuh di baris bawah sehingga bar menyatu ke body panel.
  canvas.fillRoundRect(x, y, w, kTitleBarH, radius, kAquaTop);

  const int innerX = x + r;
  const int innerW = w - 2 * r;
  if (innerW > 0) {
    canvas.gradientRect(innerX, y, innerW, kTitleBarH - r, kAquaTop, kAquaBottom);
    canvas.gradientRect(innerX, y + 1, innerW, kTitleBarH / 2,
                        Rgb{kTitleShine.r, kTitleShine.g, kTitleShine.b,
                            static_cast<std::uint8_t>(kTitleGlossAlpha)},
                        kGlossClear);
    canvas.fillRoundRect(innerX, y + 1, innerW, 2, 1.0f, kSpecular);
  }
  canvas.strokeRoundRect(x, y, w, kTitleBarH, radius, kAquaDeep);
  // Pita dasar: menutup sudut bawah tumpul dan menyamakan warna dasar bar
  // dengan ujung gradasi.
  canvas.fillRect(x, y + kTitleBarH - r, w, r, kAquaBottom);
  canvas.line(x + 1, y + kTitleBarH - r, x + 1, y + kTitleBarH - 1, 1.0f, kAquaDeep);
  canvas.line(x + w - 1, y + kTitleBarH - r, x + w - 1, y + kTitleBarH - 1, 1.0f,
              kAquaDeep);

  const std::string caption = "[_][o][x]";
  const int capW = canvas.textWidth(caption, kCaptionSize);
  const int textY = y + (kTitleBarH - kTitleSize) / 2;
  const bool captionFits = capW + 24 < w;
  if (captionFits) {
    const int capX = x + w - capW - 8;
    canvas.text(caption, capX + 1, textY + 1, kCaptionSize, kTextShadow);
    canvas.text(caption, capX, textY, kCaptionSize, kTitleText);
  }
  const int titleMax = w - 16 - (captionFits ? capW + 8 : 0);
  const std::string shown = fit(canvas, title, kTitleSize, titleMax);
  canvas.text(shown, x + 9, textY + 1, kTitleSize, kTextShadow);
  canvas.text(shown, x + 8, textY, kTitleSize, kTitleText);
}

void gloss(ICanvas& canvas, int x, int y, int w, int h, Rgb face) {
  if (w <= 8 || h <= 4) return;
  // Kilau mengikuti pil: sisakan radius di kedua sisi supaya tidak ada
  // bahu terang di luar silhouette.
  const float radius = std::min(static_cast<float>(h) / 2.0f,
                                static_cast<float>(w) / 2.0f);
  const int inset = std::max(1, static_cast<int>(std::lround(radius)));
  const int innerW = w - 2 * inset;
  if (innerW <= 0) return;
  const int topH = std::max(1, (h - 2) / 2);
  canvas.gradientRect(x + inset, y + 1, innerW, topH, lighten(face, 0.55f), face);

  const int bottomY = y + 1 + topH;
  const int bottomH = h - 2 - topH;
  if (bottomH > 0) {
    canvas.gradientRect(x + inset, bottomY, innerW, bottomH, darken(face, 0.18f),
                        lighten(face, 0.28f));
  }
  const int shineW = innerW - 2 * inset;
  if (shineW > 0) {
    canvas.fillRoundRect(x + 2 * inset, y + 1, shineW, 2, 1.0f, kSpecular);
  }
}

void button(ICanvas& canvas, int x, int y, int w, int h, const std::string& label,
            int size, bool focused, bool enabled) {
  const Rgb face = (focused && enabled) ? kLeaf : kSilver;
  const float radius = static_cast<float>(h) / 2.0f;

  if (focused && enabled) {
    canvas.fillRoundRect(x - 2, y - 2, w + 4, h + 4, radius + 2.0f,
                         Rgb{123, 214, 90, 60});
  }
  canvas.fillRoundRect(x + 2, y + 3, w, h, radius, kShadow);
  canvas.fillRoundRect(x, y, w, h, radius, face);
  if (enabled) gloss(canvas, x, y, w, h, face);
  // Outline sama untuk aktif dan nonaktif: siluet tombol tetap terlihat,
  // pembeda utama tombol nonaktif ada pada warna labelnya.
  canvas.strokeRoundRect(x, y, w, h, radius, kSilverDark);

  const std::string shown = fit(canvas, label, size, w - 8);
  const int tw = canvas.textWidth(shown, size);
  canvas.text(shown, x + (w - tw) / 2, y + (h - size) / 2, size,
              enabled ? kInk : kTextDisabled);
}

}  // namespace theme
}  // namespace rogue
