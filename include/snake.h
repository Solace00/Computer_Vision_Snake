#pragma once
#include <deque>
#include "common.h"
#include "shader.h"

struct Cell {
    int x = 0;
    int y = 0;
    bool operator==(const Cell& o) const { return x == o.x && y == o.y; }
};

class Snake {
public:
    std::deque<Cell> body;
    Cell             food;
    Command          direction = Command::RIGHT;
    Command          nextDir = Command::RIGHT;
    GameState        state = GameState::PLAYING;
    int              score = 0;

    void init();
    void reset();
    void setDirection(Command cmd);
    bool step();
    void draw(const Shader& shader) const;
    void cleanup();

private:
    unsigned int VAO = 0, VBO = 0, EBO = 0;

    void spawnFood();
    bool checkSelfCollision() const;
    void drawCell(const Shader& shader,
        int col, int row,
        float r, float g, float b,
        float shrink = 0.0f) const;

    static float toNDC_X(int col);
    static float toNDC_Y(int row);
};