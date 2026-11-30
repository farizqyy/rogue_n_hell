// Menguji MenuScreen lewat canvas pencatat (tanpa jendela dan tanpa display).
#include <memory>
#include <string>
#include <vector>

#include "RecordingCanvas.hpp"
#include "check.hpp"
#include "controller/GameController.hpp"
#include "controller/ScoreService.hpp"
#include "core/Achievement.hpp"
#include "core/Exceptions.hpp"
#include "core/IScoreStore.hpp"
#include "core/Rng.hpp"
#include "core/ScoreBoard.hpp"
#include "core/StatsTracker.hpp"
#include "ui/AppContext.hpp"
#include "ui/MenuScreen.hpp"
#include "ui/Palette.hpp"
#include "ui/ScreenManager.hpp"
#include "ui/Theme.hpp"

using namespace rogue;

namespace {

constexpr int kW = 960;
constexpr int kH = 680;

// Cerminan geometri baris kesulitan di src/ui/MenuScreen.cpp. Lebar chip
// diturunkan dari konstanta kelas yang sama supaya tes tidak melenceng
// dari gambar.
constexpr int kChipX = 230;
constexpr int kChipY = 300;
constexpr int kChipH = 36;
constexpr int kChipStride = MenuScreen::kLevelOptionW;  // jarak antar chip
constexpr int kChipGap = MenuScreen::kLevelOptionGap;    // celah antar chip
constexpr int kChipW = kChipStride - kChipGap;           // lebar muka chip

// Cerminan panel pratinjau leaderboard di src/ui/MenuScreen.cpp.
constexpr int kBoardX = 500;
constexpr int kBoardY = 180;
constexpr int kBoardW = 340;
constexpr int kBoardH = 340;
constexpr int kBoardHeaderH = 24;  // tinggi strip header gel

class MemoryStore : public IScoreStore {
 public:
  std::vector<ScoreEntry> load() override {
    if (failLoad) throw ScoreFileException("Score file cannot be read.");
    return data;
  }
  void save(const std::vector<ScoreEntry>& entries) override { data = entries; }
  std::vector<ScoreEntry> data;
  // Bila true, load() melempar: meniru berkas skor yang rusak.
  bool failLoad = false;
};

struct Fixture {
  GameController controller;
  MemoryStore store;
  ScoreBoard board{store};
  Rng rng{1};
  ScoreService scores{board, rng};
  StatsTracker stats;
  std::vector<std::unique_ptr<Achievement>> achievements;
  ScreenManager screens;
  int quits = 0;
  std::vector<ScreenId> requested;
  AppContext context{controller, board, scores, screens, stats, achievements,
                     "", Difficulty::Normal, {}, ""};

  Fixture() {
    context.quit = [this] { ++quits; };
    class Dummy : public IScreen {
      void update(const InputFrame&) override {}
      void draw(ICanvas&) const override {}
    };
    screens.setFactory([this](ScreenId id) -> std::unique_ptr<IScreen> {
      requested.push_back(id);
      return std::make_unique<Dummy>();
    });
  }
  bool wentTo(ScreenId id) {
    screens.applyPending();
    return !requested.empty() && requested.back() == id;
  }
};

InputFrame typed(const std::string& chars) {
  InputFrame f;
  f.typed = chars;
  return f;
}
InputFrame key(Key k) {
  InputFrame f;
  f.pressed.push_back(k);
  return f;
}
InputFrame clickAt(int x, int y) {
  InputFrame f;
  f.clicked = true;
  f.mouseX = x;
  f.mouseY = y;
  return f;
}
RecordingCanvas render(const MenuScreen& menu) {
  RecordingCanvas canvas;
  menu.draw(canvas);
  return canvas;
}
void tab(MenuScreen& menu, int times) {
  for (int i = 0; i < times; ++i) menu.update(key(Key::Tab));
}
bool centerOf(const RecordingCanvas& canvas, const std::string& label, int& cx, int& cy) {
  for (const auto& t : canvas.texts()) {
    if (t.text == label) {
      cx = t.x + t.w / 2;
      cy = t.y + t.h / 2;
      return true;
    }
  }
  return false;
}
// Ring merah menandai tombol Start yang tidak aktif: warna bahaya UI, bukan
// warna entitas (terakota peluru).
bool hasDangerRing(const RecordingCanvas& canvas) {
  for (const auto& c : canvas.calls) {
    if ((c.kind == RecordingCanvas::Kind::Stroke ||
         c.kind == RecordingCanvas::Kind::RoundStroke) &&
        c.color == theme::kTextDanger) {
      return true;
    }
  }
  return false;
}
// Indeks chip kesulitan yang terpilih, atau -1. Yang terpilih memakai muka
// gel kSilver (atau kLeaf saat chip itu difokuskan); opsi lain memakai muka
// kaca. Geometri chip mengikuti konstanta baris kesulitan di MenuScreen.
int selectedDifficulty(const RecordingCanvas& canvas) {
  for (int i = 0; i < 3; ++i) {
    const int x = kChipX + i * kChipStride;
    for (const Rgb face : {theme::kSilver, theme::kLeaf}) {
      for (const auto& r : canvas.roundFills(face)) {
        if (r.x == x && r.y == kChipY && r.w == kChipW && r.h == kChipH) return i;
      }
    }
  }
  return -1;
}

// Ada round stroke persis di kotak (x, y, w, h) dengan warna dan radius itu.
bool hasRoundStroke(const RecordingCanvas& canvas, int x, int y, int w, int h,
                    float radius, Rgb color) {
  for (const auto& r : canvas.roundStrokes(color))
    if (r.x == x && r.y == y && r.w == w && r.h == h && r.radius == radius)
      return true;
  return false;
}

// Label chip kesulitan pada indeks ke-i: satu-satunya teks yang digambar di
// dalam kotak chip itu.
bool chipLabel(const RecordingCanvas& canvas, int index,
               RecordingCanvas::Call& out) {
  const int left = kChipX + index * kChipStride;
  for (const auto& t : canvas.texts()) {
    if (t.x < left || t.x >= left + kChipW) continue;
    if (t.y < kChipY || t.y >= kChipY + kChipH) continue;
    out = t;
    return true;
  }
  return false;
}

void testTitleAndTagline() {
  Fixture fx;
  MenuScreen menu(fx.context);
  const RecordingCanvas canvas = render(menu);
  CHECK(canvas.hasText("Rogue n Hell"));
  CHECK(canvas.hasText("R O G U E   N   H E L L"));
  CHECK(canvas.hasText("bullet hell"));
  CHECK(canvas.hasText("The walls don't apologize"));
  CHECK(canvas.allInside(kW, kH));
}

void testTypeNameAndStart() {
  Fixture fx;
  MenuScreen menu(fx.context);
  menu.update(typed("Teach"));
  CHECK(render(menu).hasText("Start"));
  tab(menu, 3);  // Name -> Seed -> Difficulty -> Start
  menu.update(key(Key::Enter));
  CHECK(fx.wentTo(ScreenId::Game));
  CHECK_EQ(fx.controller.playerName(), std::string("Teach"));
  CHECK_EQ(fx.context.lastName, std::string("Teach"));
}

void testInvalidStartStaysVisibleButDisabled() {
  Fixture fx;
  MenuScreen menu(fx.context);
  menu.update(typed("ab"));
  RecordingCanvas canvas = render(menu);
  CHECK(canvas.hasText("Start"));
  CHECK(canvas.hasText("Name must be at least 3 characters."));
  CHECK(hasDangerRing(canvas));

  int cx = 0, cy = 0;
  CHECK(centerOf(canvas, "Start", cx, cy));
  menu.update(clickAt(cx, cy));
  CHECK(!fx.wentTo(ScreenId::Game));

  menu.update(typed("c"));  // sekarang valid
  canvas = render(menu);
  CHECK(!hasDangerRing(canvas));
  CHECK(centerOf(canvas, "Start", cx, cy));
  menu.update(clickAt(cx, cy));
  CHECK(fx.wentTo(ScreenId::Game));
}

void testInvalidStartIsSkippedByKeyboard() {
  Fixture fx;
  MenuScreen menu(fx.context);
  menu.update(typed("ab"));
  tab(menu, 3);  // fokus ke Start (tetap ada)
  menu.update(key(Key::Enter));
  CHECK(!fx.wentTo(ScreenId::Game));
  tab(menu, 1);  // Leaderboard
  menu.update(key(Key::Enter));
  CHECK(fx.wentTo(ScreenId::Leaderboard));
}

void testStrangeTypingIsFiltered() {
  Fixture fx;
  MenuScreen menu(fx.context);
  menu.update(typed("\xC3\xA9"));              // non-ASCII
  menu.update(typed(std::string(1, '\x01')));  // karakter kontrol
  menu.update(typed("!@#"));
  for (int i = 0; i < 5; ++i) menu.update(key(Key::Backspace));
  CHECK(render(menu).hasText("Start"));  // tetap ada, tetapi nonaktif

  menu.update(typed(std::string(40, 'a')));
  menu.update(typed("A B"));
  RecordingCanvas canvas = render(menu);
  CHECK(canvas.hasText(std::string(16, 'a')));
  CHECK(!canvas.hasText(std::string(17, 'a')));
  CHECK(canvas.allInside(kW, kH));

  tab(menu, 1);  // Seed: hanya digit, maksimum 9
  menu.update(typed("12ab34"));
  menu.update(typed(std::string(20, '7')));
  canvas = render(menu);
  CHECK(canvas.hasText("123477777"));
  CHECK(!canvas.hasText("1234777777"));
  CHECK(canvas.allInside(kW, kH));
}

void testSpaceInNameAndFocusWrap() {
  Fixture fx;
  MenuScreen menu(fx.context);
  menu.update(typed("A B"));
  CHECK(render(menu).hasText("A B"));
  CHECK(render(menu).hasText("Start"));
  menu.update(key(Key::Up));  // melingkar ke tombol terakhir (Quit)
  menu.update(key(Key::Enter));
  CHECK_EQ(fx.quits, 1);
}

void testDifficultySelection() {
  Fixture fx;
  MenuScreen menu(fx.context);
  menu.update(typed("Teach"));
  const RecordingCanvas canvas = render(menu);
  CHECK(canvas.hasText("Easy"));
  CHECK(canvas.hasText("Normal"));
  CHECK(canvas.hasText("Hard"));
  tab(menu, 2);  // fokus Difficulty (bawaan Normal)
  menu.update(key(Key::Right));
  menu.update(key(Key::Right));  // dijepit di Hard
  menu.update(key(Key::Down));   // Start
  menu.update(key(Key::Enter));
  CHECK(fx.wentTo(ScreenId::Game));
  CHECK(fx.context.lastDifficulty == Difficulty::Sulit);
}

void testClickQuitButton() {
  Fixture fx;
  MenuScreen menu(fx.context);
  int cx = 0, cy = 0;
  CHECK(centerOf(render(menu), "Quit", cx, cy));
  menu.update(clickAt(cx, cy));
  CHECK_EQ(fx.quits, 1);
}

void testClickStartButton() {
  Fixture fx;
  MenuScreen menu(fx.context);
  menu.update(typed("Teach"));
  int cx = 0, cy = 0;
  CHECK(centerOf(render(menu), "Start", cx, cy));
  menu.update(clickAt(cx, cy));
  CHECK(fx.wentTo(ScreenId::Game));
}

void testClickLeaderboardButton() {
  Fixture fx;
  MenuScreen menu(fx.context);
  int cx = 0, cy = 0;
  CHECK(centerOf(render(menu), "Leaderboard", cx, cy));
  menu.update(clickAt(cx, cy));
  CHECK(fx.wentTo(ScreenId::Leaderboard));
}

void testCompactLeaderboard() {
  Fixture fx;
  fx.store.data = {ScoreEntry{"Sari", 1042, "Legend"},
                   ScoreEntry{"Budi", 817, "Wall Bumper"}};
  MenuScreen menu(fx.context);
  const RecordingCanvas canvas = render(menu);
  CHECK(canvas.hasText("1. Sari"));
  CHECK(canvas.hasText("1042"));
  CHECK(canvas.hasText("2. Budi"));
  CHECK(canvas.hasText("Top 5"));
  CHECK(canvas.allInside(kW, kH));
}

void testMusicStatus() {
  Fixture fx;
  fx.context.musicStatus = "Music: 3 tracks";
  MenuScreen with(fx.context);
  CHECK(render(with).hasText("Music: 3 tracks"));
  fx.context.musicStatus = "Music: none (put files in music/)";
  MenuScreen none(fx.context);
  const RecordingCanvas canvas = render(none);
  CHECK(canvas.hasText("Music: none"));
  CHECK(canvas.allInside(kW, kH));
  fx.context.musicStatus.clear();
  MenuScreen empty(fx.context);
  CHECK(!render(empty).hasText("Music:"));
}

// Tema Frutiger Aero: latar langit, jendela kaca, field inset, dan tombol gel.
void testThemedLook() {
  Fixture fx;
  MenuScreen menu(fx.context);
  RecordingCanvas canvas = render(menu);
  CHECK(canvas.calls.front().kind == RecordingCanvas::Kind::Gradient);
  CHECK(canvas.calls.front().w == kW && canvas.calls.front().h == kH);
  CHECK(canvas.hasText("[_][o][x]"));
  CHECK(canvas.hasText("Rogue n Hell"));
  // Bentuk pil chip kesulitan (round fill 80x36, apa pun warnanya) + muka
  // gel tiga tombol. Warna tiap chip dicek di testAllDifficultyOptionsHaveChips.
  int chipShapes = 0;
  int buttonFaces = 0;
  for (const auto& c : canvas.calls) {
    if (c.kind != RecordingCanvas::Kind::RoundFill) continue;
    if (c.w == kChipW && c.h == kChipH) ++chipShapes;
    if ((c.color == theme::kSilver || c.color == theme::kLeaf) && c.h == 40)
      ++buttonFaces;
  }
  CHECK_EQ(chipShapes, 3);
  CHECK_EQ(buttonFaces, 3);
  CHECK_EQ(chipShapes + buttonFaces, 6);
  CHECK(canvas.allInside(kW, kH));
  RecordingCanvas wide;
  wide.charWidth = 16;
  menu.draw(wide);
  CHECK(wide.allInside(kW, kH));
}

void testFieldsAreGlass() {
  Fixture fx;
  MenuScreen menu(fx.context);
  const RecordingCanvas canvas = render(menu);
  bool field = false;
  for (const auto& r : canvas.roundFills(theme::kGlass))
    if (r.x == 230 && r.y == 190 && r.w == 230 && r.h == 36) field = true;
  CHECK(field);

  bool focusRing = false;
  for (const auto& r : canvas.roundStrokes(theme::kAquaBottom))
    if (r.x == 230 && r.y == 190 && r.w == 230 && r.h == 36) focusRing = true;
  CHECK(focusRing);
  CHECK(canvas.allInside(kW, kH));
}

// Ketiga pilihan kesulitan punya chip, bukan cuma yang terpilih.
void testAllDifficultyOptionsHaveChips() {
  Fixture fx;
  MenuScreen menu(fx.context);
  RecordingCanvas canvas = render(menu);
  int chips = 0;
  for (int i = 0; i < 3; ++i) {
    const int x = kChipX + i * kChipStride;
    bool chip = false;
    for (const auto& c : canvas.calls)
      if (c.kind == RecordingCanvas::Kind::RoundFill && c.x == x &&
          c.y == kChipY && c.w == kChipW && c.h == kChipH)
        chip = true;
    CHECK(chip);
    if (chip) ++chips;
  }
  CHECK_EQ(chips, 3);
  // Yang terpilih memakai muka gel, dua lainnya tetap kaca: ketiganya
  // terbaca sebagai opsi, bukan hanya yang terpilih.
  int gelChips = 0;
  int glassChips = 0;
  for (const auto& c : canvas.calls) {
    if (c.kind != RecordingCanvas::Kind::RoundFill) continue;
    if (c.w != kChipW || c.h != kChipH) continue;
    if (c.color == theme::kSilver || c.color == theme::kLeaf) ++gelChips;
    if (c.color == theme::kGlass) ++glassChips;
  }
  CHECK_EQ(gelChips, 1);
  CHECK_EQ(glassChips, 2);

  // Label harus muat di dalam chipnya: Lato 20 "Normal" ~ 67 px, sedangkan
  // slot label hanya 80 - 12 = 68 px. Lebar per huruf dinaikkan supaya
  // pemotongan label ikut teruji.
  RecordingCanvas wide;
  wide.charWidth = 16;
  menu.draw(wide);
  int labels = 0;
  for (int i = 0; i < 3; ++i) {
    RecordingCanvas::Call label;
    if (!chipLabel(wide, i, label)) continue;
    ++labels;
    CHECK(label.w <= kChipW - 12);
    CHECK(label.x + label.w <= kChipX + i * kChipStride + kChipW);
  }
  CHECK_EQ(labels, 3);  // pemeriksaan tidak boleh vakum
  CHECK(wide.allInside(kW, kH));
}

// Chip kesulitan adalah segmented control: label, outline pil, dan ring fokus
// harus mengikuti status terpilih dan fokus, bukan hanya geometrinya.
void testDifficultyChipSegmentedContract() {
  Fixture fx;
  MenuScreen menu(fx.context);
  const RecordingCanvas idle = render(menu);
  tab(menu, 2);  // fokus Difficulty (bawaan Normal)
  const RecordingCanvas focused = render(menu);
  const int selected = selectedDifficulty(focused);
  CHECK_EQ(selected, 1);
  for (int i = 0; i < 3; ++i) {
    const int x = kChipX + i * kChipStride;
    // Label: yang terpilih kInk, yang lain kTextMuted.
    RecordingCanvas::Call label;
    CHECK(chipLabel(focused, i, label));
    CHECK(label.color == (i == selected ? theme::kInk : theme::kTextMuted));
    // Outline: setiap chip punya round stroke di kotaknya sendiri.
    const Rgb outline = i == selected ? theme::kSilverDark : theme::kEdge;
    CHECK(hasRoundStroke(focused, x, kChipY, kChipW, kChipH, kChipH / 2.0f,
                         outline));
    // Ring fokus: kotak diperbesar 1 px tiap sisi, hanya saat baris fokus.
    CHECK(hasRoundStroke(focused, x - 1, kChipY - 1, kChipW + 2, kChipH + 2,
                         kChipH / 2.0f + 1.0f, theme::kAquaTop));
    CHECK(!hasRoundStroke(idle, x - 1, kChipY - 1, kChipW + 2, kChipH + 2,
                          kChipH / 2.0f + 1.0f, theme::kAquaTop));
  }
  CHECK(focused.allInside(kW, kH));
}

// Kilau chip terpilih sekarang berupa gradasi yang mengikuti kurva pil:
// satu gradasi utuh persis di kotak chip (bukan tambal di dalam dan bukan
// dash putih lepas).
void testSelectedChipHasShapeAwareGloss() {
  Fixture fx;
  MenuScreen menu(fx.context);
  RecordingCanvas canvas = render(menu);
  const int index = selectedDifficulty(canvas);
  CHECK(index >= 0);
  const int left = kChipX + index * kChipStride;
  bool gloss = false;
  for (const auto& c : canvas.roundGradients()) {
    if (c.x != left || c.y != kChipY || c.w != kChipW || c.h != kChipH) continue;
    gloss = true;
    // Radius pil chip = setengah tinggi chip.
    CHECK(c.radius == kChipH / 2.0f);
    // Gradasi jalan dari terang ke gelap.
    CHECK(!(c.color == c.color2));
  }
  CHECK(gloss);
  // Dash specular lepas sudah dihapus dari dalam chip (kilau panel dan
  // title bar memang tetap pakai garis specular, jadi yang diperiksa hanya
  // area chip terpilih).
  int looseSpeculars = 0;
  for (const auto& c : canvas.calls) {
    if (c.kind != RecordingCanvas::Kind::RoundFill) continue;
    if (!(c.color == theme::kSpecular)) continue;
    if (c.x < left || c.x + c.w > left + kChipW) continue;
    if (c.y < kChipY || c.y + c.h > kChipY + kChipH) continue;
    ++looseSpeculars;
  }
  CHECK_EQ(looseSpeculars, 0);
}

// Pratinjau leaderboard bukan window bersarang: hanya satu bar judul Aqua,
// dan pratinjau memakai strip header gel.
void testLeaderboardPreviewIsNotNestedWindow() {
  Fixture fx;
  fx.store.data = {ScoreEntry{"Sari", 1042, "Legend"},
                   ScoreEntry{"Budi", 817, "Wall Bumper"},
                   ScoreEntry{"Ani", 640, "Wall Bumper"},
                   ScoreEntry{"Dewi", 512, "Wall Bumper"},
                   ScoreEntry{"Eko", 300, "Wall Bumper"}};
  MenuScreen menu(fx.context);
  RecordingCanvas canvas = render(menu);
  // Hanya satu bar judul setinggi kTitleBarH: window utama saja.
  int titleBars = 0;
  for (const auto& c : canvas.calls)
    if (c.kind == RecordingCanvas::Kind::RoundFill &&
        c.color == theme::kAquaTop && c.h == theme::kTitleBarH)
      ++titleBars;
  CHECK_EQ(titleBars, 1);
  // Strip header gel untuk judul board, tanpa chrome window kedua.
  bool strip = false;
  for (const auto& c : canvas.calls)
    if (c.kind == RecordingCanvas::Kind::RoundFill &&
        c.color == theme::kAquaTop && c.h == kBoardHeaderH &&
        c.x == kBoardX + 2 && c.y == kBoardY + 2 && c.w == kBoardW - 4)
      strip = true;
  CHECK(strip);
  // Judul board ada di strip header, bukan di bar judul window.
  bool header = false;
  for (const auto& t : canvas.texts())
    if (t.text == "Leaderboard" && t.x == kBoardX + 14 && t.y == kBoardY + 6)
      header = true;
  CHECK(header);
  // Caption window hanya milik satu window (bayangan + teks).
  int captions = 0;
  for (const auto& t : canvas.texts())
    if (t.text == "[_][o][x]") ++captions;
  CHECK_EQ(captions, 2);
  // Setiap baris daftar (1..5) mulai di bawah strip header dan tetap di dalam
  // panel, supaya perubahan tinggi baris tidak mendorong baris 5 keluar.
  // Posisi absolutnya tidak dipatok (jarak antarbaris boleh berubah); yang
  // dijamin hanya urutan ke bawah dan jarak yang seragam.
  const char* names[] = {"Sari", "Budi", "Ani", "Dewi", "Eko"};
  std::vector<int> rowY;
  for (int i = 0; i < 5; ++i) {
    const std::string want = std::to_string(i + 1) + ". " + names[i];
    bool found = false;
    for (const auto& t : canvas.texts()) {
      if (t.text != want) continue;
      found = true;
      CHECK(t.x >= kBoardX && t.x + t.w <= kBoardX + kBoardW);
      CHECK(t.y >= kBoardY + kBoardHeaderH && t.y + t.h <= kBoardY + kBoardH);
      rowY.push_back(t.y);
    }
    CHECK(found);
  }
  CHECK_EQ(static_cast<int>(rowY.size()), 5);
  if (rowY.size() == 5) {
    const int pitch = rowY[1] - rowY[0];
    CHECK(pitch > 0);
    for (std::size_t i = 1; i < rowY.size(); ++i) {
      CHECK(rowY[i] > rowY[i - 1]);          // berurutan ke bawah
      CHECK_EQ(rowY[i] - rowY[i - 1], pitch); // jarak antarbaris seragam
    }
  }
  // Hint "Top 5 ..." juga harus berada di dalam panel.
  bool hint = false;
  for (const auto& t : canvas.texts()) {
    if (t.text.rfind("Top 5", 0) != 0) continue;
    hint = true;
    CHECK(t.x >= kBoardX && t.x + t.w <= kBoardX + kBoardW);
    CHECK(t.y >= kBoardY && t.y + t.h <= kBoardY + kBoardH);
  }
  CHECK(hint);
  CHECK(canvas.allInside(kW, kH));
}

// Draf nama/seed/kesulitan bertahan saat pindah ke Leaderboard lalu kembali.
void testDraftSurvivesLeaderboardRoundTrip() {
  Fixture fx;
  { MenuScreen menu(fx.context);
    menu.update(typed("Teach"));
    tab(menu, 1);                       // ke Seed
    menu.update(typed("42"));
    tab(menu, 1);                       // ke Difficulty
    menu.update(key(Key::Right));       // Hard
    menu.update(key(Key::Enter));       // ke Start
    CHECK_EQ(fx.context.draftName, std::string("Teach"));
    CHECK_EQ(fx.context.draftSeed, std::string("42"));
    CHECK(fx.context.draftDifficulty == Difficulty::Sulit); }
  // Layar baru (setelah pindah ke Leaderboard dan kembali) memuat draf.
  { MenuScreen again(fx.context);
    RecordingCanvas canvas = render(again);
    CHECK(canvas.hasText("Teach"));
    CHECK(canvas.hasText("42"));
    // Kesulitan terpilih juga harus ikut kembali: chip "Hard".
    CHECK_EQ(selectedDifficulty(canvas), 2); }
}

// Enter dan karakter di frame yang sama: karakter masuk ke field yang fokus
// ketika frame itu dimulai, bukan ke field berikutnya.
void testTypedUsesFocusAtFrameStart() {
  Fixture fx;
  MenuScreen menu(fx.context);
  InputFrame f;
  f.pressed.push_back(Key::Enter);   // Name -> Seed
  f.typed = std::string("7");
  menu.update(f);
  // Digit harus masuk ke field Name; kalau salah, ia mendarat di field Seed.
  CHECK_EQ(fx.context.draftName, std::string("7"));
  CHECK(fx.context.draftSeed.empty());
}

// Layar pertama tidak menampilkan galat validasi sebelum ada input.
void testNoValidationErrorBeforeInput() {
  Fixture fx;
  MenuScreen menu(fx.context);
  RecordingCanvas canvas = render(menu);
  CHECK(!canvas.hasText("Name must be at least 3 characters."));
  CHECK(!hasDangerRing(canvas));
}

// Klik field Name menandai field itu sudah disentuh: galat validasi dan ring
// merah tombol Start baru muncul setelah klik itu.
void testClickNameFieldRevealsValidationError() {
  Fixture fx;
  MenuScreen menu(fx.context);
  // Belum ada sentuhan: belum ada galat.
  CHECK(!render(menu).hasText("Name must be at least 3 characters."));
  // Klik di dalam field Name (kFieldX=230, kNameY=190).
  menu.update(clickAt(240, 200));
  RecordingCanvas canvas = render(menu);
  CHECK(canvas.hasText("Name must be at least 3 characters."));
  CHECK(hasDangerRing(canvas));
}

// Karakter yang difilter tidak dianggap "menyentuh" field: mengetik "!"
// di field Name yang kosong tidak boleh memunculkan galat validasi.
void testRejectedCharDoesNotRevealValidationError() {
  Fixture fx;
  MenuScreen menu(fx.context);
  menu.update(typed("!"));   // karakter tidak valid, ditolak filter
  RecordingCanvas canvas = render(menu);
  CHECK(!canvas.hasText("Name must be at least 3 characters."));
  CHECK(!hasDangerRing(canvas));
  // Karakter yang diterima baru menandai field sebagai disentuh.
  menu.update(typed("A"));
  canvas = render(menu);
  CHECK(canvas.hasText("Name must be at least 3 characters."));
}

// Galat sistem (mis. berkas skor tidak terbaca) harus tampil sebagai
// pesan sistem, bukan digantikan galat validasi nama yang belum disentuh.
void testSystemMessageShownInsteadOfValidationError() {
  Fixture fx;
  fx.store.failLoad = true;
  MenuScreen menu(fx.context);
  RecordingCanvas canvas = render(menu);
  CHECK(canvas.hasText("Score file cannot be read."));
  CHECK(!canvas.hasText("Name must be at least 3 characters."));
}

// Pesan sekali pakai dari layar sebelumnya tampil di menu lalu dibersihkan.
void testNoticeShownOnce() {
  Fixture fx;
  fx.context.notice = "Score saved: 1234";
  MenuScreen menu(fx.context);
  CHECK(render(menu).hasText("Score saved: 1234"));
  CHECK(fx.context.notice.empty());
}

// Label tombol Start yang tidak aktif harus terbaca: kTextDisabled di atas
// kSilver >= 4,5:1 (sebelumnya kEdge hanya 2,0:1).
void testDisabledStartLabelIsReadable() {
  Fixture fx;
  MenuScreen menu(fx.context);
  menu.update(typed("ab"));  // nama terpendek -> tombol Start nonaktif
  const RecordingCanvas canvas = render(menu);
  bool found = false;
  for (const auto& t : canvas.texts()) {
    if (t.text != "Start") continue;
    found = true;
    CHECK(t.color == theme::kTextDisabled);
  }
  CHECK(found);
  CHECK(canvas.allInside(kW, kH));
}

}  // namespace

int main() {
  testTitleAndTagline();
  testTypeNameAndStart();
  testInvalidStartStaysVisibleButDisabled();
  testInvalidStartIsSkippedByKeyboard();
  testStrangeTypingIsFiltered();
  testSpaceInNameAndFocusWrap();
  testDifficultySelection();
  testClickQuitButton();
  testClickStartButton();
  testClickLeaderboardButton();
  testCompactLeaderboard();
  testMusicStatus();
  testThemedLook();
  testAllDifficultyOptionsHaveChips();
  testDifficultyChipSegmentedContract();
  testSelectedChipHasShapeAwareGloss();
  testLeaderboardPreviewIsNotNestedWindow();
  testFieldsAreGlass();
  testDraftSurvivesLeaderboardRoundTrip();
  testTypedUsesFocusAtFrameStart();
  testNoValidationErrorBeforeInput();
  testClickNameFieldRevealsValidationError();
  testRejectedCharDoesNotRevealValidationError();
  testSystemMessageShownInsteadOfValidationError();
  testNoticeShownOnce();
  testDisabledStartLabelIsReadable();
  return check_summary();
}
