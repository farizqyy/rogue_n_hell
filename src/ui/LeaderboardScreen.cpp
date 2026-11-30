#include "ui/LeaderboardScreen.hpp"

#include <cstddef>
#include <string>

#include "core/Exceptions.hpp"
#include "ui/Palette.hpp"
#include "ui/Theme.hpp"

namespace rogue {

namespace {

constexpr int kWindowW = 960;
constexpr int kWindowH = 680;
constexpr int kPanelX = 80;
constexpr int kPanelY = 60;
constexpr int kPanelW = 800;
constexpr int kPanelH = 560;
constexpr int kTextSize = 20;
constexpr int kSmallSize = 16;
constexpr int kLine = 32;
constexpr int kRankX = 120;
constexpr int kNameX = 180;
constexpr int kScoreRight = 600;
constexpr int kTitleX = 640;
constexpr int kButtonX = 380;
constexpr int kButtonY = 540;
constexpr int kButtonW = 200;
constexpr int kButtonH = 40;

}  // namespace

LeaderboardScreen::LeaderboardScreen(AppContext& context) : context_(context) {
  try {
    context_.board.reload();
  } catch (const GameException& error) {
    message_ = error.what();
  }
  top_ = context_.board.top();
}

void LeaderboardScreen::backToMenu() { context_.screens.go(ScreenId::Menu); }

bool LeaderboardScreen::onEscape() {
  backToMenu();
  return true;
}

void LeaderboardScreen::update(const InputFrame& input) {
  if (input.pressedKey(Key::Enter)) {
    backToMenu();
    return;
  }
  if (input.clicked &&
      theme::inRect(input.mouseX, input.mouseY, kButtonX, kButtonY, kButtonW,
                    kButtonH)) {
    backToMenu();
  }
}

void LeaderboardScreen::draw(ICanvas& canvas) const {
  const Rgb ink = colorOf(ColorId::Default);
  // Token teks UI: header kolom dan pesan galat tidak memakai warna entitas.
  const Rgb muted = theme::kTextMuted;
  const Rgb danger = theme::kTextDanger;

  theme::background(canvas, kWindowW, kWindowH);
  theme::window(canvas, kPanelX, kPanelY, kPanelW, kPanelH, "Leaderboard");

  // Garis pemisah memakai kSilverDark (bukan kGlassBottom yang nyaris tak
  // terlihat di atas badan kaca); warna yang sama dengan hairline GameScreen.
  const int ruleEnd = kPanelX + kPanelW - 40;

  int y = kPanelY + theme::kTitleBarH + 20;
  canvas.text("Rank", kRankX, y, kSmallSize, muted);
  canvas.text("Name", kNameX, y, kSmallSize, muted);
  canvas.text("Score", kScoreRight - canvas.textWidth("Score", kSmallSize), y,
              kSmallSize, muted);
  canvas.text("Title", kTitleX, y, kSmallSize, muted);
  y += kLine;
  // Garis bawah header kolom, tepat di atas baris data pertama.
  canvas.line(kRankX, y - 6, ruleEnd, y - 6, 1.0f, theme::kSilverDark);

  if (top_.empty()) {
    canvas.text("(no scores yet)", kNameX, y, kTextSize, muted);
  }
  for (std::size_t i = 0; i < top_.size(); ++i) {
    // Peringkat 1 memakai token aksen agar baris teratas menonjol.
    const Rgb rowInk = (i == 0) ? theme::kTextAccent : ink;
    const std::string rank = std::to_string(i + 1) + ".";
    const std::string score = std::to_string(top_[i].score);
    canvas.text(rank, kRankX, y, kTextSize, rowInk);
    canvas.text(theme::fit(canvas, top_[i].name, kTextSize,
                           kScoreRight - kNameX - 70),
                kNameX, y, kTextSize, rowInk);
    canvas.text(score, kScoreRight - canvas.textWidth(score, kTextSize), y,
                kTextSize, rowInk);
    canvas.text(theme::fit(canvas, top_[i].title, kTextSize,
                           kPanelX + kPanelW - 40 - kTitleX),
                kTitleX, y, kTextSize, rowInk);
    y += kLine;
    // Pemisah tipis di antara baris data (di bawah baris ini).
    canvas.line(kRankX, y - 6, ruleEnd, y - 6, 1.0f, theme::kSilverDark);
  }

  if (!message_.empty()) {
    canvas.text(theme::fit(canvas, "! " + message_, kTextSize, kPanelW - 40),
                kPanelX + 20, kButtonY - 34, kTextSize, danger);
  }
  theme::button(canvas, kButtonX, kButtonY, kButtonW, kButtonH, "Back",
                kTextSize, true);
}

}  // namespace rogue
