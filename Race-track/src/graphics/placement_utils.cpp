#include "placement_utils.hpp"
#include <glm/geometric.hpp>
#include <algorithm>
#include <cmath>

namespace PlacementUtils {

    // Configurable tolerances for placement rules
    // Smaller values = props can be placed closer to track and each other
    constexpr float TRACK_CLEARANCE_MARGIN = 0.02f;   // Minimal clearance from track edge
    constexpr float OVERLAP_TIGHTNESS = 0.7f;         // Factor for overlap checking (0.7 = 30% closer allowed)

    float distanceToSegment(const glm::vec2& p, const glm::vec2& a, const glm::vec2& b) {
        glm::vec2 ab = b - a;
        glm::vec2 ap = p - a;
        
        // Handle degenerate case where segment is a point
        float segmentLengthSq = glm::dot(ab, ab);
        if (segmentLengthSq < 1e-8f) {
            return glm::length(ap);
        }
        
        // Project point onto line, clamped to segment
        float t = glm::clamp(glm::dot(ap, ab) / segmentLengthSq, 0.0f, 1.0f);
        
        // Find closest point on segment
        glm::vec2 closestPoint = a + t * ab;
        
        // Return distance
        return glm::length(p - closestPoint);
    }

    bool isPointOnTrack(const glm::vec2& p, 
                        const std::vector<glm::vec2>& centerline,
                        float roadWidth,
                        float margin) {
        if (centerline.size() < 2) {
            return false;
        }
        
        // Calculate forbidden radius (half road width + minimal margin)
        // Use TRACK_CLEARANCE_MARGIN instead of large passed-in margin for looser placement
        float forbiddenRadius = (roadWidth * 0.5f) + TRACK_CLEARANCE_MARGIN;
        
        // Check distance to each segment of the centerline
        for (size_t i = 0; i < centerline.size(); ++i) {
            size_t nextIdx = (i + 1) % centerline.size();
            
            glm::vec2 segmentStart = centerline[i];
            glm::vec2 segmentEnd = centerline[nextIdx];
            
            float dist = distanceToSegment(p, segmentStart, segmentEnd);
            
            // If point is within forbidden zone, it's on the track
            if (dist < forbiddenRadius) {
                return true;
            }
        }
        
        return false;
    }

    bool isOverlappingExisting(const glm::vec3& candidatePos,
                               float candidateRadius,
                               const std::vector<PlacedObject>& placed) {
        for (const auto& obj : placed) {
            // Calculate distance between centers
            float dist = glm::length(candidatePos - obj.position);
            
            // Check if bounding spheres overlap (with tightness factor)
            // OVERLAP_TIGHTNESS allows props to be closer (0.7 = 30% closer)
            float minDist = (candidateRadius + obj.radius) * OVERLAP_TIGHTNESS;
            if (dist < minDist) {
                return true;  // Overlap detected
            }
        }
        
        return false;  // No overlap
    }

} // namespace PlacementUtils
