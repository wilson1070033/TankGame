#ifndef GAME_TYPES_H
#define GAME_TYPES_H

#include <string>
#include <vector>
#include <memory>

using namespace std;

// 遊戲常數
const int MAP_WIDTH = 50;
const int MAP_HEIGHT = 20;
const int MAX_PLAYERS = 5;

// 方向枚舉
enum Direction {
    UP,
    DOWN,
    LEFT,
    RIGHT
};

// 位置結構
struct Position {
    int x;
    int y;

    Position(int x = 0, int y = 0) : x(x), y(y) {}

    bool operator==(const Position& other) const {
        return x == other.x && y == other.y;
    }
};

// 戰車結構
struct Tank {
    int id;
    Position pos;
    bool alive;

    Tank(int id, Position pos) : id(id), pos(pos), alive(true) {}
};

// 子彈結構
struct Bullet {
    Position pos;
    Direction dir;
    int owner_id;

    Bullet(Position pos, Direction dir, int owner_id)
        : pos(pos), dir(dir), owner_id(owner_id) {}

    // 更新子彈位置
    void move() {
        switch(dir) {
            case UP:    pos.y--; break;
            case DOWN:  pos.y++; break;
            case LEFT:  pos.x--; break;
            case RIGHT: pos.x++; break;
        }
    }
};

// 遊戲狀態結構
struct GameState {
    vector<shared_ptr<Tank>> tanks;
    vector<shared_ptr<Bullet>> bullets;
    bool game_over;
    int winner_id;

    GameState() : game_over(false), winner_id(-1) {}
};

#endif // GAME_TYPES_H