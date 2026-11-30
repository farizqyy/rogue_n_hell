// Tes tema Frutiger Aero: palet bebas neon, kontras teks, kaca, dan gel.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

#include "RecordingCanvas.hpp"
#include "check.hpp"
#include "ui/Palette.hpp"
#include "ui/Theme.hpp"

using namespace rogue;

namespace {

int chroma(Rgb c) {
  return std::max({c.r, c.g, c.b}) - std::min({c.r, c.g, c.b});
}

double luminance(Rgb c) {
  auto lin = [](int v) {
    const double s = v / 255.0;
    return s <= 0.03928 ? s / 12.92 : std::pow((s + 0.055) / 1.055, 2.4);
  };
  return 0.2126 * lin(c.r) + 0.7152 * lin(c.g) + 0.0722 * lin(c.b);
}

double contrast(Rgb a, Rgb b) {
  const double la = luminance(a), lb = luminance(b);
  return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

const ColorId kAllColors[] = {ColorId::Default, ColorId::Dim,   ColorId::Yellow,
                              ColorId::Cyan,    ColorId::Red,   ColorId::Brown,
                              ColorId::LightGreen, ColorId::DarkGreen};

// Tidak ada warna neon: selisih kanal maksimum-minimum <= 140 (0,55).
void testNoNeon() {
  for (ColorId id : kAllColors) CHECK(chroma(colorOf(id)) <= 140);
  const Rgb chrome[] = {
      theme::kSkyTop,       theme::kSkyBottom,  theme::kGrassTop,
      theme::kGrassBottom,  theme::kAquaTop,    theme::kAquaBottom,
      theme::kTitleShine,   theme::kTitleText,  theme::kAquaDeep,
      theme::kGlass,        theme::kGlassShine, theme::kGlassBottom,
      theme::kEdge,         theme::kSilver,     theme::kSilverLight,
      theme::kSilverDark,   theme::kLeaf,       theme::kInk,
      theme::kShadow,       theme::kSpecular,
      theme::kTextMuted,    theme::kTextDanger, theme::kTextAccent,
      theme::kTextDisabled, theme::kWall,       theme::kWallLight,
      theme::kWallDark};
  for (const Rgb& c : chrome) CHECK(chroma(c) <= 140);
}

// Teks UI harus minimal 4,5:1 di atas kaca; warna entitas punya syarat
// sendiri terhadap latar peta.
void testTextContrast() {
  CHECK(contrast(theme::kTextMuted, theme::kGlass) >= 4.5);
  CHECK(contrast(theme::kTextDanger, theme::kGlass) >= 4.5);
  CHECK(contrast(theme::kTextAccent, theme::kGlass) >= 4.5);
  CHECK(contrast(theme::kTextDisabled, theme::kSilver) >= 4.5);
  // Target 4,5:1 berlaku di dua permukaan: kaca (panel) dan perak (muka
  // tombol). Karena itu kTextDanger dan kTextAccent digelapkan menjadi
  // #A84239 dan #7D610D — dengan nilai lama (#AE463C, #83660F) kontrasnya
  // di kSilver hanya 4,42 dan 4,27. Ambang 4,5 di sini bukan angka bulat.
  CHECK(contrast(theme::kTextDanger, theme::kSilver) >= 4.5);
  CHECK(contrast(theme::kTextAccent, theme::kSilver) >= 4.5);
  CHECK(contrast(theme::kTitleText, theme::kAquaBottom) >= 3.0);
  // Teks judul (y 5..21 dari bar 26 px) berada di tengah gradasi, bukan di dasarnya:
  // uji warna paling terang di zona itu (t = 5/26 ~ 0,2), lalu komposit kilau
  // kTitleShine yang menutup baris teks. Ini meniru lapisan gloss sebenarnya.
  const Rgb baseUnderText{
      static_cast<std::uint8_t>(theme::kAquaTop.r + (theme::kAquaBottom.r - theme::kAquaTop.r) * 0.2),
      static_cast<std::uint8_t>(theme::kAquaTop.g + (theme::kAquaBottom.g - theme::kAquaTop.g) * 0.2),
      static_cast<std::uint8_t>(theme::kAquaTop.b + (theme::kAquaBottom.b - theme::kAquaTop.b) * 0.2)};
  const float gloss = static_cast<float>(theme::kTitleGlossAlpha) / 255.0f;
  const auto over = [gloss](std::uint8_t base, std::uint8_t shine) {
    return static_cast<std::uint8_t>(std::lround(
        static_cast<float>(base) * (1.0f - gloss) + static_cast<float>(shine) * gloss));
  };
  const Rgb lightestUnderText{over(baseUnderText.r, theme::kTitleShine.r),
                              over(baseUnderText.g, theme::kTitleShine.g),
                              over(baseUnderText.b, theme::kTitleShine.b)};
  CHECK(contrast(theme::kTitleText, lightestUnderText) >= 3.0);
  CHECK(contrast(theme::kInk, theme::kSilver) >= 4.5);
  CHECK(contrast(theme::kInk, theme::kLeaf) >= 3.0);
}

// Dinding harus berbeda jelas dari lantai dan dari zona aman.
void testWallContrast() {
  CHECK(contrast(theme::kWall, theme::kGlass) >= 2.0);
  CHECK(contrast(theme::kWall, colorOf(ColorId::DarkGreen)) >= 2.0);
  CHECK(contrast(theme::kWallLight, theme::kWall) >= 1.2);
  CHECK(contrast(theme::kWallDark, theme::kWall) >= 1.2);
}

// Entitas tetap berbeda satu sama lain dan dari latar peta.
void testEntitiesDistinct() {
  CHECK(!(colorOf(ColorId::Red) == colorOf(ColorId::Cyan)));
  CHECK(!(colorOf(ColorId::Yellow) == colorOf(ColorId::Brown)));
  CHECK(contrast(colorOf(ColorId::Cyan), colorOf(ColorId::DarkGreen)) >= 2.0);
  CHECK(contrast(colorOf(ColorId::Red), colorOf(ColorId::DarkGreen)) >= 2.0);
  CHECK(contrast(colorOf(ColorId::Dim), theme::kSkyBottom) >= 2.0);  // dinding vs lantai
  // Glyph entitas di atas lantai kaca tetap terbaca (>= 3:1).
  const ColorId glyphs[] = {ColorId::Default, ColorId::Dim,   ColorId::Yellow,
                             ColorId::Red,      ColorId::LightGreen};
  for (ColorId id : glyphs) CHECK(contrast(colorOf(id), theme::kGlass) >= 3.0);
}

void testBackground() {
  RecordingCanvas c;
  theme::background(c, 960, 680);
  CHECK(c.calls.front().kind == RecordingCanvas::Kind::Gradient);
  CHECK(c.calls.front().x == 0 && c.calls.front().y == 0 && c.calls.front().w == 960 &&
        c.calls.front().h == 680);
  CHECK(c.calls.front().color == theme::kSkyTop && c.calls.front().color2 == theme::kSkyBottom);

  bool grass = false;
  for (const auto& k : c.calls)
    if (k.kind == RecordingCanvas::Kind::Gradient && k.color == theme::kGrassTop &&
        k.color2 == theme::kGrassBottom && k.y > 0 && k.h > 0)
      grass = true;
  CHECK(grass);

  int bubbles = 0;
  for (const auto& k : c.calls)
    if (k.kind == RecordingCanvas::Kind::CircleFill && k.color.a < 255) ++bubbles;
  CHECK(bubbles >= 3);
  CHECK(c.allInside(960, 680));
}

void testWindow() {
  RecordingCanvas c;
  theme::window(c, 100, 50, 300, 200, "Status");

  bool panel = false;
  for (const auto& k : c.calls)
    if (k.kind == RecordingCanvas::Kind::RoundFill && k.color == theme::kGlass &&
        k.x == 100 && k.y == 50 && k.w == 300 && k.h == 200)
      panel = true;
  CHECK(panel);

  bool bar = false;
  for (const auto& k : c.calls)
    if (k.kind == RecordingCanvas::Kind::Gradient && k.y == 50 && k.h == theme::kTitleBarH &&
        k.color == theme::kAquaTop && k.color2 == theme::kAquaBottom && k.x >= 100 &&
        k.x + k.w <= 400)
      bar = true;
  CHECK(bar);

  CHECK(c.hasText("Status"));
  CHECK(c.hasText("[_][o][x]"));
  for (const auto& t : c.texts()) {
    CHECK(t.y >= 50 && t.y + t.h <= 50 + theme::kTitleBarH);  // judul di dalam bar
    CHECK(t.x >= 100 && t.x + t.w <= 400);
  }
  CHECK(c.allInside(400, 250));
  // Judul panjang dipotong, bukan meluber.
  RecordingCanvas narrow;
  theme::window(narrow, 0, 0, 120, 100, std::string(40, 'J'));
  CHECK(narrow.allInside(120, 100));
}

void testButton() {
  RecordingCanvas idle, focused;
  theme::button(idle, 10, 10, 140, 40, "Start", 20, false);
  theme::button(focused, 10, 10, 140, 40, "Start", 20, true);
  CHECK(idle.hasText("Start") && focused.hasText("Start"));
  CHECK(!idle.roundFills(theme::kSilver).empty());
  CHECK(!focused.roundFills(theme::kLeaf).empty());
  CHECK(idle.allInside(160, 60) && focused.allInside(160, 60));
  const auto t = idle.texts()[0];  // teks di tengah tombol
  CHECK_EQ(t.x + t.w / 2, 10 + 70);

  bool gloss = false;
  for (const auto& k : idle.calls)
    if (k.kind == RecordingCanvas::Kind::Gradient && k.x >= 10 && k.y >= 10 &&
        !(k.color == k.color2))
      gloss = true;
  CHECK(gloss);
}

void testHelpers() {
  RecordingCanvas c;
  CHECK_EQ(theme::fit(c, "abc", 16, 100), std::string("abc"));
  const std::string cut = theme::fit(c, std::string(40, 'x'), 16, 80);
  CHECK(c.textWidth(cut, 16) <= 80);
  CHECK(cut.size() > 3 && cut.substr(cut.size() - 3) == "...");
  CHECK(theme::inRect(5, 5, 0, 0, 10, 10));
  CHECK(!theme::inRect(10, 5, 0, 0, 10, 10));
}

// Hasil fit() selalu lebih sempit dari maxWidth.
void testFitNeverOverflows() {
  RecordingCanvas c;
  CHECK_EQ(theme::fit(c, std::string(40, 'x'), 16, 4), std::string());
  CHECK(c.textWidth(theme::fit(c, std::string(40, 'x'), 16, 4), 16) <= 4);
  CHECK(c.textWidth(theme::fit(c, std::string(40, 'x'), 16, 20), 16) <= 20);
}

}  // namespace

int main() {
  testNoNeon();
  testTextContrast();
  testWallContrast();
  testEntitiesDistinct();
  testBackground();
  testWindow();
  testButton();
  testHelpers();
  testFitNeverOverflows();
  return check_summary();
}
