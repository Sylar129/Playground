#include "app.h"

#include <algorithm>
#include <vector>

constexpr int kCellSize = 40;
constexpr int kGap = 4;
constexpr int kHeaderH = 80;
constexpr int kScreenW = kCols * kCellSize;
constexpr int kScreenH = kRows * kCellSize + kHeaderH;

// ── Visuals ───────────────────────────────────────────────────────────────────

static Color ValueColor(int v) {
  switch (v) {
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
    default:   return {60,  58,  50, 255};
  }
}

static Color TextColor(int v) {
  return (v <= 4) ? Color{119, 110, 101, 255} : WHITE;
}

static void DrawTile(int px, int py, int sz, int value, bool is_head = false) {
  Color bg = ValueColor(value);
  if (is_head) {
    // Slightly brighter outline to distinguish the head
    DrawRectangleRounded({(float)(px - 2), (float)(py - 2), (float)(sz + 4), (float)(sz + 4)},
                         0.15f, 6, WHITE);
  }
  DrawRectangleRounded({(float)px, (float)py, (float)sz, (float)sz}, 0.15f, 6, bg);

  const char* txt = TextFormat("%d", value);
  int fs = (value < 100) ? 20 : (value < 1000) ? 16 : 12;
  int tw = MeasureText(txt, fs);
  DrawText(txt, px + (sz - tw) / 2, py + (sz - fs) / 2, fs, TextColor(value));
}

// ── App lifecycle ─────────────────────────────────────────────────────────────

App::App() {
  InitWindow(kScreenW, kScreenH, "Snake 2048");
  SetTargetFPS(60);
  Reset();
}

App::~App() { CloseWindow(); }

void App::Reset() {
  history_.clear();
  segments_.clear();
  food_.clear();
  score_ = 0;
  state_ = GameState::Playing;
  step_timer_ = 0.0f;
  dir_ = {1, 0};
  next_dir_ = {1, 0};

  history_.push_back({(float)(kCols / 2), (float)(kRows / 2)});
  segments_.push_back({2, 0});

  SpawnFood();
  SpawnFood();
  SpawnFood();
}

void App::Run() {
  while (!WindowShouldClose()) {
    Update();
    Draw();
  }
}

// ── Update ────────────────────────────────────────────────────────────────────

void App::Update() {
  if (state_ != GameState::Playing) {
    if (IsKeyPressed(KEY_R)) Reset();
    return;
  }

  if ((IsKeyPressed(KEY_UP)    || IsKeyPressed(KEY_W)) && dir_.y == 0) next_dir_ = {0, -1};
  if ((IsKeyPressed(KEY_DOWN)  || IsKeyPressed(KEY_S)) && dir_.y == 0) next_dir_ = {0,  1};
  if ((IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_A)) && dir_.x == 0) next_dir_ = {-1, 0};
  if ((IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) && dir_.x == 0) next_dir_ = { 1, 0};

  step_timer_ += GetFrameTime();
  if (step_timer_ >= kStepInterval) {
    step_timer_ = 0.0f;
    Step();
  }
}

// ── Step (one snake move) ─────────────────────────────────────────────────────

void App::Step() {
  dir_ = next_dir_;

  // Where the head wants to go
  Vector2 cur = history_.front();
  Vector2 next = {cur.x + dir_.x, cur.y + dir_.y};

  // Wall check
  if (next.x < 0 || next.x >= kCols || next.y < 0 || next.y >= kRows) {
    state_ = GameState::GameOver;
    return;
  }

  // Body collision: compare next against each segment's current position
  for (int i = 1; i < (int)segments_.size(); ++i) {
    Vector2 sp = SegmentPos(segments_[i]);
    if ((int)sp.x != (int)next.x || (int)sp.y != (int)next.y) continue;

    if (segments_[i].value == segments_[0].value) {
      // Merge: head absorbs segment i. Depths of remaining segments unchanged.
      segments_[0].value *= 2;
      score_ += segments_[0].value;
      segments_.erase(segments_.begin() + i);
      if (segments_[0].value >= 2048) state_ = GameState::Won;
    } else {
      state_ = GameState::GameOver;
      return;
    }
    break; // at most one collision per step
  }

  // Food: new tail segment with food's value, then chain-merge from tail toward head
  for (auto it = food_.begin(); it != food_.end(); ++it) {
    if (it->col == (int)next.x && it->row == (int)next.y) {
      int tail_depth = segments_.back().depth + 1;
      segments_.push_back({it->value, tail_depth});
      food_.erase(it);
      SpawnFood();

      // Chain merge: repeatedly scan tail→head, merge first adjacent equal pair found
      bool merged = true;
      while (merged) {
        merged = false;
        for (int i = (int)segments_.size() - 1; i >= 1; --i) {
          if (segments_[i].value == segments_[i - 1].value) {
            segments_[i - 1].value *= 2;
            score_ += segments_[i - 1].value;
            segments_.erase(segments_.begin() + i);
            if (segments_[0].value >= 2048) state_ = GameState::Won;
            merged = true;
            break;
          }
        }
      }
      break;
    }
  }

  // Advance history: push_front shifts all existing indices by +1 automatically,
  // so segment depths remain correct without any modification.
  history_.push_front(next);

  // Trim history beyond what any segment needs
  int max_depth = 0;
  for (auto& s : segments_) max_depth = std::max(max_depth, s.depth);
  while ((int)history_.size() > max_depth + 2) history_.pop_back();
}

// ── Helpers ───────────────────────────────────────────────────────────────────

Vector2 App::SegmentPos(const Segment& s) const {
  int d = std::min(s.depth, (int)history_.size() - 1);
  return history_[d];
}

bool App::CellOccupied(int col, int row) const {
  for (auto& s : segments_) {
    Vector2 p = SegmentPos(s);
    if ((int)p.x == col && (int)p.y == row) return true;
  }
  for (auto& f : food_) {
    if (f.col == col && f.row == row) return true;
  }
  return false;
}

void App::SpawnFood() {
  std::vector<std::pair<int, int>> free;
  for (int r = 0; r < kRows; ++r)
    for (int c = 0; c < kCols; ++c)
      if (!CellOccupied(c, r)) free.emplace_back(c, r);
  if (free.empty()) return;

  auto [c, r] = free[GetRandomValue(0, (int)free.size() - 1)];
  int val = (GetRandomValue(0, 3) == 0) ? 4 : 2;
  food_.push_back({c, r, val});
}

// ── Draw ──────────────────────────────────────────────────────────────────────

void App::Draw() {
  BeginDrawing();
  ClearBackground({250, 248, 239, 255});

  DrawHUD();
  DrawBoard();

  if (state_ != GameState::Playing) DrawOverlay();

  EndDrawing();
}

void App::DrawHUD() {
  DrawText("SNAKE 2048", 16, 22, 32, {119, 110, 101, 255});
  const char* score_txt = TextFormat("SCORE  %d", score_);
  int sw = MeasureText(score_txt, 22);
  DrawText(score_txt, kScreenW - sw - 16, 28, 22, {119, 110, 101, 255});
  DrawText("WASD / Arrows  |  R: restart", 16, kScreenH - 18, 14, LIGHTGRAY);
}

void App::DrawBoard() {
  // Board background
  DrawRectangle(0, kHeaderH, kScreenW, kRows * kCellSize, {187, 173, 160, 255});

  // Empty cell backgrounds
  for (int r = 0; r < kRows; ++r) {
    for (int c = 0; c < kCols; ++c) {
      int px = c * kCellSize + kGap;
      int py = kHeaderH + r * kCellSize + kGap;
      int sz = kCellSize - kGap * 2;
      DrawRectangleRounded({(float)px, (float)py, (float)sz, (float)sz},
                           0.15f, 4, {205, 193, 180, 255});
    }
  }

  // Food tiles
  for (auto& f : food_) {
    int px = f.col * kCellSize + kGap;
    int py = kHeaderH + f.row * kCellSize + kGap;
    int sz = kCellSize - kGap * 2;
    // Draw food slightly smaller to distinguish from snake
    int margin = 4;
    DrawTile(px + margin, py + margin, sz - margin * 2, f.value);
  }

  // Snake segments: draw tail-to-head so head is always on top
  for (int i = (int)segments_.size() - 1; i >= 0; --i) {
    Vector2 pos = SegmentPos(segments_[i]);
    int px = (int)pos.x * kCellSize + kGap;
    int py = kHeaderH + (int)pos.y * kCellSize + kGap;
    int sz = kCellSize - kGap * 2;
    DrawTile(px, py, sz, segments_[i].value, /*is_head=*/i == 0);
  }
}

void App::DrawOverlay() {
  DrawRectangle(0, 0, kScreenW, kScreenH, {255, 255, 255, 180});

  const char* msg = (state_ == GameState::Won) ? "You Win!" : "Game Over!";
  Color col = (state_ == GameState::Won) ? Color{246, 124, 95, 255}
                                         : Color{119, 110, 101, 255};
  int fs = 64;
  int tw = MeasureText(msg, fs);
  DrawText(msg, (kScreenW - tw) / 2, kScreenH / 2 - 60, fs, col);

  const char* sub = TextFormat("Score: %d", score_);
  int sw = MeasureText(sub, 28);
  DrawText(sub, (kScreenW - sw) / 2, kScreenH / 2 + 10, 28, GRAY);

  const char* hint = "Press R to restart";
  int hw = MeasureText(hint, 22);
  DrawText(hint, (kScreenW - hw) / 2, kScreenH / 2 + 52, 22, LIGHTGRAY);
}
