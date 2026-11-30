#include "ui/MenuScreen.hpp"

#include <algorithm>
#include <cstddef>

#include "controller/InputValidator.hpp"
#include "core/Exceptions.hpp"
#include "ui/Palette.hpp"
#include "ui/Theme.hpp"

namespace rogue {

namespace {

constexpr std::size_t kMaxNameChars = 16;
constexpr std::size_t kMaxSeedChars = 9;  // sama dengan batas InputValidator
constexpr std::size_t kCompactRows = 5;

constexpr int kWindowW = 960;
constexpr int kPanelX = 80;
constexpr int kPanelY = 60;
constexpr int kPanelW = 800;
constexpr int kPanelH = 560;

constexpr int kLabelX = 120;
constexpr int kFieldX = 230;
constexpr int kFieldW = 230;
constexpr int kFieldH = 36;
constexpr int kNameY = 190;
constexpr int kSeedY = 245;
constexpr int kLevelY = 300;
constexpr int kErrorY = 350;
constexpr int kButtonX = 120;
constexpr int kStartY = 390;
constexpr int kLeaderboardY = 440;
constexpr int kQuitY = 490;
constexpr int kButtonW = 200;
constexpr int kButtonH = 40;

constexpr int kBoardX = 500;
constexpr int kBoardY = 180;
constexpr int kBoardW = 340;
constexpr int kBoardH = 340;
constexpr int kBoardLine = 28;
constexpr int kBoardPadding = 20;

constexpr int kTitleSize = 26;
constexpr int kTextSize = 20;
constexpr int kSmallSize = 16;

const char* const kDifficultyNames[] = {"Easy", "Normal", "Hard"};

void centered(ICanvas& canvas, const std::string& s, int y, int size, Rgb color) {
  const std::string shown = theme::fit(canvas, s, size, kPanelW - 40);
  canvas.text(shown, kPanelX + (kPanelW - canvas.textWidth(shown, size)) / 2, y,
              size, color);
}

}  // namespace

MenuScreen::MenuScreen(AppContext& context)
    : context_(context),
      name_(context.draftName),
      seed_(context.draftSeed),
      notice_(context.notice),
      difficulty_(static_cast<int>(context.draftDifficulty)) {
  // Pesan dari layar sebelumnya dipakai sekali saja.
  context_.notice.clear();
  reloadLeaderboard();
}

void MenuScreen::reloadLeaderboard() {
  try {
    context_.board.reload();
  } catch (const GameException& error) {
    message_ = error.what();
  }
  top_ = context_.board.top();
}

std::vector<MenuScreen::Focus> MenuScreen::focusOrder() const {
  return {Focus::Name, Focus::Seed, Focus::Difficulty, Focus::Start,
          Focus::Leaderboard, Focus::Quit};
}

void MenuScreen::moveFocus(int delta) {
  const std::vector<Focus> order = focusOrder();
  const int n = static_cast<int>(order.size());
  int index = 0;
  for (int i = 0; i < n; ++i)
    if (order[static_cast<std::size_t>(i)] == focus_) index = i;
  focus_ = order[static_cast<std::size_t>(((index + delta) % n + n) % n)];
}

void MenuScreen::type(char ch, Focus target) {
  if (target == Focus::Name) {
    const bool ok = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                    (ch >= '0' && ch <= '9') || ch == ' ';
    // Hanya karakter yang benar-benar diterima yang menandai field sudah
    // disentuh; karakter yang difilter tidak boleh memunculkan galat.
    if (ok && name_.size() < kMaxNameChars) {
      name_ += ch;
      nameTouched_ = true;
    }
  } else if (target == Focus::Seed) {
    if (ch >= '0' && ch <= '9' && seed_.size() < kMaxSeedChars) seed_ += ch;
  }
}

void MenuScreen::activate(Focus target) {
  if (target == Focus::Start) {
    if (!validationMessage().empty()) return;
    onStart();
  } else if (target == Focus::Leaderboard) {
    context_.screens.go(ScreenId::Leaderboard);
  } else if (target == Focus::Quit) {
    if (context_.quit) context_.quit();
  }
}

void MenuScreen::update(const InputFrame& input) {
  // Fokus saat frame dimulai dipakai untuk apply karakter, supaya Enter dan
  // ketikan di frame yang sama tidak mendarat di field yang salah.
  const Focus focusAtStart = focus_;
  for (Key key : input.pressed) {
    switch (key) {
      case Key::Tab:
      case Key::Down:
        moveFocus(1);
        break;
      case Key::Up:
        moveFocus(-1);
        break;
      case Key::Left:
        if (focus_ == Focus::Difficulty && difficulty_ > 0) --difficulty_;
        break;
      case Key::Right:
        if (focus_ == Focus::Difficulty && difficulty_ < 2) ++difficulty_;
        break;
      case Key::Backspace:
        if (focus_ == Focus::Name && !name_.empty()) name_.pop_back();
        if (focus_ == Focus::Seed && !seed_.empty()) seed_.pop_back();
        break;
      case Key::Enter:
        if (focus_ == Focus::Start || focus_ == Focus::Leaderboard ||
            focus_ == Focus::Quit) {
          activate(focus_);
        } else {
          moveFocus(1);
        }
        break;
      case Key::Escape:
        break;  // ditangani ScreenManager
    }
  }

  for (char ch : input.typed) type(ch, focusAtStart);

  if (input.clicked) {
    const int mx = input.mouseX;
    const int my = input.mouseY;
    if (theme::inRect(mx, my, kFieldX, kNameY, kFieldW, kFieldH)) {
      focus_ = Focus::Name;
      nameTouched_ = true;
    }
    if (theme::inRect(mx, my, kFieldX, kSeedY, kFieldW, kFieldH)) focus_ = Focus::Seed;
    for (int i = 0; i < 3; ++i) {
      if (theme::inRect(mx, my, kFieldX + i * kLevelOptionW, kLevelY,
                        kLevelOptionW - kLevelOptionGap, kFieldH)) {
        focus_ = Focus::Difficulty;
        difficulty_ = i;
      }
    }
    if (theme::inRect(mx, my, kButtonX, kStartY, kButtonW, kButtonH)) {
      activate(Focus::Start);
    }
    if (theme::inRect(mx, my, kButtonX, kLeaderboardY, kButtonW, kButtonH)) {
      activate(Focus::Leaderboard);
    }
    if (theme::inRect(mx, my, kButtonX, kQuitY, kButtonW, kButtonH)) {
      activate(Focus::Quit);
    }
  }

  persistDraft();
}

void MenuScreen::persistDraft() const {
  context_.draftName = name_;
  context_.draftSeed = seed_;
  context_.draftDifficulty = static_cast<Difficulty>(std::clamp(difficulty_, 0, 2));
}

std::string MenuScreen::validationMessage() const {
  try {
    InputValidator::validateName(name_);
    InputValidator::parseSeed(seed_);
  } catch (const InvalidInputException& error) {
    return error.what();
  }
  return "";
}

void MenuScreen::onStart() {
  try {
    const Difficulty difficulty = static_cast<Difficulty>(difficulty_);
    context_.controller.startRun(name_, seed_, difficulty);
    context_.lastName = context_.controller.playerName();
    context_.lastDifficulty = difficulty;
    message_.clear();
    persistDraft();
    context_.screens.go(ScreenId::Game);
  } catch (const GameException& error) {
    message_ = error.what();
  }
}

void MenuScreen::drawDifficultyRow(ICanvas& canvas, bool focused) const {
  for (int i = 0; i < 3; ++i) {
    const int x = kFieldX + i * kLevelOptionW;
    const int w = kLevelOptionW - kLevelOptionGap;
    const bool selected = i == difficulty_;
    const float chipRadius = kFieldH / 2.0f;
    // Semua opsi punya chip; yang terpilih jadi gel limau.
    const Rgb face = selected ? (focused ? theme::kLeaf : theme::kSilver)
                              : theme::kGlass;
    canvas.fillRoundRect(x, kLevelY, w, kFieldH, chipRadius, face);
    if (selected) {
      theme::gloss(canvas, x, kLevelY, w, kFieldH, face);
      canvas.strokeRoundRect(x, kLevelY, w, kFieldH, chipRadius, theme::kSilverDark);
    } else {
      canvas.strokeRoundRect(x, kLevelY, w, kFieldH, chipRadius, theme::kEdge);
    }
    if (focused) {
      canvas.strokeRoundRect(x - 1, kLevelY - 1, w + 2, kFieldH + 2,
                             chipRadius + 1.0f, theme::kAquaTop);
    }
    // Label dipotong theme::fit supaya tidak pernah meluber dari chipnya.
    const std::string shown = theme::fit(canvas, kDifficultyNames[i], kTextSize, w - 12);
    canvas.text(shown, x + 6, kLevelY + 8, kTextSize,
                selected ? theme::kInk : theme::kTextMuted);
  }
}

void MenuScreen::draw(ICanvas& canvas) const {
  const Rgb accent = theme::kAquaBottom;
  const Rgb ink = colorOf(ColorId::Default);
  // Token teks UI: teks redup dan pesan galat tidak lagi memakai warna
  // entitas (ColorId::Dim/Red) supaya kontrasnya di atas kaca >= 4,5:1.
  const Rgb muted = theme::kTextMuted;
  const Rgb danger = theme::kTextDanger;
  const bool valid = validationMessage().empty();

  theme::background(canvas, kWindowW, 680);
  theme::window(canvas, kPanelX, kPanelY, kPanelW, kPanelH, "Rogue n Hell");
  centered(canvas, "R O G U E   N   H E L L", kPanelY + 40, kTitleSize, accent);
  centered(canvas, "Real-time roguelike bullet hell. The walls don't apologize.",
           kPanelY + 78, kTextSize, muted);

  auto field = [&](const char* label, int y, const std::string& value, bool focused) {
    canvas.text(label, kLabelX, y + 8, kTextSize, ink);
    constexpr float kFieldRadius = 6.0f;
    canvas.fillRoundRect(kFieldX, y, kFieldW, kFieldH, kFieldRadius, theme::kGlass);
    canvas.gradientRect(kFieldX + 2, y + 1, kFieldW - 4, kFieldH / 3,
                        theme::kSpecular, theme::kGlass);
    canvas.line(kFieldX + 3, y + kFieldH - 2, kFieldX + kFieldW - 4,
                y + kFieldH - 2, 1.0f, theme::kGlassBottom);
    canvas.strokeRoundRect(kFieldX, y, kFieldW, kFieldH, kFieldRadius,
                           focused ? accent : theme::kEdge);
    if (focused) {
      canvas.strokeRoundRect(kFieldX - 1, y - 1, kFieldW + 2, kFieldH + 2,
                             kFieldRadius + 1.0f, theme::kAquaTop);
    }
    const std::string shown = theme::fit(canvas, value, kTextSize, kFieldW - 24);
    canvas.text(shown, kFieldX + 10, y + 8, kTextSize, ink);
    if (focused) {
      const int caretX = kFieldX + 12 + canvas.textWidth(shown, kTextSize);
      canvas.fillRoundRect(caretX, y + 7, 2, kFieldH - 14, 1.0f, accent);
    }
  };
  field("Name", kNameY, name_, focus_ == Focus::Name);
  field("Seed", kSeedY, seed_, focus_ == Focus::Seed);
  if (seed_.empty() && focus_ != Focus::Seed) {
    canvas.text("empty = random", kFieldX + 10, kSeedY + 10, kSmallSize, muted);
  }

  canvas.text("Difficulty", kLabelX, kLevelY + 8, kTextSize, ink);
  drawDifficultyRow(canvas, focus_ == Focus::Difficulty);

  // Galat validasi hanya tampil setelah pemain menyentuh field Name, supaya
  // layar pertama tidak terbaca sebagai pesan error. Pesan sistem (mis.
  // leaderboard gagal dimuat) tidak bergantung pada sentuhan dan tetap
  // tampil apa adanya.
  const std::string validation = validationMessage();
  const std::string error =
      (nameTouched_ && !validation.empty()) ? validation : message_;
  if (!error.empty()) {
    canvas.text(theme::fit(canvas, "! " + error, kSmallSize,
                           kBoardX - kLabelX - 20),
                kLabelX, kErrorY, kSmallSize, danger);
  }

  if (!valid && nameTouched_) {
    canvas.strokeRoundRect(kButtonX - 2, kStartY - 2, kButtonW + 4,
                           kButtonH + 4, (kButtonH + 4) / 2.0f, danger);
  }
  theme::button(canvas, kButtonX, kStartY, kButtonW, kButtonH, "Start",
                kTextSize, focus_ == Focus::Start && valid, valid);
  theme::button(canvas, kButtonX, kLeaderboardY, kButtonW, kButtonH,
                "Leaderboard", kTextSize, focus_ == Focus::Leaderboard);
  theme::button(canvas, kButtonX, kQuitY, kButtonW, kButtonH, "Quit",
                kTextSize, focus_ == Focus::Quit);

  // Pratinjau leaderboard: panel kaca dengan strip header gel, bukan window
  // bersarang di dalam window menu.
  theme::panel(canvas, kBoardX, kBoardY, kBoardW, kBoardH);
  // Strip header gel: judul board tanpa chrome window kedua.
  // Radius 6 (bukan kPanelRadius = 8) supaya busur sudut strip konsentris
  // dengan sudut panel: strip di-inset 2 px, jadi 8 - 2 = 6 dan margin kaca
  // yang terlihat seragam 2 px. Jangan diubah ke 8 tanpa menghitung ulang.
  canvas.fillRoundRect(kBoardX + 2, kBoardY + 2, kBoardW - 4, 24, 6.0f,
                       theme::kAquaTop);
  canvas.text("Leaderboard", kBoardX + 14, kBoardY + 6, kSmallSize, theme::kTitleText);
  const int boardInner = kBoardW - 2 * kBoardPadding;
  int by = kBoardY + 34;
  if (top_.empty()) {
    canvas.text("(no scores yet)", kBoardX + kBoardPadding, by, kTextSize, muted);
  }
  for (std::size_t i = 0; i < top_.size() && i < kCompactRows; ++i) {
    const std::string score = std::to_string(top_[i].score);
    const int scoreW = canvas.textWidth(score, kTextSize);
    canvas.text(theme::fit(canvas,
                           std::to_string(i + 1) + ". " + top_[i].name,
                           kTextSize, boardInner - scoreW - 12),
                kBoardX + kBoardPadding, by, kTextSize, ink);
    canvas.text(score, kBoardX + kBoardW - kBoardPadding - scoreW, by,
                kTextSize, ink);
    by += kBoardLine;
  }
  if (!top_.empty()) {
    canvas.text("Top 5 - open Leaderboard for all",
                kBoardX + kBoardPadding, kBoardY + kBoardH - 40, kSmallSize, muted);
  }

  if (!context_.musicStatus.empty()) {
    centered(canvas, context_.musicStatus, kPanelY + kPanelH - 80, kSmallSize, muted);
  }
  // Pesan sekali pakai dari layar sebelumnya (mis. "Score saved: 1234").
  // `centered` memotong teks panjang dengan theme::fit.
  if (!notice_.empty()) {
    centered(canvas, notice_, kPanelY + kPanelH - 60, kSmallSize, muted);
  }
  centered(canvas,
           "Tab/Arrows: focus  Left/Right: difficulty  Enter: select  Esc: quit",
           kPanelY + kPanelH - 36, kSmallSize, muted);
}

}  // namespace rogue
