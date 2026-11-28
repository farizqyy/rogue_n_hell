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
  void type(char ch);
  void activate(Focus target);

  std::string validationMessage() const;
  void reloadLeaderboard();
  void onStart();

  AppContext& context_;
  std::string name_;
  std::string seed_;
  std::string message_;
  std::vector<ScoreEntry> top_;
  int difficulty_ = 1;
  Focus focus_ = Focus::Name;
};

}  // namespace rogue
