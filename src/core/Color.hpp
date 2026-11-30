#pragma once

namespace rogue {

// Warna logis sebuah petak/entity. Lapisan UI (Palette) yang menerjemahkannya
// ke warna layar; file ini sengaja TANPA include UI/raylib agar bisa diuji dan
// dipakai lapisan core.
enum class ColorId {
  Default,
  Dim,         // dinding (UI menggambarnya sebagai blok Aero)
  Yellow,      // tangga
  Cyan,        // pemain
  Red,         // peluru
  Brown,       // Pet Rock
  LightGreen,  // peti
  DarkGreen,   // lantai zona aman (latar hijau, glyph ' ')
  kCount       // sentinel: BUKAN warna, hanya jumlah nilai ColorId
};

}  // namespace rogue
