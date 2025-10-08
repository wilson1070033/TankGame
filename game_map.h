#ifndef GAME_MAP_H
#define GAME_MAP_H

#include "game_types.h"
#include <vector>
#include <random>

using namespace std;

// 地圖類別
class GameMap {
private:
    vector<vector<char>> grid;
    mt19937 rng;

    void init_map();

public:
    GameMap();
    GameMap(unsigned int seed);

    // 檢查位置是否可通行
    bool is_walkable(const Position& pos) const;

    // 檢查位置是否在地圖範圍內
    bool is_in_bounds(const Position& pos) const;

    // 獲取隨機空位置（用於生成戰車）
    Position get_random_spawn_position();

    // 獲取地圖格子
    char get_tile(const Position& pos) const;

    // 獲取整個地圖（用於渲染）
    const vector<vector<char>>& get_grid() const { return grid; }
};

#endif // GAME_MAP_H