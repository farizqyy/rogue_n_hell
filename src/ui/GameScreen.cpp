#include "ui/GameScreen.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "core/Bullet.hpp"
#include "core/Exceptions.hpp"
#include "core/PetRock.hpp"
#include "core/Player.hpp"
#include "core/StatsTracker.hpp"
#include "core/Types.hpp"
#include "ui/BulletSprite.hpp"
#include "ui/Palette.hpp"
#include "ui/Theme.hpp"
#include "ui/Viewport.hpp"

namespace rogue {

namespace {

// Viewport 17x15 petak; satu petak = 32 px.
constexpr int kViewW = 17;
constexpr int kViewH = 15;
constexpr int kTile = 32;
constexpr std::size_t kLogLines = 4;
constexpr std::size_t kMaxHudItems = 9;  // tombol 1-9

constexpr int kMapX = 16;
constexpr int kMapY = 16;
constexpr int kHudLine = 26;
constexpr int kLogY = GameScreen::kLogTextY;
constexpr int kLogLine = 20;
constexpr int kLegendY = 596;
constexpr int kLegendRow = 24;
constexpr int kFooterY = 656;
constexpr int kWindowW = 960;
constexpr int kWindowH = 680;
constexpr int kGlyphSize = 30;
constexpr int kTextSize = 18;
constexpr int kSmallSize = 16;

// Geometri panel Status diambil dari GameScreen supaya gambar dan tes memakai
// satu sumber kebenaran. ASSERT di bawah menjaga agar tetap selaras dengan
// geometri peta.
constexpr int kHudX = GameScreen::kHudPanelX;
constexpr int kHudY = GameScreen::kHudPanelY;
constexpr int kHudW = GameScreen::kHudPanelW;
constexpr int kHudH = GameScreen::kHudPanelH;

// Blok statistik run di dasar panel Status: jarak antarbaris dan jarak ke
// tepi bawah panel. Bloknya ditempel ke dasar panel, bukan ke daftar item,
// supaya posisinya tetap saat pemain menambah item.
//
// Ruang di bawah daftar item pada kasus terburuk (9 item, daftar item
// berakhir di y 431) hanya 66 px, jadi jaraknya dipilih pas: 6 px dari item
// terakhir ke pemisah, 4 px dari pemisah ke baris pertama, dan 3 px di bawah
// baris terakhir sebelum tepi panel (y 497).
constexpr int kStatRowH = 18;
constexpr int kStatBottomPad = 3;
constexpr int kStatSepGap = 5;

// Efek umpan balik saat kena damage.
constexpr float kShakeSeconds = 0.30f;
constexpr float kFlashSeconds = 0.45f;
constexpr float kPopupSeconds = 0.70f;

// 1000000 -> "1,000,000" agar angka besar mudah dibaca di HUD.
std::string formatThousands(int value) {
  const bool negative = value < 0;
  std::string digits = std::to_string(negative ? -value : value);
  std::string out;
  int count = 0;
  for (auto it = digits.rbegin(); it != digits.rend(); ++it) {
    if (count == 3) {
      out.push_back(',');
      count = 0;
    }
    out.push_back(*it);
    ++count;
  }
  if (negative) out.push_back('-');
  std::reverse(out.begin(), out.end());
  return out;
}

// Tinta utama tema (teks gelap di atas panel kaca terang).
Rgb ink() { return colorOf(ColorId::Default); }

constexpr int kMapW = kViewW * kTile;
constexpr int kMapH = kViewH * kTile;
constexpr int kLogPanelY = 500;
constexpr int kLogPanelH = 88;
constexpr int kLegendPanelY = 592;
constexpr int kLegendPanelH = 54;

// Panel Status menempel di peta: satu piksel di atas dan setinggi peta.
static_assert(kHudY == kMapY - 1, "panel Status harus mulai satu piksel di atas peta");
static_assert(kHudH == kMapH + 2, "tinggi panel Status harus sama dengan tinggi peta");
static_assert(kHudX + kHudW <= kWindowW, "panel Status harus muat di dalam jendela");

// Satu petak peta pada (x, y) berukuran 32 px, dipotong ke panel peta.
// Petak di tepi bisa hanya terlihat sebagian saat kamera pecahan.
void drawCellClipped(ICanvas& canvas, int x, int y, char glyph, ColorId color,
                     int clipX, int clipY, int clipW, int clipH) {
  const int left = std::max(x, clipX);
  const int top = std::max(y, clipY);
  const int right = std::min(x + kTile, clipX + clipW);
  const int bottom = std::min(y + kTile, clipY + clipH);
  if (left >= right || top >= bottom) return;

  if (glyph == '#' || (glyph == ' ' && color == ColorId::DarkGreen)) {
    const bool safe = (glyph == ' ' && color == ColorId::DarkGreen);
    const Rgb base = safe ? colorOf(color) : theme::kWall;
    const int tileW = right - left;
    const int tileH = bottom - top;
    canvas.fillRect(left, top, tileW, tileH, base);
    if (!safe) {
      // Muka gel: muka atas sedikit lebih gelap dari rim spekular, jadi
      // rim 2 px di atasnya terbaca sebagai kilau, bukan warna yang sama.
      canvas.gradientRect(left, top, tileW, std::min(tileH, 14),
                          theme::darken(theme::kWallLight, 0.25f), base);
      // Rim spekular di atas dan inner shadow di bawah.
      canvas.fillRect(left, top, tileW, std::min(2, tileH), theme::kWallLight);
      canvas.fillRect(left, bottom - std::min(3, tileH), tileW,
                      std::min(3, tileH), theme::kWallDark);
    }
    return;
  }
  // Glyph tidak bisa dipotong: gambar hanya bila petaknya utuh di panel.
  if (glyph == ' ') return;
  if (left != x || top != y || right != x + kTile || bottom != y + kTile) {
    return;
  }
  const std::string s(1, glyph);
  const int w = canvas.textWidth(s, kGlyphSize);
  canvas.text(s, x + (kTile - w) / 2, y + (kTile - kGlyphSize) / 2, kGlyphSize,
              colorOf(color));
}

}  // namespace

GameScreen::GameScreen(AppContext& context)
    : context_(context), lastHp_(context.controller.playerHp()) {}

GameScreen::HitEffect GameScreen::effectForDamage(int damage) {
  const float span = static_cast<float>(GameController::kBulletDamageMax -
                                        GameController::kBulletDamageMin);
  float t = 0.0f;
  if (span > 0.0f) {
    t = (static_cast<float>(damage) -
         static_cast<float>(GameController::kBulletDamageMin)) /
        span;
  }
  t = std::clamp(t, 0.0f, 1.0f);
  const auto lerp = [t](float low, float high) {
    return low + (high - low) * t;
  };
  HitEffect effect;
  effect.shakeX = lerp(2.0f, 5.0f);
  effect.shakeY = lerp(1.5f, 3.5f);
  effect.border = static_cast<int>(std::lround(lerp(6.0f, 30.0f)));
  effect.textSize = static_cast<int>(std::lround(lerp(26.0f, 44.0f)));
  effect.rise = static_cast<int>(std::lround(lerp(36.0f, 56.0f)));
  return effect;
}

// ---------------------------------------------------------------------------
// Input: dt + vektor gerak real-time
// ---------------------------------------------------------------------------

void GameScreen::update(const InputFrame& input) {
  if (finished_) return;

  // Timer pesan memakai dt asli (bukan dt yang dijepit controller) agar pesan
  // bertahan sekitar kMessageSeconds detik waktu nyata.
  messageTimer_ = std::max(0.0f, messageTimer_ - input.dt);
  if (messageTimer_ <= 0.0f) message_.clear();

  bool advanced = false;
  try {
    context_.controller.update(input.dt, Vec2{input.moveX, input.moveY});
    advanced = true;
  } catch (const GameException& error) {
    message_ = error.what();
    messageTimer_ = kMessageSeconds;
  }

  if (advanced) {
    const int hp = context_.controller.playerHp();
    if (lastHp_ >= 0 && hp < lastHp_) triggerHit(context_.controller.lastDamage());
    lastHp_ = hp;
  }

  // Timer efek berjalan walau frame ini tidak sempat memajukan permainan.
  shake_ = std::max(0.0f, shake_ - input.dt);
  flash_ = std::max(0.0f, flash_ - input.dt);
  popup_ = std::max(0.0f, popup_ - input.dt);
  shakeClock_ += input.dt;

  if (!context_.controller.isOver()) {
    for (char ch : input.typed) {
      if (ch < '1' || ch > '9') continue;
      try {
        context_.controller.useItem(static_cast<std::size_t>(ch - '1'));
        if (messageTimer_ <= 0.0f) message_.clear();
      } catch (const GameException& error) {
        message_ = error.what();
        messageTimer_ = kMessageSeconds;
      }
    }
  }

  if (context_.controller.isOver()) {
    finished_ = true;
    context_.screens.go(ScreenId::GameOver);
  }
}

void GameScreen::triggerHit(int damage) {
  const HitEffect effect = effectForDamage(damage);
  shake_ = kShakeSeconds;
  flash_ = kFlashSeconds;
  popup_ = kPopupSeconds;
  shakeAmpX_ = effect.shakeX;
  shakeAmpY_ = effect.shakeY;
  flashThickness_ = effect.border;
  popupSize_ = effect.textSize;
  popupRise_ = effect.rise;
  popupPos_ = context_.controller.playerBody();
  popupDamage_ = damage;
}

Vec2 GameScreen::cameraForDraw() const {
  Vec2 camera = cameraOrigin(context_.controller, kViewW, kViewH);
  if (shake_ <= 0.0f) return camera;
  const float strength = shake_ / kShakeSeconds;
  camera.x += std::sin(shakeClock_ * 90.0f) * shakeAmpX_ * strength;
  camera.y += std::cos(shakeClock_ * 70.0f) * shakeAmpY_ * strength;
  return camera;
}

bool GameScreen::onEscape() {
  if (finished_) return true;
  // Simpan skor lebih dulu, lalu kembali ke menu. Jalur record sama dengan
  // GameOverScreen sehingga tidak ada pencatatan ganda.
  if (!context_.controller.isOver()) {
    context_.controller.giveUp();
    // Hasil simpan dibawa ke menu lewat notice, supaya kegagalan tidak diam-diam.
    try {
      const int score = context_.controller.summary().score;
      context_.scores.record(context_.controller.playerName(), score);
      context_.notice = "Score saved: " + std::to_string(score);
    } catch (const GameException& error) {
      // Penyimpanan gagal tidak boleh menahan pemain di layar game.
      context_.notice = "Score not saved: " + std::string(error.what());
    }
  }
  finished_ = true;
  context_.screens.go(ScreenId::Menu);
  return true;
}

// ---------------------------------------------------------------------------
// Tampilan
// ---------------------------------------------------------------------------

void GameScreen::draw(ICanvas& canvas) const {
  try {
    theme::background(canvas, kWindowW, 680);
    drawMap(canvas);
    drawBullets(canvas);
    drawPetRock(canvas);
    drawPlayer(canvas);
    drawHud(canvas);
    drawLog(canvas);
    drawLegend(canvas);
    drawHitOverlay(canvas);

    if (message_.empty()) {
      canvas.text(theme::fit(canvas, "WASD/Arrows held: move | 1-9: use item | Esc: end run & menu",
                             kSmallSize, kWindowW - 2 * kMapX),
                  kMapX, kFooterY, kSmallSize, ink());
    } else {
      canvas.text(theme::fit(canvas, "! " + message_, kSmallSize, kWindowW - 2 * kMapX), kMapX, kFooterY,
                  kSmallSize, theme::kTextDanger);
    }
  } catch (const GameException& error) {
    canvas.text(theme::fit(canvas, std::string("Error: ") + error.what(), kTextSize, kWindowW - 2 * kMapX),
                kMapX, kMapY, kTextSize, theme::kTextDanger);
  }
}

void GameScreen::drawHitOverlay(ICanvas& canvas) const {
  const Rgb red = colorOf(ColorId::Red);
  if (flash_ > 0.0f) {
    const int thickness = std::max(
        1, static_cast<int>(std::lround(
               static_cast<float>(flashThickness_) * flash_ / kFlashSeconds)));
    canvas.fillRect(0, 0, kWindowW, thickness, red);
    canvas.fillRect(0, kWindowH - thickness, kWindowW, thickness, red);
    canvas.fillRect(0, 0, thickness, kWindowH, red);
    canvas.fillRect(kWindowW - thickness, 0, thickness, kWindowH, red);
  }
  if (popup_ <= 0.0f || popupDamage_ <= 0) return;

  const Vec2 camera = cameraForDraw();
  const int cx =
      kMapX + static_cast<int>(std::lround((popupPos_.x - camera.x) * kTile));
  const int baseY =
      kMapY + static_cast<int>(std::lround((popupPos_.y - camera.y) * kTile));
  const float progress = 1.0f - popup_ / kPopupSeconds;
  const std::string text = "-" + formatThousands(popupDamage_);
  const int w = canvas.textWidth(text, popupSize_);
  const int rise = static_cast<int>(std::lround(popupRise_ * progress));
  const int x = std::clamp(cx - w / 2, 0, kWindowW - w);
  const int y = std::clamp(baseY - popupSize_ / 2 - rise, 0,
                           kWindowH - popupSize_);
  // Pelat kaca di belakang angka: di atas dinding gelap angka kTextDanger
  // nyaris tak terlihat, jadi diberi dasar kaca semi transparan.
  const int plateX = std::max(0, x - 4);
  const int plateRight = std::min(kWindowW, x + w + 4);
  const int plateY = std::max(0, y - 2);
  const int plateBottom = std::min(kWindowH, y + popupSize_ + 2);
  if (plateRight > plateX && plateBottom > plateY) {
    canvas.fillRoundRect(plateX, plateY, plateRight - plateX,
                         plateBottom - plateY, 4.0f,
                         Rgb{theme::kGlass.r, theme::kGlass.g, theme::kGlass.b, 230});
  }
  canvas.text(text, x, y, popupSize_, theme::kTextDanger);
}

void GameScreen::drawMap(ICanvas& canvas) const {
  const Vec2 camera = cameraForDraw();
  const Pos origin{static_cast<int>(std::floor(camera.x)),
                   static_cast<int>(std::floor(camera.y))};
  // Satu petak ekstra di tiap sisi menutup bagian yang terpotong kamera pecahan.
  const auto grid =
      buildViewportAt(context_.controller, origin, kViewW + 1, kViewH + 1);
  theme::viewport(canvas, kMapX, kMapY, kMapW, kMapH);  // lantai: kaca biru

  // Grid lantai: satu garis setiap petak. Garis digambar pada koordinat
  // dunia (dikalikan kTile) supaya ikut bergeser dengan kamera, dan
  // dijepit ke panel peta supaya tidak keluar kotak.
  const int firstCol = static_cast<int>(std::floor(camera.x));
  const int firstRow = static_cast<int>(std::floor(camera.y));
  for (int col = firstCol; col <= firstCol + kViewW + 1; ++col) {
    const int x = kMapX + static_cast<int>(std::lround((col - camera.x) * kTile));
    if (x <= kMapX || x >= kMapX + kMapW) continue;
    canvas.line(x, kMapY + 1, x, kMapY + kMapH - 1, 1.0f, theme::kFloorLine);
  }
  for (int row = firstRow; row <= firstRow + kViewH + 1; ++row) {
    const int y = kMapY + static_cast<int>(std::lround((row - camera.y) * kTile));
    if (y <= kMapY || y >= kMapY + kMapH) continue;
    canvas.line(kMapX + 1, y, kMapX + kMapW - 1, y, 1.0f, theme::kFloorLine);
  }

  for (int row = 0; row <= kViewH; ++row) {
    for (int col = 0; col <= kViewW; ++col) {
      const Cell& cell =
          grid[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
      const float worldX = static_cast<float>(origin.x + col);
      const float worldY = static_cast<float>(origin.y + row);
      const int x = kMapX + static_cast<int>(std::lround((worldX - camera.x) * kTile));
      const int y = kMapY + static_cast<int>(std::lround((worldY - camera.y) * kTile));
      drawCellClipped(canvas, x, y, cell.glyph, cell.color, kMapX, kMapY, kMapW,
                      kMapH);
    }
  }
  // Gelembung: motion latar, digambar setelah petak dan sebelum peluru,
  // pemain, dan Pet Rock supaya tidak menutupi glyph gameplay.
  drawBubbles(canvas);
  canvas.strokeRect(kMapX - 1, kMapY - 1, kMapW + 2, kMapH + 2, theme::kSilverDark);
}

// Gelembung transparan yang naik perlahan di panel peta. Posisi diambil
// dari jam kanvas, jadi gerakannya hidup; semua gelembung dijepit ke dalam
// viewport supaya tidak pernah keluar panel.
void GameScreen::drawBubbles(ICanvas& canvas) const {
  const float t = canvas.time();
  const float span = static_cast<float>(kMapH) + 40.0f;
  for (int i = 0; i < 10; ++i) {
    const float phase = static_cast<float>(i) * 0.618f;  // sebarkan gelembung
    const float speed = 12.0f + static_cast<float>(i % 3) * 6.0f;
    const float y = kMapY + span - std::fmod(t * speed + phase * 97.0f, span);
    // Posisi dasar gelembung; drift horizontal pelan membuat gelembung
    // tidak selalu naik di lajur vertikal yang sama.
    const float baseX =
        static_cast<float>(kMapX) +
        std::fmod(phase * 311.0f, static_cast<float>(kMapW));
    const float x = baseX + std::sin(t * 0.45f + phase * 6.28f) * 14.0f;
    const float r = 3.0f + std::fmod(phase * 53.0f, 4.0f);
    // Radius terekam pembulatan ke atas, jadi dijepit memakai radius itu.
    const float edge = static_cast<float>(std::ceil(r));
    const float cx = std::clamp(x, static_cast<float>(kMapX) + edge,
                                static_cast<float>(kMapX + kMapW) - edge);
    const float cy = std::clamp(y, static_cast<float>(kMapY) + edge,
                                static_cast<float>(kMapY + kMapH) - edge);
    canvas.fillCircle(static_cast<int>(cx), static_cast<int>(cy), r,
                      theme::kGameBubbleFill);
  }
}

void GameScreen::drawBullets(ICanvas& canvas) const {
  const GameController& c = context_.controller;
  const Vec2 camera = cameraForDraw();
  for (const Bullet& bullet : c.bullets()) {
    const int cx =
        kMapX + static_cast<int>(std::lround((bullet.pos.x - camera.x) * kTile));
    const int cy =
        kMapY + static_cast<int>(std::lround((bullet.pos.y - camera.y) * kTile));
    if (cx - 5 < kMapX || cx + 5 > kMapX + kMapW ||
        cy - 5 < kMapY || cy + 5 > kMapY + kMapH) {
      continue;
    }
    drawBulletSprite(canvas, cx, cy, ink(), colorOf(ColorId::Red));
  }
}

void GameScreen::drawPetRock(ICanvas& canvas) const {
  const GameController& c = context_.controller;
  const PetRock* rock = c.petRock();
  if (rock == nullptr) return;
  const Vec2 camera = cameraForDraw();
  const Vec2 body = rock->body();
  const int cx =
      kMapX + static_cast<int>(std::lround((body.x - camera.x) * kTile));
  const int cy =
      kMapY + static_cast<int>(std::lround((body.y - camera.y) * kTile));
  if (cx < kMapX || cx >= kMapX + kMapW || cy < kMapY ||
      cy >= kMapY + kMapH) {
    return;
  }
  const std::string glyph(1, rock->glyph());
  const int w = canvas.textWidth(glyph, kGlyphSize);
  canvas.text(glyph, cx - w / 2, cy - kGlyphSize / 2, kGlyphSize,
              colorOf(rock->color()));
}

void GameScreen::drawPlayer(ICanvas& canvas) const {
  const GameController& c = context_.controller;
  const Vec2 camera = cameraForDraw();
  const Vec2 body = c.playerBody();
  const int cx =
      kMapX + static_cast<int>(std::lround((body.x - camera.x) * kTile));
  const int cy =
      kMapY + static_cast<int>(std::lround((body.y - camera.y) * kTile));
  const Rgb color =
      c.isInvulnerable() ? colorOf(ColorId::Yellow) : colorOf(ColorId::Cyan);
  const std::string glyph = "@";
  const int w = canvas.textWidth(glyph, kGlyphSize);
  canvas.text(glyph, cx - w / 2, cy - kGlyphSize / 2, kGlyphSize, color);
}

void GameScreen::drawHud(ICanvas& canvas) const {
  const GameController& c = context_.controller;
  const int innerX = kHudX + 12;
  const int innerW = kHudW - 24;
  int y = kMapY - 1 + theme::kTitleBarH + 8;

  const int hp = c.playerHp();
  const float ratio = static_cast<float>(hp) / static_cast<float>(Player::kMaxHp);
  Rgb hpColor = colorOf(ColorId::LightGreen);
  if (ratio <= 0.25f) {
    hpColor = colorOf(ColorId::Red);
  } else if (ratio <= 0.5f) {
    hpColor = colorOf(ColorId::Yellow);
  }

  theme::window(canvas, kHudX, kMapY - 1, kHudW, kHudH, "Status");

  // Anggaran 15 baris isi: 4 (nama, lantai+skor, HP, gauge) + 1 (status)
  // + 1 (judul item) + 9 (item maksimum) = 15.
  canvas.text(theme::fit(canvas, c.playerName(), kTextSize, innerW), innerX, y, kTextSize, ink());
  y += kHudLine;
  canvas.text(theme::fit(canvas,
                  "Floor " + std::to_string(c.depth()) + "   Score " +
                      std::to_string(c.summary().score),
                  kTextSize, innerW),
              innerX, y, kTextSize, ink());
  y += kHudLine;
  // Angka HP memakai tinta utama; status warna tetap dibawa gauge di bawahnya.
  canvas.text("HP " + formatThousands(hp) + "/" +
                  formatThousands(Player::kMaxHp),
              innerX, y, kTextSize, ink());
  y += kHudLine;
  const int gaugeW = std::max(0, std::min(innerW, static_cast<int>(ratio * innerW)));
  constexpr int kGaugeH = 14;
  const float gaugeRadius = kGaugeH / 2.0f;
  canvas.fillRoundRect(innerX, y, innerW, kGaugeH, gaugeRadius,
                       theme::kSilver);  // jalur slider
  if (gaugeW > 0) {
    canvas.fillRoundRect(innerX, y, gaugeW, kGaugeH, gaugeRadius, hpColor);
    const int glossW = std::max(0, gaugeW - 4);
    if (glossW > 0) {
      canvas.gradientRect(innerX + 2, y + 1, glossW, kGaugeH / 2,
                          theme::lighten(hpColor, 0.55f), hpColor);
    }
    const int shineW = std::max(0, gaugeW - 6);
    if (shineW > 0) {
      canvas.fillRoundRect(innerX + 3, y + 1, shineW, 2, 1.0f,
                           theme::kSpecular);
    }
  }
  canvas.strokeRoundRect(innerX, y, innerW, kGaugeH, gaugeRadius,
                         theme::kSilverDark);
  y += kHudLine;

  const std::vector<std::string> statuses = c.statusNames();
  std::string statusText = "Status: ";
  if (statuses.empty()) statusText += "clean";
  for (std::size_t i = 0; i < statuses.size(); ++i) {
    if (i > 0) statusText += ", ";
    statusText += statuses[i];
  }
  canvas.text(theme::fit(canvas, statusText, kTextSize, innerW), innerX, y, kTextSize, ink());
  y += kHudLine;

  canvas.text("Item:", innerX, y, kTextSize, theme::kTextAccent);
  y += kHudLine;
  const std::vector<std::string> items = c.inventoryNames();
  if (items.empty()) {
    canvas.text("  (empty)", innerX, y, kTextSize, theme::kTextMuted);
  }
  for (std::size_t i = 0; i < items.size() && i < kMaxHudItems; ++i) {
    canvas.text(theme::fit(canvas, " [" + std::to_string(i + 1) + "] " + items[i], kTextSize, innerW),
                innerX, y, kTextSize, ink());
    y += kHudLine;
  }

  // Statistik run: mengisi rongga bawah panel Status dan memberi info yang
  // sama dengan layar Game Over. Bloknya ditempel ke dasar panel sehingga
  // tetap muat walau tas berisi 9 item.
  const int statTop =
      kHudY + kHudH - kStatBottomPad - kSmallSize - 2 * kStatRowH;
  // Garis pemisah: hairline 1 px memakai kSilverDark, warna outline yang sama
  // dengan gauge dan tombol. kGlassBottom terlalu mirip dengan badan kaca
  // (1,16:1) sehingga pemisah tidak terbaca sama sekali.
  canvas.fillRect(innerX, statTop - kStatSepGap, innerW, 1, theme::kSilverDark);
  drawRunStats(canvas, innerX, statTop, innerW);
}

// Statistik run dibaca apa adanya dari StatsTracker; labelnya sama dengan
// layar Game Over supaya kedua layar memakai istilah yang sama.
void GameScreen::drawRunStats(ICanvas& canvas, int x, int y, int w) const {
  const StatsTracker& stats = context_.stats;
  const struct {
    const char* label;
    const char* key;
  } rows[] = {{"Steps", "langkah"},
               {"Distance (fake m)", "meter_fiktif"},
               {"Times hit a wall", "tabrak_tembok"}};
  int rowY = y;
  for (const auto& row : rows) {
    const std::string text =
        std::string(row.label) + " " + std::to_string(stats.get(row.key));
    canvas.text(theme::fit(canvas, text, kSmallSize, w), x, rowY, kSmallSize,
                theme::kTextMuted);
    rowY += kStatRowH;
  }
}

void GameScreen::drawLog(ICanvas& canvas) const {
  theme::panel(canvas, kMapX - 4, kLogPanelY, kWindowW - 2 * (kMapX - 4), kLogPanelH);
  const auto& log = context_.controller.log();
  const std::size_t shown = std::min(kLogLines, log.size());
  int y = kLogY;
  for (std::size_t i = log.size() - shown; i < log.size(); ++i) {
    canvas.text(theme::fit(canvas, "> " + log[i], kSmallSize, kWindowW - 2 * kMapX), kMapX, y,
                kSmallSize, ink());
    y += kLogLine;
  }
}

void GameScreen::drawLegend(ICanvas& canvas) const {
  const std::vector<LegendItem> items = legend();
  const std::size_t perRow = (items.size() + 1) / 2;
  const int colW = (kWindowW - 2 * kMapX) / static_cast<int>(perRow);
  theme::panel(canvas, kMapX - 4, kLegendPanelY, kWindowW - 2 * (kMapX - 4), kLegendPanelH);

  for (std::size_t i = 0; i < items.size(); ++i) {
    const int col = static_cast<int>(i % perRow);
    const int row = static_cast<int>(i / perRow);
    const int x = kMapX + col * colW;
    const int y = kLegendY + row * kLegendRow;

    // Simbol kecil (setengah petak) lalu nama.
    const LegendItem& item = items[i];
    if (item.glyph == '#' || (item.glyph == ' ' && item.color == ColorId::DarkGreen)) {
      const Rgb base = colorOf(item.color);
      // Swatch legenda: chip gel, bukan kotak datar.
      canvas.fillRoundRect(x, y, 20, 20, 4.0f, base);
      canvas.fillRoundRect(x, y, 20, 3, 2.0f, theme::lighten(base, 0.35f));
    } else {
      const std::string s(1, item.glyph);
      canvas.text(s, x + (20 - canvas.textWidth(s, kSmallSize)) / 2, y + 2, kSmallSize,
                  colorOf(item.color));
    }
    canvas.text(theme::fit(canvas, item.label, kSmallSize, colW - 30), x + 28, y + 2, kSmallSize, ink());
  }
}

}  // namespace rogue
