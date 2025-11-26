#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>

class Terrain;

/**
 * TrackFence - Perimeter fence around the terrain in 3D mode
 * 
 * Uses Bresenham line algorithm to place fence posts uniformly
 * along the terrain boundary.
 */
class TrackFence {
public:
    TrackFence();
    ~TrackFence();

    /**
     * Build fence around the terrain perimeter
     * Uses Bresenham to generate fence post positions
     * 
     * @param terrain Reference to the terrain object
     * @param trackCenterline Track centerline for placement validation
     * @param roadWidth Track width for placement validation
     */
    void buildFromTerrain(const std::vector<glm::vec2>& terrainCorners,
                          const std::vector<glm::vec2>& trackCenterline,
                          float roadWidth);

    void draw() const;
    void cleanup();

    bool isInitialized() const { return initialized_; }

private:
    struct Vertex {
        glm::vec3 position;
        glm::vec3 normal;
        glm::vec3 color;
    };

    void generateFenceMesh(const std::vector<glm::vec2>& fencePostLocations);
    void setupMesh();

    std::vector<Vertex> vertices_;
    std::vector<unsigned int> indices_;
    
    unsigned int vao_;
    unsigned int vbo_;
    unsigned int ebo_;
    bool initialized_;

    const float FENCE_HEIGHT = 1.0f;
    const float POST_WIDTH = 0.05f;
    const float RAIL_HEIGHT = 0.03f;
};
