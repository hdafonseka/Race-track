#pragma once
#include <string>
#include <glad/glad.h>
#include <glm/glm.hpp>

class ShaderProgram {
public:
    bool loadFromFiles(const std::string& vertPath, const std::string& fragPath);
    void use() const { if (program_) glUseProgram(program_); }
    GLuint id() const { return program_; }
    
    // Uniform setters
    void setBool(const std::string& name, bool value) const;
    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;
    void setVec3(const std::string& name, const glm::vec3& value) const;
    void setMat4(const std::string& name, const glm::mat4& mat) const;
    
private:
    GLuint program_{0};
    static std::string readFile(const std::string& path);
    static GLuint compile(GLenum type, const std::string& src);
};
