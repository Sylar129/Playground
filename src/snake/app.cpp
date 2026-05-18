#include "app.h"

#include "raylib.h"

constexpr int kScreenWidth = 800;
constexpr int kScreenHeight = 450;
constexpr int kTargetFPS = 60;

App::App() {
  InitWindow(kScreenWidth, kScreenWidth, "Snake");

  SetTargetFPS(kTargetFPS);  // Set our game to run at 60 frames-per-second
}

App::~App() { CloseWindow(); }

void App::Run() {
  while (!WindowShouldClose()) {
    Update();

    Draw();
  }
}

void App::Update() {}

void App::Draw() {
  BeginDrawing();

  ClearBackground(RAYWHITE);

  DrawText("Hello World", 190, 200, 20, LIGHTGRAY);

  EndDrawing();
}
