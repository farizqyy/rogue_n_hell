#include "ui/Viewport.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "core/Chest.hpp"
#include "core/Dungeon.hpp"
#include "core/Entity.hpp"
#include "core/Ghost.hpp"
#include "core/Goblin.hpp"
#include "core/PetRock.hpp"
#include "core/Player.hpp"
#include "core/Slime.hpp"
#include "core/Tile.hpp"

namespace rogue {

namespace {

Cell cellForTile(const Tile& tile) {
  switch (tile.type()) {
    case Wall:
      return Cell{'#', ColorId::Dim};
    case Floor:
      // Lantai dibiarkan kosong; hanya zona aman yang diberi warna (latar hijau).
      return Cell{' ', tile.isSafe() ? ColorId::DarkGreen : ColorId::Default};
    case Stairs:
      return Cell{'>', ColorId::Yellow};
  }
  return Cell{'?', ColorId::Default};
}

Cell cellForEntity(const Entity& entity) {
  if (dynamic_cast<const Player*>(&entity) != nullptr) {
    return Cell{'@', ColorId::Cyan};
  }
  if (dynamic_cast<const Goblin*>(&entity) != nullptr) {
    return Cell{'g', ColorId::Red};
  }
  if (dynamic_cast<const Slime*>(&entity) != nullptr) {
    return Cell{'s', ColorId::Red};
  }
  if (dynamic_cast<const Ghost*>(&entity) != nullptr) {
    return Cell{'H', ColorId::Red};
  }
  if (dynamic_cast<const PetRock*>(&entity) != nullptr) {
    return Cell{'o', ColorId::Brown};
  }
  if (dynamic_cast<const Chest*>(&entity) != nullptr) {
    return Cell{'C', ColorId::LightGreen};
  }
  return Cell{'?', ColorId::Default};
}

}  // namespace

Vec2 cameraOrigin(const GameController& controller, int viewW, int viewH) {
  if (viewW <= 0 || viewH <= 0) {
    throw std::invalid_argument("Viewport size must be greater than zero.");
  }
  const Dungeon& dungeon = controller.dungeon();  // melempar bila belum mulai
  const Vec2 body = controller.playerBody();
  Vec2 camera{body.x - static_cast<float>(viewW) / 2.0f,
              body.y - static_cast<float>(viewH) / 2.0f};
  const float maxX = std::max(0.0f, static_cast<float>(dungeon.width() - viewW));
  const float maxY = std::max(0.0f, static_cast<float>(dungeon.height() - viewH));
  camera.x = std::clamp(camera.x, 0.0f, maxX);
  camera.y = std::clamp(camera.y, 0.0f, maxY);
  return camera;
}

Pos viewportOrigin(const GameController& controller, int viewW, int viewH) {
  const Vec2 camera = cameraOrigin(controller, viewW, viewH);
  return Pos{static_cast<int>(std::floor(camera.x)),
             static_cast<int>(std::floor(camera.y))};
}

std::vector<std::vector<Cell>> buildViewportAt(const GameController& controller,
                                               Pos origin, int viewW,
                                               int viewH) {
  if (viewW <= 0 || viewH <= 0) {
    throw std::invalid_argument("Viewport size must be greater than zero.");
  }
  const Dungeon& dungeon = controller.dungeon();

  std::vector<std::vector<Cell>> grid(
      static_cast<std::size_t>(viewH),
      std::vector<Cell>(static_cast<std::size_t>(viewW), Cell{}));

  // Lapisan 1: petak peta.
  for (int y = 0; y < viewH; ++y) {
    for (int x = 0; x < viewW; ++x) {
      const Pos world{origin.x + x, origin.y + y};
      if (!dungeon.inBounds(world)) continue;
      grid[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] =
          cellForTile(dungeon.tile(world));
    }
  }

  // Lapisan 2: entity statis (peti dan musuh lama bila ada). Pet Rock dan
  // pemain digambar terpisah di posisi body agar geraknya halus.
  auto draw = [&](const Entity& entity) {
    const int x = entity.pos().x - origin.x;
    const int y = entity.pos().y - origin.y;
    if (x < 0 || y < 0 || x >= viewW || y >= viewH) return;
    grid[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] =
        cellForEntity(entity);
  };
  for (const auto& entity : dungeon.entities()) {
    if (!entity->isAlive()) continue;
    if (dynamic_cast<const Player*>(entity.get()) != nullptr) continue;
    if (dynamic_cast<const PetRock*>(entity.get()) != nullptr) continue;
    draw(*entity);
  }

  return grid;
}

std::vector<std::vector<Cell>> buildViewport(const GameController& controller,
                                             int viewW, int viewH) {
  if (viewW <= 0 || viewH <= 0) {
    throw std::invalid_argument("Viewport size must be greater than zero.");
  }
  return buildViewportAt(controller, viewportOrigin(controller, viewW, viewH),
                         viewW, viewH);
}

std::vector<LegendItem> legend() {
  return {
      {'@', ColorId::Cyan, "You", false},
      {'*', ColorId::Red, "Bullet", true},
      {'o', ColorId::Brown, "Rock", false},
      {'C', ColorId::LightGreen, "Chest", false},
      {'>', ColorId::Yellow, "Stairs", false},
      {' ', ColorId::DarkGreen, "Safe zone", false},
      {'#', ColorId::Dim, "Wall", false},
  };
}

}  // namespace rogue
