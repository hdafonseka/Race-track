#include "center_area.hpp"
#include "road_mesh.hpp"
#include "../algorithms/midpoint_circle.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <algorithm>
#include <set>

CenterArea::CenterArea()
    : vao_(0), vbo_(0), ebo_(0), textureID_(0), initialized_(false)
{
}

CenterArea::~CenterArea() {
    cleanup();
}

glm::vec2 CenterArea::calculateCentroid(const std::vector<glm::vec2>& points) {
    if (points.empty()) return glm::vec2(0.0f);
    
    glm::vec2 sum(0.0f);
    for (const auto& p : points) {
        sum += p;
    }
    return sum / static_cast<float>(points.size());
}

void CenterArea::buildFromTrack(const std::vector<glm::vec2>& controlPoints) {
    cleanup();
    vertices_.clear();
    indices_.clear();

    if (controlPoints.size() < 4) return;

    // Calculate track center (centroid)
    glm::vec2 center = calculateCentroid(controlPoints);
    
    // Create a platform/viewing area in the center
    float platformSize = 0.15f;
    float height = 0.02f;
    
    // Create a rectangular platform
    glm::vec3 positions[4] = {
        glm::vec3(center.x - platformSize, height, center.y - platformSize),
        glm::vec3(center.x + platformSize, height, center.y - platformSize),
        glm::vec3(center.x + platformSize, height, center.y + platformSize),
        glm::vec3(center.x - platformSize, height, center.y + platformSize)
    };

    glm::vec3 normal(0.0f, 1.0f, 0.0f);
    glm::vec2 uvs[4] = {
        glm::vec2(0.0f, 0.0f),
        glm::vec2(1.0f, 0.0f),
        glm::vec2(1.0f, 1.0f),
        glm::vec2(0.0f, 1.0f)
    };

    for (int i = 0; i < 4; ++i) {
        vertices_.push_back({positions[i], normal, uvs[i]});
    }

    // Indices for two triangles
    indices_ = {0, 1, 2, 0, 2, 3};

    // Add walls/barriers around the platform
    float wallHeight = 0.05f;
    for (int i = 0; i < 4; ++i) {
        int next = (i + 1) % 4;
        unsigned int baseIdx = vertices_.size();
        
        glm::vec3 p1 = positions[i];
        glm::vec3 p2 = positions[next];
        glm::vec3 wallDir = glm::normalize(glm::vec3(p2.x - p1.x, 0, p2.z - p1.z));
        glm::vec3 wallNormal = glm::vec3(-wallDir.z, 0, wallDir.x);

        // Wall quad
        vertices_.push_back({glm::vec3(p1.x, height, p1.z), wallNormal, glm::vec2(0, 0)});
        vertices_.push_back({glm::vec3(p2.x, height, p2.z), wallNormal, glm::vec2(1, 0)});
        vertices_.push_back({glm::vec3(p2.x, height + wallHeight, p2.z), wallNormal, glm::vec2(1, 1)});
        vertices_.push_back({glm::vec3(p1.x, height + wallHeight, p1.z), wallNormal, glm::vec2(0, 1)});

        indices_.push_back(baseIdx + 0);
        indices_.push_back(baseIdx + 1);
        indices_.push_back(baseIdx + 2);
        indices_.push_back(baseIdx + 0);
        indices_.push_back(baseIdx + 2);
        indices_.push_back(baseIdx + 3);
    }

    // Add center pole for race positions using midpoint circle algorithm
    float poleRadius = 0.01f;
    float poleHeight = 0.4f;
    int radiusPixels = 100; // Scale for midpoint algorithm
    
    glm::vec3 poleBase(center.x, height, center.y);
    glm::vec3 poleTop(center.x, height + poleHeight, center.y);
    
    // Use midpoint circle algorithm to generate circle points
    std::vector<glm::ivec2> circlePoints = midpointCircle(glm::ivec2(0, 0), radiusPixels);
    
    // Remove duplicates and sort by angle
    std::set<std::pair<int, int>> uniquePoints;
    for (const auto& pt : circlePoints) {
        uniquePoints.insert({pt.x, pt.y});
    }
    
    // Convert to sorted vector by angle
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
    
    // Create cylindrical pole using midpoint circle points
    size_t numPoints = sortedPoints.size();
    for (size_t i = 0; i < numPoints; ++i) {
        size_t next = (i + 1) % numPoints;
        
        glm::vec2 p1 = sortedPoints[i].pos;
        glm::vec2 p2 = sortedPoints[next].pos;
        
        // Scale to actual pole radius
        glm::vec3 base1(poleBase.x + p1.x * poleRadius, poleBase.y, poleBase.z + p1.y * poleRadius);
        glm::vec3 base2(poleBase.x + p2.x * poleRadius, poleBase.y, poleBase.z + p2.y * poleRadius);
        glm::vec3 top1(poleTop.x + p1.x * poleRadius, poleTop.y, poleTop.z + p1.y * poleRadius);
        glm::vec3 top2(poleTop.x + p2.x * poleRadius, poleTop.y, poleTop.z + p2.y * poleRadius);
        
        // Normal for this face (pointing outward)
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
    
    // Add pole top cap using midpoint circle
    unsigned int topCapBase = vertices_.size();
    vertices_.push_back({poleTop, glm::vec3(0, 1, 0), glm::vec2(0.5f, 0.5f)}); // Center vertex
    
    for (const auto& pt : sortedPoints) {
        glm::vec3 pos(poleTop.x + pt.pos.x * poleRadius, poleTop.y, poleTop.z + pt.pos.y * poleRadius);
        vertices_.push_back({pos, glm::vec3(0, 1, 0), glm::vec2(0.5f + pt.pos.x * 0.5f, 0.5f + pt.pos.y * 0.5f)});
    }
    
    for (size_t i = 0; i < numPoints; ++i) {
        size_t next = (i + 1) % numPoints;
        indices_.push_back(topCapBase); // Center
        indices_.push_back(topCapBase + 1 + i);
        indices_.push_back(topCapBase + 1 + next);
    }

    createCenterTexture();
    setupMesh();
}

void CenterArea::setupMesh() {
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

void CenterArea::createCenterTexture() {
    const int width = 512;
    const int height = 512;
    std::vector<unsigned char> data(width * height * 3);

    // Create a concrete/viewing platform texture
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int idx = (y * width + x) * 3;
            
            // Grid pattern for viewing platform
            bool isGridLine = (x % 64 < 4) || (y % 64 < 4);
            
            if (isGridLine) {
                // White grid lines
                data[idx + 0] = 255;
                data[idx + 1] = 255;
                data[idx + 2] = 255;
            } else {
                // Gray concrete with slight variation
                int variation = ((x * 7 + y * 13) % 30) - 15;
                unsigned char gray = 140 + variation;
                data[idx + 0] = gray;
                data[idx + 1] = gray;
                data[idx + 2] = gray;
            }
        }
    }

    glGenTextures(1, &textureID_);
    glBindTexture(GL_TEXTURE_2D, textureID_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

void CenterArea::draw() const {
    if (!initialized_ || indices_.empty()) return;
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void CenterArea::cleanup() {
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (ebo_) glDeleteBuffers(1, &ebo_);
    if (textureID_) glDeleteTextures(1, &textureID_);
    vao_ = vbo_ = ebo_ = textureID_ = 0;
    initialized_ = false;
}
