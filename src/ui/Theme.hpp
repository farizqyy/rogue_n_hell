#pragma once

#include <string>

#include "ui/ICanvas.hpp"

namespace rogue {

// Widget bersama bertema Frutiger Aero: kaca kilap, langit-rumput, dan gel
// aqua. Semua layar memakai ini supaya tampilannya seragam dan tak ada logika
// bisnis di UI.
namespace theme {

inline constexpr int kTitleBarH = 26;
inline constexpr int kPanelRadius = 8;
inline constexpr int kTitleGlossAlpha = 100;  // alpha kilau di title bar

extern const Rgb kSkyTop, kSkyBottom;        // latar jendela (langit)
extern const Rgb kGrassTop, kGrassBottom;    // pita rumput di bawah
extern const Rgb kAquaTop, kAquaBottom;      // title bar kilap
extern const Rgb kTitleShine;                // kilau atas title bar
extern const Rgb kTitleText;                 // teks di title bar
extern const Rgb kAquaDeep;                  // bayangan/tepi biru tua
extern const Rgb kGlass, kGlassShine, kGlassBottom;  // panel kaca
extern const Rgb kEdge;                      // tepi panel
extern const Rgb kSilver, kSilverLight, kSilverDark;  // tombol perak-biru
extern const Rgb kLeaf;                      // tombol fokus (hijau limau)
extern const Rgb kInk;                       // teks utama
extern const Rgb kShadow, kSpecular;         // bayangan dan kilau ber-alpha
extern const Rgb kGameBubbleFill;            // isi gelembung ambient di peta
extern const Rgb kBulletShine;               // kilau kecil di pelet peluru

// Token warna TEKS UI. Terpisah dari warna entitas (lihat ui/Palette.hpp)
// supaya teks tetap >= 4,5:1 di atas kaca meski warna entitas berubah.
// kTextDanger dan kTextAccent digelapkan agar tetap >= 4,5:1 juga di atas
// muka tombol kSilver, bukan hanya di atas kaca.
extern const Rgb kTextMuted;     // teks redup, caption, header tabel
extern const Rgb kTextDanger;    // pesan galat dan penanda bahaya
extern const Rgb kTextAccent;    // label aksen ("Item:", "Title:")
extern const Rgb kTextDisabled;  // label tombol yang tidak aktif

// Token warna DINDING peta (blok Aero), terpisah dari warna entitas lain.
extern const Rgb kWall;       // muka dinding
extern const Rgb kWallLight;  // kilau tepi atas dinding
extern const Rgb kWallDark;   // bayangan tepi bawah dinding

// Token warna LANTAI peta: dasar akuarium dan garis grid-nya.
extern const Rgb kFloor;      // dasar lantai kaca biru
extern const Rgb kFloorLine;  // garis grid lantai

bool inRect(int px, int py, int x, int y, int w, int h);

// Memotong teks (dengan "...") agar muat dalam maxWidth piksel.
std::string fit(const ICanvas& canvas, std::string s, int size, int maxWidth);

void background(ICanvas& canvas, int w, int h);
void panel(ICanvas& canvas, int x, int y, int w, int h);
// Viewport peta: kaca persegi dengan kilau tipis, tanpa sudut tumpul.
void viewport(ICanvas& canvas, int x, int y, int w, int h);
// Panel + title bar aqua kilap berisi judul dan tombol "[_][o][x]". Isi mulai
// di y + kTitleBarH.
void window(ICanvas& canvas, int x, int y, int w, int h, const std::string& title);
void button(ICanvas& canvas, int x, int y, int w, int h, const std::string& label, int size,
            bool focused, bool enabled = true);

Rgb lighten(Rgb color, float amount);
Rgb darken(Rgb color, float amount);
// Lapisan gel (bagian atas terang, bawah memantul) di atas permukaan `face`.
void gloss(ICanvas& canvas, int x, int y, int w, int h, Rgb face);

}  // namespace theme
}  // namespace rogue
