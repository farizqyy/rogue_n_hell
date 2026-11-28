#pragma once

#include <string>
#include <vector>

#include "core/ScoreBoard.hpp"
#include "ui/AppContext.hpp"
#include "ui/IScreen.hpp"

namespace rogue {

// Layar papan skor penuh: 10 entri teratas beserta gelar.
class LeaderboardScreen : public IScreen {
 public:
  explicit LeaderboardScreen(AppContext& context);

  void update(const InputFrame& input) override;
  void draw(ICanvas& canvas) const override;
  bool onEscape() override;

 private:
  void backToMenu();

  AppContext& context_;
  std::vector<ScoreEntry> top_;
  std::string message_;
};

}  // namespace rogue
