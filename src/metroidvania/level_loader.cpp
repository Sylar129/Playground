#include "level_loader.h"

#include <fstream>
#include <sstream>
#include <cstdio>

bool LoadLevel(const std::string& path, LevelData& out) {
  std::ifstream file(path);
  if (!file.is_open()) {
    std::fprintf(stderr, "[level] 无法打开文件: %s\n", path.c_str());
    return false;
  }

  out = {};

  // 平台颜色（与 app.cpp 保持一致）
  Color green  = {92,  148,  52, 255};
  Color brown  = {139,  90,  43, 255};
  Color stone  = {160, 160, 170, 255};
  Color stone2 = {120, 120, 130, 255};

  std::string line;
  int line_num = 0;

  while (std::getline(file, line)) {
    ++line_num;

    // 去除行内注释（# 及之后的内容）
    auto hash = line.find('#');
    if (hash != std::string::npos) line = line.substr(0, hash);

    // 去除首尾空白和回车
    while (!line.empty() && (line.back() == ' ' || line.back() == '\t' || line.back() == '\r'))
      line.pop_back();
    size_t start = line.find_first_not_of(" \t");
    if (start == std::string::npos) continue;  // 空行
    line = line.substr(start);

    std::istringstream ss(line);
    std::string kw;
    ss >> kw;
    if (kw.empty()) continue;

    if (kw == "name") {
      // name 后面可能有空格，整体读取剩余内容
      std::getline(ss >> std::ws, out.name);

    } else if (kw == "width") {
      ss >> out.width;

    } else if (kw == "flag_x") {
      ss >> out.flag_x;

    } else if (kw == "ground") {
      // ground  x  width
      // 地面顶面固定在 y=440，高 80px
      float x, w;
      if (ss >> x >> w)
        out.platforms.push_back({{x, 440, w, 80}, green, brown});

    } else if (kw == "platform") {
      // platform  x  y  width
      // 浮空平台，高 18px
      float x, y, w;
      if (ss >> x >> y >> w)
        out.platforms.push_back({{x, y, w, 18}, stone, stone2});

    } else if (kw == "coin") {
      // coin  x  y
      float x, y;
      if (ss >> x >> y)
        out.coins.push_back({x, y, false});

    } else if (kw == "enemy") {
      // enemy  x  floor_y  patrol_min  patrol_max  [speed=60]
      // floor_y 为脚踩的地面/平台顶面 y，自动换算为左上角 y
      float x, floor_y, mn, mx, spd = 60.0f;
      if (ss >> x >> floor_y >> mn >> mx) {
        ss >> spd;  // 可选速度参数
        out.enemies.push_back({x, floor_y - Enemy::kH, spd, mn, mx, true});
      }

    } else {
      std::fprintf(stderr, "[level] 第 %d 行：未知关键字 \"%s\"，已跳过\n",
                   line_num, kw.c_str());
    }
  }

  return true;
}
