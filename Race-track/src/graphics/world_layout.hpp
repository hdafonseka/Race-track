#pragma once
#include <vector>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

// Shared data structure for all world prop placements
// Used by both 2D preview and 3D rendering

struct BillboardPlacement {
    glm::vec3 position;
    glm::vec3 normal;      // facing direction
    float width;
    float height;
};

struct GrandstandPlacement {
    glm::vec3 position;
    glm::vec3 facingDir;   // direction toward track
    float width;
    float depth;
};

struct BarrierSegmentPlacement {
    glm::vec3 start;
    glm::vec3 end;
    float height;
};

struct WorldLayout {
    std::vector<BillboardPlacement> billboards;
    std::vector<GrandstandPlacement> grandstands;
    std::vector<BarrierSegmentPlacement> barriers;
    glm::vec3 stadiumCenter;
    glm::vec3 rankPolePos;
    
    void clear() {
        billboards.clear();
        grandstands.clear();
        barriers.clear();
        stadiumCenter = glm::vec3(0.0f);
        rankPolePos = glm::vec3(0.0f);
    }
};
