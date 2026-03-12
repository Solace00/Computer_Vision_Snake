#include <iostream>
#include <string>
#include <chrono>
#include <vector>

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <opencv2/opencv.hpp>

#include "common.h"
#include "shader.h"
#include "snake.h"
#include "cv_processor.h"

// ── GLFW callbacks ─────────────────────────────────────────────
static void framebufferSizeCallback(GLFWwindow*, int w, int h) {
    glViewport(0, 0, w, h);
}
static void keyCallback(GLFWwindow* window, int key, int,
    int action, int) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

// ── Inline shaders ─────────────────────────────────────────────
static const char* BG_VERT = R"GLSL(
#version 330 core
layout(location = 0) in vec2 aPos;
out vec2 vPos;
void main() {
    vPos = aPos;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)GLSL";

static const char* BG_FRAG = R"GLSL(
#version 330 core
in  vec2 vPos;
out vec4 FragColor;
void main() {
    vec3 top    = vec3(0.04, 0.08, 0.04);
    vec3 bottom = vec3(0.01, 0.03, 0.01);
    float t = (vPos.y + 1.0) * 0.5;
    FragColor = vec4(mix(bottom, top, t), 1.0);
}
)GLSL";

static const char* GRID_FRAG = R"GLSL(
#version 330 core
out vec4 FragColor;
void main() {
    FragColor = vec4(0.08, 0.16, 0.08, 1.0);
}
)GLSL";

static const char* OVERLAY_VERT = R"GLSL(
#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;
out vec2 vUV;
void main() {
    vUV = aUV;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)GLSL";

static const char* OVERLAY_FRAG = R"GLSL(
#version 330 core
in  vec2 vUV;
out vec4 FragColor;
uniform sampler2D uTex;
void main() {
    FragColor = texture(uTex, vUV);
}
)GLSL";

// ── Inline shader compiler ─────────────────────────────────────
static unsigned int makeInlineShader(const char* vertSrc,
    const char* fragSrc) {
    auto compile = [](GLenum type, const char* src) {
        unsigned int id = glCreateShader(type);
        glShaderSource(id, 1, &src, nullptr);
        glCompileShader(id);
        int ok;
        glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[512];
            glGetShaderInfoLog(id, 512, nullptr, log);
            std::cerr << "[Shader] " << log << "\n";
        }
        return id;
        };
    unsigned int v = compile(GL_VERTEX_SHADER, vertSrc);
    unsigned int f = compile(GL_FRAGMENT_SHADER, fragSrc);
    unsigned int p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);
    glDeleteShader(v);
    glDeleteShader(f);
    return p;
}

// ── Upload cv::Mat as OpenGL texture ──────────────────────────
static unsigned int matToTexture(const cv::Mat& mat) {
    unsigned int tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    cv::Mat flipped;
    cv::flip(mat, flipped, 0);  // OpenGL Y is flipped vs OpenCV

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
        flipped.cols, flipped.rows, 0,
        GL_BGRA, GL_UNSIGNED_BYTE, flipped.data);
    return tex;
}

// ── Draw HUD (score + game over screen) ───────────────────────
static void drawHUD(unsigned int overlayVAO,
    unsigned int overlayProg,
    int score,
    GameState state)
{
    // Transparent BGRA canvas
    cv::Mat canvas(Config::WINDOW_H, Config::WINDOW_W,
        CV_8UC4, cv::Scalar(0, 0, 0, 0));

    // ── Score top-left ────────────────────────────────────────
    std::string scoreStr = "SCORE: " + std::to_string(score);

    // Score shadow
    cv::putText(canvas, scoreStr, { 22, 47 },
        cv::FONT_HERSHEY_DUPLEX, 1.2,
        cv::Scalar(0, 0, 0, 200), 3);
    // Score text (white)
    cv::putText(canvas, scoreStr, { 20, 45 },
        cv::FONT_HERSHEY_DUPLEX, 1.2,
        cv::Scalar(255, 255, 255, 230), 2);

    // ── Controls hint (bottom left) ───────────────────────────
    cv::putText(canvas, "Wave to move | ESC to quit",
        { 20, Config::WINDOW_H - 15 },
        cv::FONT_HERSHEY_SIMPLEX, 0.5,
        cv::Scalar(150, 150, 150, 180), 1);

    // ── Game Over overlay ─────────────────────────────────────
    if (state == GameState::GAME_OVER || state == GameState::WIN) {

        // Dark semi-transparent panel in the centre
        int panelW = 500, panelH = 300;
        int panelX = (Config::WINDOW_W - panelW) / 2;
        int panelY = (Config::WINDOW_H - panelH) / 2;

        // Panel background
        cv::rectangle(canvas,
            { panelX, panelY },
            { panelX + panelW, panelY + panelH },
            cv::Scalar(10, 10, 10, 210), cv::FILLED);
        // Panel border
        cv::rectangle(canvas,
            { panelX, panelY },
            { panelX + panelW, panelY + panelH },
            cv::Scalar(60, 180, 60, 255), 2);

        // Title text
        std::string title = (state == GameState::WIN)
            ? "YOU WIN!" : "GAME OVER";
        cv::Scalar titleColor = (state == GameState::WIN)
            ? cv::Scalar(60, 255, 60, 255)
            : cv::Scalar(60, 60, 255, 255);

        int baseline = 0;
        cv::Size titleSize = cv::getTextSize(
            title, cv::FONT_HERSHEY_DUPLEX, 2.5, 4, &baseline);

        cv::Point titlePos{
            panelX + (panelW - titleSize.width) / 2,
            panelY + 90
        };
        // Shadow
        cv::putText(canvas, title,
            titlePos + cv::Point(3, 3),
            cv::FONT_HERSHEY_DUPLEX, 2.5,
            cv::Scalar(0, 0, 0, 255), 4);
        // Main
        cv::putText(canvas, title, titlePos,
            cv::FONT_HERSHEY_DUPLEX, 2.5,
            titleColor, 4);

        // Final score line
        std::string fsText = "Score: " + std::to_string(score);
        cv::Size fsSize = cv::getTextSize(
            fsText, cv::FONT_HERSHEY_DUPLEX, 1.0, 2, &baseline);
        cv::putText(canvas, fsText,
            { panelX + (panelW - fsSize.width) / 2,
             panelY + 155 },
            cv::FONT_HERSHEY_DUPLEX, 1.0,
            cv::Scalar(200, 200, 200, 255), 2);

        // ── Restart button ────────────────────────────────────
        int btnW = 280, btnH = 55;
        int btnX = panelX + (panelW - btnW) / 2;
        int btnY = panelY + 190;

        // Button background
        cv::rectangle(canvas,
            { btnX, btnY },
            { btnX + btnW, btnY + btnH },
            cv::Scalar(30, 140, 30, 230), cv::FILLED);
        // Button border
        cv::rectangle(canvas,
            { btnX, btnY },
            { btnX + btnW, btnY + btnH },
            cv::Scalar(80, 255, 80, 255), 2);

        // Button text
        std::string rText = "Press R to Restart";
        cv::Size rSize = cv::getTextSize(
            rText, cv::FONT_HERSHEY_DUPLEX, 0.75, 1, &baseline);
        cv::putText(canvas, rText,
            { btnX + (btnW - rSize.width) / 2,
             btnY + btnH / 2 + rSize.height / 2 },
            cv::FONT_HERSHEY_DUPLEX, 0.75,
            cv::Scalar(255, 255, 255, 255), 1);
    }

    // Upload canvas as texture and draw fullscreen quad
    unsigned int tex = matToTexture(canvas);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(overlayProg);
    glUniform1i(glGetUniformLocation(overlayProg, "uTex"), 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glBindVertexArray(overlayVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);

    glDeleteTextures(1, &tex);
}

// ── main ───────────────────────────────────────────────────────
int main(int argc, char** argv) {
    int cameraIndex = 0;
    if (argc > 1) cameraIndex = std::stoi(argv[1]);

    // ── GLFW ─────────────────────────────────────────────────
    if (!glfwInit()) {
        std::cerr << "Failed to init GLFW\n";
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(
        Config::WINDOW_W, Config::WINDOW_H,
        "Webcam Snake", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetKeyCallback(window, keyCallback);
    glfwSwapInterval(1);

    // ── GLAD ─────────────────────────────────────────────────
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to load OpenGL\n";
        return -1;
    }
    std::cout << "[GL] " << glGetString(GL_VERSION) << "\n";

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // ── Background quad ───────────────────────────────────────
    float bgVerts[] = { -1,-1,  1,-1,  1,1,  -1,1 };
    unsigned int bgIdx[] = { 0,1,2,  2,3,0 };
    unsigned int bgVAO, bgVBO, bgEBO;
    glGenVertexArrays(1, &bgVAO);
    glGenBuffers(1, &bgVBO);
    glGenBuffers(1, &bgEBO);
    glBindVertexArray(bgVAO);
    glBindBuffer(GL_ARRAY_BUFFER, bgVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(bgVerts), bgVerts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, bgEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(bgIdx), bgIdx, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
        2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    unsigned int bgProg = makeInlineShader(BG_VERT, BG_FRAG);

    // ── Grid lines ────────────────────────────────────────────
    std::vector<float> gridVerts;
    int G = Config::GRID_SIZE;
    for (int i = 0; i <= G; i++) {
        float t = -1.0f + Config::CELL_SIZE * i;
        gridVerts.push_back(t);    gridVerts.push_back(-1.0f);
        gridVerts.push_back(t);    gridVerts.push_back(1.0f);
        gridVerts.push_back(-1.0f); gridVerts.push_back(t);
        gridVerts.push_back(1.0f); gridVerts.push_back(t);
    }
    int gridLineCount = (G + 1) * 2;

    unsigned int gridVAO, gridVBO;
    glGenVertexArrays(1, &gridVAO);
    glGenBuffers(1, &gridVBO);
    glBindVertexArray(gridVAO);
    glBindBuffer(GL_ARRAY_BUFFER, gridVBO);
    glBufferData(GL_ARRAY_BUFFER,
        gridVerts.size() * sizeof(float),
        gridVerts.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
        2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    unsigned int gridProg = makeInlineShader(BG_VERT, GRID_FRAG);

    // ── Overlay quad (UV coords for texture) ──────────────────
    float overlayVerts[] = {
        -1.0f, -1.0f,   0.0f, 0.0f,
         1.0f, -1.0f,   1.0f, 0.0f,
         1.0f,  1.0f,   1.0f, 1.0f,
        -1.0f,  1.0f,   0.0f, 1.0f,
    };
    unsigned int overlayIdx[] = { 0,1,2,  2,3,0 };
    unsigned int overlayVAO, overlayVBO, overlayEBO;
    glGenVertexArrays(1, &overlayVAO);
    glGenBuffers(1, &overlayVBO);
    glGenBuffers(1, &overlayEBO);
    glBindVertexArray(overlayVAO);
    glBindBuffer(GL_ARRAY_BUFFER, overlayVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(overlayVerts),
        overlayVerts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, overlayEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(overlayIdx),
        overlayIdx, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(float),
        (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
    unsigned int overlayProg = makeInlineShader(OVERLAY_VERT,
        OVERLAY_FRAG);

    // ── Snake shader (from files) ─────────────────────────────
    Shader snakeShader("shaders/character.vert",
        "shaders/character.frag");
    if (snakeShader.ID == 0) {
        std::cerr << "Snake shader failed to load\n";
        return -1;
    }

    // ── Snake ─────────────────────────────────────────────────
    Snake snake;
    snake.init();

    // ── CV ────────────────────────────────────────────────────
    CVProcessor cv;
    bool cvOk = cv.init(cameraIndex);
    if (!cvOk)
        std::cerr << "[Main] No camera — snake won't respond\n";

    std::cout << "\n=== Webcam Snake ===\n"
        << "  Wave your body left/right/up/down to steer\n"
        << "  Press R to restart after game over\n"
        << "  Press ESC to quit\n\n";

    // ── Timing ────────────────────────────────────────────────
    auto  lastTime = std::chrono::high_resolution_clock::now();
    float stepTimer = 0.0f;
    Command lastCmd = Command::NONE;

    // ── Main loop ─────────────────────────────────────────────
    while (!glfwWindowShouldClose(window)) {

        // Delta time
        auto now = std::chrono::high_resolution_clock::now();
        float dt = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;
        dt = std::min(dt, 0.05f);

        // ── CV ────────────────────────────────────────────────
        if (cvOk) {
            lastCmd = cv.update();
            cv::Mat dbg = cv.getDebugFrame();
            if (!dbg.empty()) {
                cv::imshow("Camera Feed", dbg);
                if (cv::waitKey(1) == 'q')
                    cv::destroyAllWindows();
            }
        }

        // ── Input ─────────────────────────────────────────────
        glfwPollEvents();

        // Restart
        if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS &&
            snake.state != GameState::PLAYING)
            snake.reset();

        // ── Snake update ──────────────────────────────────────
        if (snake.state == GameState::PLAYING) {
            snake.setDirection(lastCmd);
            stepTimer += dt;
            if (stepTimer >= Config::MOVE_INTERVAL) {
                stepTimer = 0.0f;
                snake.step();
            }
        }

        // ── Render ────────────────────────────────────────────
        glClearColor(0.01f, 0.03f, 0.01f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Background gradient
        glUseProgram(bgProg);
        glBindVertexArray(bgVAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // Grid lines
        glUseProgram(gridProg);
        glBindVertexArray(gridVAO);
        glDrawArrays(GL_LINES, 0, gridLineCount * 2);
        glBindVertexArray(0);

        // Snake + food
        snake.draw(snakeShader);

        // HUD (score + game over screen on top)
        drawHUD(overlayVAO, overlayProg,
            snake.score, snake.state);

        glfwSwapBuffers(window);
    }

    // ── Cleanup ───────────────────────────────────────────────
    snake.cleanup();
    cv.release();
    glDeleteVertexArrays(1, &bgVAO);
    glDeleteBuffers(1, &bgVBO);
    glDeleteBuffers(1, &bgEBO);
    glDeleteVertexArrays(1, &gridVAO);
    glDeleteBuffers(1, &gridVBO);
    glDeleteVertexArrays(1, &overlayVAO);
    glDeleteBuffers(1, &overlayVBO);
    glDeleteBuffers(1, &overlayEBO);
    glDeleteProgram(bgProg);
    glDeleteProgram(gridProg);
    glDeleteProgram(overlayProg);
    glfwTerminate();

    return 0;
}