// Menguji GameScreen lewat canvas pencatat (tanpa jendela dan tanpa display).
#include <cmath>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "RecordingCanvas.hpp"
#include "check.hpp"
#include "controller/GameController.hpp"
#include "controller/ScoreService.hpp"
#include "core/Achievement.hpp"
#include "core/FileScoreStore.hpp"
#include "core/Hiccups.hpp"
#include "core/PetRock.hpp"
#include "core/Player.hpp"
#include "core/Rng.hpp"
#include "core/Potion.hpp"
#include "core/ScoreBoard.hpp"
#include "core/StatsTracker.hpp"
#include "ui/AppContext.hpp"
#include "ui/GameScreen.hpp"
#include "ui/Palette.hpp"
#include "ui/ScreenManager.hpp"
#include "ui/Theme.hpp"
#include "ui/Viewport.hpp"

using namespace rogue;

namespace {

constexpr int kW = 960;
constexpr int kH = 680;
constexpr int kViewW = 17;
constexpr int kViewH = 15;
constexpr int kTile = 32;
constexpr int kMapX = 16;
constexpr int kMapY = 16;
constexpr int kMapW = kViewW * kTile;
constexpr int kMapH = kViewH * kTile;
// Panel "Status" di kanan peta: isi panel tidak boleh keluar kotaknya.
constexpr int kHudX = 584;
constexpr int kHudW = 360;
constexpr int kHudBottom = 497;

// Semua yang dibutuhkan sebuah GameScreen, dimiliki satu tempat.
struct Fixture {
  GameController controller;
  FileScoreStore store{"test_gamescreen_scores.txt"};
  ScoreBoard board{store};
  Rng rng{1};
  ScoreService scores{board, rng};
  StatsTracker stats;
  std::vector<std::unique_ptr<Achievement>> achievements;
  ScreenManager screens;
  AppContext context{controller, board, scores, screens, stats, achievements,
                     "", Difficulty::Normal, {}, ""};
  int gameOverScreens = 0;
  ScreenId lastScreenRequested = ScreenId::Menu;

  Fixture() {
    controller.startRun("Tester", "7", Difficulty::Mudah);
    class Dummy : public IScreen {
      void update(const InputFrame&) override {}
      void draw(ICanvas&) const override {}
    };
    screens.setFactory([this](ScreenId id) -> std::unique_ptr<IScreen> {
      lastScreenRequested = id;
      if (id == ScreenId::GameOver) ++gameOverScreens;
      return std::make_unique<Dummy>();
    });
  }
  Player& me() {
    return *const_cast<Dungeon&>(controller.dungeon()).player();
  }
  Dungeon& d() { return const_cast<Dungeon&>(controller.dungeon()); }
};

InputFrame typed(const std::string& chars) {
  InputFrame f;
  f.typed = chars;
  return f;
}

InputFrame held(float x, float y, float dt) {
  InputFrame f;
  f.dt = dt;
  f.moveX = x;
  f.moveY = y;
  return f;
}

RecordingCanvas render(const GameScreen& screen) {
  RecordingCanvas canvas;
  screen.draw(canvas);
  return canvas;
}

// (a) Tembok = persegi penuh 32x32 berwarna Dim, tanpa teks '#'.
void testWallsAreSolidBlocks() {
  Fixture fx;
  GameScreen screen(fx.context);
  const RecordingCanvas canvas = render(screen);
  const auto walls = canvas.rects(colorOf(ColorId::Dim));
  int blocks = 0;
  for (const auto& w : walls)
    if (w.w == 32 && w.h == 32) ++blocks;
  CHECK(blocks > 0);
  for (const auto& t : canvas.texts()) CHECK(t.text != "#");
  CHECK(canvas.allInside(kW, kH));
}

// (b) Pemain '@' digambar tepat di posisi piksel body-nya.
void testPlayerGlyphMatchesBody() {
  Fixture fx;
  GameScreen screen(fx.context);
  const RecordingCanvas canvas = render(screen);
  const Vec2 camera = cameraOrigin(fx.controller, kViewW, kViewH);
  const Vec2 body = fx.controller.playerBody();
  const int expectedX =
      kMapX + static_cast<int>(std::lround((body.x - camera.x) * kTile));
  const int expectedY =
      kMapY + static_cast<int>(std::lround((body.y - camera.y) * kTile));

  int found = 0;
  for (const auto& t : canvas.texts()) {
    if (t.text != "@" || !(t.color == colorOf(ColorId::Cyan))) continue;
    if (t.y > 500) continue;  // abaikan legenda
    ++found;
    const int cx = t.x + t.w / 2;
    const int cy = t.y + t.h / 2;
    CHECK(std::abs(cx - expectedX) <= 1);
    CHECK(std::abs(cy - expectedY) <= 1);
  }
  CHECK_EQ(found, 1);
}

// (b2) Jauh dari tepi, pemain tepat di tengah panel peta.
void testPlayerIsCenteredAwayFromEdges() {
  Fixture fx;
  fx.me().setPos(Pos{20, 12});
  GameScreen screen(fx.context);
  const RecordingCanvas canvas = render(screen);

  int found = 0;
  for (const auto& t : canvas.texts()) {
    if (t.text != "@" || !(t.color == colorOf(ColorId::Cyan)) || t.y > 500) continue;
    ++found;
    CHECK(std::abs(t.x + t.w / 2 - (kMapX + kMapW / 2)) <= 1);
    CHECK(std::abs(t.y + t.h / 2 - (kMapY + kMapH / 2)) <= 1);
  }
  CHECK_EQ(found, 1);
}

// (b2b) Body pecahan: pemain tetap tepat di tengah, bukan ikut petak.
void testPlayerStaysCenteredAtFractionalBody() {
  Fixture fx;
  fx.me().setBody(Vec2{20.9f, 12.4f});
  GameScreen screen(fx.context);
  const RecordingCanvas canvas = render(screen);

  int found = 0;
  for (const auto& t : canvas.texts()) {
    if (t.text != "@" || !(t.color == colorOf(ColorId::Cyan)) || t.y > 500) continue;
    ++found;
    CHECK(std::abs(t.x + t.w / 2 - (kMapX + kMapW / 2)) <= 1);
    CHECK(std::abs(t.y + t.h / 2 - (kMapY + kMapH / 2)) <= 1);
  }
  CHECK_EQ(found, 1);
}

// (b3) Di tepi peta kamera dijepit: tidak ada gambar yang keluar panel.
void testCameraClampsAtEdges() {
  Fixture fx;
  fx.me().setPos(Pos{0, 0});
  GameScreen screen(fx.context);
  const RecordingCanvas canvas = render(screen);

  for (const auto& r : canvas.rects(colorOf(ColorId::Dim))) {
    if (r.y >= 500) continue;  // legenda, bukan peta
    CHECK(r.x >= kMapX);
    CHECK(r.y >= kMapY);
    CHECK(r.x + r.w <= kMapX + kMapW);
    CHECK(r.y + r.h <= kMapY + kMapH);
  }

  int found = 0;
  for (const auto& t : canvas.texts()) {
    if (t.text != "@" || !(t.color == colorOf(ColorId::Cyan)) || t.y > 500) continue;
    ++found;
    const int cx = t.x + t.w / 2;
    const int cy = t.y + t.h / 2;
    CHECK(cx >= kMapX && cx <= kMapX + kTile);
    CHECK(cy >= kMapY && cy <= kMapY + kTile);
  }
  CHECK_EQ(found, 1);
  CHECK(canvas.allInside(kW, kH));
}

// (b4) Kamera pecahan: semua blok tembok tetap terpotong di dalam panel.
void testFractionalCameraStaysInsidePanel() {
  Fixture fx;
  fx.me().setBody(Vec2{10.37f, 8.62f});
  GameScreen screen(fx.context);
  const RecordingCanvas canvas = render(screen);
  for (const auto& r : canvas.rects(colorOf(ColorId::Dim))) {
    if (r.y >= 500) continue;  // legenda, bukan peta
    CHECK(r.x >= kMapX);
    CHECK(r.y >= kMapY);
    CHECK(r.x + r.w <= kMapX + kMapW);
    CHECK(r.y + r.h <= kMapY + kMapH);
  }
  CHECK(canvas.allInside(kW, kH));
}

// (b5) Pet Rock digambar halus di posisi body, bukan di tengah petak.
void testPetRockUsesBodyPosition() {
  Fixture fx;
  fx.me().setPos(Pos{20, 12});
  PetRock* rock = fx.d().petRock();
  CHECK(rock != nullptr);
  if (rock == nullptr) return;
  rock->setBody(Vec2{21.37f, 12.62f});

  GameScreen screen(fx.context);
  const RecordingCanvas canvas = render(screen);
  const Vec2 camera = cameraOrigin(fx.controller, kViewW, kViewH);
  const int expectedX =
      kMapX + static_cast<int>(std::lround((21.37f - camera.x) * kTile));
  const int expectedY =
      kMapY + static_cast<int>(std::lround((12.62f - camera.y) * kTile));

  int found = 0;
  for (const auto& t : canvas.texts()) {
    if (t.text != "o" || !(t.color == colorOf(ColorId::Brown)) || t.y > 500) continue;
    ++found;
    CHECK(std::abs(t.x + t.w / 2 - expectedX) <= 1);
    CHECK(std::abs(t.y + t.h / 2 - expectedY) <= 1);
  }
  CHECK_EQ(found, 1);
}

// (c) Tas penuh (9 item) dan satu status: HUD menampilkan [1]..[9], tetap muat.
void testHudShowsFullInventory() {
  Fixture fx;
  while (fx.me().inventory().size() < 9) {
    fx.me().inventory().push_back(std::make_shared<Potion>());
  }
  fx.me().addStatus(std::make_unique<Hiccups>(5.0f));
  GameScreen screen(fx.context);
  const RecordingCanvas canvas = render(screen);
  for (int i = 1; i <= 9; ++i) {
    CHECK(canvas.hasText("[" + std::to_string(i) + "]"));
  }
  CHECK(canvas.hasText("Status:"));
  CHECK(canvas.allInside(kW, kH));
}

// Panel HUD menampilkan statistik run: data yang biasanya baru bisa dilihat
// setelah run berakhir.
void testHudShowsRunStats() {
  Fixture fx;
  fx.controller.addObserver(&fx.stats);
  GameScreen game(fx.context);
  // Gerakkan pemain supaya penghitung langkah, meter, dan tabrakan terisi.
  const float dirs[] = {1.0f, -1.0f, 0.0f, 0.0f};
  for (int i = 0; i < 12; ++i) {
    game.update(held(dirs[i % 4], dirs[(i / 2) % 4], 0.1f));
  }
  const RecordingCanvas canvas = render(game);
  CHECK(fx.stats.get("langkah") > 0);
  CHECK(canvas.hasText("Steps " + std::to_string(fx.stats.get("langkah"))));
  CHECK(canvas.hasText("Distance (fake m) " +
                       std::to_string(fx.stats.get("meter_fiktif"))));
  CHECK(canvas.hasText("Times hit a wall " +
                       std::to_string(fx.stats.get("tabrak_tembok"))));
}

// Kasus terburuk: tas berisi 9 item. Isi panel Status tidak boleh keluar
// dari panel maupun jendela, dan blok statistik tetap tampil.
void testHudWorstCaseStaysInsidePanel() {
  Fixture fx;
  while (fx.me().inventory().size() < 9) {
    fx.me().inventory().push_back(std::make_shared<Potion>());
  }
  GameScreen game(fx.context);
  const RecordingCanvas canvas = render(game);

  CHECK(canvas.allInside(kW, kH));
  int hudTexts = 0;
  for (const auto& t : canvas.texts()) {
    // Teks yang menabrak kotak panel Status (584..944, 15..497) harus
    // berada sepenuhnya di dalamnya. Teks peta, log, dan legenda tidak
    // menabrak panel jadi tidak ikut diperiksa.
    const bool overlapsHud = t.x + t.w > kHudX && t.x < kHudX + kHudW &&
                             t.y + t.h > kMapY - 1 && t.y < kHudBottom;
    if (!overlapsHud) continue;
    ++hudTexts;
    CHECK(t.x >= kHudX);
    CHECK(t.x + t.w <= kHudX + kHudW);
    CHECK(t.y >= kMapY - 1);
    CHECK(t.y + t.h <= kHudBottom);
  }
  CHECK(hudTexts > 0);

  // Statistik run tetap ada di kasus terburuk.
  CHECK(canvas.hasText("Steps"));
  CHECK(canvas.hasText("Distance (fake m)"));
  CHECK(canvas.hasText("Times hit a wall"));
}

// (d) Legenda memuat entri tetap; simbol bahaya berwarna merah.
void testLegend() {
  Fixture fx;
  GameScreen screen(fx.context);
  const RecordingCanvas canvas = render(screen);
  CHECK(canvas.hasText("Safe zone"));
  CHECK(canvas.hasText("Bullet"));
  CHECK(canvas.hasText("Wall"));
  int redBullets = 0;
  for (const auto& t : canvas.texts())
    if (t.text == "*" && t.y >= 590 && t.color == colorOf(ColorId::Red)) ++redBullets;
  CHECK_EQ(redBullets, 1);
}

// Tema Aero: tile dinding punya rim spekular, gauge HP berbentuk gel, dan
// swatch legenda ikut mengkilap.
void testAeroSurfaceDetails() {
  Fixture fx;
  GameScreen screen(fx.context);
  const RecordingCanvas canvas = render(screen);

  // Dinding Aero: muka atas lebih terang sebagai rim spekular 2 px.
  bool wallGloss = false;
  for (const auto& r : canvas.rects(theme::kWallLight))
    if (r.w == kTile && r.h == 2 && r.y >= kMapY && r.y < 500) wallGloss = true;
  CHECK(wallGloss);

  bool gauge = false;
  for (const auto& r : canvas.roundFills(colorOf(ColorId::LightGreen)))
    if (r.x == 596 && r.h == 14) gauge = true;
  CHECK(gauge);

  bool specular = false;
  for (const auto& r : canvas.roundFills(theme::kSpecular))
    if (r.h == 2 && r.y < 500) specular = true;
  CHECK(specular);

  // Swatch legenda jadi chip gel: kilau atas berupa rounded rect.
  bool legendGloss = false;
  for (const auto& r : canvas.roundFills(theme::kWallLight))
    if (r.w == 20 && r.h == 3 && r.y >= 590) legendGloss = true;
  CHECK(legendGloss);

  CHECK(canvas.allInside(kW, kH));
}

// Dinding peta memakai warna dinding Aero, bukan abu-batu lama. Setiap muka
// dinding (petak 32x32) harus memakai token kWall; satu petak yang kembali
// ke warna lama saja sudah cukup untuk menggagalkan tes ini.
void testMapWallsUseAeroWallColor() {
  Fixture fx;
  GameScreen game(fx.context);
  const RecordingCanvas canvas = render(game);
  int faces = 0;
  for (const auto& c : canvas.calls) {
    if (c.kind != RecordingCanvas::Kind::Fill) continue;
    if (c.w != kTile) continue;  // hanya petak selebar satu tile
    if (c.y < kMapY || c.y + c.h > kMapY + kMapH) continue;  // hanya panel peta
    if (c.color == colorOf(ColorId::DarkGreen)) continue;  // petak zona aman
    if (c.h == kTile) {
      // Muka dinding penuh: harus token dinding Aero.
      ++faces;
      CHECK(c.color == theme::kWall);
    } else {
      // Rim spekular, bayangan bawah, dan petak terpotong juga warna
      // dinding, bukan warna entitas.
      CHECK(c.color == theme::kWall || c.color == theme::kWallLight ||
            c.color == theme::kWallDark);
    }
  }
  CHECK(faces > 0);
}

// Gelembung di viewport mengikuti waktu: waktu berbeda menghasilkan
// posisi gelembung berbeda.
void testViewportBubblesFollowTime() {
  Fixture fx;
  GameScreen game(fx.context);
  RecordingCanvas a;
  a.timeValue = 0.0f;
  game.draw(a);
  RecordingCanvas b;
  b.timeValue = 3.7f;
  game.draw(b);
  const auto bubbles = [](const RecordingCanvas& c) {
    std::vector<std::pair<int, int>> out;
    for (const auto& k : c.calls)
      if (k.kind == RecordingCanvas::Kind::CircleFill && k.color.a < 255)
        out.emplace_back(k.x, k.y);
    return out;
  };
  const auto ba = bubbles(a);
  const auto bb = bubbles(b);
  CHECK(ba.size() >= 8);  // ada gelembung
  CHECK(ba != bb);        // posisi gelembung berbeda

  // Gelembung peta harus tetap di dalam panel peta.
  const Rgb bubble{255, 255, 255, 40};
  int inside = 0;
  for (const auto& k : a.calls) {
    if (k.kind != RecordingCanvas::Kind::CircleFill) continue;
    if (!(k.color == bubble)) continue;
    ++inside;
    CHECK(k.x >= kMapX);
    CHECK(k.y >= kMapY);
    CHECK(k.x + k.w <= kMapX + kMapW);
    CHECK(k.y + k.h <= kMapY + kMapH);
  }
  CHECK_EQ(inside, 10);  // sepuluh gelembung, semuanya di dalam panel
}

// Grid lantai digambar di dalam panel peta dan mengikuti kamera.
void testFloorGridStaysInsideViewport() {
  Fixture fx;
  GameScreen game(fx.context);
  const RecordingCanvas canvas = render(game);
  int lines = 0;
  for (const auto& k : canvas.calls) {
    if (k.kind != RecordingCanvas::Kind::Line) continue;
    if (!(k.color == theme::kFloorLine)) continue;
    ++lines;
    CHECK(k.x >= kMapX);
    CHECK(k.y >= kMapY);
    CHECK(k.x + k.w <= kMapX + kMapW);
    CHECK(k.y + k.h <= kMapY + kMapH);
  }
  CHECK(lines > 0);
  CHECK(canvas.allInside(kW, kH));

  // Grid memakai koordinat dunia: garis ikut bergeser saat kamera bergerak.
  const auto firstGridX = [](const RecordingCanvas& c) {
    int left = 1 << 30;
    for (const auto& k : c.calls)
      // Garis tegak (tinggi > lebar) adalah batas kolom petak.
      if (k.kind == RecordingCanvas::Kind::Line && k.color == theme::kFloorLine &&
          k.h > k.w)
        left = std::min(left, k.x);
    return left;
  };
  Fixture moved;
  moved.me().setBody(Vec2{20.9f, 12.4f});
  GameScreen movedGame(moved.context);
  const RecordingCanvas shifted = render(movedGame);
  CHECK(firstGridX(canvas) != firstGridX(shifted));
  CHECK(shifted.allInside(kW, kH));
}

// Angka damage dilapisi pelat kaca yang benar-benar memuat teksnya: pelat
// harus menutupi seluruh kotak teks angka, bukan sekadar ada di layar.
void testDamagePopupHasBackingPlate() {
  Fixture fx;
  GameScreen game(fx.context);
  fx.controller.spawnBullet(fx.controller.playerBody(), Vec2{});
  game.update(held(0, 0, 0.016f));

  const RecordingCanvas canvas = render(game);
  bool foundText = false;
  for (const auto& t : canvas.texts()) {
    // Angka damage: token bahaya dan diawali tanda minus.
    if (!(t.color == theme::kTextDanger) || t.text.size() < 2) continue;
    if (t.text[0] != '-') continue;
    foundText = true;

    bool plate = false;
    for (const auto& r : canvas.calls) {
      if (r.kind != RecordingCanvas::Kind::RoundFill) continue;
      // Pelat = kaca setengah transparan; panel biasa memakai kaca pekat.
      if (r.color.r != theme::kGlass.r || r.color.g != theme::kGlass.g ||
          r.color.b != theme::kGlass.b) {
        continue;
      }
      if (r.color.a == 255) continue;
      // Pelat harus memuat kotak teks angka dari kiri, kanan, atas, bawah.
      if (r.x > t.x || r.y > t.y) continue;
      if (r.x + r.w < t.x + t.w || r.y + r.h < t.y + t.h) continue;
      plate = true;
      CHECK(r.x >= 0 && r.y >= 0);
      CHECK(r.x + r.w <= kW && r.y + r.h <= kH);
    }
    CHECK(plate);
  }
  CHECK(foundText);
  CHECK(canvas.allInside(kW, kH));
}

// Tema: latar langit penuh, lantai peta berupa panel kaca, HUD berupa jendela.
void testThemedLook() {
  Fixture fx;
  GameScreen screen(fx.context);
  const RecordingCanvas canvas = render(screen);
  CHECK(canvas.calls.front().kind == RecordingCanvas::Kind::Gradient);
  CHECK(canvas.calls.front().w == kW && canvas.calls.front().h == kH);
  bool floor = false;
  for (const auto& r : canvas.rects(theme::kFloor))
    if (r.x == 16 && r.y == 16 && r.w == 544 && r.h == 480) floor = true;
  CHECK(floor);
  CHECK(canvas.hasText("Status"));
  CHECK(canvas.hasText("[_][o][x]"));
  CHECK(canvas.allInside(kW, kH));
  RecordingCanvas wide;
  wide.charWidth = 16;
  screen.draw(wide);
  CHECK(wide.allInside(kW, kH));
}

// (e) + (f) Input real-time: dt + vektor gerak; item lewat karakter 1-9.
void testInputMapsToController() {
  Fixture fx;
  GameScreen screen(fx.context);

  while (fx.me().inventory().size() >= 9) fx.me().inventory().pop_back();
  screen.update(typed("9"));
  CHECK(render(screen).hasText("! Item not found."));

  bool moved = false;
  const InputFrame dirs[] = {held(1, 0, 0.1f), held(-1, 0, 0.1f),
                             held(0, 1, 0.1f), held(0, -1, 0.1f)};
  for (const InputFrame& f : dirs) {
    const Vec2 start = fx.controller.playerBody();
    screen.update(f);
    const Vec2 now = fx.controller.playerBody();
    if (std::fabs(now.x - start.x) > 0.01f ||
        std::fabs(now.y - start.y) > 0.01f) {
      moved = true;
    }
  }
  CHECK(moved);
  // 0,4 detik setelah pesan: pesan HARUS masih ada (dulu hilang seketika).
  CHECK(render(screen).hasText("! Item not found."));

  // Pakai item: Potion di slot 1. Item yang berhasil dipakai tidak menghapus pesan.
  fx.me().inventory().clear();
  fx.me().inventory().push_back(std::make_shared<Potion>());
  screen.update(typed("1"));
  CHECK(fx.me().inventory().empty());
  CHECK(render(screen).hasText("! Item not found."));

  // Waktu nyata 1,3 detik total: sisa timer 0,2 detik. Frame 0,9 detik memakai
  // dt asli, bukan dt yang dijepit controller (0,1 detik).
  screen.update(held(0, 0, GameScreen::kMessageSeconds - 0.4f - 0.2f));
  CHECK(render(screen).hasText("! Item not found."));
  // Frame 0,25 detik menghabiskan sisa 0,2 detik: pesan hilang. Dengan dt
  // yang dijepit (0,1) sisa 0,1 detik dan pesan masih ada.
  screen.update(held(0, 0, 0.25f));
  CHECK(!render(screen).hasText("! Item not found."));
}

// Footer tidak boleh mengklaim "save" yang belum diketahui hasilnya.
void testFooterDoesNotClaimSave() {
  Fixture fx;
  GameScreen screen(fx.context);
  const RecordingCanvas canvas = render(screen);
  CHECK(canvas.hasText("Esc: end run & menu"));
  CHECK(!canvas.hasText("Esc: save & menu"));
}

// (g) Run selesai: pindah ke Game Over tepat sekali, input sesudahnya aman.
void testGameOverIsScheduledOnce() {
  Fixture fx;
  GameScreen screen(fx.context);
  fx.me().takeDamage(Player::kMaxHp - 1);
  fx.controller.spawnBullet(fx.controller.playerBody(), Vec2{});
  screen.update(held(0, 0, 0.016f));
  CHECK(fx.controller.isOver());
  CHECK(fx.screens.applyPending());
  CHECK_EQ(fx.gameOverScreens, 1);
  for (int i = 0; i < 3; ++i) screen.update(held(1, 0, 0.1f));
  CHECK(!fx.screens.applyPending());
  CHECK_EQ(fx.gameOverScreens, 1);
}

// (h) Kasus terburuk tata letak: log 4 baris panjang dan nama 16 karakter.
void testWorstCaseLayoutFits() {
  Fixture fx;
  fx.controller.startRun("ABCDEFGHIJKLMNOP", "7", Difficulty::Mudah);
  GameScreen screen(fx.context);
  while (fx.me().inventory().size() < 9) {
    fx.me().inventory().push_back(std::make_shared<Potion>());
  }
  for (int i = 0; i < 8; ++i) screen.update(held(i % 2 == 0 ? 1.0f : -1.0f, 0, 0.1f));
  const RecordingCanvas canvas = render(screen);
  CHECK(canvas.hasText("ABCDEFGHIJKLMNOP"));
  CHECK(canvas.allInside(kW, kH));
}

// (i) Kena peluru: border merah di tepi jendela + angka damage merah.
void testHitShowsRedBorderAndDamagePopup() {
  Fixture fx;
  GameScreen screen(fx.context);
  fx.controller.spawnBullet(fx.controller.playerBody(), Vec2{});
  screen.update(held(0, 0, 0.016f));
  CHECK(fx.controller.lastDamage() >= GameController::kBulletDamageMin);
  CHECK(fx.controller.lastDamage() <= GameController::kBulletDamageMax);

  const RecordingCanvas canvas = render(screen);
  const GameScreen::HitEffect effect =
      GameScreen::effectForDamage(fx.controller.lastDamage());
  bool popup = false;
  for (const auto& t : canvas.texts()) {
    // Angka damage adalah teks UI, jadi memakai token bahaya (bukan warna
    // entitas terakota).
    if (!(t.color == theme::kTextDanger) || t.text.size() < 2) continue;
    if (t.text[0] == '-' && t.h == effect.textSize) popup = true;
  }
  CHECK(popup);

  bool border = false;
  for (const auto& r : canvas.rects(colorOf(ColorId::Red))) {
    if (r.x == 0 && r.y == 0 && r.w == kW) {
      border = true;
      CHECK(r.h >= 6 && r.h <= 30);
    }
  }
  CHECK(border);
}

// (l) Efek membesar mengikuti damage.
void testHitEffectsScaleWithDamage() {
  const auto low =
      GameScreen::effectForDamage(GameController::kBulletDamageMin);
  const auto high =
      GameScreen::effectForDamage(GameController::kBulletDamageMax);
  CHECK(low.shakeX < high.shakeX);
  CHECK(low.shakeY < high.shakeY);
  CHECK(low.border < high.border);
  CHECK(low.textSize < high.textSize);
  CHECK(low.rise < high.rise);
  CHECK_EQ(low.border, 6);
  CHECK_EQ(high.border, 30);
  CHECK_EQ(low.textSize, 26);
  CHECK_EQ(high.textSize, 44);

  // Damage di luar rentang dijepit ke batas.
  CHECK_EQ(GameScreen::effectForDamage(0).border, 6);
  CHECK_EQ(GameScreen::effectForDamage(999'999).border, 30);
}

// (j) Heal tidak boleh memicu efek hit.
void testHealDoesNotTriggerHitEffects() {
  Fixture fx;
  fx.me().takeDamage(500'000);
  GameScreen screen(fx.context);
  screen.update(held(0, 0, 0.016f));  // tetapkan HP pembanding
  fx.me().heal(400'000);
  screen.update(held(0, 0, 0.016f));

  const RecordingCanvas canvas = render(screen);
  for (const auto& r : canvas.rects(colorOf(ColorId::Red))) {
    CHECK(!(r.x == 0 && r.y == 0 && r.w == kW));
  }
}

// (k) Esc: skor tersimpan lalu kembali ke menu.
void testEscapeRecordsScoreAndReturnsToMenu() {
  std::error_code ec;
  std::filesystem::remove("test_gamescreen_scores.txt", ec);
  Fixture fx;
  fx.board.reload();
  const std::size_t before = fx.store.load().size();
  GameScreen screen(fx.context);

  CHECK(screen.onEscape());
  CHECK(fx.controller.isOver());
  CHECK_EQ(fx.store.load().size(), before + 1);
  CHECK(fx.screens.applyPending());
  CHECK_EQ(fx.lastScreenRequested, ScreenId::Menu);

  // Pesan harus memuat skor yang benar-benar tersimpan.
  const int score = fx.controller.summary().score;
  CHECK_EQ(fx.context.notice, "Score saved: " + std::to_string(score));
  bool stored = false;
  for (const ScoreEntry& entry : fx.store.load())
    if (entry.score == score) stored = true;
  CHECK(stored);
}

// Penyimpanan gagal (path berupa direktori, jadi load() melempar) harus
// dilaporkan lewat notice, bukan dibuang diam-diam.
void testEscapeReportsScoreSaveFailure() {
  const std::string dir = "test_gamescreen_scores_dir";
  std::error_code ec;
  std::filesystem::remove_all(dir, ec);
  std::filesystem::create_directory(dir);

  {
    GameController controller;
    controller.startRun("Tester", "7", Difficulty::Mudah);
    FileScoreStore store{dir};
    ScoreBoard board{store};
    Rng rng{1};
    ScoreService scores{board, rng};
    StatsTracker stats;
    std::vector<std::unique_ptr<Achievement>> achievements;
    ScreenManager screens;
    AppContext context{controller, board, scores, screens, stats, achievements,
                       "", Difficulty::Normal, {}, ""};
    GameScreen screen(context);

    CHECK(screen.onEscape());
    CHECK(context.notice.rfind("Score not saved: ", 0) == 0);
    CHECK(context.notice.size() > std::string("Score not saved: ").size());
  }

  std::filesystem::remove_all(dir, ec);
}

}  // namespace

int main() {
  testWallsAreSolidBlocks();
  testPlayerGlyphMatchesBody();
  testPlayerIsCenteredAwayFromEdges();
  testPlayerStaysCenteredAtFractionalBody();
  testCameraClampsAtEdges();
  testFractionalCameraStaysInsidePanel();
  testPetRockUsesBodyPosition();
  testHudShowsFullInventory();
  testHudShowsRunStats();
  testHudWorstCaseStaysInsidePanel();
  testLegend();
  testAeroSurfaceDetails();
  testMapWallsUseAeroWallColor();
  testViewportBubblesFollowTime();
  testFloorGridStaysInsideViewport();
  testDamagePopupHasBackingPlate();
  testThemedLook();
  testInputMapsToController();
  testGameOverIsScheduledOnce();
  testWorstCaseLayoutFits();
  testHitShowsRedBorderAndDamagePopup();
  testHitEffectsScaleWithDamage();
  testHealDoesNotTriggerHitEffects();
  testEscapeRecordsScoreAndReturnsToMenu();
  testFooterDoesNotClaimSave();
  testEscapeReportsScoreSaveFailure();
  return check_summary();
}
