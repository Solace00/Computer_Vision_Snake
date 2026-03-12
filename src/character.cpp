#include "character.h"
#include <cmath>
#include <algorithm>
#include <glad/glad.h>

// Simple identity/translation helpers (no GLM dependency)
static void mat4Identity(float* m) {
    for (int i = 0; i < 16; i++) m[i] = 0.0f;
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

static void mat4Translate(float* m, float tx, float ty) {
    mat4Identity(m);
    m[12] = tx;
    m[13] = ty;
}

static void mat4Scale(float* m, float sx, float sy) {
    mat4Identity(m);
    m[0] = sx;
    m[5] = sy;
}

static void mat4Rotate(float* m, float angle) {
    mat4Identity(m);
    float c = cosf(angle), s = sinf(angle);
    m[0] = c; m[4] = -s;
    m[1] = s; m[5] = c;
}

static void mat4Mul(float* out, const float* a, const float* b) {
    float tmp[16] = {};
    for (int row = 0; row < 4; row++)
        for (int col = 0; col < 4; col++)
            for (int k = 0; k < 4; k++)
                tmp[row + col * 4] += a[row + k * 4] * b[k + col * 4];
    for (int i = 0; i < 16; i++) out[i] = tmp[i];
}

// ── Geometry: a simple humanoid made of quads ──────────────────────────────
// Each part is drawn as a unit square scaled & translated in the vertex shader.

void Character::init() {
    // Simple quad: 2 triangles
    float verts[] = {
        // pos       // uv
        -0.5f,  0.5f,   0.0f, 1.0f,
         0.5f,  0.5f,   1.0f, 1.0f,
         0.5f, -0.5f,   1.0f, 0.0f,
        -0.5f, -0.5f,   0.0f, 0.0f,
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

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

void Character::update(Command cmd, float dt) {
    time += dt;

    float speed = Config::CHAR_SPEED;
    float targetTilt = 0.0f;

    switch (cmd) {
    case Command::LEFT:  x -= speed * dt; targetTilt = 0.3f; break;
    case Command::RIGHT: x += speed * dt; targetTilt = -0.3f; break;
    case Command::UP:    y += speed * dt; break;
    case Command::DOWN:  y -= speed * dt; break;
    default: break;
    }

    // Smooth tilt
    tilt += (targetTilt - tilt) * 10.0f * dt;

    // Bob when moving
    if (cmd != Command::NONE)
        bobOffset = sinf(time * 10.0f) * 0.008f;
    else
        bobOffset *= 0.85f; // decay

    clampPosition();
}

// Draw a simple stick-figure style character using multiple quads
void Character::draw(const Shader& shader) const {
    shader.use();
    glBindVertexArray(VAO);

    float asp = (float)Config::WINDOW_W / Config::WINDOW_H;

    // --- helper lambda to draw one quad part ---
    auto drawPart = [&](float ox, float oy, float sw, float sh,
        float r, float g, float b)
        {
            // Build transform: translate to char pos + offset, rotate by tilt, scale
            float T[16], S[16], R[16], tmp[16], model[16];
            mat4Translate(T, x + ox, y + oy + bobOffset);
            mat4Rotate(R, tilt);
            mat4Scale(S, sw / asp, sh);   // correct for aspect ratio
            mat4Mul(tmp, R, S);
            mat4Mul(model, T, tmp);

            shader.setMat4("model", model);
            shader.setVec4("color", r, g, b, 1.0f);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        };

    // Body parts (offsets relative to character centre)
    drawPart(0.0f, 0.05f, 0.06f, 0.12f, 0.25f, 0.55f, 1.00f);  // torso (blue)
    drawPart(0.0f, 0.14f, 0.05f, 0.05f, 1.00f, 0.85f, 0.70f);  // head (skin)
    drawPart(-0.05f, 0.05f, 0.02f, 0.08f, 0.20f, 0.45f, 0.90f);  // left arm
    drawPart(0.05f, 0.05f, 0.02f, 0.08f, 0.20f, 0.45f, 0.90f);  // right arm
    drawPart(-0.025f, -0.08f, 0.025f, 0.08f, 0.15f, 0.40f, 0.80f); // left leg
    drawPart(0.025f, -0.08f, 0.025f, 0.08f, 0.15f, 0.40f, 0.80f); // right leg

    // Eyes (white + pupil)
    drawPart(-0.012f, 0.145f, 0.012f, 0.012f, 1.0f, 1.0f, 1.0f);
    drawPart(0.012f, 0.145f, 0.012f, 0.012f, 1.0f, 1.0f, 1.0f);
    drawPart(-0.012f, 0.145f, 0.006f, 0.006f, 0.1f, 0.1f, 0.2f);
    drawPart(0.012f, 0.145f, 0.006f, 0.006f, 0.1f, 0.1f, 0.2f);

    glBindVertexArray(0);
}

void Character::cleanup() {
    if (VAO) { glDeleteVertexArrays(1, &VAO); VAO = 0; }
    if (VBO) { glDeleteBuffers(1, &VBO); VBO = 0; }
    if (EBO) { glDeleteBuffers(1, &EBO); EBO = 0; }
}

void Character::clampPosition() {
    x = std::max(-0.88f, std::min(0.88f, x));
    y = std::max(-0.88f, std::min(0.88f, y));
}