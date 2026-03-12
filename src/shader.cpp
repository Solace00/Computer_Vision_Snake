#include "shader.h"
#include <fstream>
#include <sstream>
#include <iostream>

Shader::Shader(const char* vertexPath, const char* fragmentPath) {
    std::string vertSrc = loadFile(vertexPath);
    std::string fragSrc = loadFile(fragmentPath);

    if (vertSrc.empty() || fragSrc.empty()) {
        std::cerr << "[Shader] Failed to load files:\n  "
            << vertexPath << "\n  " << fragmentPath << "\n";
        return;
    }

    unsigned int vert = compileShader(GL_VERTEX_SHADER, vertSrc);
    unsigned int frag = compileShader(GL_FRAGMENT_SHADER, fragSrc);

    ID = glCreateProgram();
    glAttachShader(ID, vert);
    glAttachShader(ID, frag);
    glLinkProgram(ID);

    int success;
    glGetProgramiv(ID, GL_LINK_STATUS, &success);
    if (!success) {
        char log[512];
        glGetProgramInfoLog(ID, 512, nullptr, log);
        std::cerr << "[Shader] Link error:\n" << log << "\n";
    }
    glDeleteShader(vert);
    glDeleteShader(frag);
}

void Shader::use() const { glUseProgram(ID); }

void Shader::setFloat(const std::string& n, float v) const {
    glUniform1f(glGetUniformLocation(ID, n.c_str()), v);
}
void Shader::setVec2(const std::string& n, float x, float y) const {
    glUniform2f(glGetUniformLocation(ID, n.c_str()), x, y);
}
void Shader::setVec3(const std::string& n, float x, float y, float z) const {
    glUniform3f(glGetUniformLocation(ID, n.c_str()), x, y, z);
}
void Shader::setVec4(const std::string& n, float x, float y, float z, float w) const {
    glUniform4f(glGetUniformLocation(ID, n.c_str()), x, y, z, w);
}
void Shader::setMat4(const std::string& n, const float* m) const {
    glUniformMatrix4fv(glGetUniformLocation(ID, n.c_str()), 1, GL_FALSE, m);
}

unsigned int Shader::compileShader(GLenum type, const std::string& src) {
    unsigned int id = glCreateShader(type);
    const char* c = src.c_str();
    glShaderSource(id, 1, &c, nullptr);
    glCompileShader(id);
    int success;
    glGetShaderiv(id, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[512];
        glGetShaderInfoLog(id, 512, nullptr, log);
        std::cerr << "[Shader] Compile error: " << log << "\n";
    }
    return id;
}

std::string Shader::loadFile(const char* path) {
    std::ifstream f(path);
    if (!f.is_open()) {
        std::cerr << "[Shader] Cannot open: " << path << "\n";
        return "";
    }
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}