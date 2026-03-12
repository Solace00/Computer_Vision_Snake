#pragma once
#include <string>
#include <glad/glad.h>

class Shader {
public:
    unsigned int ID = 0;

    Shader() = default;
    Shader(const char* vertexPath, const char* fragmentPath);

    void use() const;
    void setFloat(const std::string& name, float value) const;
    void setVec2(const std::string& name, float x, float y) const;
    void setVec3(const std::string& name, float x, float y, float z) const;
    void setVec4(const std::string& name, float x, float y, float z, float w) const;
    void setMat4(const std::string& name, const float* mat) const;

private:
    static unsigned int compileShader(GLenum type, const std::string& src);
    static std::string  loadFile(const char* path);
};