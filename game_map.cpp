#include "game_map.h"
#include <ctime>

GameMap::GameMap() : rng(static_cast<unsigned>(time(nullptr))) {
    // 預設建構函式使用當前時間作為種子
    init_map();
}

GameMap::GameMap(unsigned int seed) : rng(seed) {
    // 使用指定種子建立地圖
    init_map();
}

void GameMap::init_map() {
    // 初始化地圖（50x20）
    grid.resize(MAP_HEIGHT, vector<char>(MAP_WIDTH, '.'));

    // 建立邊界牆
    for (int x = 0; x < MAP_WIDTH; x++) {
        grid[0][x] = '#';
        grid[MAP_HEIGHT - 1][x] = '#';
    }
    for (int y = 0; y < MAP_HEIGHT; y++) {
        grid[y][0] = '#';
        grid[y][MAP_WIDTH - 1] = '#';
    }

    // 添加隨機障礙物（約 30 個）
    uniform_int_distribution<> dist_x(2, MAP_WIDTH - 3);
    uniform_int_distribution<> dist_y(2, MAP_HEIGHT - 3);

    for (int i = 0; i < 30; i++) {
        int x = dist_x(rng);
        int y = dist_y(rng);
        grid[y][x] = '#';
    }
}

bool GameMap::is_walkable(const Position& pos) const {
    if (!is_in_bounds(pos)) return false;
    return grid[pos.y][pos.x] == '.';
}

bool GameMap::is_in_bounds(const Position& pos) const {
    return pos.x >= 0 && pos.x < MAP_WIDTH &&
           pos.y >= 0 && pos.y < MAP_HEIGHT;
}

Position GameMap::get_random_spawn_position() {
    uniform_int_distribution<> dist_x(1, MAP_WIDTH - 2);
    uniform_int_distribution<> dist_y(1, MAP_HEIGHT - 2);

    Position pos;
    int attempts = 0;
    do {
        pos.x = dist_x(rng);
        pos.y = dist_y(rng);
        attempts++;
    } while (!is_walkable(pos) && attempts < 100);

    return pos;
}

char GameMap::get_tile(const Position& pos) const {
    if (!is_in_bounds(pos)) return '#';
    return grid[pos.y][pos.x];
}