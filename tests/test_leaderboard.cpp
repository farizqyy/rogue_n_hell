// Menguji LeaderboardScreen lewat canvas pencatat (tanpa jendela).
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
#include "ui/LeaderboardScreen.hpp"
#include "ui/ScreenManager.hpp"
#include "ui/Theme.hpp"

using namespace rogue;

namespace {

constexpr int kW = 960;
constexpr int kH = 680;

class MemoryStore : public IScoreStore {
 public:
  std::vector<ScoreEntry> load() override { return data; }
  void save(const std::vector<ScoreEntry>& entries) override { data = entries; }
  std::vector<ScoreEntry> data;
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
  std::vector<ScreenId> requested;
  AppContext context{controller, board, scores, screens, stats, achievements,
                     "", Difficulty::Normal, {}, ""};

  Fixture() {
    class Dummy : public IScreen {
      void update(const InputFrame&) override {}
      void draw(ICanvas&) const override {}
    };
    screens.setFactory([this](ScreenId id) -> std::unique_ptr<IScreen> {
      requested.push_back(id);
      return std::make_unique<Dummy>();
    });
  }
};

void testShowsFullBoard() {
  Fixture fx;
  fx.store.data = {ScoreEntry{"Sari", 1042, "Coffee Shop Legend"},
                   ScoreEntry{"Budi", 817, "Sewer Knight"}};
  LeaderboardScreen screen(fx.context);
  RecordingCanvas canvas;
  screen.draw(canvas);
  CHECK(canvas.hasText("Leaderboard"));
  CHECK(canvas.hasText("Sari"));
  CHECK(canvas.hasText("1042"));
  CHECK(canvas.hasText("Coffee Shop Legend"));
  CHECK(canvas.hasText("Budi"));
  CHECK(canvas.hasText("817"));
  CHECK(canvas.hasText("Back"));
  CHECK(canvas.allInside(kW, kH));
}

void testEmptyBoard() {
  Fixture fx;
  LeaderboardScreen screen(fx.context);
  RecordingCanvas canvas;
  screen.draw(canvas);
  CHECK(canvas.hasText("(no scores yet)"));
  CHECK(canvas.hasText("Back"));
  CHECK(canvas.allInside(kW, kH));
}

void testBackButtonAndEscape() {
  Fixture fx;
  LeaderboardScreen screen(fx.context);
  RecordingCanvas canvas;
  screen.draw(canvas);
  int cx = 0, cy = 0;
  for (const auto& t : canvas.texts()) {
    if (t.text == "Back") {
      cx = t.x + t.w / 2;
      cy = t.y + t.h / 2;
    }
  }
  InputFrame click;
  click.clicked = true;
  click.mouseX = cx;
  click.mouseY = cy;
  screen.update(click);
  fx.screens.applyPending();
  CHECK(!fx.requested.empty() && fx.requested.back() == ScreenId::Menu);

  CHECK(screen.onEscape());
  fx.screens.applyPending();
  CHECK(fx.requested.back() == ScreenId::Menu);
}

// Header kolom punya garis bawah; baris punya pemisah halus.
void testLeaderboardHasRowSeparators() {
  Fixture fx;
  fx.store.data = {ScoreEntry{"Sari", 1042, "Coffee Shop Legend"},
                   ScoreEntry{"Budi", 817, "Sewer Knight"}};
  LeaderboardScreen board(fx.context);
  RecordingCanvas canvas;
  board.draw(canvas);
  int separators = 0;
  int rules = 0;  // garis pemisah tabel: header + satu per baris data
  for (const auto& c : canvas.calls) {
    if (c.kind != RecordingCanvas::Kind::Line) continue;
    ++separators;
    if (c.color == theme::kSilverDark) ++rules;
  }
  CHECK(separators >= 2);
  CHECK(rules >= 3);
  CHECK(canvas.allInside(kW, kH));
}

}  // namespace

int main() {
  testShowsFullBoard();
  testEmptyBoard();
  testBackButtonAndEscape();
  testLeaderboardHasRowSeparators();
  return check_summary();
}
