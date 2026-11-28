#include "core/ScoreBoard.hpp"

#include <algorithm>
#include <utility>

namespace rogue {

namespace {

// Urut menurun secara stabil, lalu potong ke 10 teratas.
void normalizeEntries(std::vector<ScoreEntry>& entries) {
  std::stable_sort(entries.begin(), entries.end(),
                   [](const ScoreEntry& a, const ScoreEntry& b) {
                     return a.score > b.score;
                   });
  if (entries.size() > ScoreBoard::kMaxEntries) {
    entries.resize(ScoreBoard::kMaxEntries);
  }
}

}  // namespace

ScoreBoard::ScoreBoard(IScoreStore& store) : store_(store) {}

void ScoreBoard::reload() {
  std::vector<ScoreEntry> loaded = store_.load();  // bila melempar, entries_ utuh
  normalizeEntries(loaded);
  entries_ = std::move(loaded);
}

void ScoreBoard::add(const ScoreEntry& entry) {
  // Simpan dulu ke penyimpanan; baru commit ke memori bila berhasil.
  std::vector<ScoreEntry> updated = entries_;
  updated.push_back(entry);
  normalizeEntries(updated);
  store_.save(updated);
  entries_ = std::move(updated);
}

const std::vector<ScoreEntry>& ScoreBoard::top() const { return entries_; }

}  // namespace rogue
