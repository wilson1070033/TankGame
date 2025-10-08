#include "tcp_socket.h"
#include "protocol.h"
#include "game_types.h"
#include "game_map.h"
#include <iostream>
#include <thread>
#include <atomic>
#include <mutex>
#include <chrono>
#include <conio.h>
#include <windows.h>

using namespace std;

// 全域變數
GameState current_state;
mutex state_mutex;
atomic<bool> running(true);
int my_player_id = -1;

// 清除螢幕
void clear_screen() {
    system("cls");
}

// 設定游標位置
void set_cursor_position(int x, int y) {
    COORD coord;
    coord.X = x;
    coord.Y = y;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

// 渲染遊戲畫面
void render(const GameMap& map) {
    lock_guard<mutex> lock(state_mutex);

    clear_screen();

    // 建立渲染緩衝區
    vector<vector<char>> display(MAP_HEIGHT, vector<char>(MAP_WIDTH, '.'));

    // 複製地圖
    const auto& grid = map.get_grid();
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            display[y][x] = grid[y][x];
        }
    }

    // 繪製子彈
    for (const auto& bullet : current_state.bullets) {
        if (bullet->pos.x >= 0 && bullet->pos.x < MAP_WIDTH &&
            bullet->pos.y >= 0 && bullet->pos.y < MAP_HEIGHT) {
            display[bullet->pos.y][bullet->pos.x] = '*';
        }
    }

    // 繪製戰車
    for (const auto& tank : current_state.tanks) {
        if (tank->alive && tank->pos.x >= 0 && tank->pos.x < MAP_WIDTH &&
            tank->pos.y >= 0 && tank->pos.y < MAP_HEIGHT) {
            char tank_char = '0' + tank->id;
            display[tank->pos.y][tank->pos.x] = tank_char;
        }
    }

    // 輸出畫面
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            cout << display[y][x];
        }
        cout << endl;
    }

    // Display game info
    cout << "\nPlayer ID: " << my_player_id << endl;
    cout << "Alive Players: ";
    for (const auto& tank : current_state.tanks) {
        if (tank->alive) {
            cout << tank->id << " ";
        }
    }
    cout << endl;

    if (current_state.game_over) {
        if (current_state.winner_id == -1) {
            cout << "\nGame Over! Draw!" << endl;
        } else {
            cout << "\nGame Over! Player " << current_state.winner_id << " Wins!" << endl;
        }
    } else {
        cout << "\nControls: W(Up) A(Left) S(Down) D(Right) | WASD + Space(Shoot)" << endl;
    }
}

// Receive server state updates
void receive_state(TCPSocket* socket, GameMap* map) {
    while (running && socket->is_valid()) {
        string msg = socket->recv();
        if (msg.empty()) {
            cout << "Server disconnected" << endl;
            running = false;
            break;
        }

        GameState new_state;
        if (Protocol::parse_state_message(msg, new_state)) {
            {
                lock_guard<mutex> lock(state_mutex);
                current_state = new_state;
            }
            render(*map);
        }

        if (current_state.game_over) {
            this_thread::sleep_for(chrono::seconds(3));
            running = false;
        }
    }
}

// Handle player input
void handle_input(TCPSocket* socket) {
    Direction last_direction = UP;

    while (running) {
        if (_kbhit()) {
            char key = _getch();
            string action = "";

            // 處理移動
            if (key == 'w' || key == 'W') {
                action = "move_up";
                last_direction = UP;
            } else if (key == 's' || key == 'S') {
                action = "move_down";
                last_direction = DOWN;
            } else if (key == 'a' || key == 'A') {
                action = "move_left";
                last_direction = LEFT;
            } else if (key == 'd' || key == 'D') {
                action = "move_right";
                last_direction = RIGHT;
            } else if (key == ' ') {
                // Shoot bullet (using last movement direction)
                string dir_str[] = {"up", "down", "left", "right"};
                action = "shoot_" + dir_str[last_direction];
            }

            if (!action.empty()) {
                string msg = Protocol::create_action_message(my_player_id, action);
                socket->send(msg);
            }
        }

        this_thread::sleep_for(chrono::milliseconds(50));
    }
}

int main() {
    const string SERVER_IP = "127.0.0.1";
    const int PORT = 8888;

    TCPSocket client;
    if (!client.is_valid()) {
        cerr << "Failed to create client socket" << endl;
        return 1;
    }

    if (!client.connect(SERVER_IP, PORT)) {
        cerr << "Failed to connect to server" << endl;
        return 1;
    }

    cout << "Connected to server" << endl;

    // Receive player ID and map seed
    string id_msg = client.recv();
    if (id_msg == "SERVER_FULL") {
        cout << "Server is full" << endl;
        return 1;
    }

    unsigned int map_seed;
    if (!Protocol::parse_id_assignment(id_msg, my_player_id, map_seed)) {
        cerr << "Failed to parse player ID" << endl;
        return 1;
    }

    cout << "Your Player ID: " << my_player_id << endl;
    cout << "Game starting..." << endl;
    this_thread::sleep_for(chrono::seconds(1));

    // Create map using server-provided seed (synchronized with server)
    GameMap map(map_seed);

    // Start receive thread
    thread receive_thread(receive_state, &client, &map);

    // Start input handling thread
    thread input_thread(handle_input, &client);

    // Wait for game to end
    receive_thread.join();
    input_thread.join();

    cout << "\nThanks for playing!" << endl;
    return 0;
}
