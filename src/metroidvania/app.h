#pragma once
#include "world.h"
#include <string>
#include <vector>

class App {
 public:
  App();
  ~App();
  void Run();

 private:
  void LoadRoom(const std::string& id, float spawn_x, float spawn_y);
  void Update(float dt);
  void Draw();

  // Physics
  Rectangle PlayerRect() const;
  Rectangle EnemyRect(const Enemy& e) const;
  void ResolvePlayerPlatform(const Platform& p);
  void ResolvePlayerWall(Rectangle wall);   // horizontal-only push

  // Draw passes (called inside BeginDrawing/EndDrawing)
  void DrawBackground();
  void DrawPlatform(const Platform& p);
  void DrawCoin(const Coin& c);
  void DrawEnemy(const Enemy& e);
  void DrawPlayer();
  void DrawAbilityGates();
  void DrawShortcutDoors();
  void DrawAbilityItems();
  void DrawLevers();
  void DrawHUD();
  void DrawOverlay();
  void DrawNotifications();

  void PushNote(const std::string& text, float dur = 3.5f);

  // ── World ────────────────────────────────────────────────────────────
  WorldMap   world_;
  WorldState world_state_;
  Room*      room_ = nullptr;   // pointer into world_.rooms; valid while room lives

  // ── Per-frame runtime ────────────────────────────────────────────────
  Player    player_;
  float     camera_x_  = 0;
  int       score_      = 0;
  GameState state_      = GameState::Playing;
  float     dead_timer_ = 0;
  float     anim_timer_ = 0;

  struct Note { std::string text; float timer; };
  std::vector<Note> notes_;

  float       ability_flash_    = 0;
  std::string ability_flash_msg_;

  Lever* nearby_lever_ = nullptr;   // set each Update; safe because room_ owns the vector
};
