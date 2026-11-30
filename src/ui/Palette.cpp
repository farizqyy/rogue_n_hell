#include "ui/Palette.hpp"

#include "ui/Theme.hpp"

namespace rogue {

// Tema Frutiger Aero: biru laut, limau, dan tinta samudra di atas kaca terang.
// Warna entitas (dinding, tangga, pemain, peluru, peti) sudah terpisah dari
// warna teks UI, yang memakai token di ui/Theme.hpp.
Rgb colorOf(ColorId id) {
  switch (id) {
    case ColorId::Dim:
      return theme::kWall;  // #1F5C7A dinding Aero
    case ColorId::Yellow:
      return {160, 124, 24};  // #A07C18 emas tangga
    case ColorId::Cyan:
      return {45, 138, 184};  // #2D8AB8 biru laut (pemain)
    case ColorId::Red:
      return {194, 84, 74};  // #C2544A terakota (peluru)
    case ColorId::Brown:
      return {150, 107, 74};  // #966B4A cokelat tanah
    case ColorId::LightGreen:
      return {72, 150, 56};  // #489638 hijau daun (peti)
    case ColorId::DarkGreen:
      return {155, 223, 123};  // #9BDF7B limau (zona aman)
    case ColorId::Default:
    case ColorId::kCount:
      break;
  }
  return {15, 59, 87};  // #0F3B57 tinta samudra
}

}  // namespace rogue
