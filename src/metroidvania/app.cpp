#include "app.h"
#include <algorithm>
#include <cmath>

// ── Lifecycle ─────────────────────────────────────────────────────────────────

App::App() {
  world_ = BuildWorldMap();
  InitWindow(kScreenW, kScreenH, "Metroidvania");
  SetTargetFPS(60);
  LoadRoom(world_.start_room, world_.start_x, world_.start_y);
}

App::~App() { CloseWindow(); }

void App::LoadRoom(const std::string& id, float spawn_x, float spawn_y) {
  int saved_lives = (room_ || player_.lives > 0) ? player_.lives : 3;

  room_ = &world_.rooms.at(id);

  player_            = {};
  player_.lives      = saved_lives > 0 ? saved_lives : 3;
  player_.x          = spawn_x;
  player_.y          = spawn_y;
  player_.jumps_left = HasAbility(world_state_, Ability::DoubleJump) ? 2 : 1;

  float target = player_.x - kScreenW / 2.f + Player::kW / 2.f;
  camera_x_    = std::clamp(target, 0.f, room_->width - (float)kScreenW);
  state_       = GameState::Playing;
  dead_timer_  = 0;
  nearby_lever_ = nullptr;
}

void App::PushNote(const std::string& text, float dur) {
  notes_.push_back({text, dur});
}

void App::Run() {
  while (!WindowShouldClose()) {
    float dt = GetFrameTime();
    if (dt > 0.05f) dt = 0.05f;
    Update(dt);
    Draw();
  }
}

// ── Physics ───────────────────────────────────────────────────────────────────

Rectangle App::PlayerRect() const {
  return {player_.x, player_.y, Player::kW, Player::kH};
}

Rectangle App::EnemyRect(const Enemy& e) const {
  return {e.x, e.y, Enemy::kW, Enemy::kH};
}

// Standard AABB resolution: pushes along the axis of least overlap.
void App::ResolvePlayerPlatform(const Platform& p) {
  Rectangle pr = PlayerRect();
  if (!CheckCollisionRecs(pr, p.rect)) return;

  float ox = std::min(pr.x + pr.width,  p.rect.x + p.rect.width)  - std::max(pr.x, p.rect.x);
  float oy = std::min(pr.y + pr.height, p.rect.y + p.rect.height) - std::max(pr.y, p.rect.y);

  if (oy <= ox) {
    bool above = (pr.y + pr.height / 2.f) < (p.rect.y + p.rect.height / 2.f);
    if (above) {
      player_.y        = p.rect.y - Player::kH;
      player_.vy       = 0;
      player_.on_ground = true;
    } else {
      player_.y += oy;
      if (player_.vy < 0) player_.vy = 0;
    }
  } else {
    if (pr.x < p.rect.x) player_.x -= ox;
    else                  player_.x += ox;
  }
}

// Wall-only resolution: always pushes horizontally.
// Used for ability gates and shortcut doors so a jumping player can't
// accidentally land on top of them.
void App::ResolvePlayerWall(Rectangle wall) {
  Rectangle pr = PlayerRect();
  if (!CheckCollisionRecs(pr, wall)) return;
  float ox = std::min(pr.x + pr.width, wall.x + wall.width) - std::max(pr.x, wall.x);
  if (pr.x < wall.x) player_.x -= ox;
  else               player_.x += ox;
}

// ── Update ────────────────────────────────────────────────────────────────────

void App::Update(float dt) {
  anim_timer_ += dt;

  // Tick notifications
  for (auto& n : notes_) n.timer -= dt;
  notes_.erase(std::remove_if(notes_.begin(), notes_.end(),
                              [](const Note& n){ return n.timer <= 0; }),
               notes_.end());
  if (ability_flash_ > 0) ability_flash_ -= dt;

  // ── Dead / GameOver ──
  if (state_ == GameState::Dead) {
    dead_timer_ -= dt;
    if (dead_timer_ <= 0) {
      if (player_.lives <= 0) {
        state_ = GameState::GameOver;
      } else {
        LoadRoom(world_.start_room, world_.start_x, world_.start_y);
      }
    }
    return;
  }
  if (state_ == GameState::GameOver) {
    if (IsKeyPressed(KEY_R)) {
      world_state_ = {};
      world_       = BuildWorldMap();   // rebuild so collected items reset
      room_        = nullptr;
      player_.lives = 3;
      score_        = 0;
      LoadRoom(world_.start_room, world_.start_x, world_.start_y);
    }
    return;
  }

  // ── Inputs ──
  bool go_left  = IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A);
  bool go_right = IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D);
  bool jump     = IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
  bool do_dash  = IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_Z);
  bool interact = IsKeyPressed(KEY_E)  || IsKeyPressed(KEY_F);

  // ── Dash ──
  if (player_.is_dashing) {
    player_.dash_timer -= dt;
    if (player_.dash_timer <= 0) {
      player_.is_dashing = false;
      player_.vx *= 0.25f;
    }
  } else {
    player_.vx = 0;
    if (go_left)  { player_.vx = -kMoveSpeed; player_.facing_right = false; }
    if (go_right) { player_.vx =  kMoveSpeed; player_.facing_right = true;  }

    if (do_dash && HasAbility(world_state_, Ability::Dash) && player_.dash_cd <= 0) {
      player_.is_dashing  = true;
      player_.dash_timer  = Player::kDashTime;
      player_.dash_cd     = Player::kDashCooldown;
      player_.vx          = player_.facing_right ? Player::kDashSpeed : -Player::kDashSpeed;
      player_.vy          = 0;
    }
  }
  if (player_.dash_cd > 0) player_.dash_cd -= dt;

  // ── Jump (supports double jump) ──
  if (jump) {
    if (player_.on_ground) {
      player_.vy        = kJumpVel;
      player_.on_ground = false;
      player_.jumps_left = HasAbility(world_state_, Ability::DoubleJump) ? 1 : 0;
    } else if (player_.jumps_left > 0) {
      player_.vy = kJumpVel * 0.88f;
      player_.jumps_left--;
    }
  }

  // ── Physics integration ──
  if (!player_.is_dashing) player_.vy += kGravity * dt;
  player_.x += player_.vx * dt;
  player_.y += player_.vy * dt;

  player_.on_ground = false;

  // Room horizontal bounds
  if (player_.x < 0)                         player_.x = 0;
  if (player_.x + Player::kW > room_->width)  player_.x = room_->width - Player::kW;

  // Platforms
  for (auto& p : room_->platforms) ResolvePlayerPlatform(p);

  // Ability gates (impassable until ability acquired)
  for (auto& gate : room_->ability_gates)
    if (!HasAbility(world_state_, gate.required)) ResolvePlayerWall(gate.rect);

  // Shortcut doors (impassable until lever pulled)
  for (auto& door : room_->shortcut_doors)
    if (!world_state_.activated_shortcuts.count(door.shortcut_id))
      ResolvePlayerWall(door.rect);

  // Reset jump count on landing
  if (player_.on_ground)
    player_.jumps_left = HasAbility(world_state_, Ability::DoubleJump) ? 2 : 1;

  Rectangle pr = PlayerRect();

  // ── Room exits ──
  for (auto& ex : room_->exits) {
    if (CheckCollisionRecs(pr, ex.trigger)) {
      LoadRoom(ex.target_room, ex.spawn_x, ex.spawn_y);
      return;
    }
  }

  // ── Pit death ──
  if (player_.y > kScreenH + 60) {
    player_.lives--;
    state_      = GameState::Dead;
    dead_timer_ = 1.6f;
    return;
  }

  // ── Coin pickup ──
  for (auto& c : room_->coins)
    if (!c.collected && CheckCollisionCircleRec({c.x, c.y}, 12.f, pr)) {
      c.collected = true;
      score_ += 100;
    }

  // ── Ability item pickup ──
  for (auto& item : room_->ability_items) {
    if (item.collected) continue;
    Rectangle ir = {item.x - 14, item.y - 14, 28, 28};
    if (!CheckCollisionRecs(pr, ir)) continue;

    item.collected = true;
    world_state_.collected_items.insert(item.id);
    score_ += 500;

    if (item.ability == Ability::DoubleJump) {
      world_state_.abilities.insert("double_jump");
      player_.jumps_left  = 2;
      ability_flash_msg_  = "Double Jump";
      PushNote("Ability GET: DOUBLE JUMP!  (press Space twice)", 4.5f);
    } else if (item.ability == Ability::Dash) {
      world_state_.abilities.insert("dash");
      ability_flash_msg_  = "Dash";
      PushNote("Ability GET: DASH!  (press Shift / Z)", 4.5f);
    }
    ability_flash_ = 4.5f;
  }

  // ── Lever interaction ──
  nearby_lever_ = nullptr;
  for (auto& lv : room_->levers) {
    if (lv.activated) continue;
    Rectangle lr = {lv.x - 22, lv.y - 44, 44, 64};
    if (!CheckCollisionRecs(pr, lr)) continue;
    nearby_lever_ = &lv;
    if (interact) {
      lv.activated = true;
      world_state_.activated_shortcuts.insert(lv.shortcut_id);
      score_ += 300;
      PushNote("秘密通道已开启！去别处探索看看吧～", 5.5f);
    }
  }

  // ── Enemies ──
  for (auto& e : room_->enemies) {
    if (!e.alive) continue;
    e.x += e.vx * dt;
    if (e.x < e.patrol_min || e.x + Enemy::kW > e.patrol_max) {
      e.vx = -e.vx;
      e.x  = std::clamp(e.x, e.patrol_min, e.patrol_max - Enemy::kW);
    }
    if (CheckCollisionRecs(pr, EnemyRect(e))) {
      bool stomp = player_.vy > 0 && (player_.y + Player::kH) < (e.y + Enemy::kH * 0.55f);
      if (stomp) {
        e.alive    = false;
        score_    += 200;
        player_.vy = kJumpVel * 0.45f;
      } else {
        player_.lives--;
        state_      = GameState::Dead;
        dead_timer_ = 1.6f;
        return;
      }
    }
  }

  // ── Camera ──
  float target = player_.x - kScreenW / 2.f + Player::kW / 2.f;
  camera_x_ = std::clamp(target, 0.f, room_->width - (float)kScreenW);
}

// ── Draw ──────────────────────────────────────────────────────────────────────

void App::DrawBackground() {
  ClearBackground(room_->sky);

  const std::string& id = room_->id;

  if (id == "ruins" || id == "valley") {
    // Parallax clouds
    float cx = camera_x_ * 0.3f;
    auto cloud = [&](float wx, float wy) {
      float sx = wx - cx;
      float wrap = room_->width * 0.32f;
      while (sx < -150) sx += wrap;
      while (sx > kScreenW + 150) sx -= wrap;
      DrawEllipse((int)sx,       (int)wy,      44, 26, WHITE);
      DrawEllipse((int)sx + 42,  (int)wy - 10, 54, 30, WHITE);
      DrawEllipse((int)sx + 90,  (int)wy,      38, 22, WHITE);
    };
    for (int i = 0; i < 9; i++) cloud(160.f + i * 390, 70.f + (i % 3) * 18);

    if (id == "valley") {
      float hx = camera_x_ * 0.5f;
      Color hill = {75, 115, 38, 175};
      for (int i = 0; i < 8; i++)
        DrawEllipse((int)(i * 460.f - std::fmod(hx, 460.f)), 432, 220, 80, hill);
    }
    if (id == "ruins") {
      // Distant crumbling columns as silhouettes
      float rx = camera_x_ * 0.4f;
      Color col = {160, 100, 55, 120};
      for (int i = 0; i < 6; i++) {
        float bx = i * 280.f - std::fmod(rx, 280.f);
        DrawRectangle((int)bx, 340, 18, 100, col);
        DrawRectangle((int)bx - 6, 338, 30, 8, col);
      }
    }
  } else if (id == "heights") {
    // Distant cloud sea below
    float cx = camera_x_ * 0.18f;
    for (int i = 0; i < 8; i++) {
      float bx = i * 430.f - std::fmod(cx, 430.f);
      DrawEllipse((int)(bx + 80), 475, 175, 38, {255, 255, 255, 150});
    }
    // Sun
    DrawCircle(680, 80, 48, {255, 240, 160, 200});
    DrawCircle(680, 80, 38, {255, 255, 220, 255});
  } else if (id == "depths") {
    // Stalactites
    float dx = camera_x_ * 0.8f;
    for (int i = 0; i < 14; i++) {
      float bx = i * 160.f - std::fmod(dx, 160.f);
      int   h  = 25 + (i % 4) * 18;
      DrawTriangle({bx - 14, 0}, {bx + 14, 0}, {bx, (float)h}, {65, 50, 85, 210});
    }
    // Ground glow
    DrawRectangleGradientV(0, 380, kScreenW, 120, {0,0,0,0}, {80, 50, 110, 80});
  }
}

void App::DrawPlatform(const Platform& p) {
  float sx = p.rect.x - camera_x_;
  if (sx + p.rect.width < 0 || sx > kScreenW) return;

  DrawRectangle((int)sx, (int)(p.rect.y + 7), (int)p.rect.width, (int)(p.rect.height - 7), p.body_color);
  DrawRectangle((int)sx, (int)p.rect.y, (int)p.rect.width, 8, p.top_color);

  if (p.rect.height > 30) {
    Color brick = {p.body_color.r, p.body_color.g, p.body_color.b, 170};
    float top   = p.rect.y + 10;
    float bot   = p.rect.y + p.rect.height - 2;
    for (float bx = sx + 1; bx < sx + p.rect.width - 1; bx += 42)
      DrawRectangle((int)bx, (int)top, 40, (int)(bot - top), brick);
    DrawLine((int)sx, (int)(top + (bot - top) / 2),
             (int)(sx + p.rect.width), (int)(top + (bot - top) / 2),
             {p.body_color.r, p.body_color.g, p.body_color.b, 110});
  }
}

void App::DrawCoin(const Coin& c) {
  if (c.collected) return;
  float sx = c.x - camera_x_;
  if (sx < -20 || sx > kScreenW + 20) return;
  float bob   = std::sin(anim_timer_ * 4.f + c.x * 0.05f) * 3.f;
  float scale = 0.72f + 0.28f * std::abs(std::sin(anim_timer_ * 3.f + c.x * 0.05f));
  float cy    = c.y + bob;
  DrawCircle((int)sx, (int)cy, 10.f * scale, {255, 210, 0, 255});
  DrawCircle((int)sx, (int)cy,  6.f * scale, {255, 242, 100, 255});
}

void App::DrawEnemy(const Enemy& e) {
  float sx = e.x - camera_x_;
  if (sx + Enemy::kW < 0 || sx > kScreenW) return;

  float ew = Enemy::kW, eh = Enemy::kH;
  Color body = {139, 90, 43, 255};
  Color dark = {100, 60, 20, 255};

  DrawRectangleRounded({sx, e.y, ew, eh - 6}, 0.35f, 8, body);
  DrawEllipse((int)(sx + 7),      (int)(e.y + eh - 3), 9, 6, dark);
  DrawEllipse((int)(sx + ew - 7), (int)(e.y + eh - 3), 9, 6, dark);

  bool right = e.vx > 0;
  float el = right ? sx + 6 : sx + 8;
  float er = right ? sx + ew - 15 : sx + ew - 11;
  DrawCircle((int)el, (int)(e.y + 9), 5, WHITE);
  DrawCircle((int)er, (int)(e.y + 9), 5, WHITE);
  DrawCircle((int)(el + (right ? 1 : -1)), (int)(e.y + 9), 3, BLACK);
  DrawCircle((int)(er + (right ? 1 : -1)), (int)(e.y + 9), 3, BLACK);
  DrawLineEx({el - 3, e.y + 4}, {el + 4, e.y + 7}, 2.f, BLACK);
  DrawLineEx({er - 3, e.y + 7}, {er + 4, e.y + 4}, 2.f, BLACK);
}

void App::DrawPlayer() {
  if (state_ == GameState::Dead) return;

  float sx = player_.x - camera_x_;
  float sy = player_.y;
  float pw = Player::kW;
  bool  fr = player_.facing_right;

  // Dash motion trail
  if (player_.is_dashing) {
    for (int i = 1; i <= 4; i++) {
      float tx = sx - (fr ? 1 : -1) * i * 9.f;
      unsigned char a = (unsigned char)(55 - i * 12);
      DrawRectangleRounded({tx, sy + 4, pw, Player::kH - 8}, 0.3f, 6, {80, 200, 255, a});
    }
  }

  DrawEllipse((int)(sx + pw / 2), (int)(sy + Player::kH + 3), (int)(pw / 2 + 2), 4, {0,0,0,55});
  DrawRectangleRounded({sx, sy + 18, pw, Player::kH - 18}, 0.2f, 6, BLUE);
  DrawRectangleRounded({sx + 2, sy + 8, pw - 4, 18}, 0.4f, 8, {255, 200, 140, 255});
  DrawRectangle((int)(sx - 3), (int)(sy + 8), (int)(pw + 6), 5, {180, 20, 20, 255});
  DrawRectangleRounded({sx + 1, sy, pw - 2, 12}, 0.3f, 6, RED);

  float eye_y = sy + 13.5f;
  float eye_l = fr ? sx + 6 : sx + pw - 13;
  float eye_r = fr ? sx + pw - 11 : sx + 4;
  DrawCircle((int)eye_l, (int)eye_y, 3, WHITE);
  DrawCircle((int)eye_r, (int)eye_y, 3, WHITE);
  DrawCircle((int)(eye_l + (fr ? 1 : -1)), (int)eye_y, 2, {30,30,30,255});
  DrawCircle((int)(eye_r + (fr ? 1 : -1)), (int)eye_y, 2, {30,30,30,255});

  float mx = sx + pw / 2;
  DrawEllipse((int)(mx - 5), (int)(sy + 19.5f), 5, 3, {70,45,15,255});
  DrawEllipse((int)(mx + 5), (int)(sy + 19.5f), 5, 3, {70,45,15,255});
  DrawCircle((int)(mx - 5), (int)(sy + 27), 2, YELLOW);
  DrawCircle((int)(mx + 5), (int)(sy + 27), 2, YELLOW);
}

void App::DrawAbilityGates() {
  for (auto& gate : room_->ability_gates) {
    if (HasAbility(world_state_, gate.required)) continue;
    float sx = gate.rect.x - camera_x_;
    if (sx + gate.rect.width < 0 || sx > kScreenW) continue;

    Color gc = AbilityColor(gate.required);
    gc.a = 230;
    DrawRectangleRec({sx, gate.rect.y, gate.rect.width, gate.rect.height}, gc);

    // Vertical label
    const char* lbl = AbilityLabel(gate.required);
    int fy = (int)(gate.rect.y + 10);
    int fx = (int)(sx + gate.rect.width / 2 - 5);
    for (const char* ch = lbl; *ch; ch++, fy += 12) {
      char buf[2] = {*ch, 0};
      DrawText(buf, fx, fy, 11, {255, 255, 255, 220});
    }
  }
}

void App::DrawShortcutDoors() {
  for (auto& door : room_->shortcut_doors) {
    if (world_state_.activated_shortcuts.count(door.shortcut_id)) continue;
    float sx = door.rect.x - camera_x_;
    if (sx + door.rect.width < 0 || sx > kScreenW) continue;

    DrawRectangleRec({sx, door.rect.y, door.rect.width, door.rect.height}, {175, 138, 52, 220});
    DrawRectangleLinesEx({sx, door.rect.y, door.rect.width, door.rect.height}, 2, {225, 185, 80, 255});
    int mid_x = (int)(sx + door.rect.width / 2 - 5);
    int mid_y = (int)(door.rect.y + door.rect.height / 2 - 10);
    DrawText("?", mid_x, mid_y, 20, WHITE);
  }
}

void App::DrawAbilityItems() {
  for (auto& item : room_->ability_items) {
    if (item.collected) continue;
    float sx = item.x - camera_x_;
    if (sx < -30 || sx > kScreenW + 30) continue;

    Color ic  = AbilityColor(item.ability);
    float p   = 0.8f + 0.2f * std::sin(anim_timer_ * 3.f);
    float r   = 14.f * p;
    float bob = std::sin(anim_timer_ * 2.4f) * 5.f;
    float sy  = item.y + bob;

    // Glow rings
    DrawCircle((int)sx, (int)sy, (int)(r + 6), {ic.r, ic.g, ic.b, 50});
    DrawCircle((int)sx, (int)sy, (int)(r + 3), {ic.r, ic.g, ic.b, 90});
    DrawCircle((int)sx, (int)sy, (int)r,       ic);
    DrawCircle((int)sx, (int)sy, (int)(r * 0.45f), WHITE);

    // Label
    const char* lbl = AbilityLabel(item.ability);
    int lw = MeasureText(lbl, 10);
    DrawText(lbl, (int)sx - lw / 2, (int)(sy - r - 16), 10, ic);
  }
}

void App::DrawLevers() {
  for (auto& lv : room_->levers) {
    float sx = lv.x - camera_x_;
    if (sx < -40 || sx > kScreenW + 40) continue;

    Color col = lv.activated ? Color{120, 120, 120, 255} : Color{225, 185, 60, 255};
    // Base
    DrawRectangle((int)(sx - 10), (int)(lv.y + 8), 20, 14, {70, 70, 70, 255});
    // Handle rod (tilts left when inactive, right when active)
    float ang = lv.activated ? 0.45f : -0.45f;
    float hx  = lv.x + std::sin(ang) * 20 - camera_x_;
    float hy  = lv.y + 8 - std::cos(ang) * 20;
    DrawLineEx({sx, lv.y + 8}, {hx, hy}, 4.f, col);
    DrawCircle((int)hx, (int)hy, 7, col);

    if (!lv.activated && nearby_lever_ == &lv) {
      const char* prompt = "[E]  Pull Lever";
      int pw2 = MeasureText(prompt, 13);
      DrawRectangle((int)(sx - pw2/2 - 5), (int)(lv.y - 42), pw2 + 10, 22, {0,0,0,165});
      DrawText(prompt, (int)(sx - pw2/2), (int)(lv.y - 38), 13, YELLOW);
    }
    if (lv.activated)
      DrawText("pulled", (int)(sx - 16), (int)(lv.y - 22), 10, GREEN);
  }
}

void App::DrawHUD() {
  DrawRectangle(0, 0, kScreenW, 38, {0, 0, 0, 160});

  // Lives
  DrawRectangle(14, 12, 24, 4, {180, 20, 20, 255});
  DrawRectangleRounded({16, 8, 20, 10}, 0.3f, 6, RED);
  DrawText(TextFormat("x%d", player_.lives), 44, 9, 20, WHITE);

  // Room
  DrawText(room_->id.c_str(), 82, 10, 18, {185, 185, 225, 255});

  // Score (centre)
  const char* stxt = TextFormat("SCORE  %d", score_);
  DrawText(stxt, kScreenW / 2 - MeasureText(stxt, 20) / 2, 9, 20, YELLOW);

  // Ability chips (right)
  auto chip = [&](int& ax, const char* name, Color c, bool owned) {
    ax -= 74;
    Color bg = owned ? Color{c.r, c.g, c.b, 200} : Color{50, 50, 50, 180};
    DrawRectangleRounded({(float)ax, 6, 70, 26}, 0.35f, 6, bg);
    DrawText(name, ax + 5, 13, 11, owned ? WHITE : Color{90,90,90,255});
  };
  int ax = kScreenW - 4;
  chip(ax, "DASH",    {80, 230, 200, 255}, HasAbility(world_state_, Ability::Dash));
  chip(ax, "DBL JMP", {100, 180, 255, 255}, HasAbility(world_state_, Ability::DoubleJump));

  // Controls hint at bottom
  const char* hint = "WASD/Arrows: Move   Space: Jump   Shift/Z: Dash   E/F: Interact";
  DrawText(hint, 8, kScreenH - 16, 11, {180, 180, 180, 145});
}

void App::DrawNotifications() {
  if (notes_.empty()) return;
  const Note& n = notes_.back();
  float fade = std::min(1.f, n.timer * 2.f);   // fade out in last 0.5 s

  const char* txt = n.text.c_str();
  int fs = 17;
  int tw = MeasureText(txt, fs);
  int bx = kScreenW / 2 - tw / 2 - 8;
  int by = kScreenH / 2 - 22;

  DrawRectangle(bx, by, tw + 16, 30, {0, 0, 0, (unsigned char)(170 * fade)});
  DrawText(txt, bx + 8, by + 6, fs, {255, 230, 100, (unsigned char)(255 * fade)});
}

void App::DrawOverlay() {
  if (state_ == GameState::Dead) {
    DrawRectangle(0, 0, kScreenW, kScreenH, {0,0,0,110});
    const char* msg = player_.lives > 0 ? "OOPS!" : "GAME OVER";
    int fs = 58;
    DrawText(msg, kScreenW/2 - MeasureText(msg, fs)/2, kScreenH/2 - 48, fs, WHITE);
    if (player_.lives > 0) {
      const char* sub = TextFormat("Lives: %d   (respawning at ruins)", player_.lives);
      DrawText(sub, kScreenW/2 - MeasureText(sub, 20)/2, kScreenH/2 + 22, 20, YELLOW);
    }
  } else if (state_ == GameState::GameOver) {
    DrawRectangle(0, 0, kScreenW, kScreenH, {0,0,0,165});
    DrawText("GAME OVER", kScreenW/2 - MeasureText("GAME OVER",60)/2, kScreenH/2 - 62, 60, RED);
    const char* sub = TextFormat("Score: %d       R: Restart", score_);
    DrawText(sub, kScreenW/2 - MeasureText(sub, 20)/2, kScreenH/2 + 14, 20, WHITE);
  }

  // Ability acquisition flash
  if (ability_flash_ > 0 && !ability_flash_msg_.empty()) {
    float f = std::min(1.f, ability_flash_);
    const char* msg = TextFormat("New Ability: %s !", ability_flash_msg_.c_str());
    int fs = 22, mw = MeasureText(msg, fs);
    DrawRectangle(kScreenW/2 - mw/2 - 10, kScreenH - 82, mw + 20, 34, {0,0,0,(unsigned char)(155*f)});
    DrawText(msg, kScreenW/2 - mw/2, kScreenH - 76, fs, {100, 255, 200, (unsigned char)(255*f)});
  }
}

void App::Draw() {
  BeginDrawing();
  DrawBackground();
  for (auto& p : room_->platforms) DrawPlatform(p);
  for (auto& c : room_->coins)     DrawCoin(c);
  for (auto& e : room_->enemies)   if (e.alive) DrawEnemy(e);
  DrawAbilityGates();
  DrawShortcutDoors();
  DrawAbilityItems();
  DrawLevers();
  DrawPlayer();
  DrawHUD();
  DrawNotifications();
  DrawOverlay();
  EndDrawing();
}
