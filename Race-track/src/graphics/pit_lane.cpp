#include "pit_lane.hpp"
#include "road_mesh.hpp"
#include <glm/gtc/matrix_transform.hpp>

PitLane::PitLane()
    : vao_(0), vbo_(0), ebo_(0), textureID_(0), initialized_(false)
{
}

PitLane::~PitLane() {
    cleanup();
}

void PitLane::buildFromTrack(const std::vector<glm::vec2>& controlPoints, float trackWidth, float pitOffset) {
    cleanup();
    vertices_.clear();
    indices_.clear();

    if (controlPoints.size() < 4) return;

    // Build pit lane along first section of track (longer - first 20% of points)
    size_t pitLength = std::min(controlPoints.size() / 5, controlPoints.size() - 1);
    pitLength = std::max(pitLength, size_t(2)); // At least 2 segments
    float pitWidth = 0.08f;
    float uvScale = 0.3f;

    for (size_t i = 0; i < pitLength; ++i) {
        glm::vec2 current = controlPoints[i];
        glm::vec2 tangent;

        if (i == 0) {
            tangent = glm::normalize(controlPoints[i + 1] - controlPoints[i]);
        } else if (i == pitLength - 1) {
            tangent = glm::normalize(controlPoints[i] - controlPoints[i - 1]);
        } else {
            tangent = glm::normalize(controlPoints[i + 1] - controlPoints[i - 1]);
        }

        glm::vec2 perpendicular(-tangent.y, tangent.x);
        
        // Offset pit lane to the side of main track
        float offsetDist = (trackWidth * 0.5f) + pitOffset + (pitWidth * 0.5f);
        glm::vec2 centerOffset = current + perpendicular * offsetDist;

        glm::vec3 leftPos(centerOffset.x - perpendicular.x * pitWidth * 0.5f, 0.01f, 
                         centerOffset.y - perpendicular.y * pitWidth * 0.5f);
        glm::vec3 rightPos(centerOffset.x + perpendicular.x * pitWidth * 0.5f, 0.01f,
                          centerOffset.y + perpendicular.y * pitWidth * 0.5f);

        glm::vec3 normal(0.0f, 1.0f, 0.0f);
        float u = static_cast<float>(i) * uvScale;

        vertices_.push_back({leftPos, normal, glm::vec2(0.0f, u)});
        vertices_.push_back({rightPos, normal, glm::vec2(1.0f, u)});
    }

    // Generate indices
    for (size_t i = 0; i < pitLength - 1; ++i) {
        unsigned int baseIndex = static_cast<unsigned int>(i * 2);
        indices_.push_back(baseIndex);
        indices_.push_back(baseIndex + 1);
        indices_.push_back(baseIndex + 2);
        indices_.push_back(baseIndex + 1);
        indices_.push_back(baseIndex + 3);
        indices_.push_back(baseIndex + 2);
    }
    
    // Build cuboid pit structure with opening facing the track
    float wallHeight = 0.15f;
    float structureWidth = pitWidth + 0.04f;
    
    // Build walls and roof for pit lane cuboid
    for (size_t i = 0; i < pitLength; ++i) {
        glm::vec2 current = controlPoints[i];
        glm::vec2 tangent;
        
        if (i == 0) {
            tangent = glm::normalize(controlPoints[i + 1] - controlPoints[i]);
        } else if (i == pitLength - 1) {
            tangent = glm::normalize(controlPoints[i] - controlPoints[i - 1]);
        } else {
            tangent = glm::normalize(controlPoints[i + 1] - controlPoints[i - 1]);
        }
        
        glm::vec2 perpendicular(-tangent.y, tangent.x);
        float offsetDist = (trackWidth * 0.5f) + pitOffset + (pitWidth * 0.5f);
        glm::vec2 centerPos = current + perpendicular * offsetDist;
        
        float halfWidth = structureWidth * 0.5f;
        
        // Back wall (outer side)
        glm::vec3 backBottomPos(centerPos.x + perpendicular.x * halfWidth, 0.01f, centerPos.y + perpendicular.y * halfWidth);
        glm::vec3 backTopPos(centerPos.x + perpendicular.x * halfWidth, wallHeight, centerPos.y + perpendicular.y * halfWidth);
        
        // Front edge (track side - no wall, just edge for roof)
        glm::vec3 frontBottomPos(centerPos.x - perpendicular.x * halfWidth, 0.01f, centerPos.y - perpendicular.y * halfWidth);
        glm::vec3 frontTopPos(centerPos.x - perpendicular.x * halfWidth, wallHeight, centerPos.y - perpendicular.y * halfWidth);
        
        float u = static_cast<float>(i) * 0.3f;
        glm::vec3 perpendicular3d(perpendicular.x, 0, perpendicular.y);
        
        // Back wall vertices
        vertices_.push_back({backBottomPos, perpendicular3d, glm::vec2(0.0f, u)});
        vertices_.push_back({backTopPos, perpendicular3d, glm::vec2(1.0f, u)});
        
        // Roof vertices
        vertices_.push_back({backTopPos, glm::vec3(0, 1, 0), glm::vec2(0.0f, u)});
        vertices_.push_back({frontTopPos, glm::vec3(0, 1, 0), glm::vec2(1.0f, u)});
    }
    
    // Generate indices for back wall
    unsigned int wallBaseIdx = static_cast<unsigned int>(pitLength * 2);
    for (size_t i = 0; i < pitLength - 1; ++i) {
        unsigned int idx = wallBaseIdx + static_cast<unsigned int>(i * 4);
        
        // Back wall
        indices_.push_back(idx);
        indices_.push_back(idx + 4);
        indices_.push_back(idx + 5);
        indices_.push_back(idx);
        indices_.push_back(idx + 5);
        indices_.push_back(idx + 1);
        
        // Roof
        indices_.push_back(idx + 2);
        indices_.push_back(idx + 6);
        indices_.push_back(idx + 7);
        indices_.push_back(idx + 2);
        indices_.push_back(idx + 7);
        indices_.push_back(idx + 3);
    }
    
    // End walls (left and right sides)
    if (pitLength >= 2) {
        glm::vec2 startPt = controlPoints[0];
        glm::vec2 endPt = controlPoints[pitLength - 1];
        glm::vec2 startTangent = glm::normalize(controlPoints[1] - controlPoints[0]);
        glm::vec2 endTangent = glm::normalize(controlPoints[pitLength - 1] - controlPoints[pitLength - 2]);
        glm::vec2 startPerp(-startTangent.y, startTangent.x);
        glm::vec2 endPerp(-endTangent.y, endTangent.x);
        
        float offsetDist = (trackWidth * 0.5f) + pitOffset + (pitWidth * 0.5f);
        float halfWidth = structureWidth * 0.5f;
        
        // Start wall
        glm::vec2 startCenter = startPt + startPerp * offsetDist;
        glm::vec3 startBackBottom(startCenter.x + startPerp.x * halfWidth, 0.01f, startCenter.y + startPerp.y * halfWidth);
        glm::vec3 startBackTop(startCenter.x + startPerp.x * halfWidth, wallHeight, startCenter.y + startPerp.y * halfWidth);
        glm::vec3 startFrontBottom(startCenter.x - startPerp.x * halfWidth, 0.01f, startCenter.y - startPerp.y * halfWidth);
        glm::vec3 startFrontTop(startCenter.x - startPerp.x * halfWidth, wallHeight, startCenter.y - startPerp.y * halfWidth);
        
        glm::vec3 startNormal(-startTangent.x, 0, -startTangent.y);
        unsigned int sIdx = vertices_.size();
        vertices_.push_back({startBackBottom, startNormal, glm::vec2(0, 0)});
        vertices_.push_back({startFrontBottom, startNormal, glm::vec2(1, 0)});
        vertices_.push_back({startFrontTop, startNormal, glm::vec2(1, 1)});
        vertices_.push_back({startBackTop, startNormal, glm::vec2(0, 1)});
        
        indices_.push_back(sIdx); indices_.push_back(sIdx + 1); indices_.push_back(sIdx + 2);
        indices_.push_back(sIdx); indices_.push_back(sIdx + 2); indices_.push_back(sIdx + 3);
        
        // End wall
        glm::vec2 endCenter = endPt + endPerp * offsetDist;
        glm::vec3 endBackBottom(endCenter.x + endPerp.x * halfWidth, 0.01f, endCenter.y + endPerp.y * halfWidth);
        glm::vec3 endBackTop(endCenter.x + endPerp.x * halfWidth, wallHeight, endCenter.y + endPerp.y * halfWidth);
        glm::vec3 endFrontBottom(endCenter.x - endPerp.x * halfWidth, 0.01f, endCenter.y - endPerp.y * halfWidth);
        glm::vec3 endFrontTop(endCenter.x - endPerp.x * halfWidth, wallHeight, endCenter.y - endPerp.y * halfWidth);
        
        glm::vec3 endNormal(endTangent.x, 0, endTangent.y);
        unsigned int eIdx = vertices_.size();
        vertices_.push_back({endFrontBottom, endNormal, glm::vec2(0, 0)});
        vertices_.push_back({endBackBottom, endNormal, glm::vec2(1, 0)});
        vertices_.push_back({endBackTop, endNormal, glm::vec2(1, 1)});
        vertices_.push_back({endFrontTop, endNormal, glm::vec2(0, 1)});
        
        indices_.push_back(eIdx); indices_.push_back(eIdx + 1); indices_.push_back(eIdx + 2);
        indices_.push_back(eIdx); indices_.push_back(eIdx + 2); indices_.push_back(eIdx + 3);
    }

    createPitTexture();
    setupMesh();
}

void PitLane::setupMesh() {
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

void PitLane::createPitTexture() {
    const int width = 256;
    const int height = 256;
    std::vector<unsigned char> data(width * height * 3);

    // Yellow and black stripes for pit lane
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int idx = (y * width + x) * 3;
            bool isYellow = ((y / 32) % 2) == 0;
            if (isYellow) {
                data[idx + 0] = 255; // R
                data[idx + 1] = 220; // G
                data[idx + 2] = 0;   // B
            } else {
                data[idx + 0] = 40;
                data[idx + 1] = 40;
                data[idx + 2] = 40;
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

void PitLane::draw() const {
    if (!initialized_ || indices_.empty()) return;
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void PitLane::cleanup() {
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (ebo_) glDeleteBuffers(1, &ebo_);
    if (textureID_) glDeleteTextures(1, &textureID_);
    vao_ = vbo_ = ebo_ = textureID_ = 0;
    initialized_ = false;
}
