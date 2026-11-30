#include "ui/GameOverScreen.hpp"

#include <cstddef>
#include <random>
#include <string>

#include "core/Exceptions.hpp"
#include "ui/Palette.hpp"
#include "ui/Theme.hpp"

namespace rogue {

namespace {

constexpr int kLeftX = 40;
constexpr int kLeftW = 540;
constexpr int kRightX = 600;
constexpr int kRightW = 320;
constexpr int kPanelY = 22;
constexpr int kPanelH = 500;
constexpr int kWindowW = 960;
constexpr int kWindowH = 680;
constexpr int kLine = 26;
constexpr int kTextSize = 20;
constexpr int kSmallSize = 16;

constexpr int kButtonY = 560;
constexpr int kButtonW = 170;
constexpr int kButtonH = 44;
constexpr int kAgainX = 300;
constexpr int kMenuX = 490;

// Kolom nilai statistik: nilai rata kanan di sini, label rata kiri di kLeftX + 20.
constexpr int kStatValueX = kLeftX + 320;
// Batas achievement yang digambar; sisanya diringkas menjadi "(+N more)".
// Angkanya 5, bukan 6: baris ringkasan ikut menghabiskan anggaran tinggi panel.
// Dengan 5 baris + 1 ringkasan, baris statistik terakhir berakhir di y = 510,
// masih di dalam panel (bawah 522); dengan 6 + 1 akan keluar sampai y = 536.
constexpr std::size_t kMaxAchievementRows = 5;

// Satu baris label + nilai; nilai dirapatkan ke kanan pada kolom kStatValueX.
void drawRow(ICanvas& canvas, int x, int y, const std::string& label, const std::string& value,
             Rgb labelColor, Rgb valueColor) {
  canvas.text(label, x, y, kTextSize, labelColor);
  const int vw = canvas.textWidth(value, kTextSize);
  canvas.text(value, kStatValueX - vw, y, kTextSize, valueColor);
}

}  // namespace

GameOverScreen::GameOverScreen(AppContext& context) : context_(context) { saveScore(); }

void GameOverScreen::saveScore() {
  const RunSummary s = context_.controller.summary();
  try {
    title_ = context_
                 .scores.record(context_.controller.playerName(), s.score)
                 .title;
  } catch (const GameException& error) {
    message_ = error.what();
  }
  top_ = context_.board.top();
}

void GameOverScreen::activate(Choice choice) {
  if (choice == Choice::Menu) {
    context_.screens.go(ScreenId::Menu);
    return;
  }
  try {
    context_.controller.startRun(context_.lastName, "", context_.lastDifficulty);
    context_.screens.go(ScreenId::Game);
  } catch (const GameException& error) {
    message_ = error.what();
  }
}

void GameOverScreen::update(const InputFrame& input) {
  for (Key key : input.pressed) {
    switch (key) {
      case Key::Left:
      case Key::Right:
      case Key::Tab:
        focus_ = focus_ == Choice::PlayAgain ? Choice::Menu : Choice::PlayAgain;
        break;
      case Key::Enter:
        activate(focus_);
        break;
      default:
        break;
    }
  }
  if (input.clicked) {
    if (theme::inRect(input.mouseX, input.mouseY, kAgainX, kButtonY, kButtonW, kButtonH)) {
      activate(Choice::PlayAgain);
    } else if (theme::inRect(input.mouseX, input.mouseY, kMenuX, kButtonY, kButtonW, kButtonH)) {
      activate(Choice::Menu);
    }
  }
}

void GameOverScreen::draw(ICanvas& canvas) const {
  const RunSummary s = context_.controller.summary();
  const Rgb white = colorOf(ColorId::Default);  // tinta utama
  // Token teks UI: baris redup, judul galat, dan label aksen tidak memakai
  // warna entitas.
  const Rgb muted = theme::kTextMuted;
  const Rgb accent = theme::kTextAccent;
  const Rgb danger = theme::kTextDanger;
  const int leftInner = kLeftW - 40;
  const int rightInner = kRightW - 40;

  // ---- Panel kiri ----
  theme::background(canvas, kWindowW, kWindowH);
  theme::window(canvas, kLeftX, kPanelY, kLeftW, kPanelH, "Run Results");
  int x = kLeftX + 20;
  int y = kPanelY + theme::kTitleBarH + 6;
  const std::string over = "GAME OVER";
  canvas.text(over, kLeftX + (kLeftW - canvas.textWidth(over, 32)) / 2, y, 32,
              danger);
  y += 52;
  // Nilai teks dirapatkan ke batas kiri kolom nilai, agar tidak menabrak label.
  const int valueMaxW = kStatValueX - x - 100;
  drawRow(canvas, x, y, "Player", theme::fit(canvas, context_.controller.playerName(), kTextSize, valueMaxW),
          white, white);
  y += kLine;
  drawRow(canvas, x, y, "Score", std::to_string(s.score), white, white);
  y += kLine;
  drawRow(canvas, x, y, "Floor", std::to_string(s.depth), white, white);
  y += kLine;
  drawRow(canvas, x, y, "Title", theme::fit(canvas, title_, kTextSize, valueMaxW), accent, accent);
  y += kLine + 10;

  canvas.text("Achievements:", x, y, kTextSize, white);
  y += kLine;
  std::size_t shown = 0;
  std::size_t extra = 0;
  for (const auto& a : context_.achievements) {
    if (!a->unlocked()) continue;
    if (shown >= kMaxAchievementRows) {
      ++extra;
      continue;
    }
    ++shown;
    canvas.text(theme::fit(canvas, "  * " + a->title(), kTextSize, leftInner), x, y, kTextSize, white);
    y += kLine;
  }
  if (extra > 0) {
    canvas.text("  (+" + std::to_string(extra) + " more)", x, y, kTextSize, muted);
    y += kLine;
  }
  if (shown == 0 && extra == 0) {
    canvas.text("  (none yet, sadly)", x, y, kTextSize, muted);
    y += kLine;
  }
  y += 10;

  canvas.text("Statistics:", x, y, kTextSize, white);
  y += kLine;
  const struct {
    const char* label;
    const char* key;
  } stats[] = {{"Steps", "langkah"},
               {"Distance (fake m)", "meter_fiktif"},
               {"Times hit a wall", "tabrak_tembok"}};
  for (const auto& st : stats) {
    drawRow(canvas, x, y, st.label, std::to_string(context_.stats.get(st.key)), white, white);
    y += kLine;
  }

  // ---- Panel kanan: papan skor ----
  theme::window(canvas, kRightX, kPanelY, kRightW, kPanelH, "Leaderboard");
  int ry = kPanelY + theme::kTitleBarH + 14;
  if (top_.empty()) canvas.text("(empty)", kRightX + 20, ry, kTextSize, muted);
  for (std::size_t i = 0; i < top_.size(); ++i) {
    // Skor selalu utuh dan rata kanan; hanya nama yang dipotong bila sempit.
    const std::string score = std::to_string(top_[i].score);
    const int scoreW = canvas.textWidth(score, kTextSize);
    canvas.text(theme::fit(canvas, std::to_string(i + 1) + ". " + top_[i].name, kTextSize,
                    rightInner - scoreW - 12),
                kRightX + 20, ry, kTextSize, white);
    canvas.text(score, kRightX + kRightW - 20 - scoreW, ry, kTextSize, white);
    ry += kLine;
  }

  // ---- Pesan galat, tombol, bantuan ----
  if (!message_.empty()) {
    canvas.text(theme::fit(canvas, "! " + message_, kTextSize, 880), kLeftX, kPanelY + kPanelH + 14,
                kTextSize, danger);
  }
  theme::button(canvas, kAgainX, kButtonY, kButtonW, kButtonH, "Play Again", kTextSize,
                focus_ == Choice::PlayAgain);
  theme::button(canvas, kMenuX, kButtonY, kButtonW, kButtonH, "Menu", kTextSize,
                focus_ == Choice::Menu);

  const std::string help = "Left/Right: switch   Enter: select   Esc: quit";
  canvas.text(help, (960 - canvas.textWidth(help, kSmallSize)) / 2, 630, kSmallSize, white);
}

}  // namespace rogue
