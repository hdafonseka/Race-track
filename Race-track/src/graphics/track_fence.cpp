#include "track_fence.hpp"
#include "terrain.hpp"
#include "placement_utils.hpp"
#include "../algorithms/bresenham.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

TrackFence::TrackFence()
    : vao_(0), vbo_(0), ebo_(0), initialized_(false)
{
}

TrackFence::~TrackFence() {
    cleanup();
}

void TrackFence::buildFromTerrain(const std::vector<glm::vec2>& terrainCorners,
                                   const std::vector<glm::vec2>& trackCenterline,
                                   float roadWidth) {
    cleanup();
    vertices_.clear();
    indices_.clear();

    if (terrainCorners.size() < 4 || trackCenterline.empty()) {
        return;
    }

    // === STEP 1: Generate fence perimeter using Bresenham ===
    // Convert terrain corners to grid space (scale up for better resolution)
    const float GRID_SCALE = 100.0f;  // 1 world unit = 100 grid units
    
    std::vector<glm::ivec2> gridCorners;
    for (const auto& corner : terrainCorners) {
        gridCorners.push_back(glm::ivec2(
            static_cast<int>(corner.x * GRID_SCALE),
            static_cast<int>(corner.y * GRID_SCALE)
        ));
    }

    // Use Bresenham to generate fence posts along each edge of terrain
    std::vector<glm::ivec2> gridFencePosts;
    for (size_t i = 0; i < gridCorners.size(); ++i) {
        size_t nextIdx = (i + 1) % gridCorners.size();
        
        // Generate points along this edge using Bresenham
        std::vector<glm::ivec2> edgePoints = bresenhamLine(gridCorners[i], gridCorners[nextIdx]);
        
        // Add all but the last point (to avoid duplicates at corners)
        for (size_t j = 0; j < edgePoints.size() - 1; ++j) {
            gridFencePosts.push_back(edgePoints[j]);
        }
    }

    // === STEP 2: Convert back to world space and filter invalid positions ===
    std::vector<glm::vec2> validFencePosts;
    
    for (const auto& gridPost : gridFencePosts) {
        glm::vec2 worldPos(
            static_cast<float>(gridPost.x) / GRID_SCALE,
            static_cast<float>(gridPost.y) / GRID_SCALE
        );

        // RULE: Fence posts must not be on the track
        // Use the same placement validation as other 3D props
        if (!PlacementUtils::isPointOnTrack(worldPos, trackCenterline, roadWidth, 0.02f)) {
            validFencePosts.push_back(worldPos);
        }
    }

    // Thin out posts if too dense (every Nth post)
    std::vector<glm::vec2> finalFencePosts;
    const int POST_SPACING = 3;  // Keep every 3rd post
    for (size_t i = 0; i < validFencePosts.size(); i += POST_SPACING) {
        finalFencePosts.push_back(validFencePosts[i]);
    }

    // === STEP 3: Generate 3D mesh from fence post locations ===
    if (!finalFencePosts.empty()) {
        generateFenceMesh(finalFencePosts);
        setupMesh();
    }
}

void TrackFence::generateFenceMesh(const std::vector<glm::vec2>& fencePostLocations) {
    vertices_.clear();
    indices_.clear();

    const glm::vec3 FENCE_COLOR(0.4f, 0.3f, 0.2f);  // Brown wood color
    const glm::vec3 RAIL_COLOR(0.5f, 0.4f, 0.3f);   // Lighter wood

    // === Generate vertical posts ===
    for (size_t i = 0; i < fencePostLocations.size(); ++i) {
        const glm::vec2& postXZ = fencePostLocations[i];
        unsigned int baseIdx = vertices_.size();

        // Post vertices (8 corners of a box)
        glm::vec3 basePos(postXZ.x, 0.0f, postXZ.y);
        
        // Bottom square
        vertices_.push_back({basePos + glm::vec3(-POST_WIDTH, 0.0f, -POST_WIDTH), glm::vec3(0, 1, 0), FENCE_COLOR});
        vertices_.push_back({basePos + glm::vec3(POST_WIDTH, 0.0f, -POST_WIDTH), glm::vec3(0, 1, 0), FENCE_COLOR});
        vertices_.push_back({basePos + glm::vec3(POST_WIDTH, 0.0f, POST_WIDTH), glm::vec3(0, 1, 0), FENCE_COLOR});
        vertices_.push_back({basePos + glm::vec3(-POST_WIDTH, 0.0f, POST_WIDTH), glm::vec3(0, 1, 0), FENCE_COLOR});
        
        // Top square
        vertices_.push_back({basePos + glm::vec3(-POST_WIDTH, FENCE_HEIGHT, -POST_WIDTH), glm::vec3(0, 1, 0), FENCE_COLOR});
        vertices_.push_back({basePos + glm::vec3(POST_WIDTH, FENCE_HEIGHT, -POST_WIDTH), glm::vec3(0, 1, 0), FENCE_COLOR});
        vertices_.push_back({basePos + glm::vec3(POST_WIDTH, FENCE_HEIGHT, POST_WIDTH), glm::vec3(0, 1, 0), FENCE_COLOR});
        vertices_.push_back({basePos + glm::vec3(-POST_WIDTH, FENCE_HEIGHT, POST_WIDTH), glm::vec3(0, 1, 0), FENCE_COLOR});

        // Post faces (simple indexed quads)
        // Front face
        indices_.insert(indices_.end(), {baseIdx+0, baseIdx+1, baseIdx+5, baseIdx+0, baseIdx+5, baseIdx+4});
        // Right face
        indices_.insert(indices_.end(), {baseIdx+1, baseIdx+2, baseIdx+6, baseIdx+1, baseIdx+6, baseIdx+5});
        // Back face
        indices_.insert(indices_.end(), {baseIdx+2, baseIdx+3, baseIdx+7, baseIdx+2, baseIdx+7, baseIdx+6});
        // Left face
        indices_.insert(indices_.end(), {baseIdx+3, baseIdx+0, baseIdx+4, baseIdx+3, baseIdx+4, baseIdx+7});
        // Top face
        indices_.insert(indices_.end(), {baseIdx+4, baseIdx+5, baseIdx+6, baseIdx+4, baseIdx+6, baseIdx+7});
    }

    // === Generate horizontal rails between posts ===
    for (size_t i = 0; i < fencePostLocations.size(); ++i) {
        size_t nextIdx = (i + 1) % fencePostLocations.size();
        
        const glm::vec2& postA = fencePostLocations[i];
        const glm::vec2& postB = fencePostLocations[nextIdx];
        
        // Calculate rail direction
        glm::vec2 railDir = postB - postA;
        float railLength = glm::length(railDir);
        
        // Skip if posts are too far apart
        if (railLength > 2.0f) continue;
        
        railDir = glm::normalize(railDir);
        glm::vec2 railPerp(-railDir.y, railDir.x);  // Perpendicular for thickness

        // Top rail (at 80% of fence height)
        float railY = FENCE_HEIGHT * 0.8f;
        unsigned int railBaseIdx = vertices_.size();

        glm::vec3 p0(postA.x, railY, postA.y);
        glm::vec3 p1(postB.x, railY, postB.y);
        glm::vec3 perpOffset(railPerp.x * RAIL_HEIGHT, 0.0f, railPerp.y * RAIL_HEIGHT);

        // Rail quad vertices
        vertices_.push_back({p0 - perpOffset, glm::vec3(0, 1, 0), RAIL_COLOR});
        vertices_.push_back({p1 - perpOffset, glm::vec3(0, 1, 0), RAIL_COLOR});
        vertices_.push_back({p1 + perpOffset, glm::vec3(0, 1, 0), RAIL_COLOR});
        vertices_.push_back({p0 + perpOffset, glm::vec3(0, 1, 0), RAIL_COLOR});

        // Rail quad indices
        indices_.insert(indices_.end(), {
            railBaseIdx+0, railBaseIdx+1, railBaseIdx+2,
            railBaseIdx+0, railBaseIdx+2, railBaseIdx+3
        });

        // Middle rail (at 50% of fence height)
        railY = FENCE_HEIGHT * 0.5f;
        railBaseIdx = vertices_.size();

        p0.y = railY;
        p1.y = railY;

        vertices_.push_back({p0 - perpOffset, glm::vec3(0, 1, 0), RAIL_COLOR});
        vertices_.push_back({p1 - perpOffset, glm::vec3(0, 1, 0), RAIL_COLOR});
        vertices_.push_back({p1 + perpOffset, glm::vec3(0, 1, 0), RAIL_COLOR});
        vertices_.push_back({p0 + perpOffset, glm::vec3(0, 1, 0), RAIL_COLOR});

        indices_.insert(indices_.end(), {
            railBaseIdx+0, railBaseIdx+1, railBaseIdx+2,
            railBaseIdx+0, railBaseIdx+2, railBaseIdx+3
        });
    }
}

void TrackFence::setupMesh() {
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
    
    // Color attribute
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, color));

    glBindVertexArray(0);

    initialized_ = true;
}

void TrackFence::draw() const {
    if (!initialized_ || vertices_.empty()) return;

    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, indices_.size(), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void TrackFence::cleanup() {
    if (vao_) {
        glDeleteVertexArrays(1, &vao_);
        vao_ = 0;
    }
    if (vbo_) {
        glDeleteBuffers(1, &vbo_);
        vbo_ = 0;
    }
    if (ebo_) {
        glDeleteBuffers(1, &ebo_);
        ebo_ = 0;
    }
    initialized_ = false;
    vertices_.clear();
    indices_.clear();
}
