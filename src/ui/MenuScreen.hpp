#pragma once

#include <string>
#include <vector>

#include "core/ScoreBoard.hpp"
#include "ui/AppContext.hpp"
#include "ui/IScreen.hpp"

namespace rogue {

// Layar menu: nama, seed (opsional), kesulitan, tombol aksi, dan leaderboard
// ringkas. Tombol Start selalu tampil, tetapi tidak aktif saat input salah.
class MenuScreen : public IScreen {
 public:
  explicit MenuScreen(AppContext& context);

  void update(const InputFrame& input) override;
  void draw(ICanvas& canvas) const override;

 private:
  enum class Focus { Name, Seed, Difficulty, Start, Leaderboard, Quit };

  std::vector<Focus> focusOrder() const;
  void moveFocus(int delta);
  void type(char ch, Focus target);
  void activate(Focus target);

  std::string validationMessage() const;
  void reloadLeaderboard();
  void onStart();
  // Menyalin isi field ke draf di AppContext supaya tidak hilang saat
  // pindah layar.
  void persistDraft() const;

  AppContext& context_;
  std::string name_;
  std::string seed_;
  std::string message_;
  // Pesan sekali pakai dari layar sebelumnya (mis. "Score saved: 1234").
  std::string notice_;
  std::vector<ScoreEntry> top_;
  int difficulty_ = 1;
  Focus focus_ = Focus::Name;
  // True setelah pemain menyentuh field Name; galat validasi baru tampil
  // setelah itu, supaya layar pertama tidak terbaca sebagai pesan error.
  bool nameTouched_ = false;
};

}  // namespace rogue
