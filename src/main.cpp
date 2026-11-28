#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <vector>

#include <raylib.h>

#include "audio/MiniaudioPlayer.hpp"
#include "controller/GameController.hpp"
#include "controller/ScoreService.hpp"
#include "controller/SecurityAudit.hpp"
#include "core/Achievement.hpp"
#include "core/Exceptions.hpp"
#include "core/FileScoreStore.hpp"
#include "core/IMusicPlayer.hpp"
#include "core/MusicLibrary.hpp"
#include "core/NullMusicPlayer.hpp"
#include "core/Rng.hpp"
#include "core/ScoreBoard.hpp"
#include "core/ShuffleQueue.hpp"
#include "core/StatsTracker.hpp"
#include "core/WallBumper.hpp"
#include "platform/Display.hpp"
#include "platform/RaylibCanvas.hpp"
#include "platform/RaylibInput.hpp"
#include "ui/AppContext.hpp"
#include "ui/GameOverScreen.hpp"
#include "ui/GameScreen.hpp"
#include "ui/LeaderboardScreen.hpp"
#include "ui/MenuScreen.hpp"
#include "ui/ScreenManager.hpp"

namespace {

constexpr int kWindowW = 960;
constexpr int kWindowH = 680;

// Menutup jendela dengan aman, juga bila terjadi pengecualian.
class WindowGuard {
 public:
  ~WindowGuard() {
    if (IsWindowReady()) CloseWindow();
  }
};

bool hasFlag(int argc, char** argv, const char* flag) {
  for (int i = 1; i < argc; ++i) {
    if (std::string(argv[i]) == flag) return true;
  }
  return false;
}

// Audit keamanan offline; tidak membuka jendela.
int runSecurityAudit() {
  using namespace rogue;
  const SecurityReport report = SecurityAudit("scores.txt").run();
  for (const SecurityCheck& check : report.checks) {
    std::cout << (check.passed ? "[PASS] " : "[FAIL] ") << check.id << ": "
              << check.detail << '\n';
  }
  std::cout << "Security audit: " << (report.allPassed() ? "PASS" : "FAIL")
            << '\n';
  return report.allPassed() ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
  using namespace rogue;
  try {
    SetTraceLogLevel(LOG_WARNING);
    if (hasFlag(argc, argv, "--security-audit")) {
      return runSecurityAudit();
    }
    if (!displayAvailable()) {
      std::cerr << "Error: the graphical window could not be created (check display/GL driver).\n";
      return 1;
    }
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(kWindowW, kWindowH, "Rogue n Hell");
    if (!IsWindowReady()) {
      std::cerr << "Error: the graphical window could not be created (check display/GL driver).\n";
      return 1;
    }
    WindowGuard windowGuard;
    SetExitKey(KEY_NULL);  // Esc ditangani aplikasi, bukan menutup jendela otomatis
    SetTargetFPS(60);

    GameController controller;
    FileScoreStore store("scores.txt");
    ScoreBoard board(store);
    Rng scoreRng(std::random_device{}());
    ScoreService scores(board, scoreRng);
    StatsTracker stats;

    std::vector<std::unique_ptr<Achievement>> achievements;
    achievements.push_back(std::make_unique<WallBumper>());

    controller.addObserver(&stats);
    for (auto& a : achievements) controller.addObserver(a.get());

    // Musik latar: semua lagu di folder music/ (termasuk subfolder), diacak.
    const auto songs = MusicLibrary("music").scan();
    std::unique_ptr<IMusicPlayer> music;
    if (songs.empty()) {
      music = std::make_unique<NullMusicPlayer>();
    } else {
      music = std::make_unique<MiniaudioPlayer>(
          ShuffleQueue(songs, Rng(std::random_device{}())));
    }

    bool quitRequested = false;
    ScreenManager screens;
    AppContext context{controller, board, scores, screens, stats, achievements, "",
                       Difficulty::Normal, [&quitRequested] { quitRequested = true; },
                       MusicLibrary::statusText(songs.size())};

    // Registry layar: menambah layar berarti menambah satu entri, bukan
    // mengubah cabang switch di dalam factory.
    using ScreenCreator = std::function<std::unique_ptr<IScreen>(AppContext&)>;
    const std::map<ScreenId, ScreenCreator> screenCreators = {
        {ScreenId::Menu,
         [](AppContext& c) -> std::unique_ptr<IScreen> {
           return std::make_unique<MenuScreen>(c);
         }},
        {ScreenId::Game,
         [](AppContext& c) -> std::unique_ptr<IScreen> {
           return std::make_unique<GameScreen>(c);
         }},
        {ScreenId::GameOver,
         [](AppContext& c) -> std::unique_ptr<IScreen> {
           return std::make_unique<GameOverScreen>(c);
         }},
        {ScreenId::Leaderboard,
         [](AppContext& c) -> std::unique_ptr<IScreen> {
           return std::make_unique<LeaderboardScreen>(c);
         }},
    };
    screens.setFactory([&screenCreators, &context](
                           ScreenId id) -> std::unique_ptr<IScreen> {
      const auto found = screenCreators.find(id);
      if (found == screenCreators.end()) return nullptr;
      return found->second(context);
    });

    screens.go(ScreenId::Menu);
    RaylibCanvas canvas;
    music->start();
    while (!WindowShouldClose() && !quitRequested) {
      screens.update(readInput(), context.quit);
      BeginDrawing();
      ClearBackground(BLACK);
      screens.draw(canvas);
      EndDrawing();
    }
    music->stop();
  } catch (const GameException& error) {
    std::cerr << "Game error: " << error.what() << '\n';
    return 1;
  } catch (const std::exception& error) {
    std::cerr << "Unexpected error: " << error.what() << '\n';
    return 1;
  }
  return 0;
}
