#include "snake.h"
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <glad/glad.h>

// ── Coordinate helpers ─────────────────────────────────────────
float Snake::toNDC_X(int col) {
    return -1.0f + Config::CELL_SIZE * col + Config::CELL_SIZE * 0.5f;
}
float Snake::toNDC_Y(int row) {
    return -1.0f + Config::CELL_SIZE * row + Config::CELL_SIZE * 0.5f;
}

// ── init ───────────────────────────────────────────────────────
void Snake::init() {
    float verts[] = {
        -0.5f,  0.5f,
         0.5f,  0.5f,
         0.5f, -0.5f,
        -0.5f, -0.5f,
    };
    unsigned int idx[] = { 0,1,2,  2,3,0 };

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
        2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    std::srand((unsigned)std::time(nullptr));
    reset();
}

// ── reset ──────────────────────────────────────────────────────
void Snake::reset() {
    body.clear();
    score = 0;
    state = GameState::PLAYING;
    direction = Command::RIGHT;
    nextDir = Command::RIGHT;

    int midX = Config::GRID_SIZE / 2;
    int midY = Config::GRID_SIZE / 2;
    body.push_back({ midX,     midY });
    body.push_back({ midX - 1, midY });
    body.push_back({ midX - 2, midY });

    std::cout << "[Snake] Reset. Head at ("
        << midX << "," << midY << ")\n";
    spawnFood();
}

// ── spawnFood ──────────────────────────────────────────────────
void Snake::spawnFood() {
    Cell candidate;
    bool occupied;
    do {
        occupied = false;
        candidate = { std::rand() % Config::GRID_SIZE,
                      std::rand() % Config::GRID_SIZE };
        for (const auto& seg : body)
            if (seg == candidate) { occupied = true; break; }
    } while (occupied);
    food = candidate;
}

// ── setDirection ───────────────────────────────────────────────
void Snake::setDirection(Command cmd) {
    if (cmd == Command::NONE) return;

    bool badReverse =
        (cmd == Command::LEFT && direction == Command::RIGHT) ||
        (cmd == Command::RIGHT && direction == Command::LEFT) ||
        (cmd == Command::UP && direction == Command::DOWN) ||
        (cmd == Command::DOWN && direction == Command::UP);

    if (!badReverse)
        nextDir = cmd;
}

// ── step ───────────────────────────────────────────────────────
bool Snake::step() {
    if (state != GameState::PLAYING) return false;

    direction = nextDir;

    Cell head = body.front();
    switch (direction) {
    case Command::LEFT:  head.x -= 1; break;
    case Command::RIGHT: head.x += 1; break;
    case Command::UP:    head.y += 1; break;
    case Command::DOWN:  head.y -= 1; break;
    default: break;
    }

    // Wall collision
    //if (head.x < 0 || head.x >= Config::GRID_SIZE ||
    //    head.y < 0 || head.y >= Config::GRID_SIZE) {
    //    std::cout << "[Snake] Wall hit at ("
    //        << head.x << "," << head.y << ")\n";
    //    state = GameState::GAME_OVER;
    //    return false;
    //}

    // Wrap around — exit one side, enter the other
    if (head.x < 0)                  head.x = Config::GRID_SIZE - 1;
    if (head.x >= Config::GRID_SIZE) head.x = 0;
    if (head.y < 0)                  head.y = Config::GRID_SIZE - 1;
    if (head.y >= Config::GRID_SIZE) head.y = 0;

    body.push_front(head);

    // Food eaten
    if (head == food) {
        score++;
        std::cout << "[Snake] Food eaten! Score: " << score << "\n";
        if ((int)body.size() >= Config::GRID_SIZE * Config::GRID_SIZE)
            state = GameState::WIN;
        else
            spawnFood();
    }
    else {
        body.pop_back();
    }

    // Self collision
    if (checkSelfCollision()) {
        std::cout << "[Snake] Self collision!\n";
        state = GameState::GAME_OVER;
        return false;
    }

    return true;
}

bool Snake::checkSelfCollision() const {
    const Cell& head = body.front();
    for (size_t i = 1; i < body.size(); i++)
        if (body[i] == head) return true;
    return false;
}

// ── drawCell ───────────────────────────────────────────────────
void Snake::drawCell(const Shader& shader,
    int col, int row,
    float r, float g, float b,
    float shrink) const
{
    float cx = toNDC_X(col);
    float cy = toNDC_Y(row);
    float s = Config::CELL_SIZE * (1.0f - shrink);

    float model[16] = {
        s,    0.0f, 0.0f, 0.0f,
        0.0f, s,    0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        cx,   cy,   0.0f, 1.0f
    };

    shader.setMat4("model", model);
    shader.setVec4("color", r, g, b, 1.0f);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

// ── draw ───────────────────────────────────────────────────────
void Snake::draw(const Shader& shader) const {
    shader.use();
    glBindVertexArray(VAO);

    // Food — bright red with slight pulse effect via shrink
    drawCell(shader, food.x, food.y,
        1.0f, 0.15f, 0.15f, 0.08f);

    // Body segments
    for (size_t i = 0; i < body.size(); i++) {
        if (i == 0) {
            // Head — bright lime green
            drawCell(shader, body[i].x, body[i].y,
                0.2f, 1.0f, 0.3f, 0.02f);
        }
        else {
            // Body — fades darker toward tail
            float shade = 0.65f - (float)i /
                (float)body.size() * 0.35f;
            drawCell(shader, body[i].x, body[i].y,
                0.0f, shade, 0.12f, 0.1f);
        }
    }

    glBindVertexArray(0);
}

// ── cleanup ────────────────────────────────────────────────────
void Snake::cleanup() {
    if (VAO) { glDeleteVertexArrays(1, &VAO); VAO = 0; }
    if (VBO) { glDeleteBuffers(1, &VBO);      VBO = 0; }
    if (EBO) { glDeleteBuffers(1, &EBO);      EBO = 0; }
}