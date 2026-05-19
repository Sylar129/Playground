#pragma once

#include <deque>

#include "raylib.h"

class App {
 public:
  App();
  ~App();

  void Run();

 private:
  void Update();
  void Draw();

  std::deque<Vector2> snake_;
  int snake_length_ = 3;
  Vector2 snake_direction_ = Vector2{1, 0};

  Vector2 food_position_ = Vector2{10, 10};
  int score_ = 0;
  bool lose_ = false;
};
