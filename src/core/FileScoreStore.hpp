#pragma once

#include <string>
#include <vector>

#include "core/IScoreStore.hpp"

namespace rogue {

// Menyimpan skor ke berkas teks, satu baris per entri: "skor|nama|gelar".
// Berkas tidak ada = daftar kosong.
// load()  : toleran — baris yang tak terbaca dilewati, papan skor tetap jalan.
// loadStrict(): melempar ScoreFileException pada baris rusak (dipakai audit).
// save()  : menulis ke berkas sementara lalu mengganti berkas asli, jadi
//           penulisan yang gagal tidak pernah memotong leaderboard lama.
class FileScoreStore : public IScoreStore {
 public:
  explicit FileScoreStore(std::string path);

  std::vector<ScoreEntry> load() override;
  std::vector<ScoreEntry> loadStrict();
  void save(const std::vector<ScoreEntry>& entries) override;

 private:
  std::vector<ScoreEntry> readEntries(bool strict);
  std::string path_;
};

}  // namespace rogue
