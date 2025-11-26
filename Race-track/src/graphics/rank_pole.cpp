#include "rank_pole.hpp"
#include "road_mesh.hpp"
#include "../algorithms/midpoint_circle.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <algorithm>
#include <set>

RankPole::RankPole()
    : vao_(0), vbo_(0), ebo_(0), textureID_(0), initialized_(false)
{
}

RankPole::~RankPole() {
    cleanup();
}

glm::vec2 RankPole::calculateCentroid(const std::vector<glm::vec2>& points) {
    if (points.empty()) return glm::vec2(0.0f);
    
    glm::vec2 sum(0.0f);
    for (const auto& p : points) {
        sum += p;
    }
    return sum / static_cast<float>(points.size());
}

void RankPole::buildFromTrack(const std::vector<glm::vec2>& controlPoints) {
    cleanup();
    vertices_.clear();
    indices_.clear();

    if (controlPoints.size() < 4) return;

    glm::vec2 center = calculateCentroid(controlPoints);
    
    // Find minimum distance to track edge
    float minDistToTrack = std::numeric_limits<float>::max();
    for (const auto& pt : controlPoints) {
        float dist = glm::length(pt - center);
        minDistToTrack = std::min(minDistToTrack, dist);
    }
    
    float poleRadius = 0.015f;
    float poleHeight = 0.5f;
    int radiusPixels = 100;
    
    // Place pole outside stadium (at 50% of track radius, outside the 40% stadium)
    float poleOffset = minDistToTrack * 0.5f;
    glm::vec3 poleBase(center.x + poleOffset, 0.02f, center.y);
    glm::vec3 poleTop(center.x + poleOffset, poleHeight, center.y);
    
    // Use midpoint circle algorithm
    std::vector<glm::ivec2> circlePoints = midpointCircle(glm::ivec2(0, 0), radiusPixels);
    
    std::set<std::pair<int, int>> uniquePoints;
    for (const auto& pt : circlePoints) {
        uniquePoints.insert({pt.x, pt.y});
    }
    
    struct AnglePoint {
        glm::vec2 pos;
        float angle;
    };
    std::vector<AnglePoint> sortedPoints;
    
    for (const auto& pt : uniquePoints) {
        glm::vec2 normalized(pt.first / (float)radiusPixels, pt.second / (float)radiusPixels);
        float angle = atan2(normalized.y, normalized.x);
        sortedPoints.push_back({normalized, angle});
    }
    
    std::sort(sortedPoints.begin(), sortedPoints.end(), 
              [](const AnglePoint& a, const AnglePoint& b) { return a.angle < b.angle; });
    
    size_t numPoints = sortedPoints.size();
    
    // Create cylindrical pole
    for (size_t i = 0; i < numPoints; ++i) {
        size_t next = (i + 1) % numPoints;
        
        glm::vec2 p1 = sortedPoints[i].pos;
        glm::vec2 p2 = sortedPoints[next].pos;
        
        glm::vec3 base1(poleBase.x + p1.x * poleRadius, poleBase.y, poleBase.z + p1.y * poleRadius);
        glm::vec3 base2(poleBase.x + p2.x * poleRadius, poleBase.y, poleBase.z + p2.y * poleRadius);
        glm::vec3 top1(poleTop.x + p1.x * poleRadius, poleTop.y, poleTop.z + p1.y * poleRadius);
        glm::vec3 top2(poleTop.x + p2.x * poleRadius, poleTop.y, poleTop.z + p2.y * poleRadius);
        
        glm::vec2 avgPos = (p1 + p2) * 0.5f;
        glm::vec3 normal = glm::normalize(glm::vec3(avgPos.x, 0, avgPos.y));
        
        unsigned int baseIdx = vertices_.size();
        vertices_.push_back({base1, normal, glm::vec2(0, 0)});
        vertices_.push_back({base2, normal, glm::vec2(1, 0)});
        vertices_.push_back({top2, normal, glm::vec2(1, 1)});
        vertices_.push_back({top1, normal, glm::vec2(0, 1)});
        
        indices_.push_back(baseIdx + 0);
        indices_.push_back(baseIdx + 1);
        indices_.push_back(baseIdx + 2);
        indices_.push_back(baseIdx + 0);
        indices_.push_back(baseIdx + 2);
        indices_.push_back(baseIdx + 3);
    }
    
    // Top cap
    unsigned int topCapBase = vertices_.size();
    vertices_.push_back({poleTop, glm::vec3(0, 1, 0), glm::vec2(0.5f, 0.5f)});
    
    for (const auto& pt : sortedPoints) {
        glm::vec3 pos(poleTop.x + pt.pos.x * poleRadius, poleTop.y, poleTop.z + pt.pos.y * poleRadius);
        vertices_.push_back({pos, glm::vec3(0, 1, 0), glm::vec2(0.5f + pt.pos.x * 0.5f, 0.5f + pt.pos.y * 0.5f)});
    }
    
    for (size_t i = 0; i < numPoints; ++i) {
        size_t next = (i + 1) % numPoints;
        indices_.push_back(topCapBase);
        indices_.push_back(topCapBase + 1 + i);
        indices_.push_back(topCapBase + 1 + next);
    }

    createPoleTexture();
    setupMesh();
}

void RankPole::setupMesh() {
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

void RankPole::createPoleTexture() {
    int width = 64;
    int height = 64;
    std::vector<unsigned char> data(width * height * 3);

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int idx = (y * width + x) * 3;
            // Metallic silver
            data[idx + 0] = 220;
            data[idx + 1] = 220;
            data[idx + 2] = 230;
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

void RankPole::draw() const {
    if (!initialized_) return;
    
    glBindVertexArray(vao_);
    glBindTexture(GL_TEXTURE_2D, textureID_);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void RankPole::cleanup() {
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (ebo_) glDeleteBuffers(1, &ebo_);
    if (textureID_) glDeleteTextures(1, &textureID_);
    vao_ = vbo_ = ebo_ = textureID_ = 0;
    initialized_ = false;
}
