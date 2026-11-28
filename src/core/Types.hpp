#pragma once

namespace rogue {

// Koordinat petak. Sumbu y bertambah ke bawah (seperti baris di layar).
struct Pos {
  int x = 0;
  int y = 0;
};

inline bool operator==(const Pos& a, const Pos& b) {
  return a.x == b.x && a.y == b.y;
}
inline bool operator!=(const Pos& a, const Pos& b) { return !(a == b); }

// Koordinat pecahan dalam satuan petak. (0,0) adalah pojok kiri atas peta.
struct Vec2 {
  float x = 0.0f;
  float y = 0.0f;
};

inline Vec2 operator+(Vec2 a, Vec2 b) { return Vec2{a.x + b.x, a.y + b.y}; }
inline Vec2 operator-(Vec2 a, Vec2 b) { return Vec2{a.x - b.x, a.y - b.y}; }
inline Vec2 operator*(Vec2 a, float scale) {
  return Vec2{a.x * scale, a.y * scale};
}

// Panjang vektor; vektor nol mengembalikan 0.
float length(Vec2 v);

// Vektor satuan; vektor nol mengembalikan {0, 0}.
Vec2 normalized(Vec2 v);

enum class Dir { Up, Down, Left, Right, None };

// Satu langkah dari p menuju d. Dir::None berarti tetap di tempat.
Pos step(Pos p, Dir d);

// Jarak Manhattan: |dx| + |dy|.
int manhattan(Pos a, Pos b);

}  // namespace rogue
