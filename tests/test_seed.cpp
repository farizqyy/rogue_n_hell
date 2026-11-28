// Tes helper seed deterministik: mixSeed, makeFloorSeed, seededRange, seededChance.
#include <cstdint>

#include "check.hpp"
#include "core/Seed.hpp"

using namespace rogue;

int main() {
  // Deterministik dan sensitif terhadap seed maupun salt.
  CHECK_EQ(mixSeed(42u, 7u), mixSeed(42u, 7u));
  CHECK(mixSeed(42u, 7u) != mixSeed(42u, 8u));
  CHECK(mixSeed(42u, 7u) != mixSeed(43u, 7u));

  CHECK_EQ(makeFloorSeed(42u, 1), makeFloorSeed(42u, 1));
  CHECK(makeFloorSeed(42u, 1) != makeFloorSeed(42u, 2));
  CHECK(makeFloorSeed(42u, 1) != makeFloorSeed(43u, 1));

  // seededRange selalu dalam rentang, dan lo == hi menghasilkan lo.
  for (std::uint32_t salt = 0; salt < 1000; ++salt) {
    const int v = seededRange(42u, salt, 1, 3);
    CHECK(v >= 1 && v <= 3);
  }
  CHECK_EQ(seededRange(42u, 1u, 5, 5), 5);
  CHECK_EQ(seededRange(42u, 1u, -2, -2), -2);

  // seededChance: 0% selalu salah, 100% selalu benar, 30% mendekati 30%.
  int yes = 0;
  for (std::uint32_t salt = 0; salt < 1000; ++salt) {
    CHECK(!seededChance(42u, salt, 0));
    CHECK(seededChance(42u, salt, 100));
    if (seededChance(42u, salt, 30)) ++yes;
  }
  CHECK(yes >= 200 && yes <= 400);
  return check_summary();
}
