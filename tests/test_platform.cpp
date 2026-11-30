// Tes lapisan raylib. Butuh display (jalankan di bawah xvfb-run); tanpa
// display tes dilewati (SKIP) supaya ctest tetap hijau di mesin headless.
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <system_error>
#include <vector>

#include <raylib.h>

#include "check.hpp"
#include "controller/GameController.hpp"
#include "controller/ScoreService.hpp"
#include "core/Achievement.hpp"
#include "core/FileScoreStore.hpp"
#include "core/Rng.hpp"
#include "core/ScoreBoard.hpp"
#include "core/StatsTracker.hpp"
#include "platform/RaylibCanvas.hpp"
#include "platform/RaylibInput.hpp"
#include "ui/AppContext.hpp"
#include "ui/GameOverScreen.hpp"
#include "ui/GameScreen.hpp"
#include "ui/LeaderboardScreen.hpp"
#include "ui/MenuScreen.hpp"
#include "ui/ScreenManager.hpp"

using namespace rogue;

namespace {

// Pindah direktori kerja dan mengembalikannya saat keluar scope, bahkan bila
// assertion gagal. Direktori sementara sekaligus dihapus.
class CwdGuard {
 public:
  explicit CwdGuard(const std::filesystem::path& dir)
      : previous_(std::filesystem::current_path()), dir_(dir) {
    std::filesystem::current_path(dir_);
  }
  ~CwdGuard() {
    std::error_code ec;
    std::filesystem::current_path(previous_, ec);
    std::filesystem::remove_all(dir_, ec);
  }
  CwdGuard(const CwdGuard&) = delete;
  CwdGuard& operator=(const CwdGuard&) = delete;

 private:
  std::filesystem::path previous_;
  std::filesystem::path dir_;
};

// Membuat direktori sementara dengan nama unik. create_directory hanya
// berhasil bila direktori benar-benar baru dibuat, jadi symlink atau sisa
// run lain tidak pernah dipakai, dan cleanup hanya menghapus yang dibuat di sini.
std::filesystem::path makeUniqueTempDir() {
  std::random_device rd;
  for (int attempt = 0; attempt < 100; ++attempt) {
    const std::filesystem::path dir =
        std::filesystem::temp_directory_path() /
        ("rogue_n_hell_cwd_test_" + std::to_string(rd()));
    std::error_code ec;
    if (std::filesystem::create_directory(dir, ec)) return dir;
  }
  return {};
}

}  // namespace

// Font harus ditemukan dari direktori kerja lain lewat
// GetApplicationDirectory(). Direktori kerja dipindah ke folder kosong tanpa
// assets/fonts, sehingga hanya kandidat direktori aplikasi yang bisa berhasil.
void testFontFoundRegardlessOfWorkingDirectory() {
  const std::filesystem::path emptyDir = makeUniqueTempDir();
  CHECK(!emptyDir.empty());
  if (emptyDir.empty()) return;
  CwdGuard guard(emptyDir);
  RaylibCanvas canvas;
  CHECK(canvas.usingBundledFont());
  CHECK(canvas.textWidth("Test", 20) > 0);
}

int main() {
  if (std::getenv("DISPLAY") == nullptr && std::getenv("WAYLAND_DISPLAY") == nullptr) {
    std::cout << "SKIP: tidak ada display (jalankan dengan xvfb-run)\n";
    return 0;
  }

  SetTraceLogLevel(LOG_WARNING);
  SetConfigFlags(FLAG_WINDOW_HIDDEN);
  InitWindow(960, 680, "Rogue n Hell");
  CHECK(IsWindowReady());
  if (!IsWindowReady()) return check_summary();

  RaylibCanvas canvas;
  CHECK(canvas.textWidth("ABC", 20) > 0);
  CHECK(canvas.textWidth("ABCDEF", 20) > canvas.textWidth("ABC", 20));
  testFontFoundRegardlessOfWorkingDirectory();

  GameController controller;
  FileScoreStore store("test_platform_scores.txt");
  ScoreBoard board(store);
  Rng rng{1};
  ScoreService scores{board, rng};
  StatsTracker stats;
  std::vector<std::unique_ptr<Achievement>> achievements;
  ScreenManager screens;
  AppContext context{controller, board, scores, screens, stats, achievements,
                     "", Difficulty::Normal, [] {}, "Music: 1 track"};
  controller.startRun("Tester", "7", Difficulty::Mudah);

  MenuScreen menu(context);
  GameScreen game(context);
  GameOverScreen over(context);
  LeaderboardScreen leaderboard(context);
  const IScreen* all[] = {&menu, &game, &over, &leaderboard};
  for (const IScreen* screen : all) {
    BeginDrawing();
    ClearBackground(BLACK);
    screen->draw(canvas);
    EndDrawing();
  }

  const InputFrame input = readInput();  // tanpa input nyata: kosong, tidak crash
  CHECK(input.typed.empty());
  CHECK(!input.clicked);

  CloseWindow();
  return check_summary();
}
