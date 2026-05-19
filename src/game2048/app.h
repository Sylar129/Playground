#pragma once

#include <array>

#include "raylib.h"

constexpr int kGridSize = 4;

enum class GameState { Playing, Won, GameOver };

class App {
 public:
  App();
  ~App();

  void Run();

 private:
  void Update();
  void Draw();

  // Grid operations
  void SpawnTile();
  bool MoveTiles(int dx, int dy);
  bool CanMove() const;

  // Draw helpers
  void DrawGrid();
  void DrawTile(int row, int col);
  void DrawOverlay();

  std::array<std::array<int, kGridSize>, kGridSize> grid_{};
  int score_ = 0;
  GameState state_ = GameState::Playing;
};
