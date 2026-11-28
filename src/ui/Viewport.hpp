#pragma once

#include <string>
#include <vector>

#include "controller/GameController.hpp"

namespace rogue {

// Warna logis sebuah petak. Lapisan UI (Palette) yang menerjemahkannya ke warna
// layar; file ini sengaja TANPA include UI/raylib agar bisa diuji.
enum class ColorId {
  Default,
  Dim,         // dinding (UI menggambarnya sebagai blok penuh)
  Yellow,      // tangga
  Cyan,        // pemain
  Red,         // peluru (dan musuh lama bila ada)
  Brown,       // Pet Rock
  LightGreen,  // peti
  DarkGreen    // lantai zona aman (latar hijau, glyph ' ')
};

struct Cell {
  char glyph = ' ';
  ColorId color = ColorId::Default;
};

// Posisi kamera pecahan (petak). Berpusat pada body pemain, lalu dijepit agar
// viewport tidak keluar peta. Melempar std::invalid_argument bila ukuran <= 0,
// dan InvalidMoveException bila belum ada run.
Vec2 cameraOrigin(const GameController& controller, int viewW, int viewH);

// Pojok kiri atas viewport (dibulatkan ke bawah dari kamera).
Pos viewportOrigin(const GameController& controller, int viewW, int viewH);

// Potongan peta viewW x viewH petak mulai dari origin tertentu. Dipakai UI
// untuk menggambar satu petak ekstra di tiap sisi saat kamera pecahan.
std::vector<std::vector<Cell>> buildViewportAt(const GameController& controller,
                                               Pos origin, int viewW,
                                               int viewH);

// Potongan peta seukuran viewW x viewH petak. Pemain, peluru, dan Pet Rock
// TIDAK dimasukkan: ketiganya digambar terpisah di posisi piksel agar gerak
// halus. Dinding '#', lantai kosong, tangga '>', Goblin 'g', Slime 's',
// Ghost 'H', peti 'C'. Musuh selalu merah.
//   Lantai zona aman ' ' dengan ColorId::DarkGreen.
std::vector<std::vector<Cell>> buildViewport(const GameController& controller,
                                             int viewW, int viewH);

// Satu baris legenda: simbol di peta, warnanya, nama, dan apakah itu musuh.
struct LegendItem {
  char glyph;
  ColorId color;
  std::string label;
  bool enemy;
};

// Daftar legenda tetap: Kamu, Peluru, Batu, Peti, Tangga, Zona aman, Tembok.
std::vector<LegendItem> legend();

}  // namespace rogue
