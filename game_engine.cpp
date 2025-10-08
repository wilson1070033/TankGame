#include "game_engine.h"
#include <algorithm>

GameEngine::GameEngine() : next_player_id(1), map_seed(static_cast<unsigned>(time(nullptr))) {}

unsigned int GameEngine::get_map_seed() const {
    return map_seed;
}

int GameEngine::add_player() {
    lock_guard<mutex> lock(state_mutex);

    if (state.tanks.size() >= MAX_PLAYERS) {
        return -1; // 超過最大玩家數
    }

    Position spawn_pos = map.get_random_spawn_position();
    auto tank = make_shared<Tank>(next_player_id, spawn_pos);
    state.tanks.push_back(tank);

    return next_player_id++;
}

void GameEngine::remove_player(int player_id) {
    lock_guard<mutex> lock(state_mutex);

    state.tanks.erase(
        remove_if(state.tanks.begin(), state.tanks.end(),
            [player_id](const shared_ptr<Tank>& tank) {
                return tank->id == player_id;
            }),
        state.tanks.end()
    );
}

bool GameEngine::process_action(int player_id, const string& action) {
    lock_guard<mutex> lock(state_mutex);

    // 找到玩家戰車
    auto it = find_if(state.tanks.begin(), state.tanks.end(),
        [player_id](const shared_ptr<Tank>& tank) {
            return tank->id == player_id && tank->alive;
        });

    if (it == state.tanks.end()) {
        return false; // 玩家不存在或已死亡
    }

    // 處理移動指令
    if (action == "move_up") {
        return move_tank(player_id, UP);
    } else if (action == "move_down") {
        return move_tank(player_id, DOWN);
    } else if (action == "move_left") {
        return move_tank(player_id, LEFT);
    } else if (action == "move_right") {
        return move_tank(player_id, RIGHT);
    } else if (action.rfind("shoot_", 0) == 0) {
        // shoot_up, shoot_down, shoot_left, shoot_right
        Direction dir = get_direction_from_action(action.substr(6));
        shoot(player_id, dir);
        return true;
    }

    return false;
}

bool GameEngine::move_tank(int player_id, Direction dir) {
    auto it = find_if(state.tanks.begin(), state.tanks.end(),
        [player_id](const shared_ptr<Tank>& tank) {
            return tank->id == player_id;
        });

    if (it == state.tanks.end()) return false;

    Position new_pos = (*it)->pos;
    switch(dir) {
        case UP:    new_pos.y--; break;
        case DOWN:  new_pos.y++; break;
        case LEFT:  new_pos.x--; break;
        case RIGHT: new_pos.x++; break;
    }

    // 檢查新位置是否可行走
    if (!map.is_walkable(new_pos)) {
        return false;
    }

    // 檢查是否與其他戰車碰撞
    for (const auto& tank : state.tanks) {
        if (tank->id != player_id && tank->alive && tank->pos == new_pos) {
            return false;
        }
    }

    (*it)->pos = new_pos;
    return true;
}

void GameEngine::shoot(int player_id, Direction dir) {
    auto it = find_if(state.tanks.begin(), state.tanks.end(),
        [player_id](const shared_ptr<Tank>& tank) {
            return tank->id == player_id;
        });

    if (it == state.tanks.end()) return;

    Position bullet_pos = (*it)->pos;

    // 子彈初始位置在戰車前方
    switch(dir) {
        case UP:    bullet_pos.y--; break;
        case DOWN:  bullet_pos.y++; break;
        case LEFT:  bullet_pos.x--; break;
        case RIGHT: bullet_pos.x++; break;
    }

    auto bullet = make_shared<Bullet>(bullet_pos, dir, player_id);
    state.bullets.push_back(bullet);
}

void GameEngine::update() {
    lock_guard<mutex> lock(state_mutex);

    // 移動所有子彈
    for (auto& bullet : state.bullets) {
        bullet->move();
    }

    check_bullet_collisions();
    check_win_condition();
}

void GameEngine::check_bullet_collisions() {
    vector<int> bullets_to_remove;
    vector<int> tanks_to_kill;

    for (size_t i = 0; i < state.bullets.size(); i++) {
        auto& bullet = state.bullets[i];

        // 檢查子彈是否撞牆
        if (!map.is_walkable(bullet->pos)) {
            bullets_to_remove.push_back(i);
            continue;
        }

        // 檢查子彈是否擊中戰車
        for (size_t j = 0; j < state.tanks.size(); j++) {
            auto& tank = state.tanks[j];
            if (tank->alive && tank->pos == bullet->pos) {
                tanks_to_kill.push_back(j);
                bullets_to_remove.push_back(i);
                break;
            }
        }
    }

    // 移除子彈（從後往前避免索引錯誤）
    sort(bullets_to_remove.rbegin(), bullets_to_remove.rend());
    for (int idx : bullets_to_remove) {
        state.bullets.erase(state.bullets.begin() + idx);
    }

    // 殺死戰車
    for (int idx : tanks_to_kill) {
        state.tanks[idx]->alive = false;
    }
}

void GameEngine::check_win_condition() {
    int alive_count = 0;
    int last_alive_id = -1;
    int total_players = state.tanks.size();

    for (const auto& tank : state.tanks) {
        if (tank->alive) {
            alive_count++;
            last_alive_id = tank->id;
        }
    }

    // Only check win condition if game has started (at least 2 players)
    if (total_players < 2) {
        return;  // Wait for more players
    }

    if (alive_count == 1) {
        state.game_over = true;
        state.winner_id = last_alive_id;
    } else if (alive_count == 0) {
        state.game_over = true;
        state.winner_id = -1; // Draw
    }
}

GameState GameEngine::get_state() {
    lock_guard<mutex> lock(state_mutex);
    return state;
}

Direction GameEngine::get_direction_from_action(const string& action) {
    if (action == "up") return UP;
    if (action == "down") return DOWN;
    if (action == "left") return LEFT;
    if (action == "right") return RIGHT;
    return UP; // 預設
}
