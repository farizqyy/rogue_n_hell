#pragma once

#include "ui/ICanvas.hpp"

namespace rogue {

// Pelet 10x10 berpusat di (centerX, centerY): bingkai gelap 10x10 dan isi
// 6x6. Latar di sekeliling pelet tetap terlihat, termasuk warna blok tembok.
void drawBulletSprite(ICanvas& canvas, int centerX, int centerY, Rgb outline,
                      Rgb fill);

}  // namespace rogue
