#include "app.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "raylib.h"

constexpr int kCellSize = 120;
constexpr int kPadding = 12;
constexpr int kBoardPadding = 16;
constexpr int kHeaderHeight = 80;
constexpr int kScreenWidth = kGridSize * kCellSize + (kGridSize + 1) * kPadding + kBoardPadding * 2;
constexpr int kScreenHeight = kScreenWidth + kHeaderHeight;

// ── Colors ────────────────────────────────────────────────────────────────────
static Color TileColor(int value) {
  switch (value) {
    case 2:    return {238, 228, 218, 255};
    case 4:    return {237, 224, 200, 255};
    case 8:    return {242, 177, 121, 255};
    case 16:   return {245, 149,  99, 255};
    case 32:   return {246, 124,  95, 255};
    case 64:   return {246,  94,  59, 255};
    case 128:  return {237, 207, 114, 255};
    case 256:  return {237, 204,  97, 255};
    case 512:  return {237, 200,  80, 255};
    case 1024: return {237, 197,  63, 255};
    case 2048: return {237, 194,  46, 255};
    default:   return {205, 193, 180, 255}; // empty
  }
}

static Color TextColor(int value) {
  return (value <= 4) ? Color{119, 110, 101, 255} : WHITE;
}

// ── App ───────────────────────────────────────────────────────────────────────
App::App() {
  InitWindow(kScreenWidth, kScreenHeight, "2048");
  SetTargetFPS(60);

  SpawnTile();
  SpawnTile();
}

App::~App() { CloseWindow(); }

void App::Run() {
  while (!WindowShouldClose()) {
    Update();
    Draw();
  }
}

// ── Update ────────────────────────────────────────────────────────────────────
void App::Update() {
  if (state_ == GameState::Won || state_ == GameState::GameOver) {
    if (IsKeyPressed(KEY_R)) {
      grid_ = {};
      score_ = 0;
      state_ = GameState::Playing;
      SpawnTile();
      SpawnTile();
    }
    return;
  }

  bool moved = false;
  if (IsKeyPressed(KEY_UP)    || IsKeyPressed(KEY_W)) moved = MoveTiles( 0, -1);
  if (IsKeyPressed(KEY_DOWN)  || IsKeyPressed(KEY_S)) moved = MoveTiles( 0,  1);
  if (IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_A)) moved = MoveTiles(-1,  0);
  if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) moved = MoveTiles( 1,  0);

  if (moved) {
    SpawnTile();
    if (!CanMove()) state_ = GameState::GameOver;
  }
}

// ── Grid operations ───────────────────────────────────────────────────────────
void App::SpawnTile() {
  std::vector<std::pair<int, int>> empty;
  for (int r = 0; r < kGridSize; ++r)
    for (int c = 0; c < kGridSize; ++c)
      if (grid_[r][c] == 0) empty.emplace_back(r, c);

  if (empty.empty()) return;

  auto [r, c] = empty[GetRandomValue(0, static_cast<int>(empty.size()) - 1)];
  grid_[r][c] = (GetRandomValue(0, 9) < 9) ? 2 : 4;
}

// Slide and merge a single row/column (passed as a linear strip).
// Returns true if anything changed.
static bool SlideStrip(std::array<int, kGridSize>& strip, int& score) {
  auto original = strip;

  // Compact non-zero tiles to the front
  std::array<int, kGridSize> compacted{};
  int idx = 0;
  for (int v : strip) if (v) compacted[idx++] = v;

  // Merge adjacent equal tiles
  for (int i = 0; i + 1 < kGridSize; ++i) {
    if (compacted[i] && compacted[i] == compacted[i + 1]) {
      compacted[i] *= 2;
      score += compacted[i];
      compacted[i + 1] = 0;
      ++i; // skip merged tile
    }
  }

  // Compact again after merges
  idx = 0;
  std::array<int, kGridSize> result{};
  for (int v : compacted) if (v) result[idx++] = v;

  strip = result;
  return strip != original;
}

bool App::MoveTiles(int dx, int dy) {
  bool changed = false;

  if (dy == 0) { // horizontal move — operate on rows
    for (int r = 0; r < kGridSize; ++r) {
      auto& row = grid_[r];
      std::array<int, kGridSize> strip{};
      for (int c = 0; c < kGridSize; ++c)
        strip[c] = (dx < 0) ? row[c] : row[kGridSize - 1 - c];

      if (SlideStrip(strip, score_)) changed = true;

      for (int c = 0; c < kGridSize; ++c)
        row[c] = (dx < 0) ? strip[c] : strip[kGridSize - 1 - c];
    }
  } else { // vertical move — operate on columns
    for (int c = 0; c < kGridSize; ++c) {
      std::array<int, kGridSize> strip{};
      for (int r = 0; r < kGridSize; ++r)
        strip[r] = (dy < 0) ? grid_[r][c] : grid_[kGridSize - 1 - r][c];

      if (SlideStrip(strip, score_)) changed = true;

      for (int r = 0; r < kGridSize; ++r)
        grid_[r][c] = (dy < 0) ? strip[r] : strip[kGridSize - 1 - r];
    }
  }

  // Check win
  if (changed) {
    for (auto& row : grid_)
      for (int v : row)
        if (v == 2048) state_ = GameState::Won;
  }

  return changed;
}

bool App::CanMove() const {
  for (int r = 0; r < kGridSize; ++r)
    for (int c = 0; c < kGridSize; ++c) {
      if (grid_[r][c] == 0) return true;
      if (r + 1 < kGridSize && grid_[r][c] == grid_[r + 1][c]) return true;
      if (c + 1 < kGridSize && grid_[r][c] == grid_[r][c + 1]) return true;
    }
  return false;
}

// ── Draw ──────────────────────────────────────────────────────────────────────
void App::Draw() {
  BeginDrawing();
  ClearBackground({250, 248, 239, 255});

  // Header
  DrawText("2048", 20, 20, 48, {119, 110, 101, 255});
  DrawText(TextFormat("SCORE  %d", score_), kScreenWidth - 160, 28, 20, {119, 110, 101, 255});

  // Board background
  DrawRectangleRounded(
      {kBoardPadding, kHeaderHeight, kScreenWidth - kBoardPadding * 2,
       kScreenWidth - kBoardPadding * 2},
      0.04f, 8, {187, 173, 160, 255});

  DrawGrid();

  if (state_ != GameState::Playing) DrawOverlay();

  EndDrawing();
}

void App::DrawGrid() {
  for (int r = 0; r < kGridSize; ++r)
    for (int c = 0; c < kGridSize; ++c)
      DrawTile(r, c);
}

void App::DrawTile(int row, int col) {
  int x = kBoardPadding + kPadding + col * (kCellSize + kPadding);
  int y = kHeaderHeight + kPadding + row * (kCellSize + kPadding);
  int value = grid_[row][col];

  DrawRectangleRounded({(float)x, (float)y, kCellSize, kCellSize},
                       0.1f, 8, TileColor(value));

  if (value == 0) return;

  const char* text = TextFormat("%d", value);
  int fontSize = (value < 100) ? 48 : (value < 1000) ? 36 : 28;
  int tw = MeasureText(text, fontSize);
  DrawText(text, x + (kCellSize - tw) / 2, y + (kCellSize - fontSize) / 2,
           fontSize, TextColor(value));
}

void App::DrawOverlay() {
  DrawRectangle(0, 0, kScreenWidth, kScreenHeight, {255, 255, 255, 160});

  const char* msg = (state_ == GameState::Won) ? "You Win!" : "Game Over!";
  Color msgColor = (state_ == GameState::Won)
                       ? Color{119, 110, 101, 255}
                       : Color{246, 94, 59, 255};
  int fontSize = 56;
  int tw = MeasureText(msg, fontSize);
  DrawText(msg, (kScreenWidth - tw) / 2, kScreenHeight / 2 - 50, fontSize, msgColor);

  const char* hint = "Press R to restart";
  int hw = MeasureText(hint, 24);
  DrawText(hint, (kScreenWidth - hw) / 2, kScreenHeight / 2 + 20, 24, GRAY);
}
