#include "controller/ScoreService.hpp"

#include "core/Rng.hpp"
#include "core/TitleGenerator.hpp"

namespace rogue {

ScoreService::ScoreService(ScoreBoard& board, Rng& rng)
    : board_(board), rng_(rng) {}

ScoreEntry ScoreService::record(const std::string& playerName, int score) {
  // reload dulu supaya berkas yang rusak tidak tertimpa diam-diam.
  board_.reload();
  const ScoreEntry entry{playerName, score,
                         TitleGenerator{}.titleFor(score, rng_)};
  board_.add(entry);
  return entry;
}

}  // namespace rogue
