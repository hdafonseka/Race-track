#include "terrain.hpp"
#include "road_mesh.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

Terrain::Terrain()
    : vao_(0), vbo_(0), ebo_(0), textureID_(0), initialized_(false)
{
}

Terrain::~Terrain() {
    cleanup();
}

glm::vec2 Terrain::calculateCentroid(const std::vector<glm::vec2>& points) {
    if (points.empty()) return glm::vec2(0.0f);
    
    glm::vec2 sum(0.0f);
    for (const auto& p : points) {
        sum += p;
    }
    return sum / static_cast<float>(points.size());
}

void Terrain::buildFromTrack(const std::vector<glm::vec2>& controlPoints, float size) {
    cleanup();
    vertices_.clear();
    indices_.clear();

    if (controlPoints.size() < 4) return;

    glm::vec2 center = calculateCentroid(controlPoints);
    
    // Find the bounding box of the track
    float minX = controlPoints[0].x, maxX = controlPoints[0].x;
    float minY = controlPoints[0].y, maxY = controlPoints[0].y;
    
    for (const auto& pt : controlPoints) {
        minX = std::min(minX, pt.x);
        maxX = std::max(maxX, pt.x);
        minY = std::min(minY, pt.y);
        maxY = std::max(maxY, pt.y);
    }
    
    // Add padding to ensure track is always inside terrain (extended by 1 unit)
    float padding = size * 0.5f + 1.0f;  // Added 1 unit extension
    float terrainWidth = (maxX - minX) + padding;
    float terrainHeight = (maxY - minY) + padding;
    float halfWidth = terrainWidth / 2.0f;
    float halfHeight = terrainHeight / 2.0f;
    
    glm::vec3 positions[4] = {
        glm::vec3(center.x - halfWidth, -0.001f, center.y - halfHeight),
        glm::vec3(center.x + halfWidth, -0.001f, center.y - halfHeight),
        glm::vec3(center.x + halfWidth, -0.001f, center.y + halfHeight),
        glm::vec3(center.x - halfWidth, -0.001f, center.y + halfHeight)
    };

    glm::vec3 normal(0.0f, 1.0f, 0.0f);
    
    // UV coordinates for tiling
    float uvScale = std::max(terrainWidth, terrainHeight) / 0.5f;
    glm::vec2 uvs[4] = {
        glm::vec2(0.0f, 0.0f),
        glm::vec2(uvScale, 0.0f),
        glm::vec2(uvScale, uvScale),
        glm::vec2(0.0f, uvScale)
    };

    for (int i = 0; i < 4; ++i) {
        vertices_.push_back({positions[i], normal, uvs[i]});
    }

    indices_ = {0, 1, 2, 0, 2, 3};

    createTerrainTexture();
    setupMesh();
}

void Terrain::setupMesh() {
    if (vertices_.empty()) return;

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);

    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, vertices_.size() * sizeof(RoadMesh::Vertex), vertices_.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices_.size() * sizeof(unsigned int), indices_.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(RoadMesh::Vertex), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(RoadMesh::Vertex), (void*)offsetof(RoadMesh::Vertex, normal));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(RoadMesh::Vertex), (void*)offsetof(RoadMesh::Vertex, uv));

    glBindVertexArray(0);
    initialized_ = true;
}

void Terrain::createTerrainTexture() {
    int width = 128;
    int height = 128;
    std::vector<unsigned char> data(width * height * 3);

    // Create grass texture
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int idx = (y * width + x) * 3;
            
            // Grass green with variation
            int variation = (x * 11 + y * 17) % 30 - 15;
            data[idx + 0] = std::max(0, std::min(255, 40 + variation));   // R
            data[idx + 1] = std::max(0, std::min(255, 120 + variation));  // G
            data[idx + 2] = std::max(0, std::min(255, 50 + variation));   // B
        }
    }

    glGenTextures(1, &textureID_);
    glBindTexture(GL_TEXTURE_2D, textureID_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

void Terrain::draw() const {
    if (!initialized_) return;
    
    glBindVertexArray(vao_);
    glBindTexture(GL_TEXTURE_2D, textureID_);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void Terrain::cleanup() {
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (ebo_) glDeleteBuffers(1, &ebo_);
    if (textureID_) glDeleteTextures(1, &textureID_);
    vao_ = vbo_ = ebo_ = textureID_ = 0;
    initialized_ = false;
}
