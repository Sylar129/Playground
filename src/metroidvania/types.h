#pragma once
#include "raylib.h"

constexpr int   kScreenW     = 800;
constexpr int   kScreenH     = 500;
constexpr float kGravity     = 1300.0f;
constexpr float kJumpVel     = -590.0f;
constexpr float kMoveSpeed   = 230.0f;

struct Platform {
  Rectangle rect;
  Color     top_color;
  Color     body_color;
};

struct Coin {
  float x, y;
  bool  collected;
};

struct Enemy {
  float x, y;
  float vx;
  float patrol_min, patrol_max;
  bool  alive;
  static constexpr float kW = 32.0f;
  static constexpr float kH = 28.0f;
};

struct Player {
  float x = 0, y = 0;
  float vx = 0, vy = 0;
  bool  on_ground    = false;
  bool  facing_right = true;
  int   lives        = 3;
  int   jumps_left   = 1;   // resets to 2 on ground when double-jump owned
  bool  is_dashing   = false;
  float dash_timer   = 0;
  float dash_cd      = 0;

  static constexpr float kW            = 28.0f;
  static constexpr float kH            = 36.0f;
  static constexpr float kDashSpeed    = 560.0f;
  static constexpr float kDashTime     = 0.18f;
  static constexpr float kDashCooldown = 0.85f;
};

enum class GameState { Playing, Dead, GameOver };
