// Tes dasar UI grafis: Palette, InputFrame, dan RecordingCanvas.
#include <filesystem>
#include <string>

#include "RecordingCanvas.hpp"
#include "check.hpp"
#include "ui/BulletSprite.hpp"
#include "ui/InputFrame.hpp"
#include "ui/Palette.hpp"

using namespace rogue;

namespace {

void testPalette() {
  CHECK(colorOf(ColorId::Default) == (Rgb{15, 59, 87}));    // tinta samudra
  CHECK(colorOf(ColorId::Dim) == (Rgb{31, 92, 122}));      // dinding: blok Aero
  CHECK(colorOf(ColorId::Yellow) == (Rgb{160, 124, 24}));   // emas tangga
  CHECK(colorOf(ColorId::Cyan) == (Rgb{45, 138, 184}));     // pemain: biru laut
  CHECK(colorOf(ColorId::Red) == (Rgb{194, 84, 74}));       // peluru: terakota
  CHECK(colorOf(ColorId::Brown) == (Rgb{150, 107, 74}));    // Pet Rock
  CHECK(colorOf(ColorId::LightGreen) == (Rgb{72, 150, 56}));  // peti: hijau daun
  CHECK(colorOf(ColorId::DarkGreen) == (Rgb{155, 223, 123}));  // zona aman: limau
  CHECK(!(colorOf(ColorId::Red) == colorOf(ColorId::Cyan)));
  CHECK(!(colorOf(ColorId::Red) == colorOf(ColorId::DarkGreen)));
}

void testInputFrame() {
  InputFrame f;
  CHECK(!f.pressedKey(Key::Enter));
  f.pressed.push_back(Key::Enter);
  CHECK(f.pressedKey(Key::Enter));
  CHECK(!f.pressedKey(Key::Escape));
  CHECK(!f.clicked);
  CHECK_EQ(f.dt, 0.0f);
  CHECK_EQ(f.moveX, 0.0f);
  CHECK_EQ(f.moveY, 0.0f);
}

void testBulletSpriteKeepsWallBackground() {
  RecordingCanvas canvas;
  const Rgb wall = colorOf(ColorId::Dim);
  canvas.fillRect(100, 100, 32, 32, wall);
  drawBulletSprite(canvas, 116, 116, colorOf(ColorId::Default),
                   colorOf(ColorId::Red));
  CHECK_EQ(canvas.rects(wall).size(), static_cast<std::size_t>(1));
  // Peluru Aero digambar sebagai bola glossy: isi merah berupa lingkaran
  // di dalam petak dinding, bukan persegi yang menindih dinding.
  const auto red = canvas.circles(colorOf(ColorId::Red));
  CHECK_EQ(red.size(), static_cast<std::size_t>(1));
  CHECK(red[0].x > 100 && red[0].x + red[0].w < 132);
  CHECK(red[0].y > 100 && red[0].y + red[0].h < 132);
  // Kilau putih di kiri atas bola.
  const auto shine = canvas.circles(Rgb{255, 255, 255, 190});
  CHECK_EQ(shine.size(), static_cast<std::size_t>(1));
  CHECK(shine[0].x + shine[0].w / 2 < red[0].x + red[0].w / 2);
  CHECK(shine[0].y + shine[0].h / 2 < red[0].y + red[0].h / 2);
}

void testFontAsset() {
  const char* candidates[] = {"assets/fonts/Lato-Regular.ttf",
                              "../assets/fonts/Lato-Regular.ttf",
                              "../../assets/fonts/Lato-Regular.ttf"};
  bool found = false;
  for (const char* path : candidates) {
    if (std::filesystem::exists(path)) found = true;
  }
  CHECK(found);
}

void testAeroPrimitives() {
  CHECK(Rgb{1, 2, 3}.a == 255);
  CHECK(Rgb{1, 2, 3, 128}.a == 128);

  RecordingCanvas canvas;
  const Rgb translucent{255, 255, 255, 96};
  canvas.fillRoundRect(10, 10, 80, 40, 8.0f, translucent);
  canvas.strokeRoundRect(10, 10, 80, 40, 8.0f, translucent);
  canvas.fillCircle(50, 50, 10.0f, translucent);
  canvas.strokeCircle(50, 50, 12.0f, translucent);
  canvas.line(20, 20, 80, 40, 2.0f, translucent);

  CHECK_EQ(canvas.roundFills(translucent).size(), static_cast<std::size_t>(1));
  CHECK_EQ(canvas.roundStrokes(translucent).size(), static_cast<std::size_t>(1));
  CHECK_EQ(canvas.circles(translucent).size(), static_cast<std::size_t>(1));
  CHECK(canvas.allInside(100, 100));

  const auto rounds = canvas.roundFills(translucent);
  CHECK(rounds[0].radius == 8.0f);

  bool line = false;
  for (const auto& c : canvas.calls) {
    if (c.kind != RecordingCanvas::Kind::Line) continue;
    line = true;
    CHECK(c.x == 19 && c.y == 19 && c.w == 62 && c.h == 22);
  }
  CHECK(line);

  // Kontrak: outline rounded digambar di dalam kotak yang diminta.
  RecordingCanvas edge;
  edge.strokeRoundRect(0, 0, 20, 20, 6.0f, translucent);
  CHECK(edge.allInside(20, 20));
}

void testRecordingCanvas() {
  RecordingCanvas canvas;
  const Rgb red{230, 60, 60};
  canvas.fillRect(10, 20, 32, 32, red);
  canvas.text("Halo", 100, 50, 20, red);
  CHECK_EQ(canvas.calls.size(), static_cast<std::size_t>(2));
  CHECK(canvas.hasText("Hal"));
  CHECK(!canvas.hasText("Dunia"));
  CHECK_EQ(canvas.rects(red).size(), static_cast<std::size_t>(1));
  CHECK_EQ(canvas.rects(Rgb{0, 0, 0}).size(), static_cast<std::size_t>(0));
  CHECK(canvas.allInside(960, 680));

  RecordingCanvas wide;
  wide.text(std::string(30, 'x'), 800, 10, 20, red);  // 240 px dari x=800 -> 1040 > 960
  CHECK(!wide.allInside(960, 680));

  RecordingCanvas fancy;
  const Rgb a{1, 2, 3}, b{4, 5, 6}, c{7, 8, 9};
  fancy.gradientRect(0, 0, 50, 20, a, b);
  fancy.bevelRect(5, 5, 40, 30, a, c, b);
  CHECK_EQ(fancy.calls.size(), static_cast<std::size_t>(2));
  CHECK(fancy.calls[0].kind == RecordingCanvas::Kind::Gradient);
  CHECK(fancy.calls[0].color == a && fancy.calls[0].color2 == b);
  CHECK(fancy.calls[1].kind == RecordingCanvas::Kind::Bevel);
  CHECK(fancy.allInside(50, 35));
  CHECK(!fancy.allInside(44, 35));
}

// Gradasi pada bentuk bersudut tumpul: satu call membawa kotak, radius, dan
// dua warna ujung gradasi.
void testRoundGradientPrimitive() {
  RecordingCanvas canvas;
  const Rgb top{240, 248, 252};
  const Rgb bottom{180, 200, 210};
  canvas.gradientRoundRect(30, 40, 120, 36, 18.0f, top, bottom);

  const auto gradients = canvas.roundGradients();
  CHECK_EQ(gradients.size(), static_cast<std::size_t>(1));
  if (gradients.empty()) return;
  const RecordingCanvas::Call& g = gradients[0];
  CHECK(g.kind == RecordingCanvas::Kind::RoundGradient);
  CHECK_EQ(g.x, 30);
  CHECK_EQ(g.y, 40);
  CHECK_EQ(g.w, 120);
  CHECK_EQ(g.h, 36);
  CHECK(g.radius == 18.0f);
  CHECK(g.color == top);
  CHECK(g.color2 == bottom);
  CHECK(canvas.allInside(200, 100));
}

}  // namespace

int main() {
  testPalette();
  testInputFrame();
  testBulletSpriteKeepsWallBackground();
  testFontAsset();
  testAeroPrimitives();
  testRecordingCanvas();
  testRoundGradientPrimitive();
  return check_summary();
}
