#include "world.h"

bool HasAbility(const WorldState& ws, Ability a) {
  if (a == Ability::None)        return true;
  if (a == Ability::DoubleJump)  return ws.abilities.count("double_jump") > 0;
  if (a == Ability::Dash)        return ws.abilities.count("dash") > 0;
  return false;
}

const char* AbilityLabel(Ability a) {
  switch (a) {
    case Ability::DoubleJump: return "DBL JUMP";
    case Ability::Dash:       return "DASH";
    default:                  return "";
  }
}

Color AbilityColor(Ability a) {
  switch (a) {
    case Ability::DoubleJump: return {100, 180, 255, 255};
    case Ability::Dash:       return {80,  230, 200, 255};
    default:                  return {180, 180, 180, 255};
  }
}

// ── Room-building helpers ─────────────────────────────────────────────────

// Grass-topped ground tile
static Platform Grass(float x, float y, float w, float h = 80.f) {
  return {{x, y, w, h}, {92, 148, 52, 255}, {139, 90, 43, 255}};
}
// Stone floating platform
static Platform Stone(float x, float y, float w) {
  return {{x, y, w, 18.f}, {160, 160, 170, 255}, {110, 110, 120, 255}};
}
// Sky-island tile (heights)
static Platform Cloud(float x, float y, float w, float h = 18.f) {
  return {{x, y, w, h}, {210, 235, 255, 255}, {170, 200, 235, 255}};
}
// Underground dark tile
static Platform Rock(float x, float y, float w, float h = 80.f) {
  return {{x, y, w, h}, {85, 65, 105, 255}, {55, 42, 72, 255}};
}
static Coin  C(float x, float y) { return {x, y, false}; }
static Enemy E(float x, float fy, float mn, float mx, float spd = 65.f) {
  return {x, fy - Enemy::kH, spd, mn, mx, true};
}

// ── World definition ──────────────────────────────────────────────────────
//
//  Map layout (conceptual):
//
//    [HEIGHTS] ←─── shortcut opens after lever ───────────┐
//        ↑  (double-jump gate in valley)                  │
//    [VALLEY] ──(dash gate)──► [DEPTHS]               [RUINS]
//        ↑                                                 │
//    [RUINS] ──────────────────────────────────────────────┘
//
//  Player journey:
//    1. ruins → valley  (explore, find DOUBLE JUMP on tall platform)
//    2. valley → heights  (double-jump gate now open)
//    3. heights: collect DASH, pull LEVER  ("secret passage opened!")
//    4. Back to ruins: left wall is now open → shortcut directly to heights!
//    5. valley → depths  (dash gate now open, bonus coin area)

WorldMap BuildWorldMap() {
  WorldMap wm;
  wm.start_room = "ruins";
  wm.start_x    = 100.f;
  wm.start_y    = 404.f;   // 440 - Player::kH

  // ─── RUINS  (dusk orange, 1400 px wide) ────────────────────────────────
  {
    Room r;
    r.id    = "ruins";
    r.width = 1400.f;
    r.sky   = {210, 140, 80, 255};

    r.platforms = {
      Grass(-60, 440, 1520),          // full floor
      Stone(160, 380, 130),
      Stone(360, 320, 110),
      Stone(570, 360, 120),
      Stone(785, 290, 130),
      Stone(1005, 360, 110),
      Stone(1200, 305, 160),
    };

    r.coins = {
      C(210,420), C(260,420), C(310,420),
      C(395,295), C(425,295),
      C(835,265), C(865,265),
      C(1245,278), C(1278,278), C(1311,278),
    };

    r.enemies = {
      E(420,  440, 310,  700, 70),
      E(1060, 440, 920, 1380, 75),
    };

    // Left-wall shortcut door: solid until "ruins_shortcut" is activated.
    // When open it reveals a passage directly to the heights room.
    r.shortcut_doors = {{{0, 215, 28, 225}, "ruins_shortcut"}};

    // Exit: right → valley
    r.exits.push_back({{1382, 0, 18, 500}, "valley", 60.f, 404.f});
    // Exit: left shortcut → heights (trigger behind the shortcut door)
    r.exits.push_back({{0, 220, 18, 220}, "heights", 60.f, 384.f});

    wm.rooms["ruins"] = std::move(r);
  }

  // ─── VALLEY  (blue sky, 1600 px wide) ─────────────────────────────────
  {
    Room r;
    r.id    = "valley";
    r.width = 1600.f;
    r.sky   = {107, 140, 255, 255};

    // Ground with a gap at x 760–900
    r.platforms = {
      Grass(-60, 440, 820),
      Grass(900, 440, 760),
      Stone(155, 390, 110),
      Stone(315, 355, 100),
      Stone(465, 385, 110),
      // Staircase up to double-jump orb
      Stone(515, 335, 100),
      Stone(595, 300, 100),
      Stone(678, 265, 120),   // ← double-jump item lives here
      // Left-wall approach platform (for the heights gate above)
      Stone(24,  292,  90),
      // Over the gap
      Stone(810, 370,  90),
      // Right half
      Stone(955,  345, 110),
      Stone(1115, 390, 120),
      Stone(1285, 315, 130),
      Stone(1465, 370, 110),
    };

    // Double-jump orb: center of the top staircase platform
    r.ability_items = {{738.f, 247.f, Ability::DoubleJump, "dj", false}};

    // Ability gates (solid walls until ability obtained)
    r.ability_gates = {
      // Upper-left wall: blocks the heights exit (needs double jump)
      {{0, 205, 28, 90}, Ability::DoubleJump},
      // Right wall: blocks the depths exit (needs dash)
      {{1572, 200, 28, 280}, Ability::Dash},
    };

    // Exits
    r.exits = {
      // Lower-left → ruins   (ground level, always reachable)
      {{0, 300, 18, 200}, "ruins",   1360.f, 404.f},
      // Upper-left → heights (behind the double-jump gate)
      {{0, 205, 18,  90}, "heights",   60.f, 384.f},
      // Right → depths (behind the dash gate)
      {{1582, 200, 18, 280}, "depths", 60.f, 404.f},
    };

    r.coins = {
      C(200,420), C(255,420),
      C(345,325), C(378,325),
      C(547,305), C(634,270), C(663,270), C(692,270),
      C(838,340),
      C(995,310), C(1028,310),
      C(1318,280), C(1351,280),
      C(42, 260),  C(74, 260),    // near heights gate (hard-to-reach reward)
    };

    r.enemies = {
      E(360,  440, 210,  710, 70),
      E(910,  440, 900, 1105, 78),
      E(1165, 440, 1105, 1560, 82),
    };

    wm.rooms["valley"] = std::move(r);
  }

  // ─── HEIGHTS  (bright sky, 1400 px wide) ──────────────────────────────
  // No ground floor — falling off any edge exits back to valley.
  {
    Room r;
    r.id    = "heights";
    r.width = 1400.f;
    r.sky   = {185, 230, 255, 255};

    r.platforms = {
      Cloud(0,    420, 300, 80),   // left landing pad (spawn here from valley)
      Cloud(230,  360, 130),
      Cloud(400,  300, 120),
      Cloud(555,  365, 130),
      Cloud(715,  305, 120),
      Cloud(875,  360, 110),
      Cloud(1035, 295, 120),       // dash orb is above this one
      Cloud(1195, 375, 205, 80),   // right landing pad (lever here)
    };

    // Dash orb above second-to-last platform
    r.ability_items = {{1095.f, 277.f, Ability::Dash, "dash", false}};

    // Shortcut lever on the right pad
    r.levers = {{1300.f, 355.f, "ruins_shortcut", false}};

    r.coins = {
      C(65,395), C(105,395), C(145,395),
      C(265,335), C(298,335), C(331,335),
      C(440,275), C(473,275),
      C(592,340), C(628,340),
      C(753,280), C(789,280),
      C(914,335), C(950,335),
      C(1060,268), C(1090,268), C(1120,268),
      C(1228,348), C(1268,348), C(1340,348),
    };

    // Any fall exits to valley (full-width trigger at screen bottom)
    r.exits = {{{0, 482, 1400, 25}, "valley", 50.f, 256.f}};

    wm.rooms["heights"] = std::move(r);
  }

  // ─── DEPTHS  (underground, 1200 px wide) ──────────────────────────────
  {
    Room r;
    r.id    = "depths";
    r.width = 1200.f;
    r.sky   = {38, 28, 58, 255};

    r.platforms = {
      Rock(-60, 440, 1320),
      Rock(105,  375, 130, 18),
      Rock(295,  320, 120, 18),
      Rock(478,  365, 110, 18),
      Rock(658,  285, 130, 18),
      Rock(848,  355, 120, 18),
      Rock(1018, 290, 150, 18),
    };

    r.coins = {
      C(155,420), C(205,420), C(255,420), C(305,420),
      C(338,295), C(368,295), C(398,295),
      C(518,340), C(551,340),
      C(710,260), C(743,260), C(776,260),
      C(888,330), C(921,330),
      C(1058,264), C(1090,264), C(1122,264), C(1154,264),
      C(508,420),  C(608,420),
    };

    r.enemies = {
      E(210,  440,  105,  465,  96),
      E(560,  440,  475,  845,  92),
      E(912,  440,  848, 1162, 102),
      E(710,  285,  658,  808,  82),  // platform enemy
    };

    // Only exit: back left to valley
    r.exits = {{{0, 0, 18, 500}, "valley", 1555.f, 404.f}};

    wm.rooms["depths"] = std::move(r);
  }

  return wm;
}
