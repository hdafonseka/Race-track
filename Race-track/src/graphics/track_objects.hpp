#pragma once
#include <vector>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glad/glad.h>
#include "placement_utils.hpp"
#include "world_layout.hpp"

class TrackObjects {
public:
    TrackObjects();
    ~TrackObjects();

    void buildFromTrack(const std::vector<glm::vec2>& controlPoints);
    void buildFromWorldLayout(const WorldLayout& layout);
    void populateWorldLayout(const std::vector<glm::vec2>& controlPoints, WorldLayout& layout);
    void draw() const;
    void cleanup();
    void updateTextures(); // Call this when texture styles change
    
    // Set road width for track avoidance (default 0.12f)
    void setRoadWidth(float width) { roadWidth_ = width; }
    
    // Getters for texture IDs
    GLuint getTireBarrierTextureID() const { return tireBarrierTextureID_; }
    GLuint getGrandstandTextureID() const { return grandstandTextureID_; }
    GLuint getBillboardTextureID() const { return billboardTextureID_; }
    
    // User-configurable parameters
    int numTireBarriers = 5;
    float tireBarrierLength = 0.15f;
    int numGrandstands = 3;
    float grandstandLength = 0.3f;
    int numBillboards = 8;
    
    // Texture selection parameters (0-3 for different texture variants)
    int tireTextureStyle = 0;      // 0=Black, 1=Dark Gray, 2=Brown, 3=White
    int grandstandTextureStyle = 0; // 0=Red/Blue, 1=Green/Yellow, 2=Orange/Purple, 3=Rainbow
    int billboardTextureStyle = 0;  // 0=Red/Blue, 1=Green/Yellow, 2=Orange/White, 3=Multi-color

private:
    struct Vertex {
        glm::vec3 position;
        glm::vec3 normal;
        glm::vec2 uv;
    };
    
    struct ObjectGroup {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        GLuint vao;
        GLuint vbo;
        GLuint ebo;
        GLuint textureID;
        
        ObjectGroup() : vao(0), vbo(0), ebo(0), textureID(0) {}
    };

    void createTireBarriers(const std::vector<glm::vec2>& controlPoints);
    void createGrandstands(const std::vector<glm::vec2>& controlPoints);
    void createBillboards(const std::vector<glm::vec2>& controlPoints);
    
    // WorldLayout population methods
    void populateBarriers(const std::vector<glm::vec2>& controlPoints, WorldLayout& layout);
    void populateGrandstands(const std::vector<glm::vec2>& controlPoints, WorldLayout& layout);
    void populateBillboards(const std::vector<glm::vec2>& controlPoints, WorldLayout& layout);
    
    // Build geometry from WorldLayout
    void buildBarriersFromLayout(const WorldLayout& layout);
    void buildGrandstandsFromLayout(const WorldLayout& layout);
    void buildBillboardsFromLayout(const WorldLayout& layout);
    
    void createTireBarrierTexture();
    void createGrandstandTexture();
    void createBillboardTexture();
    void setupMesh(ObjectGroup& group);
    
    // Helper for fallback placement
    bool tryFallbackPlacement(glm::vec2& outPos, float offsetFromTrack, float radius, int maxTries);
    
    // Maximum counts for guaranteed placement
    static constexpr int MAX_BILLBOARDS = 8;
    static constexpr int MAX_GRANDSTANDS = 4;
    
    // Per-type collision radii (smaller to allow more objects)
    static constexpr float BILLBOARD_COLLISION_RADIUS  = 0.06f;
    static constexpr float GRANDSTAND_COLLISION_RADIUS = 0.18f;
    static constexpr float BARRIER_COLLISION_RADIUS    = 0.04f;
    
    // Per-type track margins
    static constexpr float BILLBOARD_TRACK_MARGIN  = 0.02f;
    static constexpr float GRANDSTAND_TRACK_MARGIN = 0.05f;
    static constexpr float BARRIER_TRACK_MARGIN    = 0.01f;

    ObjectGroup tireBarriers_;
    ObjectGroup grandstands_;
    ObjectGroup billboards_;
    
    // Per-type placement registries (separate to avoid cross-type blocking)
    std::vector<PlacementUtils::PlacedObject> billboardObjects_;
    std::vector<PlacementUtils::PlacedObject> grandstandObjects_;
    std::vector<PlacementUtils::PlacedObject> barrierObjects_;
    std::vector<glm::vec2> trackCenterline_;  // Copy of control points
    float roadWidth_ = 0.12f;  // Track width for avoidance
    
    GLuint tireBarrierTextureID_;
    GLuint grandstandTextureID_;
    GLuint billboardTextureID_;
    bool initialized_;
};
