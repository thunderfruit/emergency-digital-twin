#pragma once
#include <string>

// Compiles and links a program; throws with the GLSL log on failure.
class Shader {
public:
    Shader(const std::string& vertexPath, const std::string& fragmentPath);
    ~Shader();
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void use() const;
    unsigned id() const { return program_; }

private:
    unsigned program_ = 0;
};
