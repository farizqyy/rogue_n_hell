#include "ui/BulletSprite.hpp"

namespace rogue {

void drawBulletSprite(ICanvas& canvas, int centerX, int centerY, Rgb outline,
                      Rgb fill) {
  // Peluru Aero: bola glossy, bukan kotak datar.
  canvas.fillCircle(centerX, centerY, 5.0f, outline);
  canvas.fillCircle(centerX, centerY, 3.2f, fill);
  canvas.fillCircle(centerX - 1, centerY - 1, 1.4f, Rgb{255, 255, 255, 190});
}

}  // namespace rogue
