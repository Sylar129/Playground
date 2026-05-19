#include "app.h"

#include <algorithm>

#include "raylib.h"
#include "raymath.h"

constexpr Vector2 kMapSize = {32, 18};
constexpr int kTargetFPS = 6;
constexpr int kCellSize = 20;
constexpr int kScreenWidth = kMapSize.x * kCellSize;
constexpr int kScreenHeight = kMapSize.y * kCellSize;

App::App() {
  InitWindow(kScreenWidth, kScreenHeight, "Snake");

  SetTargetFPS(kTargetFPS);

  snake_.push_back(Vector2{5, 5});
}

App::~App() { CloseWindow(); }

void App::Run() {
  while (!WindowShouldClose()) {
    Update();

    Draw();
  }
}

void App::Update() {
  if (lose_) return;

  if (IsKeyPressed(KEY_W) && snake_direction_ != Vector2{0, 1}) {
    snake_direction_ = Vector2{0, -1};
  } else if (IsKeyPressed(KEY_S) && snake_direction_ != Vector2{0, -1}) {
    snake_direction_ = Vector2{0, 1};
  } else if (IsKeyPressed(KEY_A) && snake_direction_ != Vector2{1, 0}) {
    snake_direction_ = Vector2{-1, 0};
  } else if (IsKeyPressed(KEY_D) && snake_direction_ != Vector2{-1, 0}) {
    snake_direction_ = Vector2{1, 0};
  }

  auto head = snake_.front();
  head += snake_direction_;
  if (std::ranges::find(snake_, head) != snake_.end()) {
    lose_ = true;
    return;
  }
  if (head.x < 0 || head.x >= kMapSize.x || head.y < 0 ||
      head.y >= kMapSize.y) {
    lose_ = true;
    return;
  }
  if (head == food_position_) {
    score_++;
    snake_length_++;
    do {
      food_position_.x = GetRandomValue(0, kMapSize.x - 1);
      food_position_.y = GetRandomValue(0, kMapSize.y - 1);
    } while (std::ranges::find(snake_, food_position_) != snake_.end());
  }
  snake_.push_front(head);
  if (snake_.size() > snake_length_) {
    snake_.pop_back();
  }
}

void App::Draw() {
  BeginDrawing();
  ClearBackground(RAYWHITE);

  if (lose_) {
    DrawText(TextFormat("You lose! Your score: %d", score_), 190, 200, 20,
             LIGHTGRAY);
    EndDrawing();
    return;
  }

  // draw snake
  for (const auto& part : snake_) {
    DrawRectangleV(part * kCellSize, Vector2{20, 20}, DARKGREEN);
  }

  // draw food
  DrawCircleV(
      food_position_ * kCellSize + Vector2{kCellSize / 2, kCellSize / 2},
      kCellSize / 2, RED);

  EndDrawing();
}
