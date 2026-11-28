#include "core/Pacifist.hpp"

namespace rogue {

Pacifist::Pacifist() : Achievement("Wait 20 times for no reason") {}

void Pacifist::handle(const GameEvent& event) {
  if (event.type != EventType::Waited || event.detail != "diam") return;
  ++waits_;
  if (waits_ >= kRequired) unlock();
}

void Pacifist::reset() { waits_ = 0; }

}  // namespace rogue
