#include "core/FortuneTeller.hpp"

#include <cstddef>
#include <random>

namespace rogue {

namespace {

// Hanya karakter ASCII supaya aman di konsol Windows.
const char* const kFortunes[] = {
    "Today you will find a gold coin. Sadly, it is chocolate shaped like a coin.",
    "Someone is thinking about you. Probably a debt collector.",
    "Soon you will meet a wall. The wall is looking forward to it.",
    "The stars say: do not trust stairs that shine too much.",
    "Your luck today is three centimeters tall. Watch your step.",
    "You will win big, as long as your opponent gives up out of boredom.",
    "Today's fortune is taking a break. Please come back tomorrow.",
    "A bullet will greet you politely, then charge you for parking.",
    "Money flows toward you, unfortunately into someone else's wallet.",
    "The Pet Rock holds a great secret. Sadly it is a rock and cannot tell you.",
    "Avoid turning left today. Or right. Or going straight. Standing still might be safe.",
    "You are destined to become a legend, at least in the family group chat.",
};

constexpr std::size_t kFortuneCount = sizeof(kFortunes) / sizeof(kFortunes[0]);

}  // namespace

std::string FortuneTeller::fortune(Rng& rng) const {
  std::uniform_int_distribution<std::size_t> pick(0, kFortuneCount - 1);
  return kFortunes[pick(rng)];
}

}  // namespace rogue
