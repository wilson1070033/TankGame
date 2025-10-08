#ifndef GAME_ENGINE_H
#define GAME_ENGINE_H

#include "game_types.h"
#include "game_map.h"
#include <mutex>
#include <memory>

using namespace std;

// 遊戲引擎類別（處理遊戲邏輯）
class GameEngine {
private:
    GameState state;
    GameMap map;
    mutex state_mutex;
    int next_player_id;
    unsigned int map_seed;

public:
    GameEngine();

    // 獲取地圖種子
    unsigned int get_map_seed() const;

    // 添加新玩家
    int add_player();

    // 移除玩家
    void remove_player(int player_id);

    // 處理玩家動作
    bool process_action(int player_id, const string& action);

    // 更新遊戲邏輯（移動子彈、檢測碰撞）
    void update();

    // 獲取當前遊戲狀態（線程安全）
    GameState get_state();

    // 檢查遊戲是否結束
    bool is_game_over() const { return state.game_over; }

    // 獲取地圖
    const GameMap& get_map() const { return map; }

private:
    // 移動戰車
    bool move_tank(int player_id, Direction dir);

    // 發射子彈
    void shoot(int player_id, Direction dir);

    // 檢測子彈碰撞
    void check_bullet_collisions();

    // 檢查勝利條件
    void check_win_condition();

    // 根據字串獲取方向
    Direction get_direction_from_action(const string& action);
};

#endif // GAME_ENGINE_H
