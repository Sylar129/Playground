#pragma once

#include <deque>
#include <vector>

#include "raylib.h"

constexpr int kCols = 20;
constexpr int kRows = 14;

enum class GameState { Playing, Won, GameOver };

// Each body segment has a numeric value and a "depth":
// depth = index into the head's position history (0 = head, 1 = one step behind, ...)
// Depths never change on movement; push_front to history naturally shifts positions.
struct Segment {
  int value;
  int depth;
};

struct Food {
  int col, row;
  int value;
};

class App {
 public:
  App();
  ~App();
  void Run();

 private:
  void Reset();
  void Update();
  void Draw();

  void Step();
  void SpawnFood();

  Vector2 SegmentPos(const Segment& s) const;
  bool CellOccupied(int col, int row) const;

  void DrawHUD();
  void DrawBoard();
  void DrawOverlay();

  // All positions the head has visited, newest at front.
  // segment.depth is the index into this deque.
  std::deque<Vector2> history_;
  std::vector<Segment> segments_;
  std::vector<Food> food_;

  Vector2 dir_ = {1, 0};
  Vector2 next_dir_ = {1, 0};

  int score_ = 0;
  GameState state_ = GameState::Playing;
  float step_timer_ = 0.0f;
  static constexpr float kStepInterval = 0.15f;
};
