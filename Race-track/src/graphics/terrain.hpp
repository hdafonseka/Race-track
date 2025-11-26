#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>
#include "road_mesh.hpp"

class Terrain {
public:
    Terrain();
    ~Terrain();

    void buildFromTrack(const std::vector<glm::vec2>& controlPoints, float size);
    void draw() const;
    void cleanup();

    unsigned int getTextureID() const { return textureID_; }

private:
    void setupMesh();
    void createTerrainTexture();
    glm::vec2 calculateCentroid(const std::vector<glm::vec2>& points);

    std::vector<RoadMesh::Vertex> vertices_;
    std::vector<unsigned int> indices_;
    
    unsigned int vao_;
    unsigned int vbo_;
    unsigned int ebo_;
    unsigned int textureID_;
    bool initialized_;
};
