#include "road_mesh.hpp"
#include "../algorithms/bresenham.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <set>

RoadMesh::RoadMesh()
    : vao_(0), vbo_(0), ebo_(0), initialized_(false)
{
}

RoadMesh::~RoadMesh() {
    cleanup();
}

void RoadMesh::buildFromControlPoints(const std::vector<glm::vec2>& controlPoints, float roadWidth) {
    cleanup();
    vertices_.clear();
    indices_.clear();

    if (controlPoints.size() < 2) return;

    // Use Bresenham's algorithm to create uniform road segments
    std::vector<glm::vec2> roadPoints;
    
    // Scale factor for Bresenham (convert to integer coordinates)
    float scale = 1000.0f;
    
    // Generate all points along the path using Bresenham
    for (size_t i = 0; i < controlPoints.size() - 1; ++i) {
        glm::ivec2 p0(controlPoints[i].x * scale, controlPoints[i].y * scale);
        glm::ivec2 p1(controlPoints[i + 1].x * scale, controlPoints[i + 1].y * scale);
        
        std::vector<glm::ivec2> linePoints = bresenhamLine(p0, p1);
        
        for (const auto& pt : linePoints) {
            roadPoints.push_back(glm::vec2(pt.x / scale, pt.y / scale));
        }
    }
    
    // Remove duplicates while preserving order
    std::vector<glm::vec2> uniquePoints;
    std::set<std::pair<int, int>> seen;
    
    for (const auto& pt : roadPoints) {
        int x = static_cast<int>(pt.x * scale);
        int y = static_cast<int>(pt.y * scale);
        auto key = std::make_pair(x, y);
        
        if (seen.find(key) == seen.end()) {
            seen.insert(key);
            uniquePoints.push_back(pt);
        }
    }
    
    if (uniquePoints.size() < 2) return;

    // Generate road ribbon from Bresenham points with uniform width
    float halfWidth = roadWidth * 0.5f;
    float uvScale = 0.5f;

    for (size_t i = 0; i < uniquePoints.size(); ++i) {
        glm::vec2 current = uniquePoints[i];
        glm::vec2 tangent;

        // Calculate tangent direction
        if (i == 0) {
            tangent = glm::normalize(uniquePoints[i + 1] - uniquePoints[i]);
        } else if (i == uniquePoints.size() - 1) {
            tangent = glm::normalize(uniquePoints[i] - uniquePoints[i - 1]);
        } else {
            glm::vec2 incoming = glm::normalize(uniquePoints[i] - uniquePoints[i - 1]);
            glm::vec2 outgoing = glm::normalize(uniquePoints[i + 1] - uniquePoints[i]);
            tangent = glm::normalize(incoming + outgoing);
        }

        // Perpendicular for road width (always normalized)
        glm::vec2 perpendicular = glm::normalize(glm::vec2(-tangent.y, tangent.x));

        // Left and right edge vertices
        glm::vec3 leftPos(current.x - perpendicular.x * halfWidth, 0.0f, current.y - perpendicular.y * halfWidth);
        glm::vec3 rightPos(current.x + perpendicular.x * halfWidth, 0.0f, current.y + perpendicular.y * halfWidth);

        glm::vec3 normal(0.0f, 1.0f, 0.0f);

        float u = static_cast<float>(i) * uvScale / 10.0f; // Adjusted for more points

        Vertex leftVertex{leftPos, normal, glm::vec2(0.0f, u)};
        Vertex rightVertex{rightPos, normal, glm::vec2(1.0f, u)};

        vertices_.push_back(leftVertex);
        vertices_.push_back(rightVertex);
    }

    // Generate indices for triangle strip
    for (size_t i = 0; i < uniquePoints.size() - 1; ++i) {
        unsigned int baseIndex = static_cast<unsigned int>(i * 2);

        indices_.push_back(baseIndex);
        indices_.push_back(baseIndex + 1);
        indices_.push_back(baseIndex + 2);

        indices_.push_back(baseIndex + 1);
        indices_.push_back(baseIndex + 3);
        indices_.push_back(baseIndex + 2);
    }

    setupMesh();
}

void RoadMesh::setupMesh() {
    if (vertices_.empty()) return;

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);

    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, vertices_.size() * sizeof(Vertex), vertices_.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices_.size() * sizeof(unsigned int), indices_.data(), GL_STATIC_DRAW);

    // Position attribute
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);

    // Normal attribute
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));

    // UV attribute
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));

    glBindVertexArray(0);
    initialized_ = true;
}

void RoadMesh::draw() const {
    if (!initialized_ || vertices_.empty()) return;

    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void RoadMesh::cleanup() {
    if (initialized_) {
        glDeleteVertexArrays(1, &vao_);
        glDeleteBuffers(1, &vbo_);
        glDeleteBuffers(1, &ebo_);
        vao_ = vbo_ = ebo_ = 0;
        initialized_ = false;
    }
}
