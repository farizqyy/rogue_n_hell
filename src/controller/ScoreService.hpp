#pragma once

#include <string>

#include "core/Rng.hpp"
#include "core/ScoreBoard.hpp"

namespace rogue {

// Orkestrasi penyimpanan skor akhir run: memuat papan skor terbaru, memberi
// gelar, menambah entri, lalu menyimpannya. Layar tidak lagi mengurus detail
// ini (Single Responsibility).
class ScoreService {
 public:
  ScoreService(ScoreBoard& board, Rng& rng);

  // Melempar GameException bila penyimpanan gagal; entri tetap ada di memori.
  ScoreEntry record(const std::string& playerName, int score);

 private:
  ScoreBoard& board_;
  Rng& rng_;
};

}  // namespace rogue
