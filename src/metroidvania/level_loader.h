#pragma once

#include "types.h"

#include <string>
#include <vector>

// 关卡数据：从文本文件解析后填充，由 App 使用
struct LevelData {
  std::string           name    = "Level";
  float                 width   = 3400.0f;  // 关卡总宽度（世界坐标）
  float                 flag_x  = 3200.0f;  // 终点旗帜的世界 x
  std::vector<Platform> platforms;
  std::vector<Coin>     coins;
  std::vector<Enemy>    enemies;
};

// 解析关卡文本文件，成功返回 true，失败返回 false 并在 stderr 输出原因。
// 文件格式见 levels/level1.txt。
bool LoadLevel(const std::string& path, LevelData& out);
