#pragma once
#include <vector>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

/**
 * Placement Utilities for 3D Props
 * 
 * This header provides helper functions to enforce two critical placement rules:
 * 1. No prop should be placed on top of the race track
 * 2. No two props should overlap each other
 */

namespace PlacementUtils {

    /**
     * Represents a placed 3D object with bounding sphere
     */
    struct PlacedObject {
        glm::vec3 position;  // Center of object in world space
        float radius;        // Bounding sphere radius
        
        PlacedObject(const glm::vec3& pos, float r) : position(pos), radius(r) {}
    };

    /**
     * Check if a 2D point is on or too close to the track centerline
     * 
     * @param p The point to test (in 2D world space, x-z plane)
     * @param centerline The track centerline points
     * @param roadWidth The width of the track
     * @param margin Additional safety margin beyond road edge
     * @return true if point is in forbidden zone (on track), false otherwise
     */
    bool isPointOnTrack(const glm::vec2& p, 
                        const std::vector<glm::vec2>& centerline,
                        float roadWidth,
                        float margin = 0.05f);

    /**
     * Check if a candidate position overlaps with any existing placed objects
     * 
     * @param candidatePos The position to test (in 3D world space)
     * @param candidateRadius The bounding sphere radius for the candidate
     * @param placed Vector of all previously placed objects
     * @return true if overlapping with any existing object, false otherwise
     */
    bool isOverlappingExisting(const glm::vec3& candidatePos,
                               float candidateRadius,
                               const std::vector<PlacedObject>& placed);

    /**
     * Compute shortest distance from a point to a line segment
     * Helper function for track distance calculations
     * 
     * @param p The point
     * @param a Start of line segment
     * @param b End of line segment
     * @return Distance from point to nearest point on segment
     */
    float distanceToSegment(const glm::vec2& p, 
                           const glm::vec2& a, 
                           const glm::vec2& b);

    /**
     * Standard bounding radii for different prop types
     * Smaller values allow more props to spawn closer together
     */
    namespace StandardRadii {
        constexpr float BILLBOARD = 0.10f;       // Reduced from 0.15f for denser placement
        constexpr float TIRE_BARRIER = 0.08f;    // Reduced from 0.10f for denser placement
        constexpr float GRANDSTAND = 0.20f;      // Small segment size for ring placement
        constexpr float STARTING_GATE = 0.25f;
        constexpr float RANK_POLE = 0.3f;
    }

} // namespace PlacementUtils
