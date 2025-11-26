#pragma once
#include <vector>
#include <glm/glm.hpp>
#include <glad/glad.h>

class RoadMesh {
public:
    struct Vertex {
        glm::vec3 position;
        glm::vec3 normal;
        glm::vec2 uv;
    };

    RoadMesh();
    ~RoadMesh();

    void buildFromControlPoints(const std::vector<glm::vec2>& controlPoints, float roadWidth = 0.12f);
    void draw() const;
    void cleanup();

    bool isEmpty() const { return vertices_.empty(); }

private:
    std::vector<Vertex> vertices_;
    std::vector<unsigned int> indices_;
    
    GLuint vao_;
    GLuint vbo_;
    GLuint ebo_;
    bool initialized_;

    void setupMesh();
};
