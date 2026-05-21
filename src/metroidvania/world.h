#pragma once
#include "types.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>

enum class Ability { None, DoubleJump, Dash };

// Solid colored wall; disappears once player has the required ability
struct AbilityGate {
  Rectangle rect;
  Ability   required;
};

// Orb that grants an ability on contact
struct AbilityItem {
  float       x, y;
  Ability     ability;
  std::string id;
  bool        collected = false;
};

// Press E nearby → activates a shortcut elsewhere in the world
struct Lever {
  float       x, y;
  std::string shortcut_id;
  bool        activated = false;
};

// Solid door; disappears when world_state has the matching shortcut_id activated
struct ShortcutDoor {
  Rectangle   rect;
  std::string shortcut_id;
};

// Walking into trigger rect causes a room transition
struct RoomExit {
  Rectangle   trigger;
  std::string target_room;
  float       spawn_x, spawn_y;
};

struct Room {
  std::string id;
  float       width;
  Color       sky;

  std::vector<Platform>    platforms;
  std::vector<Coin>        coins;
  std::vector<Enemy>       enemies;
  std::vector<RoomExit>    exits;
  std::vector<AbilityGate> ability_gates;
  std::vector<AbilityItem> ability_items;
  std::vector<Lever>       levers;
  std::vector<ShortcutDoor> shortcut_doors;
};

// Everything that persists across room transitions
struct WorldState {
  std::unordered_set<std::string> abilities;            // "double_jump", "dash"
  std::unordered_set<std::string> collected_items;      // ability item IDs
  std::unordered_set<std::string> activated_shortcuts;  // lever shortcut IDs
};

struct WorldMap {
  std::unordered_map<std::string, Room> rooms;
  std::string start_room;
  float       start_x, start_y;
};

WorldMap    BuildWorldMap();
bool        HasAbility(const WorldState& ws, Ability a);
const char* AbilityLabel(Ability a);
Color       AbilityColor(Ability a);
