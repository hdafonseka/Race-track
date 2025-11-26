#include "stadium.hpp"
#include "road_mesh.hpp"
#include "../algorithms/midpoint_circle.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <algorithm>
#include <set>

Stadium::Stadium()
    : vao_(0), vbo_(0), ebo_(0), textureID_(0), initialized_(false)
{
}

Stadium::~Stadium() {
    cleanup();
}

glm::vec2 Stadium::calculateCentroid(const std::vector<glm::vec2>& points) {
    if (points.empty()) return glm::vec2(0.0f);
    
    glm::vec2 sum(0.0f);
    for (const auto& p : points) {
        sum += p;
    }
    return sum / static_cast<float>(points.size());
}

void Stadium::buildFromTrack(const std::vector<glm::vec2>& controlPoints) {
    cleanup();
    vertices_.clear();
    indices_.clear();

    if (controlPoints.size() < 4) return;

    // Calculate track center and find minimum distance to track edge
    glm::vec2 center = calculateCentroid(controlPoints);
    
    // Find the closest point on the track to determine max safe radius
    float minDistToTrack = std::numeric_limits<float>::max();
    for (const auto& pt : controlPoints) {
        float dist = glm::length(pt - center);
        minDistToTrack = std::min(minDistToTrack, dist);
    }
    
    // Stadium parameters - moderate size, always fits within track
    float stadiumHeight = 0.25f;
    float wallThickness = 0.015f;
    int radiusPixels = 150;
    
    // Stadium radius is 55% of minimum distance to track edge
    float outerRadius = minDistToTrack * 0.55f;
    float innerRadius = outerRadius - wallThickness;
    
    // Use midpoint circle algorithm
    std::vector<glm::ivec2> circlePoints = midpointCircle(glm::ivec2(0, 0), radiusPixels);
    
    // Remove duplicates and sort by angle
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
    
    // Create cylindrical stadium walls with windows
    for (size_t i = 0; i < numPoints; ++i) {
        size_t next = (i + 1) % numPoints;
        
        glm::vec2 p1 = sortedPoints[i].pos;
        glm::vec2 p2 = sortedPoints[next].pos;
        
        // Outer wall vertices
        glm::vec3 outerBase1(center.x + p1.x * outerRadius, 0.0f, center.y + p1.y * outerRadius);
        glm::vec3 outerBase2(center.x + p2.x * outerRadius, 0.0f, center.y + p2.y * outerRadius);
        glm::vec3 outerTop1(center.x + p1.x * outerRadius, stadiumHeight, center.y + p1.y * outerRadius);
        glm::vec3 outerTop2(center.x + p2.x * outerRadius, stadiumHeight, center.y + p2.y * outerRadius);
        
        // Normal pointing outward
        glm::vec2 avgPos = (p1 + p2) * 0.5f;
        glm::vec3 normal = glm::normalize(glm::vec3(avgPos.x, 0, avgPos.y));
        
        // UV coordinates wrap around the cylinder
        float u1 = (float)i / (float)numPoints * 4.0f; // Scale for texture repeat
        float u2 = (float)next / (float)numPoints * 4.0f;
        
        unsigned int baseIdx = vertices_.size();
        
        // Outer wall face
        vertices_.push_back({outerBase1, normal, glm::vec2(u1, 0)});
        vertices_.push_back({outerBase2, normal, glm::vec2(u2, 0)});
        vertices_.push_back({outerTop2, normal, glm::vec2(u2, 1)});
        vertices_.push_back({outerTop1, normal, glm::vec2(u1, 1)});
        
        indices_.push_back(baseIdx + 0);
        indices_.push_back(baseIdx + 1);
        indices_.push_back(baseIdx + 2);
        indices_.push_back(baseIdx + 0);
        indices_.push_back(baseIdx + 2);
        indices_.push_back(baseIdx + 3);
        
        // Inner wall (facing inward)
        glm::vec3 innerBase1(center.x + p1.x * innerRadius, 0.0f, center.y + p1.y * innerRadius);
        glm::vec3 innerBase2(center.x + p2.x * innerRadius, 0.0f, center.y + p2.y * innerRadius);
        glm::vec3 innerTop1(center.x + p1.x * innerRadius, stadiumHeight, center.y + p1.y * innerRadius);
        glm::vec3 innerTop2(center.x + p2.x * innerRadius, stadiumHeight, center.y + p2.y * innerRadius);
        
        glm::vec3 innerNormal = -normal;
        
        baseIdx = vertices_.size();
        vertices_.push_back({innerBase2, innerNormal, glm::vec2(u2, 0)});
        vertices_.push_back({innerBase1, innerNormal, glm::vec2(u1, 0)});
        vertices_.push_back({innerTop1, innerNormal, glm::vec2(u1, 1)});
        vertices_.push_back({innerTop2, innerNormal, glm::vec2(u2, 1)});
        
        indices_.push_back(baseIdx + 0);
        indices_.push_back(baseIdx + 1);
        indices_.push_back(baseIdx + 2);
        indices_.push_back(baseIdx + 0);
        indices_.push_back(baseIdx + 2);
        indices_.push_back(baseIdx + 3);
    }
    
    // Top rim
    for (size_t i = 0; i < numPoints; ++i) {
        size_t next = (i + 1) % numPoints;
        glm::vec2 p1 = sortedPoints[i].pos;
        glm::vec2 p2 = sortedPoints[next].pos;
        
        glm::vec3 outerTop1(center.x + p1.x * outerRadius, stadiumHeight, center.y + p1.y * outerRadius);
        glm::vec3 outerTop2(center.x + p2.x * outerRadius, stadiumHeight, center.y + p2.y * outerRadius);
        glm::vec3 innerTop1(center.x + p1.x * innerRadius, stadiumHeight, center.y + p1.y * innerRadius);
        glm::vec3 innerTop2(center.x + p2.x * innerRadius, stadiumHeight, center.y + p2.y * innerRadius);
        
        unsigned int baseIdx = vertices_.size();
        vertices_.push_back({innerTop1, glm::vec3(0, 1, 0), glm::vec2(0, 0)});
        vertices_.push_back({innerTop2, glm::vec3(0, 1, 0), glm::vec2(1, 0)});
        vertices_.push_back({outerTop2, glm::vec3(0, 1, 0), glm::vec2(1, 1)});
        vertices_.push_back({outerTop1, glm::vec3(0, 1, 0), glm::vec2(0, 1)});
        
        indices_.push_back(baseIdx + 0);
        indices_.push_back(baseIdx + 1);
        indices_.push_back(baseIdx + 2);
        indices_.push_back(baseIdx + 0);
        indices_.push_back(baseIdx + 2);
        indices_.push_back(baseIdx + 3);
    }
    
    // Add roof - full circular dome covering the stadium
    // Center point of roof at peak
    glm::vec3 roofPeak(center.x, stadiumHeight + 0.05f, center.y);
    
    // Create dome roof from inner radius to center peak
    for (size_t i = 0; i < numPoints; ++i) {
        size_t next = (i + 1) % numPoints;
        glm::vec2 p1 = sortedPoints[i].pos;
        glm::vec2 p2 = sortedPoints[next].pos;
        
        glm::vec3 inner1(center.x + p1.x * innerRadius, stadiumHeight, center.y + p1.y * innerRadius);
        glm::vec3 inner2(center.x + p2.x * innerRadius, stadiumHeight, center.y + p2.y * innerRadius);
        
        // Calculate normal for dome segment
        glm::vec3 mid = (inner1 + inner2) * 0.5f;
        glm::vec3 toCenter = roofPeak - mid;
        glm::vec3 roofNormal = glm::normalize(toCenter);
        
        unsigned int baseIdx = vertices_.size();
        vertices_.push_back({inner1, roofNormal, glm::vec2(0, 0)});
        vertices_.push_back({inner2, roofNormal, glm::vec2(1, 0)});
        vertices_.push_back({roofPeak, roofNormal, glm::vec2(0.5f, 1)});
        
        indices_.push_back(baseIdx + 0);
        indices_.push_back(baseIdx + 1);
        indices_.push_back(baseIdx + 2);
    }

    createStadiumTexture();
    setupMesh();
}

void Stadium::setupMesh() {
    if (vertices_.empty()) return;

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);

    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, vertices_.size() * sizeof(RoadMesh::Vertex), vertices_.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices_.size() * sizeof(unsigned int), indices_.data(), GL_STATIC_DRAW);

    // Position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(RoadMesh::Vertex), (void*)0);
    // Normal
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(RoadMesh::Vertex), (void*)offsetof(RoadMesh::Vertex, normal));
    // UV
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(RoadMesh::Vertex), (void*)offsetof(RoadMesh::Vertex, uv));

    glBindVertexArray(0);
    initialized_ = true;
}

void Stadium::createStadiumTexture() {
    int width = 256;
    int height = 256;
    std::vector<unsigned char> data(width * height * 3);

    // Create concrete texture with windows
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int idx = (y * width + x) * 3;
            
            // Window pattern - every 32 pixels horizontally, 64 pixels vertically
            bool isWindow = ((x / 32) % 2 == 1) && ((y / 64) % 2 == 1) && (y > height / 8);
            
            if (isWindow) {
                // Light blue windows
                data[idx + 0] = 80;
                data[idx + 1] = 130;
                data[idx + 2] = 200;
            } else {
                // Concrete gray
                int variation = (x * 7 + y * 13) % 20 - 10;
                unsigned char gray = 170 + variation;
                data[idx + 0] = gray;
                data[idx + 1] = gray;
                data[idx + 2] = gray;
            }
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

void Stadium::draw() const {
    if (!initialized_) return;
    
    glBindVertexArray(vao_);
    glBindTexture(GL_TEXTURE_2D, textureID_);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void Stadium::cleanup() {
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (ebo_) glDeleteBuffers(1, &ebo_);
    if (textureID_) glDeleteTextures(1, &textureID_);
    vao_ = vbo_ = ebo_ = textureID_ = 0;
    initialized_ = false;
}
