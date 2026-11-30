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
// Indeks chip kesulitan yang terpilih, atau -1. Hanya chip terpilih yang
// digambar dengan warna kSilver (atau kLeaf saat chip itu difokuskan) pada
// posisi chip.
int selectedDifficulty(const RecordingCanvas& canvas) {
  constexpr int kChipX = 230;
  constexpr int kChipW = 70;
  constexpr int kChipY = 300;
  constexpr int kChipH = 36;
  for (int i = 0; i < 3; ++i) {
    const int x = kChipX + i * 74;
    for (const Rgb face : {theme::kSilver, theme::kLeaf}) {
      for (const auto& r : canvas.roundFills(face)) {
        if (r.x == x && r.y == kChipY && r.w == kChipW && r.h == kChipH) return i;
      }
    }
  }
  return -1;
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
  int faces = 0;
  for (const auto& c : canvas.calls)
    if (c.kind == RecordingCanvas::Kind::RoundFill &&
        (c.color == theme::kSilver || c.color == theme::kLeaf))
      ++faces;
  CHECK_EQ(faces, 4);  // 1 chip difficulty + 3 tombol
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
