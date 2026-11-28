#include "ui/BulletSprite.hpp"

namespace rogue {

void drawBulletSprite(ICanvas& canvas, int centerX, int centerY, Rgb outline,
                      Rgb fill) {
  canvas.fillRect(centerX - 5, centerY - 5, 10, 10, outline);
  canvas.fillRect(centerX - 3, centerY - 3, 6, 6, fill);
}

}  // namespace rogue
