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
  bool lose_ = false;
};
