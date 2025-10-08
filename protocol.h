#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "game_types.h"
#include <string>
#include <sstream>

using namespace std;

// 簡易協議類別（使用自訂文字格式，避免 JSON 依賴）
class Protocol {
public:
    // 客戶端 → 伺服器：動作訊息
    // 格式: "ACTION|player_id|action_type"
    static string create_action_message(int player_id, const string& action) {
        return "ACTION|" + to_string(player_id) + "|" + action;
    }

    // 伺服器 → 客戶端：狀態更新訊息
    // 格式: "STATE|tanks_data|bullets_data|game_over|winner_id"
    // tanks_data: "id:x:y:alive;id:x:y:alive;..."
    // bullets_data: "x:y:dir:owner;x:y:dir:owner;..."
    static string create_state_message(const GameState& state) {
        stringstream ss;
        ss << "STATE|";

        // 編碼戰車資料
        for (size_t i = 0; i < state.tanks.size(); i++) {
            const auto& tank = state.tanks[i];
            ss << tank->id << ":" << tank->pos.x << ":" << tank->pos.y << ":" << tank->alive;
            if (i < state.tanks.size() - 1) ss << ";";
        }
        ss << "|";

        // 編碼子彈資料
        for (size_t i = 0; i < state.bullets.size(); i++) {
            const auto& bullet = state.bullets[i];
            ss << bullet->pos.x << ":" << bullet->pos.y << ":" << bullet->dir << ":" << bullet->owner_id;
            if (i < state.bullets.size() - 1) ss << ";";
        }
        ss << "|";

        // 編碼遊戲結束狀態
        ss << state.game_over << "|" << state.winner_id;

        return ss.str();
    }

    // 解析動作訊息
    static bool parse_action_message(const string& msg, int& player_id, string& action) {
        if (msg.substr(0, 7) != "ACTION|") return false;

        stringstream ss(msg.substr(7));
        string token;

        getline(ss, token, '|');
        player_id = stoi(token);

        getline(ss, action);
        return true;
    }

    // 解析狀態訊息
    static bool parse_state_message(const string& msg, GameState& state) {
        if (msg.substr(0, 6) != "STATE|") return false;

        stringstream ss(msg.substr(6));
        string tanks_data, bullets_data, game_over_str, winner_str;

        getline(ss, tanks_data, '|');
        getline(ss, bullets_data, '|');
        getline(ss, game_over_str, '|');
        getline(ss, winner_str);

        // 清空現有狀態
        state.tanks.clear();
        state.bullets.clear();

        // 解析戰車
        if (!tanks_data.empty()) {
            stringstream tank_stream(tanks_data);
            string tank_entry;
            while (getline(tank_stream, tank_entry, ';')) {
                stringstream entry_stream(tank_entry);
                string id_str, x_str, y_str, alive_str;
                getline(entry_stream, id_str, ':');
                getline(entry_stream, x_str, ':');
                getline(entry_stream, y_str, ':');
                getline(entry_stream, alive_str, ':');

                auto tank = make_shared<Tank>(stoi(id_str), Position(stoi(x_str), stoi(y_str)));
                tank->alive = (alive_str == "1");
                state.tanks.push_back(tank);
            }
        }

        // 解析子彈
        if (!bullets_data.empty()) {
            stringstream bullet_stream(bullets_data);
            string bullet_entry;
            while (getline(bullet_stream, bullet_entry, ';')) {
                stringstream entry_stream(bullet_entry);
                string x_str, y_str, dir_str, owner_str;
                getline(entry_stream, x_str, ':');
                getline(entry_stream, y_str, ':');
                getline(entry_stream, dir_str, ':');
                getline(entry_stream, owner_str);

                auto bullet = make_shared<Bullet>(
                    Position(stoi(x_str), stoi(y_str)),
                    static_cast<Direction>(stoi(dir_str)),
                    stoi(owner_str)
                );
                state.bullets.push_back(bullet);
            }
        }

        state.game_over = (game_over_str == "1");
        state.winner_id = stoi(winner_str);

        return true;
    }

    // 建立連線訊息
    static string create_connect_message() {
        return "CONNECT";
    }

    // 建立玩家 ID 分配訊息（包含地圖種子）
    static string create_id_assignment_message(int player_id, unsigned int map_seed) {
        return "ID|" + to_string(player_id) + "|" + to_string(map_seed);
    }

    // 解析 ID 分配訊息
    static bool parse_id_assignment(const string& msg, int& player_id, unsigned int& map_seed) {
        if (msg.substr(0, 3) != "ID|") return false;

        stringstream ss(msg.substr(3));
        string id_str, seed_str;

        getline(ss, id_str, '|');
        getline(ss, seed_str);

        player_id = stoi(id_str);
        map_seed = stoul(seed_str);
        return true;
    }
};

#endif // PROTOCOL_H
