#pragma once
#include "common.h"
#include "shader.h"

class Character {
public:
    float x = 0.0f;   // NDC coords [-1, 1]
    float y = 0.0f;
    float size = 0.12f;

    // Visual state
    float tilt = 0.0f;  // lean angle (radians)
    float bobOffset = 0.0f;  // vertical bob
    float time = 0.0f;

    // Initialise GPU resources
    void init();

    // Update position/animation from a command
    void update(Command cmd, float dt);

    // Draw using the provided shader
    void draw(const Shader& shader) const;

    void cleanup();

private:
    unsigned int VAO = 0, VBO = 0, EBO = 0;

    void clampPosition();
};