#pragma once

#include <cstdint>
#include <string>

namespace rogue {

struct Rgb {
  std::uint8_t r = 0, g = 0, b = 0, a = 255;
  bool operator==(const Rgb& o) const {
    return r == o.r && g == o.g && b == o.b && a == o.a;
  }
};

// INTERFACE kanvas gambar 2D. Layar hanya tahu antarmuka ini, bukan raylib
// (Dependency Inversion); tes memakai kanvas palsu yang mencatat panggilan.
class ICanvas {
 public:
  virtual ~ICanvas() = default;
  virtual void fillRect(int x, int y, int w, int h, Rgb color) = 0;
  virtual void strokeRect(int x, int y, int w, int h, Rgb color) = 0;
  // Kotak bersudut tumpul; radius dalam piksel (dijepit ke setengah sisi).
  virtual void fillRoundRect(int x, int y, int w, int h, float radius,
                             Rgb color) = 0;
  // Outline digambar di dalam kotak; tidak menambah 1 px keluar batas.
  virtual void strokeRoundRect(int x, int y, int w, int h, float radius,
                               Rgb color) = 0;
  virtual void fillCircle(int cx, int cy, float radius, Rgb color) = 0;
  virtual void strokeCircle(int cx, int cy, float radius, Rgb color) = 0;
  // Garis lurus dengan ketebalan; dipakai untuk kilau dan bayangan tipis.
  virtual void line(int x1, int y1, int x2, int y2, float thick, Rgb color) = 0;
  // Gradasi vertikal: baris atas berwarna `top`, baris bawah `bottom` (efek kilap).
  virtual void gradientRect(int x, int y, int w, int h, Rgb top, Rgb bottom) = 0;
  // Kotak bersudut tumpul dengan gradasi vertikal; gradasi mengikuti kurva
  // sudut, bukan persegi di dalam pil.
  virtual void gradientRoundRect(int x, int y, int w, int h, float radius,
                                Rgb top, Rgb bottom) = 0;
  // Kotak timbul (bevel): isi `face`, tepi atas/kiri `light`, tepi bawah/kanan `dark`.
  virtual void bevelRect(int x, int y, int w, int h, Rgb face, Rgb light, Rgb dark) = 0;
  // (x, y) = pojok kiri atas teks.
  virtual void text(const std::string& s, int x, int y, int size, Rgb color) = 0;
  virtual int textWidth(const std::string& s, int size) const = 0;
  // Waktu berjalan dalam detik sejak aplikasi mulai. Default 0 supaya
  // kanvas uji tetap deterministik.
  virtual float time() const { return 0.0f; }
};

}  // namespace rogue
