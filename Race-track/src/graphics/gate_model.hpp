#pragma once
#include <glm/glm.hpp>
#include <glad/glad.h>
#include <vector>
#include <string>

class GateModel {
public:
    struct Vertex {
        glm::vec3 position;
        glm::vec3 normal;
        glm::vec2 uv;
    };

    GateModel();
    ~GateModel();

    void initialize(const glm::vec3& position, const glm::vec2& direction);
    void draw() const;
    void cleanup();
    void loadTexture(const std::string& texturePath);

    GLuint getTextureID() const { return textureID_; }
    glm::mat4 getModelMatrix() const { return modelMatrix_; }

private:
    void setupMesh();
    void createDefaultTexture();

    std::vector<Vertex> vertices_;
    std::vector<unsigned int> indices_;
    
    GLuint vao_;
    GLuint vbo_;
    GLuint ebo_;
    GLuint textureID_;
    bool initialized_;

    glm::mat4 modelMatrix_;
};
