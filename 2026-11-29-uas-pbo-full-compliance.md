# Rogue n Hell — Full Rubric & CPMK Compliance Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use `superpowers:subagent-driven-development` (recommended) or `superpowers:executing-plans` to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make all 19 rubric criteria and all 4 CPMK rows pass with real code evidence, remove the remaining SOLID/OCP weaknesses, and leave a clean, tested, documented repository.

**Architecture:** Keep the existing layered design (`core` → `controller` → `ui` → `platform`, plus `audio`). Replace RTTI-based entity dispatch with polymorphic entity behavior, introduce an item factory and a score service, add an offline security audit tool, and add CI that proves cross-platform builds.

**Tech Stack:** C++17, CMake 3.16+, raylib 5.5, miniaudio, CTest, GitHub Actions.

**Spec / source of truth:**
- `rubrik_cek_kode_uas_pbo.md` — examination rules and required output format.
- `DOKUMENTASI_KODE.md` — current architecture and rubric mapping.
- `hasil_pemeriksaan_uas_pbo.md` — current self-audit; must be rewritten after the work.

**Repository:** `/home/sudo/Documents/IF-UPN-2510511138/SMT3/Pemrograman_Berorientasi_Objek/PJBL/rogue_n_hell`

**Baseline at plan creation:**
- Branch `main`, clean working tree.
- Latest commits: `2f64d19`, `fad1dd9`, `738dbd6`.
- `ctest --test-dir build --output-on-failure` → **22/22 pass**.
- Existing build cache may reference `/tmp/build_clang` and `generic__rougelike_game/build`; if configuration fails, configure with:
  ```bash
  cmake -S . -B build \
    -DFETCHCONTENT_SOURCE_DIR_RAYLIB=/home/sudo/Documents/IF-UPN-2510511138/SMT3/Pemrograman_Berorientasi_Objek/PJBL/generic__rougelike_game/build/_deps/raylib-src \
    -DFETCHCONTENT_SOURCE_DIR_MINIAUDIO=/tmp/build_clang/_deps/miniaudio-src
  ```
  Otherwise use a normal `cmake -S . -B build` with network access.

## Global Constraints

- C++17; do not add a new runtime dependency unless the task explicitly says so.
- Keep the layer rule: `core` must not include `ui`, raylib, or miniaudio.
- GUI text remains English. Code comments and documentation remain Indonesian.
- Do not rewrite historical files under `docs/superpowers/specs/` or `docs/superpowers/plans/`.
- Do not remove `scores.txt` behavior or `.gitignore` entries.
- Every task must add or update a test first, watch it fail for the expected reason, then implement.
- Run the whole suite after every task, not only the task’s test.
- Commit format: `d-<dd>-<mm>-<yyyy>-<message_with_underscores>`.
- Current date for commits: `29-11-2026`.

## Definition of Done

1. `ctest --test-dir build --output-on-failure` passes all tests.
2. `rg 'dynamic_cast' src` returns no production-code result.
3. No production code directly constructs `Potion` or `Scroll`.
4. `GameOverScreen` does not own score persistence; it delegates to `ScoreService`.
5. `rogue_n_hell --security-audit` runs headless, prints a report, and exits 0 when checks pass.
6. CI matrix is configured for Linux, Windows, and macOS.
7. `DOKUMENTASI_KODE.md` reflects the new architecture.
8. `hasil_pemeriksaan_uas_pbo.md` has exactly 19 soal rows and 4 CPMK rows, all evidence real, and:
   - criterion 6 = `Ada`
   - all CPMK rows = `Ada`
9. `git status` is clean after the final commit.

## Review Focus

These are the failure modes most likely to break a real user or an examiner:

1. A symlinked or world-writable `scores.txt` must be reported by the security audit, not silently trusted.
2. An unknown item id must throw a clear exception, not return `nullptr` or crash.
3. A floor transition must reset cached `PetRock*`/`Chest*` pointers so old objects are never used.
4. A player added through the wrong dungeon API must not make `Dungeon::player()` return stale/null data.
5. Headless `--security-audit` must work without opening a window.
6. `ScreenManager` navigation must remain safe when a screen schedules a transition from inside `update()`.
7. A failing score store must still show an error on `GameOverScreen` and leave the old board intact.

Each review-focus item gets a test in the owning task below.

---

## Task 1: Move `ColorId` and add polymorphic entity visuals

**Files:**
- Create: `src/core/Color.hpp`
- Modify: `src/core/Entity.hpp`
- Modify: `src/core/Player.hpp`, `src/core/Player.cpp`
- Modify: `src/core/PetRock.hpp`, `src/core/PetRock.cpp`
- Modify: `src/core/Chest.hpp`, `src/core/Chest.cpp`
- Modify: `src/ui/Viewport.hpp`, `src/ui/Viewport.cpp`
- Modify: `src/ui/Palette.hpp`, `src/ui/Palette.cpp`
- Modify: `src/ui/GameScreen.cpp`, `src/ui/GameOverScreen.cpp`, `src/ui/MenuScreen.cpp`, `src/ui/LeaderboardScreen.cpp` only if includes break
- Test: `tests/test_entities.cpp`, `tests/test_viewport.cpp`, `tests/test_canvas.cpp`

**Interfaces:**
- Produces:
  ```cpp
  enum class ColorId { Default, Dim, Yellow, Cyan, Red, Brown, LightGreen, DarkGreen };

  class Entity {
   public:
    virtual char glyph() const = 0;
    virtual ColorId color() const = 0;
    virtual bool drawnAtBody() const { return false; }
  };
  ```
- `Player`: `glyph() == '@'`, `color() == ColorId::Cyan`, `drawnAtBody() == true`.
- `PetRock`: `glyph() == 'o'`, `color() == ColorId::Brown`, `drawnAtBody() == true`.
- `Chest`: `glyph() == 'C'`, `color() == ColorId::LightGreen`, `drawnAtBody() == false`.

- [ ] **Step 1: Write the failing visual tests**

In `tests/test_entities.cpp`, make `Dummy` implement `glyph()`/`color()`, then assert:
```cpp
CHECK_EQ(player.glyph(), '@');
CHECK(player.color() == ColorId::Cyan);
CHECK(player.drawnAtBody());
CHECK_EQ(rock.glyph(), 'o');
CHECK(rock.color() == ColorId::Brown);
CHECK(rock.drawnAtBody());
CHECK_EQ(chest.glyph(), 'C');
CHECK(chest.color() == ColorId::LightGreen);
CHECK(!chest.drawnAtBody());
```
In `tests/test_viewport.cpp`, assert a `Chest` in the grid has glyph `C`, while `Player`/`PetRock` cells remain empty because both are drawn at body.

- [ ] **Step 2: Run the tests and verify failure**

Run: `cmake --build build -j4 --target test_entities test_viewport`
Expected: compile failure because `glyph()`, `color()`, and `drawnAtBody()` do not exist.

- [ ] **Step 3: Implement `Color.hpp` and the entity API**

Move the `ColorId` enum from `ui/Viewport.hpp` to `core/Color.hpp` without changing enumerator order. Include `core/Color.hpp` from `ui/Viewport.hpp`, `ui/Palette.hpp`, and `core/Entity.hpp`.

Add pure virtual `glyph()`/`color()` to `Entity`. Implement the three entity subclasses with the exact values above. `Viewport::buildViewportAt` must skip `entity.drawnAtBody()` instead of `dynamic_cast` to `Player`/`PetRock`. `Viewport::cellForEntity` must become:
```cpp
Cell cellForEntity(const Entity& entity) {
  return Cell{entity.glyph(), entity.color()};
}
```
Remove all entity-type `dynamic_cast` calls from `Viewport.cpp` and unused includes.

- [ ] **Step 4: Run focused tests**

Run: `ctest --test-dir build -R 'entities|viewport|canvas' --output-on-failure`
Expected: all pass.

- [ ] **Step 5: Run the whole suite**

Run: `ctest --test-dir build --output-on-failure`
Expected: all tests pass.

- [ ] **Step 6: Commit**

```bash
git add src/core/Color.hpp src/core/Entity.hpp src/core/Player.* src/core/PetRock.* src/core/Chest.* src/ui/Viewport.* src/ui/Palette.* tests/test_entities.cpp tests/test_viewport.cpp tests/test_canvas.cpp
git commit -m "d-29-11-2026-polymorphic_entity_visuals"
```

---

## Task 2: Remove controller and dungeon RTTI

**Files:**
- Modify: `src/core/Dungeon.hpp`, `src/core/Dungeon.cpp`
- Modify: `src/controller/GameController.hpp`, `src/controller/GameController.cpp`
- Test: `tests/test_dungeon.cpp`, `tests/test_entities.cpp`, `tests/test_controller.cpp`

**Interfaces:**
- `Dungeon`:
  ```cpp
  Player& addPlayer(std::unique_ptr<Player> player);
  std::unique_ptr<Player> releasePlayer();
  Player* player();
  const Player* player() const;
  ```
  `add()` remains for non-player entities.
- `GameController` private members:
  ```cpp
  PetRock* petRock_ = nullptr;
  std::vector<Chest*> chests_;
  ```
- `GameController::player()`/`player() const` use `Dungeon::player()` directly; no `dynamic_cast`.
- `GameController::extractPlayer()` calls `dungeon_->releasePlayer()`.

- [ ] **Step 1: Write failing dungeon tests**

In `tests/test_dungeon.cpp`:
```cpp
Dungeon d(12, 10);
auto hero = std::make_unique<Player>("Budi", Pos{2, 2});
Player* raw = hero.get();
Player& added = d.addPlayer(std::move(hero));
CHECK(&added == raw);
CHECK(d.player() == raw);
auto released = d.releasePlayer();
CHECK(released.get() == raw);
CHECK(d.player() == nullptr);
```
In `tests/test_entities.cpp`, replace `d.add(std::make_unique<Player>(...))` with `d.addPlayer(...)`.

- [ ] **Step 2: Run and verify failure**

Run: `cmake --build build -j4 --target test_dungeon test_entities`
Expected: `addPlayer`/`releasePlayer` not declared.

- [ ] **Step 3: Implement typed player ownership**

Add `Player* player_ = nullptr` to `Dungeon`. `addPlayer` stores the raw pointer after `add()`. `releasePlayer` finds that pointer, moves its `unique_ptr` out, erases the vector slot, clears `player_`, and returns it. `player()` returns `player_`; remove `dynamic_cast` from `Dungeon.cpp`.

Update `GameController::buildFloor()` to call `dungeon_->addPlayer(std::move(hero))`. Reset `petRock_ = nullptr` and `chests_.clear()` at the start of every floor build.

`placePetRock()` assigns the newly created `PetRock&` to `petRock_`. `followWithPetRock()` uses `petRock_` directly and returns if null.

`placeChests()` stores each new `Chest&` in `chests_`. `openChestsOnContact()` iterates `chests_`, not `dungeon_->entities()` with `dynamic_cast`. `openChest()` erases the opened chest pointer from `chests_`, clears `blockedChest_` if it points to that chest, then removes the entity.

`GameController::player()` and its const overload call `dungeon_->player()` / `std::as_const(*dungeon_).player()` and return the resulting `Player&`; remove the `dynamic_cast` blocks.

`extractPlayer()` becomes:
```cpp
std::unique_ptr<Player> GameController::extractPlayer() {
  if (!dungeon_) throw InvalidMoveException("Player not found on the map.");
  return dungeon_->releasePlayer();
}
```

- [ ] **Step 4: Run focused tests**

Run: `ctest --test-dir build -R 'dungeon|entities|controller' --output-on-failure`
Expected: all pass, including Pet Rock follow and chest opening.

- [ ] **Step 5: Check no production RTTI remains**

Run: `rg 'dynamic_cast' src`
Expected: no output.

- [ ] **Step 6: Run suite and commit**

Run: `ctest --test-dir build --output-on-failure`
Expected: all pass.

```bash
git add src/core/Dungeon.* src/controller/GameController.* tests/test_dungeon.cpp tests/test_entities.cpp tests/test_controller.cpp
git commit -m "d-29-11-2026-typed_dungeon_and_controller_entities"
```

---

## Task 3: Add an item factory

**Files:**
- Create: `src/core/ItemFactory.hpp`, `src/core/ItemFactory.cpp`
- Modify: `src/controller/GameController.hpp`, `src/controller/GameController.cpp`
- Test: `tests/test_status_items.cpp`

**Interfaces:**
```cpp
class ItemFactory {
 public:
  using Creator = std::function<std::shared_ptr<Item>()>;
  ItemFactory();
  void registerItem(std::string id, Creator creator);
  std::shared_ptr<Item> create(const std::string& id) const;
 private:
  std::map<std::string, Creator> creators_;
};
```
- Default ids: `"potion"` → `Potion`, `"scroll"` → `Scroll`.
- Unknown id throws `InvalidMoveException("Unknown item id: " + id)`.
- `GameController` owns `ItemFactory items_;`.

- [ ] **Step 1: Write failing factory tests**

In `tests/test_status_items.cpp`:
```cpp
ItemFactory factory;
CHECK_EQ(factory.create("potion")->name(), std::string("Potion"));
CHECK_EQ(factory.create("scroll")->name(), std::string("Wobbly Scroll"));
CHECK_THROWS(factory.create("missing"), InvalidMoveException);
factory.registerItem("potion", [] { return std::make_shared<Potion>(); });
CHECK_EQ(factory.create("potion")->name(), std::string("Potion"));
```

- [ ] **Step 2: Run and verify failure**

Run: `cmake --build build -j4 --target test_status_items`
Expected: `ItemFactory` not defined.

- [ ] **Step 3: Implement `ItemFactory`**

Use a `std::map` of id → creator. `create` looks up the id, throws `InvalidMoveException` if absent, otherwise returns `creator()`.

In `GameController.cpp`, remove `#include "core/Potion.hpp"` and `#include "core/Scroll.hpp"`. Replace:
```cpp
hero->inventory().push_back(std::make_shared<Potion>());
hero->inventory().push_back(std::make_shared<Scroll>());
```
with `items_.create("potion")` and `items_.create("scroll")`.

Replace chest loot construction with `items_.create("potion")` and optional `items_.create("scroll")`.

- [ ] **Step 4: Run focused tests**

Run: `ctest --test-dir build -R 'status_items|controller' --output-on-failure`
Expected: all pass; chest loot names and score behavior unchanged.

- [ ] **Step 5: Run suite and commit**

```bash
ctest --test-dir build --output-on-failure
git add src/core/ItemFactory.* src/controller/GameController.* tests/test_status_items.cpp
git commit -m "d-29-11-2026-item_factory"
```

---

## Task 4: Move score persistence into `ScoreService`

**Files:**
- Create: `src/controller/ScoreService.hpp`, `src/controller/ScoreService.cpp`
- Modify: `src/ui/AppContext.hpp`
- Modify: `src/main.cpp`
- Modify: `src/ui/GameOverScreen.hpp`, `src/ui/GameOverScreen.cpp`
- Modify fixtures: `tests/test_gameover.cpp`, `tests/test_gamescreen.cpp`, `tests/test_leaderboard.cpp`, `tests/test_menuscreen.cpp`, `tests/test_platform.cpp`
- Test: `tests/test_scores.cpp`, `tests/test_gameover.cpp`

**Interfaces:**
```cpp
class ScoreService {
 public:
  ScoreService(ScoreBoard& board, Rng& rng);
  ScoreEntry record(const std::string& playerName, int score);
 private:
  ScoreBoard& board_;
  Rng& rng_;
};
```
`record` reloads the board, generates the title with `TitleGenerator`, adds the entry, and returns it.

`AppContext` gains:
```cpp
ScoreService& scores;
```
Place it immediately after `ScoreBoard& board` so the aggregate order is explicit.

- [ ] **Step 1: Write failing service tests**

In `tests/test_scores.cpp`:
```cpp
MemoryStore store;
ScoreBoard board(store);
Rng rng(7);
ScoreService service(board, rng);
const ScoreEntry entry = service.record("Budi", 120);
CHECK_EQ(entry.name, std::string("Budi"));
CHECK_EQ(entry.score, 120);
CHECK(!entry.title.empty());
CHECK_EQ(board.top().size(), std::size_t{1});
CHECK_EQ(board.top()[0].name, std::string("Budi"));
```

- [ ] **Step 2: Run and verify failure**

Run: `cmake --build build -j4 --target test_scores`
Expected: `ScoreService` not defined.

- [ ] **Step 3: Implement `ScoreService` and update `AppContext`**

`ScoreService::record` must use `board_.reload()`, `TitleGenerator{}.titleFor(score, rng_)`, `board_.add(entry)`, and return `entry`.

In `main.cpp`, create a named `Rng scoreRng(std::random_device{}());` and `ScoreService scores(board, scoreRng);`. Add `scores` to the `AppContext` aggregate.

Update every test fixture that constructs `AppContext`: add a named `Rng` and `ScoreService` member; pass `scores` after `board`.

In `GameOverScreen::saveScore`, remove `Rng`, `TitleGenerator`, and `board_.reload/add`. Call:
```cpp
const ScoreEntry entry = context_.scores.record(context_.controller.playerName(), s.score);
title_ = entry.title;
top_ = context_.board.top();
```
Keep the `GameException` catch and `message_` behavior.

- [ ] **Step 4: Run focused tests**

Run: `ctest --test-dir build -R 'scores|gameover|menuscreen|leaderboard|gamescreen' --output-on-failure`
Expected: all pass; failing store still shows the error and does not crash.

- [ ] **Step 5: Run suite and commit**

```bash
ctest --test-dir build --output-on-failure
git add src/controller/ScoreService.* src/ui/AppContext.hpp src/main.cpp src/ui/GameOverScreen.* tests/test_scores.cpp tests/test_gameover.cpp tests/test_gamescreen.cpp tests/test_leaderboard.cpp tests/test_menuscreen.cpp tests/test_platform.cpp
git commit -m "d-29-11-2026-score_service"
```

---

## Task 5: Add a headless security audit

**Files:**
- Create: `src/controller/SecurityAudit.hpp`, `src/controller/SecurityAudit.cpp`
- Create: `tests/test_security.cpp`
- Modify: `src/main.cpp`
- Modify: `CMakeLists.txt`
- Modify: `tests/test_nodisplay.cpp` only if the audit flag must be checked there

**Interfaces:**
```cpp
struct SecurityCheck {
  std::string id;
  std::string label;
  bool passed = false;
  std::string detail;
};

struct SecurityReport {
  std::vector<SecurityCheck> checks;
  bool allPassed() const;
};

class SecurityAudit {
 public:
  explicit SecurityAudit(std::string scorePath);
  SecurityReport run() const;
 private:
  std::string scorePath_;
};
```

Checks:

1. `score-path` — file is absent or a regular file; symlink fails.
2. `score-format` — if present, `FileScoreStore(scorePath_).load()` succeeds.
3. `score-permissions` — POSIX: not group/world writable; Windows: pass with `"not applicable"`.
4. `input-validation` — invalid sample names/seeds throw `InvalidInputException`.
5. `network-mode` — pass only when `ROGUE_N_HELL_NETWORK` is unset, empty, or `offline`; otherwise fail with `"network mode is not audited"`.

CLI behavior in `main`:

```text
rogue_n_hell --security-audit
```

Print one line per check:
```text
[PASS] score-path: ...
[FAIL] score-permissions: ...
Security audit: PASS
```
Return `0` if all pass, `1` otherwise. Run this before `displayAvailable()`, so it works headless.

- [ ] **Step 1: Write failing security tests**

In `tests/test_security.cpp`:
- Create a temp regular score file with one valid line; audit passes.
- Create a temp directory and use it as `scorePath`; `score-path` fails.
- On POSIX, create a symlink to a valid file; `score-path` fails.
- On POSIX, `chmod` a file world-writable; `score-permissions` fails.
- Set `ROGUE_N_HELL_NETWORK=online` and assert `network-mode` fails. Use `setenv`/`unsetenv` on POSIX; on Windows use `_putenv_s`.
- Assert `report.checks.size() == 5`.

- [ ] **Step 2: Run and verify failure**

Run: `cmake --build build -j4 --target test_security`
Expected: `SecurityAudit` not defined.

- [ ] **Step 3: Implement `SecurityAudit`**

Use `std::filesystem` for path/symlink checks. Use `FileScoreStore` and `InputValidator`. Use `#ifndef _WIN32` for `stat` permissions and `setenv`; keep Windows branches compiling.

Add `security` to the core-test list in `CMakeLists.txt`:
```cmake
foreach(t smoke seed dungeon generator entities status_items controller extras scores music bullets security)
```

Add the CLI branch in `main` before `displayAvailable()`:
```cpp
if (hasFlag(argc, argv, "--security-audit")) { ... }
```
Keep the existing no-display behavior for normal runs.

- [ ] **Step 4: Run focused tests**

Run: `ctest --test-dir build -R 'security|nodisplay' --output-on-failure`
Expected: pass; `./build/rogue_n_hell --security-audit` exits 0 with all checks PASS on a safe tree.

- [ ] **Step 5: Run suite and commit**

```bash
ctest --test-dir build --output-on-failure
git add src/controller/SecurityAudit.* tests/test_security.cpp src/main.cpp CMakeLists.txt
git commit -m "d-29-11-2026-security_audit"
```

---

## Task 6: Add cross-platform CI

**Files:**
- Create: `.github/workflows/ci.yml`
- Modify: `README.md`

**Requirements:**
- Matrix: `ubuntu-latest`, `windows-latest`, `macos-latest`.
- Linux installs:
  `libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev xvfb`.
- Configure and build:
  `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`
  `cmake --build build --config Release -j4`
- Linux tests: `xvfb-run -a ctest --test-dir build --output-on-failure`.
- Windows/macOS tests: `ctest --test-dir build -C Release --output-on-failure -E platform`.
- Trigger on `push` and `pull_request`.
- README records the exact local commands and the CI matrix.

- [ ] **Step 1: Add the workflow**

Use the commands above. Do not add a deployment step.

- [ ] **Step 2: Validate YAML locally**

Run a YAML parser or inspect indentation. Expected: valid YAML with three matrix jobs.

- [ ] **Step 3: Commit**

```bash
git add .github/workflows/ci.yml README.md
git commit -m "d-29-11-2026-cross_platform_ci"
```

- [ ] **Step 4: Push and verify CI**

After pushing, open the GitHub Actions run. Acceptance: Linux, Windows, and macOS jobs are green. If Actions is unavailable, record the limitation in `hasil_pemeriksaan_uas_pbo.md` and keep the CPMK status `Lemah` rather than claiming `Ada`.

---

## Task 7: Update documentation and the rubric result

**Files:**
- Modify: `DOKUMENTASI_KODE.md`
- Modify: `README.md`
- Modify: `hasil_pemeriksaan_uas_pbo.md`

**Documentation changes:**
- Add `Color.hpp`, `ItemFactory`, `ScoreService`, `SecurityAudit`, and CI to the architecture diagrams/tables.
- Update test count from 22 to 23.
- Update the SOLID section: no production `dynamic_cast`; item factory; score service.
- Update CPMK section: multi-platform CI, AI BFS, 23 tests, security audit.
- Update the rubric result to exactly 19 soal rows and 4 CPMK rows, evidence ≤15 words, statuses limited to `Ada`/`Lemah`/`Belum`/`Tidak dapat diperiksa`.
- Criterion 6 must be `Ada` after Tasks 1–2.
- CPMK 901–903: `Ada` only if `SecurityAudit` is implemented and its network-mode check is honest; otherwise `Lemah`.

- [ ] **Step 1: Update docs**

Edit diagrams and tables with the new classes and file paths. Do not touch historical specs.

- [ ] **Step 2: Rewrite the rubric result**

Use the exact header from `rubrik_cek_kode_uas_pbo.md`. Keep 19/4 rows and evidence ≤15 words.

- [ ] **Step 3: Validate the report**

Run:
```bash
python3 - <<'PY'
# Parse the two tables, assert 19 and 4 rows,
# allowed statuses, and evidence word count <= 15.
PY
```
Expected: no validation errors.

- [ ] **Step 4: Commit**

```bash
git add DOKUMENTASI_KODE.md README.md hasil_pemeriksaan_uas_pbo.md
git commit -m "d-29-11-2026-final_rubric_and_docs"
```

---

## Task 8: Final verification

- [ ] **Step 1: Build and run all tests**

```bash
cmake --build build -j4
ctest --test-dir build --output-on-failure
```
Expected: all tests pass.

- [ ] **Step 2: Verify no RTTI remains in production**

```bash
rg 'dynamic_cast' src
```
Expected: no output.

- [ ] **Step 3: Verify no concrete item construction in controller**

```bash
rg 'make_shared<(Potion|Scroll)>' src/controller
```
Expected: no output.

- [ ] **Step 4: Verify headless audit**

```bash
./build/rogue_n_hell --security-audit
```
Expected: exit 0 and all checks PASS on a safe tree.

- [ ] **Step 5: Verify the game still runs**

```bash
timeout 4s ./build/rogue_n_hell
```
Expected: runs until timeout, no stderr output.

- [ ] **Step 6: Check the tree and commits**

```bash
git status --short
git log --oneline -8
```
Expected: clean tree, commit messages follow `d-29-11-2026-...`.

---

## Rollback / Risk Notes

- **CPMK 901–903 interpretation:** this plan treats “network and IT infrastructure security” as an offline security audit of the score file, path safety, permissions, input validation, and network posture. If the dosen requires a real remote network service, add a separate loopback-only leaderboard sync plan; do not pretend the offline audit is remote network security.
- **Windows CI:** if GitHub Actions cannot run raylib on Windows, keep the multi-platform status `Lemah` and document the exact failure; do not claim `Ada`.
- **`ColorId` move:** many UI files include `ui/Viewport.hpp` for `ColorId`. If compilation breaks, include `core/Color.hpp` from `Palette.hpp` and keep `Viewport.hpp` including it for backward compatibility.
- **Dungeon player ownership:** any test that still calls `d.add(std::make_unique<Player>)` must switch to `addPlayer`; otherwise `Dungeon::player()` will be null.
- **ScoreService aggregate change:** every `AppContext` fixture must be updated in the same commit; otherwise compilation fails across tests.

## Suggested Execution Order

1 → 2 → 3 → 4 → 5 → 6 → 7 → 8.

Tasks 1–2 are tightly coupled (entity polymorphism and controller ownership). Tasks 3–4 are independent. Task 5 depends on `FileScoreStore` and `InputValidator` only. Task 6 depends on the final source. Task 7 depends on all code.
