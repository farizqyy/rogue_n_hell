// Tes tema Frutiger Aero: palet bebas neon, kontras teks, kaca, dan gel.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "RecordingCanvas.hpp"
#include "check.hpp"
#include "controller/GameController.hpp"
#include "controller/ScoreService.hpp"
#include "core/Achievement.hpp"
#include "core/IScoreStore.hpp"
#include "core/Rng.hpp"
#include "core/ScoreBoard.hpp"
#include "core/StatsTracker.hpp"
#include "ui/AppContext.hpp"
#include "ui/GameOverScreen.hpp"
#include "ui/GameScreen.hpp"
#include "ui/LeaderboardScreen.hpp"
#include "ui/MenuScreen.hpp"
#include "ui/Palette.hpp"
#include "ui/ScreenManager.hpp"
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

// Jumlah warna yang diuji harus sama dengan jumlah enumerator ColorId (termasuk
// sentinel kCount yang tidak diuji sebagai warna, tetapi menentukan batas loop).
constexpr int kTestedColorCount = static_cast<int>(ColorId::kCount);
static_assert(kTestedColorCount == static_cast<int>(ColorId::kCount));

// Penyimpan skor in-memory: papan skor di tes tema tidak boleh menyentuh
// berkas sungguhan.
class MemoryStore : public IScoreStore {
 public:
  std::vector<ScoreEntry> load() override { return data; }
  void save(const std::vector<ScoreEntry>& entries) override { data = entries; }
  std::vector<ScoreEntry> data;
};

// Konteks untuk merender keempat layar nyata.
struct ScreenFixture {
  GameController controller;
  MemoryStore store;
  ScoreBoard board{store};
  Rng rng{1};
  ScoreService scores{board, rng};
  StatsTracker stats;
  std::vector<std::unique_ptr<Achievement>> achievements;
  ScreenManager screens;
  AppContext context{controller, board, scores, screens, stats, achievements,
                     "", Difficulty::Normal, {}, ""};

  ScreenFixture() {
    // Layar game dan layar akhir butuh run yang sudah berjalan.
    controller.startRun("Tester", "7", Difficulty::Mudah);
  }
};

// Tidak ada warna neon: selisih kanal maksimum-minimum <= 140 (0,55).
void testNoNeon() {
  for (int i = 0; i < static_cast<int>(ColorId::kCount); ++i) {
    const ColorId id = static_cast<ColorId>(i);
    CHECK(chroma(colorOf(id)) <= 140);
  }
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
      theme::kWallDark,     theme::kFloor,      theme::kFloorLine};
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
  // Teks judul (y 5..21 dari bar 26 px) berada di dalam gradasi dalam bar,
  // yang kini setinggi kTitleBarH - kPanelRadius = 18 baris (bukan 26).
  // Baris pertama teks ada di baris ke-5 dari gradasi itu, jadi warna dasar
  // paling terang di zona teks diambil pada t = 5/18, lalu komposit kilau
  // kTitleShine yang menutup baris teks. Ini meniru lapisan gloss sebenarnya.
  const double t = 5.0 / 18.0;
  const Rgb baseUnderText{
      static_cast<std::uint8_t>(theme::kAquaTop.r + (theme::kAquaBottom.r - theme::kAquaTop.r) * t),
      static_cast<std::uint8_t>(theme::kAquaTop.g + (theme::kAquaBottom.g - theme::kAquaTop.g) * t),
      static_cast<std::uint8_t>(theme::kAquaTop.b + (theme::kAquaBottom.b - theme::kAquaTop.b) * t)};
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
  // Kontras label di atas gradasi gel diperiksa di testGlossFollowsPillCurve
  // dan testGlossKeepsLabelContrastOnSilverFace, memakai warna yang
  // benar-benar digambar (warna yang tercatat), bukan hasil hitungan ulang
  // di sini.
}

// Dinding harus berbeda jelas dari lantai dan dari zona aman.
void testWallContrast() {
  CHECK(contrast(theme::kWall, theme::kGlass) >= 2.0);
  // Lantai peta kini kFloor (dasar akuarium), bukan kGlass panel.
  CHECK(contrast(theme::kWall, theme::kFloor) >= 2.0);
  CHECK(contrast(theme::kWall, colorOf(ColorId::DarkGreen)) >= 2.0);
  CHECK(contrast(theme::kWallLight, theme::kWall) >= 1.2);
  CHECK(contrast(theme::kWallDark, theme::kWall) >= 1.2);
  // Garis grid harus terlihat di atas lantai, tapi tetap menyatu dengannya.
  CHECK(contrast(theme::kFloorLine, theme::kFloor) >= 1.05);
  CHECK(contrast(theme::kFloorLine, theme::kFloor) <= 1.6);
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
    if (k.kind == RecordingCanvas::Kind::Gradient && k.y == 50 &&
        k.h == theme::kTitleBarH - theme::kPanelRadius &&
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

// Title bar: sudut bawah siku. Pita bawah harus melintang penuh, bukan
// hanya di tengah, supaya sudut bawah bar bukan tumpul.
void testTitleBarHasSquareBottomCorners() {
  RecordingCanvas c;
  theme::window(c, 100, 50, 300, 200, "Status");
  bool band = false;
  for (const auto& k : c.calls)
    if (k.kind == RecordingCanvas::Kind::Fill &&
        k.x == 100 && k.w == 300 &&
        k.y == 50 + theme::kTitleBarH - theme::kPanelRadius &&
        k.h == theme::kPanelRadius && k.color == theme::kAquaBottom)
      band = true;
  CHECK(band);
}

// Pita dasar menutup outline bar di sisi bawah, jadi sisi kiri dan kanan
// outline harus digambar ulang sebagai dua garis vertikal kAquaDeep.
void testTitleBarKeepsSideOutlines() {
  RecordingCanvas c;
  theme::window(c, 100, 50, 300, 200, "Status");
  const int bandTop = 50 + theme::kTitleBarH - theme::kPanelRadius;  // 68
  const int bandBottom = 50 + theme::kTitleBarH - 1;                // 75
  // RecordingCanvas mencatat garis dengan bantalan 1 px di sekelilingnya,
  // jadi kolom garis = kolom-tercatat + lebar/2.
  int left = 0;
  int right = 0;
  for (const auto& k : c.calls) {
    if (k.kind != RecordingCanvas::Kind::Line) continue;
    if (!(k.color == theme::kAquaDeep)) continue;
    // Garis vertikal: lebarnya 1 px (+ bantalan), bukan selebar bar.
    if (k.w > 2) continue;
    // Vertikalnya harus membentang dari baris paling atas pita sampai baris
    // paling bawah bar.
    if (k.y > bandTop) continue;
    if (k.y + k.h - 1 < bandBottom) continue;
    const int column = k.x + k.w / 2;
    if (column == 100 + 1) ++left;
    if (column == 100 + 300 - 2) ++right;
  }
  CHECK_EQ(left, 1);
  CHECK_EQ(right, 1);
}

// Kilau tombol adalah SATU gradasi yang menutup seluruh pil: kotaknya sama
// dengan kotak tombol, jadi gradasi tidak bisa meluber keluar siluet dan
// tidak ada tambal persegi di tengah pil. Gradasi lama menggambar persegi
// di dalam pil dan menambah dash putih lepas; keduanya sudah hilang.
void testGlossFollowsPillCurve() {
  RecordingCanvas c;
  theme::button(c, 10, 10, 140, 40, "Start", 20, true);
  const auto gradients = c.roundGradients();
  CHECK_EQ(gradients.size(), static_cast<std::size_t>(1));
  if (gradients.empty()) return;
  const RecordingCanvas::Call& g = gradients[0];
  // Gradasi menutup pil seluruhnya: kotak gradasi = kotak tombol.
  CHECK_EQ(g.x, 10);
  CHECK_EQ(g.y, 10);
  CHECK_EQ(g.w, 140);
  CHECK_EQ(g.h, 40);
  // Radius pil tombol: min(h/2, w/2) = min(20, 70) = 20.
  CHECK(g.radius == 20.0f);
  // Warna jalan dari terang (atas) ke gelap (bawah).
  CHECK(!(g.color == g.color2));
  CHECK(luminance(g.color) > luminance(g.color2));
  // Dash specular lepas sudah dihapus: tidak ada lagi pil putih melayang
  // di tengah tombol.
  int looseSpeculars = 0;
  for (const auto& k : c.calls) {
    if (k.kind != RecordingCanvas::Kind::RoundFill) continue;
    if (!(k.color == theme::kSpecular)) continue;
    if (k.x < 10 || k.x + k.w > 10 + 140) continue;
    if (k.y < 10 || k.y + k.h > 10 + 40) continue;
    ++looseSpeculars;
  }
  CHECK_EQ(looseSpeculars, 0);
  CHECK(c.allInside(160, 60));
  // Kontras label (kInk) di atas gradasi yang BENAR-BENAR digambar: warna
  // yang tercatat, bukan warna yang dihitung ulang oleh tes. Muka limau
  // (tombol difokuskan) punya ujung bawah gradasi paling gelap, jadi paling
  // rawan.
  CHECK(contrast(theme::kInk, g.color) >= 4.5);
  CHECK(contrast(theme::kInk, g.color2) >= 4.5);
}

// Tombol tidak difokuskan (muka perak) memakai gradasi yang sama; label
// kInk di atasnya juga harus tetap >= 4,5:1.
void testGlossKeepsLabelContrastOnSilverFace() {
  RecordingCanvas c;
  theme::button(c, 10, 10, 140, 40, "Start", 20, false);
  const auto gradients = c.roundGradients();
  CHECK_EQ(gradients.size(), static_cast<std::size_t>(1));
  if (gradients.empty()) return;
  const RecordingCanvas::Call& g = gradients[0];
  CHECK(contrast(theme::kInk, g.color) >= 4.5);
  CHECK(contrast(theme::kInk, g.color2) >= 4.5);
}

// Tombol nonaktif tidak memakai gel sama sekali, jadi tetap terbaca sebagai
// nonaktif (muka datar + label redup), bukan tombol berkilau.
void testDisabledButtonHasNoGloss() {
  RecordingCanvas c;
  theme::button(c, 10, 10, 140, 40, "Start", 20, false, false);
  CHECK(c.roundGradients().empty());
}

// Label tombol disabled harus terbaca: kTextDisabled di atas kSilver >= 4,5.
void testDisabledButtonLabelReadable() {
  CHECK(contrast(theme::kTextDisabled, theme::kSilver) >= 4.5);
  // Tombol disabled benar-benar memakai token itu, bukan kEdge (2,0:1).
  RecordingCanvas c;
  theme::button(c, 10, 10, 140, 40, "Start", 20, false, false);
  bool found = false;
  for (const auto& t : c.texts())
    if (t.text == "Start") {
      found = true;
      CHECK(t.color == theme::kTextDisabled);
    }
  CHECK(found);
}

// Rgb punya default di setiap kanal (alpha 255, bukan 0).
void testRgbHasDefaultOnEveryChannel() {
  const Rgb c;
  CHECK_EQ(static_cast<int>(c.r), 0);
  CHECK_EQ(static_cast<int>(c.g), 0);
  CHECK_EQ(static_cast<int>(c.b), 0);
  CHECK_EQ(static_cast<int>(c.a), 255);
}

// Semua warna entitas (ColorId selain Default) dilarang jadi warna label UI.
// ColorId::Default adalah tinta utama dan memang dipakai label biasa, jadi
// dikecualikan. Teks label harus memakai token tema, bukan warna entitas.
// Daftar warna entitas diambil dari kAllColors di atas supaya warna baru
// otomatis ikut diawasi begitu ColorId-nya ditambahkan ke sana.
bool isEntityColour(Rgb c) {
  for (int i = 0; i < static_cast<int>(ColorId::kCount); ++i) {
    const ColorId id = static_cast<ColorId>(i);
    if (id == ColorId::Default) continue;
    if (id == ColorId::kCount) continue;
    if (c == colorOf(id)) return true;
  }
  return false;
}

// Glyph yang diizinkan memakai warna entitas: '@' pemain, 'o' Pet Rock,
// 'C' peti, '>' tangga, '*' peluru. Semuanya satu karakter.
bool isPermittedEntityGlyph(const std::string& text) {
  if (text.size() != 1) return false;
  const char g = text[0];
  return g == '@' || g == 'o' || g == 'C' || g == '>' || g == '*';
}

// Guard: label UI di keempat layar tidak boleh memakai warna entitas.
// Entity colour hanya boleh untuk glyph peta, Pet Rock, pemain, dan legenda.
void testUiTextNeverUsesEntityColour() {
  ScreenFixture fx;
  RecordingCanvas menu, game, over, board;
  MenuScreen menuScreen(fx.context);
  menuScreen.draw(menu);
  GameScreen gameScreen(fx.context);
  gameScreen.draw(game);
  GameOverScreen overScreen(fx.context);
  overScreen.draw(over);
  LeaderboardScreen boardScreen(fx.context);
  boardScreen.draw(board);

  int entityTexts = 0;
  const RecordingCanvas* screens[] = {&menu, &game, &over, &board};
  for (const RecordingCanvas* c : screens) {
    // Setiap layar harus punya teks, kalau tidak pemindaiannya vakum.
    CHECK(!c->texts().empty());
    for (const auto& t : c->texts()) {
      if (!isEntityColour(t.color)) continue;
      ++entityTexts;
      CHECK(isPermittedEntityGlyph(t.text));
    }
  }
  // Pemeriksaan tidak boleh vakum: glyph legenda memang memakai warna
  // entitas, jadi harusnya ada setidaknya satu.
  CHECK(entityTexts > 0);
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
    if (k.kind == RecordingCanvas::Kind::RoundGradient && k.x == 10 && k.y == 10 &&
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
  testTitleBarHasSquareBottomCorners();
  testTitleBarKeepsSideOutlines();
  testGlossFollowsPillCurve();
  testGlossKeepsLabelContrastOnSilverFace();
  testDisabledButtonHasNoGloss();
  testDisabledButtonLabelReadable();
  testRgbHasDefaultOnEveryChannel();
  testUiTextNeverUsesEntityColour();
  testButton();
  testHelpers();
  testFitNeverOverflows();
  return check_summary();
}
