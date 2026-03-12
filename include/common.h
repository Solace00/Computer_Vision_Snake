#pragma once

enum class Command {
    NONE,
    LEFT,
    RIGHT,
    UP,
    DOWN
};

enum class GameState {
    PLAYING,
    GAME_OVER,
    WIN
};

namespace Config {
    constexpr int   WINDOW_W = 900;
    constexpr int   WINDOW_H = 900;

    constexpr int   GRID_SIZE = 30;
    constexpr float CELL_SIZE = 2.0f / GRID_SIZE;

    constexpr float MOVE_INTERVAL = 0.12f;

    constexpr float MOTION_THRESH = 20.0f;
    constexpr float AREA_MIN = 300.0f;
    constexpr int   CMD_THRESHOLD = 2;
}