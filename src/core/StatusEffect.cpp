#include "core/StatusEffect.hpp"

#include <algorithm>

namespace rogue {

StatusEffect::StatusEffect(float seconds) : remaining_(std::max(0.0f, seconds)) {}

void StatusEffect::onTurnStart(Entity&) {}

bool StatusEffect::expired() const { return remaining_ <= 0.0f; }

float StatusEffect::remaining() const { return remaining_; }

void StatusEffect::tick(float dt) { remaining_ = std::max(0.0f, remaining_ - std::max(0.0f, dt)); }

}  // namespace rogue
