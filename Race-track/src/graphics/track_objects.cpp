#include "track_objects.hpp"
#include "placement_utils.hpp"
#include "road_mesh.hpp"
#include "../algorithms/midpoint_circle.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <algorithm>
#include <set>
#include <iostream>
#include <random>

TrackObjects::TrackObjects()
    : tireBarrierTextureID_(0), grandstandTextureID_(0), billboardTextureID_(0), initialized_(false)
{
}

TrackObjects::~TrackObjects() {
    cleanup();
}

void TrackObjects::buildFromTrack(const std::vector<glm::vec2>& controlPoints) {
    cleanup();
    
    tireBarriers_.vertices.clear();
    tireBarriers_.indices.clear();
    grandstands_.vertices.clear();
    grandstands_.indices.clear();
    billboards_.vertices.clear();
    billboards_.indices.clear();
    billboardObjects_.clear();
    grandstandObjects_.clear();
    barrierObjects_.clear();
    trackCenterline_ = controlPoints;  // Store for track avoidance

    if (controlPoints.size() < 4) return;

    createTireBarriers(controlPoints);
    createGrandstands(controlPoints);
    createBillboards(controlPoints);

    createTireBarrierTexture();
    createGrandstandTexture();
    createBillboardTexture();
    
    setupMesh(tireBarriers_);
    setupMesh(grandstands_);
    setupMesh(billboards_);
    
    initialized_ = true;
}

void TrackObjects::populateWorldLayout(const std::vector<glm::vec2>& controlPoints, WorldLayout& layout) {
    layout.clear();
    billboardObjects_.clear();
    grandstandObjects_.clear();
    barrierObjects_.clear();
    trackCenterline_ = controlPoints;
    
    if (controlPoints.size() < 4) return;
    
    // Compute stadium center (track centroid)
    glm::vec2 centroid2D(0.0f);
    for (const auto& pt : controlPoints) {
        centroid2D += pt;
    }
    centroid2D /= static_cast<float>(controlPoints.size());
    layout.stadiumCenter = glm::vec3(centroid2D.x, 0.0f, centroid2D.y);
    
    // Compute rank pole position (offset from centroid)
    layout.rankPolePos = layout.stadiumCenter + glm::vec3(0.0f, 0.0f, 0.15f);
    
    // Populate barriers
    populateBarriers(controlPoints, layout);
    
    // Populate grandstands
    populateGrandstands(controlPoints, layout);
    
    // Populate billboards
    populateBillboards(controlPoints, layout);
    
    std::cout << "[WorldLayout] Generated: barriers=" << layout.barriers.size()
              << " grandstands=" << layout.grandstands.size()
              << " billboards=" << layout.billboards.size() << std::endl;
}

void TrackObjects::buildFromWorldLayout(const WorldLayout& layout) {
    cleanup();
    
    tireBarriers_.vertices.clear();
    tireBarriers_.indices.clear();
    grandstands_.vertices.clear();
    grandstands_.indices.clear();
    billboards_.vertices.clear();
    billboards_.indices.clear();
    
    // Build geometry from layout positions
    buildBarriersFromLayout(layout);
    buildGrandstandsFromLayout(layout);
    buildBillboardsFromLayout(layout);
    
    createTireBarrierTexture();
    createGrandstandTexture();
    createBillboardTexture();
    
    setupMesh(tireBarriers_);
    setupMesh(grandstands_);
    setupMesh(billboards_);
    
    initialized_ = true;
}

// Helper function for fallback placement
// Attempts to find a valid random position around the track boundary
bool TrackObjects::tryFallbackPlacement(glm::vec2& outPos, float offsetFromTrack, float radius, int maxTries) {
    if (trackCenterline_.empty()) return false;
    
    // Calculate track bounds for random sampling
    float minX = trackCenterline_[0].x, maxX = trackCenterline_[0].x;
    float minY = trackCenterline_[0].y, maxY = trackCenterline_[0].y;
    
    for (const auto& pt : trackCenterline_) {
        minX = std::min(minX, pt.x);
        maxX = std::max(maxX, pt.x);
        minY = std::min(minY, pt.y);
        maxY = std::max(maxY, pt.y);
    }
    
    // Expand bounds slightly for outer placement
    float expansion = offsetFromTrack + radius;
    minX -= expansion;
    maxX += expansion;
    minY -= expansion;
    maxY += expansion;
    
    // Random number generator
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_real_distribution<float> distX(minX, maxX);
    std::uniform_real_distribution<float> distY(minY, maxY);
    
    for (int attempt = 0; attempt < maxTries; attempt++) {
        // Generate random position in outer area
        glm::vec2 candidatePos(distX(gen), distY(gen));
        
        // RULE 1: Must not be on track
        if (PlacementUtils::isPointOnTrack(candidatePos, trackCenterline_, roadWidth_, 0.01f)) {
            continue;
        }
        
        // RULE 2: Must not overlap existing objects (check ALL types for fallback)
        glm::vec3 pos3D(candidatePos.x, 0.0f, candidatePos.y);
        if (PlacementUtils::isOverlappingExisting(pos3D, radius, billboardObjects_) ||
            PlacementUtils::isOverlappingExisting(pos3D, radius, grandstandObjects_) ||
            PlacementUtils::isOverlappingExisting(pos3D, radius, barrierObjects_)) {
            continue;
        }
        
        // Valid position found
        outPos = candidatePos;
        return true;
    }
    
    return false;  // No valid position found after max tries
}

void TrackObjects::createTireBarriers(const std::vector<glm::vec2>& controlPoints) {
    if (numTireBarriers <= 0) return;
    
    float trackWidth = roadWidth_;
    float offsetFromTrack = trackWidth * 1.5f;  // Moderate offset from track edge
    float tireRadius = tireBarrierLength / 6.0f;
    float tireHeight = tireRadius * 0.8f;
    int tiresPerBarrier = std::max(3, static_cast<int>(tireBarrierLength / (tireRadius * 2.5f)));
    
    int placedCount = 0;
    int maxAttempts = numTireBarriers * 3;  // Try more positions if needed
    
    // Distribute tire barriers with significant spacing variation
    size_t totalPoints = controlPoints.size();
    size_t baseInterval = totalPoints / (numTireBarriers + 1);
    
    for (int attempt = 0; attempt < maxAttempts && placedCount < numTireBarriers; attempt++) {
        int b = placedCount;
        // Large variation: start at different positions with multiplier
        size_t i = ((b + 1) * baseInterval + (attempt * 7)) % totalPoints;
        if (i >= totalPoints) i = totalPoints - 1;
        
        glm::vec2 current = controlPoints[i];
        glm::vec2 tangent;
        
        if (i == controlPoints.size() - 1) {
            tangent = glm::normalize(controlPoints[i] - controlPoints[i - 1]);
        } else {
            tangent = glm::normalize(controlPoints[i + 1] - controlPoints[i]);
        }
        
        glm::vec2 perpendicular(-tangent.y, tangent.x);
        glm::vec2 barrierPos2D = current + perpendicular * offsetFromTrack;
        
        // RULE 1: Check if position is on track (using minimal margin for looser placement)
        if (PlacementUtils::isPointOnTrack(barrierPos2D, trackCenterline_, roadWidth_, 0.01f)) {
            continue;  // Skip, too close to track
        }
        
        // RULE 2: Check for overlap with OTHER BARRIERS ONLY
        glm::vec3 barrierPos3D(barrierPos2D.x, 0.0f, barrierPos2D.y);
        if (PlacementUtils::isOverlappingExisting(barrierPos3D, BARRIER_COLLISION_RADIUS, barrierObjects_)) {
            continue;  // Skip, overlaps with another object
        }
        
        // Position is valid - place the barrier and register it
        barrierObjects_.emplace_back(barrierPos3D, BARRIER_COLLISION_RADIUS);
        placedCount++;
        
        // Create stacked tire barrier using midpoint circle algorithm
        int stackLayers = 2;  // Two layers of tires
        float tireSpacing = tireRadius * 2.2f;  // Space between tire centers
        
        for (int t = 0; t < tiresPerBarrier; t++) {
            float tireOffset = (t - (tiresPerBarrier - 1) / 2.0f) * tireSpacing;
            glm::vec2 tireCenter2D = barrierPos2D + tangent * tireOffset;
            
            for (int layer = 0; layer < stackLayers; layer++) {
                float yOffset = layer * tireHeight * 0.9f;  // Stack tires vertically
                float xzOffset = (layer % 2) * tireRadius * 0.3f;  // Slight offset for staggered look
                
                glm::vec2 layerCenter = tireCenter2D + perpendicular * xzOffset;
                glm::vec3 tireCenter3D(layerCenter.x, yOffset, layerCenter.y);
                
                // Use midpoint circle to generate tire shape
                int circleRadius = static_cast<int>(tireRadius * 100);  // Scale for algorithm
                auto circlePoints = midpointCircle(glm::ivec2(0, 0), circleRadius);
                
                // Create cylindrical tire from circle points
                int numSegments = 16;  // Circular segments around tire
                float angleStep = 2.0f * 3.14159f / numSegments;
                
                for (int seg = 0; seg < numSegments; seg++) {
                    float angle = seg * angleStep;
                    float nextAngle = (seg + 1) * angleStep;
                    
                    float cos1 = std::cos(angle);
                    float sin1 = std::sin(angle);
                    float cos2 = std::cos(nextAngle);
                    float sin2 = std::sin(nextAngle);
                    
                    // Create quad for tire segment
                    unsigned int baseIdx = tireBarriers_.vertices.size();
                    
                    // Bottom ring
                    glm::vec3 p1 = tireCenter3D + glm::vec3(cos1 * tireRadius, 0, sin1 * tireRadius);
                    glm::vec3 p2 = tireCenter3D + glm::vec3(cos2 * tireRadius, 0, sin2 * tireRadius);
                    // Top ring
                    glm::vec3 p3 = tireCenter3D + glm::vec3(cos1 * tireRadius, tireHeight, sin1 * tireRadius);
                    glm::vec3 p4 = tireCenter3D + glm::vec3(cos2 * tireRadius, tireHeight, sin2 * tireRadius);
                    
                    glm::vec3 normal = glm::normalize(glm::vec3((cos1 + cos2) * 0.5f, 0, (sin1 + sin2) * 0.5f));
                    
                    // Outer surface
                    tireBarriers_.vertices.push_back({p1, normal, glm::vec2(0, 0)});
                    tireBarriers_.vertices.push_back({p2, normal, glm::vec2(1, 0)});
                    tireBarriers_.vertices.push_back({p4, normal, glm::vec2(1, 1)});
                    tireBarriers_.vertices.push_back({p3, normal, glm::vec2(0, 1)});
                    
                    tireBarriers_.indices.insert(tireBarriers_.indices.end(), {
                        baseIdx+0, baseIdx+1, baseIdx+2, baseIdx+0, baseIdx+2, baseIdx+3
                    });
                }
            }
        }
    }
}

void TrackObjects::createGrandstands(const std::vector<glm::vec2>& controlPoints) {
    if (numGrandstands <= 0 || controlPoints.size() < 3) return;
    
    // RING PLACEMENT STRATEGY: Small grandstand segments along outer boundary
    
    // Visual scale for appearance (does NOT affect collision radius)
    constexpr float STAND_VISUAL_SCALE = 1.3f;
    
    // Smaller segment dimensions for ring placement
    float trackWidth = roadWidth_;
    float offsetFromTrack = trackWidth * 2.5f;  // Position behind fence/barrier
    
    // Base dimensions (used for collision)
    float baseSegmentLength = grandstandLength * 0.5f;
    float baseStandDepth = baseSegmentLength * 0.3f;
    
    // Visual dimensions (scaled up for appearance)
    float segmentLength = baseSegmentLength * STAND_VISUAL_SCALE;
    float standHeight = 0.025f * STAND_VISUAL_SCALE;
    float standDepth = baseStandDepth * STAND_VISUAL_SCALE;
    int numLevels = 3;  // Fewer levels for smaller segments
    float levelStepBack = 0.015f * STAND_VISUAL_SCALE;
    
    // Calculate track centroid for facing direction
    glm::vec2 trackCentroid(0.0f);
    for (const auto& pt : controlPoints) {
        trackCentroid += pt;
    }
    trackCentroid /= static_cast<float>(controlPoints.size());
    
    // Determine target positions along the outer boundary
    int requested = numGrandstands;
    int target = std::min(requested, MAX_GRANDSTANDS);
    size_t totalPoints = controlPoints.size();
    
    // Calculate even spacing indices along the track perimeter
    std::vector<size_t> targetIndices;
    if (target == 1) {
        targetIndices.push_back(0);
    } else {
        for (int s = 0; s < target; s++) {
            size_t idx = (s * totalPoints) / target;
            targetIndices.push_back(idx % totalPoints);
        }
    }
    
    int placedCount = 0;
    // Reduce radius slightly for tighter packing
    float standRadius = PlacementUtils::StandardRadii::GRANDSTAND * 0.75f;
    
    // Place grandstand segments at target positions around the ring
    for (size_t targetIdx : targetIndices) {
        // Try the target position and nearby positions if needed
        bool placed = false;
        
        for (int offset = 0; offset < 5 && !placed; offset++) {
            size_t i = (targetIdx + offset) % totalPoints;
            
            // Get track tangent at this position
            glm::vec2 current = controlPoints[i];
            glm::vec2 tangent;
            
            if (i == controlPoints.size() - 1) {
                tangent = glm::normalize(controlPoints[i] - controlPoints[i - 1]);
            } else {
                tangent = glm::normalize(controlPoints[i + 1] - controlPoints[i]);
            }
            
            // Outward normal (perpendicular to track direction)
            glm::vec2 outwardNormal(-tangent.y, tangent.x);
            
            // Position grandstand outside the boundary
            glm::vec2 standPos2D = current + outwardNormal * offsetFromTrack;
            
            // RULE 1: Check if position is on track
            if (PlacementUtils::isPointOnTrack(standPos2D, trackCenterline_, roadWidth_, 0.01f)) {
                continue;
            }
            
            // RULE 2: Check for overlap with OTHER GRANDSTANDS ONLY
            glm::vec3 standPos3D(standPos2D.x, 0.0f, standPos2D.y);
            if (PlacementUtils::isOverlappingExisting(standPos3D, GRANDSTAND_COLLISION_RADIUS, grandstandObjects_)) {
                continue;
            }
            
            // Position is valid - place the grandstand segment
            grandstandObjects_.emplace_back(standPos3D, GRANDSTAND_COLLISION_RADIUS);
            placedCount++;
            placed = true;
            
            // Compute direction to face the track (toward centroid)
            glm::vec2 toTrack = glm::normalize(trackCentroid - standPos2D);
            glm::vec2 standTangent = toTrack;
            glm::vec2 standPerpendicular(-standTangent.y, standTangent.x);
            
            // Create small tiered grandstand segment geometry
            for (int level = 0; level < numLevels; level++) {
                float heightOffset = level * standHeight;
                float depthOffset = level * levelStepBack;
                float currentDepth = standDepth - depthOffset;
                
                glm::vec2 levelFront = standPos2D - standTangent * depthOffset;
                glm::vec2 levelBack = levelFront - standTangent * currentDepth;
                
                unsigned int baseIdx = grandstands_.vertices.size();
                
                // Front edge vertices (left and right)
                grandstands_.vertices.push_back({
                    glm::vec3(levelFront.x - standPerpendicular.x * segmentLength * 0.5f, 
                             heightOffset, 
                             levelFront.y - standPerpendicular.y * segmentLength * 0.5f),
                    glm::vec3(standTangent.x, 0, standTangent.y),
                    glm::vec2(0, static_cast<float>(level) / numLevels)
                });
                
                grandstands_.vertices.push_back({
                    glm::vec3(levelFront.x + standPerpendicular.x * segmentLength * 0.5f, 
                             heightOffset, 
                             levelFront.y + standPerpendicular.y * segmentLength * 0.5f),
                    glm::vec3(standTangent.x, 0, standTangent.y),
                    glm::vec2(1, static_cast<float>(level) / numLevels)
                });
                
                // Back edge vertices (left and right)
                grandstands_.vertices.push_back({
                    glm::vec3(levelBack.x - standPerpendicular.x * segmentLength * 0.5f, 
                             heightOffset + standHeight, 
                             levelBack.y - standPerpendicular.y * segmentLength * 0.5f),
                    glm::vec3(-standTangent.x, 0, -standTangent.y),
                    glm::vec2(0, static_cast<float>(level + 1) / numLevels)
                });
                
                grandstands_.vertices.push_back({
                    glm::vec3(levelBack.x + standPerpendicular.x * segmentLength * 0.5f, 
                             heightOffset + standHeight, 
                             levelBack.y + standPerpendicular.y * segmentLength * 0.5f),
                    glm::vec3(-standTangent.x, 0, -standTangent.y),
                    glm::vec2(1, static_cast<float>(level + 1) / numLevels)
                });
                
                // Triangles for this tier
                grandstands_.indices.push_back(baseIdx + 0);
                grandstands_.indices.push_back(baseIdx + 2);
                grandstands_.indices.push_back(baseIdx + 1);
                
                grandstands_.indices.push_back(baseIdx + 1);
                grandstands_.indices.push_back(baseIdx + 2);
                grandstands_.indices.push_back(baseIdx + 3);
            }
        }
        
        if (!placed) {
            std::cout << "[Grandstands] Could not place segment " << (placedCount + 1) 
                      << " near target position" << std::endl;
        }
    }
    
    std::cout << "[Grandstands] requested=" << requested
              << " target=" << target
              << " placed=" << placedCount
              << " (Visual scale = " << STAND_VISUAL_SCALE << ")" << std::endl;
}

void TrackObjects::createBillboards(const std::vector<glm::vec2>& controlPoints) {
    if (numBillboards <= 0) return;
    
    float trackWidth = roadWidth_;
    float offsetFromTrack = trackWidth * 1.3f;  // Closer to track but still safe
    float billboardWidth = 0.15f;
    float billboardHeight = 0.10f;
    
    int requested = numBillboards;
    int target = std::min(requested, MAX_BILLBOARDS);
    int placedCount = 0;
    int maxAttempts = target * 5;  // More attempts per billboard
    
    // Phase 1: Procedural placement along track boundary
    size_t totalPoints = controlPoints.size();
    size_t baseInterval = totalPoints / (target + 1);
    
    for (int attempt = 0; attempt < maxAttempts && placedCount < target; attempt++) {
        int bb = placedCount;
        size_t shift = (totalPoints * 2) / 5;
        size_t i = (shift + (bb * baseInterval) + (attempt * 13)) % totalPoints;
        if (i >= totalPoints) i = totalPoints - 1;
        
        glm::vec2 current = controlPoints[i];
        glm::vec2 tangent;
        
        if (i == controlPoints.size() - 1) {
            tangent = glm::normalize(controlPoints[i] - controlPoints[i - 1]);
        } else {
            tangent = glm::normalize(controlPoints[i + 1] - controlPoints[i]);
        }
        
        glm::vec2 perpendicular(-tangent.y, tangent.x);
        glm::vec2 billboardPos2D = current + perpendicular * offsetFromTrack;
        
        // RULE 1: Check if position is on track
        if (PlacementUtils::isPointOnTrack(billboardPos2D, trackCenterline_, roadWidth_, 0.01f)) {
            continue;
        }
        
        // RULE 2: Check for overlap with OTHER BILLBOARDS ONLY
        glm::vec3 billboardPos3D(billboardPos2D.x, 0.0f, billboardPos2D.y);
        if (PlacementUtils::isOverlappingExisting(billboardPos3D, BILLBOARD_COLLISION_RADIUS, billboardObjects_)) {
            continue;
        }
        
        // Position is valid - place the billboard and register it
        billboardObjects_.emplace_back(billboardPos3D, BILLBOARD_COLLISION_RADIUS);
        placedCount++;
        
        unsigned int baseIdx = billboards_.vertices.size();
        
        // Create rectangular billboard facing track
        float baseHeight = 0.05f;
        
        billboards_.vertices.push_back({
            glm::vec3(billboardPos2D.x - tangent.x * billboardWidth * 0.5f, baseHeight, billboardPos2D.y - tangent.y * billboardWidth * 0.5f),
            glm::vec3(-perpendicular.x, 0, -perpendicular.y),
            glm::vec2(0, 0)
        });
        
        billboards_.vertices.push_back({
            glm::vec3(billboardPos2D.x + tangent.x * billboardWidth * 0.5f, baseHeight, billboardPos2D.y + tangent.y * billboardWidth * 0.5f),
            glm::vec3(-perpendicular.x, 0, -perpendicular.y),
            glm::vec2(1, 0)
        });
        
        billboards_.vertices.push_back({
            glm::vec3(billboardPos2D.x - tangent.x * billboardWidth * 0.5f, baseHeight + billboardHeight, billboardPos2D.y - tangent.y * billboardWidth * 0.5f),
            glm::vec3(-perpendicular.x, 0, -perpendicular.y),
            glm::vec2(0, 1)
        });
        
        billboards_.vertices.push_back({
            glm::vec3(billboardPos2D.x + tangent.x * billboardWidth * 0.5f, baseHeight + billboardHeight, billboardPos2D.y + tangent.y * billboardWidth * 0.5f),
            glm::vec3(-perpendicular.x, 0, -perpendicular.y),
            glm::vec2(1, 1)
        });
        
        billboards_.indices.push_back(baseIdx + 0);
        billboards_.indices.push_back(baseIdx + 1);
        billboards_.indices.push_back(baseIdx + 2);
        
        billboards_.indices.push_back(baseIdx + 1);
        billboards_.indices.push_back(baseIdx + 3);
        billboards_.indices.push_back(baseIdx + 2);
    }
    
    // Phase 2: Fallback placement if below target
    int fallbackAttempts = 0;
    while (placedCount < target && fallbackAttempts < 15) {
        fallbackAttempts++;
        
        glm::vec2 fallbackPos;
        
        if (tryFallbackPlacement(fallbackPos, offsetFromTrack, BILLBOARD_COLLISION_RADIUS, 1)) {
            // Found a valid fallback position
            glm::vec3 billboardPos3D(fallbackPos.x, 0.0f, fallbackPos.y);
            billboardObjects_.emplace_back(billboardPos3D, BILLBOARD_COLLISION_RADIUS);
            placedCount++;
            
            // Create billboard geometry at fallback position
            unsigned int baseIdx = billboards_.vertices.size();
            float baseHeight = 0.05f;
            
            // Use default orientation
            glm::vec2 tangent(1.0f, 0.0f);
            glm::vec2 perpendicular(0.0f, 1.0f);
            
            billboards_.vertices.push_back({
                glm::vec3(fallbackPos.x - tangent.x * billboardWidth * 0.5f, baseHeight, fallbackPos.y - tangent.y * billboardWidth * 0.5f),
                glm::vec3(-perpendicular.x, 0, -perpendicular.y),
                glm::vec2(0, 0)
            });
            
            billboards_.vertices.push_back({
                glm::vec3(fallbackPos.x + tangent.x * billboardWidth * 0.5f, baseHeight, fallbackPos.y + tangent.y * billboardWidth * 0.5f),
                glm::vec3(-perpendicular.x, 0, -perpendicular.y),
                glm::vec2(1, 0)
            });
            
            billboards_.vertices.push_back({
                glm::vec3(fallbackPos.x - tangent.x * billboardWidth * 0.5f, baseHeight + billboardHeight, fallbackPos.y - tangent.y * billboardWidth * 0.5f),
                glm::vec3(-perpendicular.x, 0, -perpendicular.y),
                glm::vec2(0, 1)
            });
            
            billboards_.vertices.push_back({
                glm::vec3(fallbackPos.x + tangent.x * billboardWidth * 0.5f, baseHeight + billboardHeight, fallbackPos.y + tangent.y * billboardWidth * 0.5f),
                glm::vec3(-perpendicular.x, 0, -perpendicular.y),
                glm::vec2(1, 1)
            });
            
            billboards_.indices.push_back(baseIdx + 0);
            billboards_.indices.push_back(baseIdx + 1);
            billboards_.indices.push_back(baseIdx + 2);
            
            billboards_.indices.push_back(baseIdx + 1);
            billboards_.indices.push_back(baseIdx + 3);
            billboards_.indices.push_back(baseIdx + 2);
        }
    }
    
    std::cout << "[Billboards] requested=" << requested
              << " target=" << target
              << " placed=" << placedCount << std::endl;
}

// ========== WorldLayout Population Methods ==========

void TrackObjects::populateBarriers(const std::vector<glm::vec2>& controlPoints, WorldLayout& layout) {
    if (numTireBarriers <= 0) return;
    
    float trackWidth = roadWidth_;
    float offsetFromTrack = trackWidth * 1.5f;
    float tireRadius = tireBarrierLength / 6.0f;
    float tireHeight = tireRadius * 0.8f;
    
    int placedCount = 0;
    int maxAttempts = numTireBarriers * 3;
    size_t totalPoints = controlPoints.size();
    size_t baseInterval = totalPoints / (numTireBarriers + 1);
    
    for (int attempt = 0; attempt < maxAttempts && placedCount < numTireBarriers; attempt++) {
        int b = placedCount;
        size_t i = ((b + 1) * baseInterval + (attempt * 7)) % totalPoints;
        if (i >= totalPoints) i = totalPoints - 1;
        
        glm::vec2 current = controlPoints[i];
        glm::vec2 tangent;
        
        if (i == controlPoints.size() - 1) {
            tangent = glm::normalize(controlPoints[i] - controlPoints[i - 1]);
        } else {
            tangent = glm::normalize(controlPoints[i + 1] - controlPoints[i]);
        }
        
        glm::vec2 perpendicular(-tangent.y, tangent.x);
        glm::vec2 barrierPos2D = current + perpendicular * offsetFromTrack;
        
        // RULE 1: Check if position is on track (barrier-specific margin)
        if (PlacementUtils::isPointOnTrack(barrierPos2D, trackCenterline_, roadWidth_, BARRIER_TRACK_MARGIN)) {
            continue;
        }
        
        // RULE 2: Check for overlap with OTHER BARRIERS ONLY
        glm::vec3 barrierPos3D(barrierPos2D.x, 0.0f, barrierPos2D.y);
        if (PlacementUtils::isOverlappingExisting(barrierPos3D, BARRIER_COLLISION_RADIUS, barrierObjects_)) {
            continue;
        }
        
        // Position is valid - register barrier
        barrierObjects_.emplace_back(barrierPos3D, BARRIER_COLLISION_RADIUS);
        placedCount++;
        
        // Store barrier segment in layout
        glm::vec2 startOffset = tangent * (tireBarrierLength * 0.5f);
        BarrierSegmentPlacement barrier;
        barrier.start = glm::vec3(barrierPos2D.x - startOffset.x, 0.0f, barrierPos2D.y - startOffset.y);
        barrier.end = glm::vec3(barrierPos2D.x + startOffset.x, 0.0f, barrierPos2D.y + startOffset.y);
        barrier.height = tireHeight * 2.0f;
        layout.barriers.push_back(barrier);
    }
    
    std::cout << "[Barriers] placed=" << placedCount << std::endl;
}

void TrackObjects::populateGrandstands(const std::vector<glm::vec2>& controlPoints, WorldLayout& layout) {
    if (numGrandstands <= 0 || controlPoints.size() < 3) return;
    
    float trackWidth = roadWidth_;
    float offsetFromTrack = trackWidth * 2.5f;
    float baseSegmentLength = grandstandLength * 0.5f;
    float baseStandDepth = baseSegmentLength * 0.3f;
    
    // Calculate track centroid for facing direction
    glm::vec2 trackCentroid(0.0f);
    for (const auto& pt : controlPoints) {
        trackCentroid += pt;
    }
    trackCentroid /= static_cast<float>(controlPoints.size());
    
    int requested = numGrandstands;
    int target = std::min(requested, MAX_GRANDSTANDS);
    size_t totalPoints = controlPoints.size();
    
    std::vector<size_t> targetIndices;
    if (target == 1) {
        targetIndices.push_back(0);
    } else {
        for (int s = 0; s < target; s++) {
            size_t idx = (s * totalPoints) / target;
            targetIndices.push_back(idx % totalPoints);
        }
    }
    
    int placedCount = 0;
    
    for (size_t targetIdx : targetIndices) {
        bool placed = false;
        
        for (int offset = 0; offset < 5 && !placed; offset++) {
            size_t i = (targetIdx + offset) % totalPoints;
            
            glm::vec2 current = controlPoints[i];
            glm::vec2 tangent;
            
            if (i == controlPoints.size() - 1) {
                tangent = glm::normalize(controlPoints[i] - controlPoints[i - 1]);
            } else {
                tangent = glm::normalize(controlPoints[i + 1] - controlPoints[i]);
            }
            
            glm::vec2 outwardNormal(-tangent.y, tangent.x);
            glm::vec2 standPos2D = current + outwardNormal * offsetFromTrack;
            
            // RULE 1: Check if position is on track (grandstand-specific margin)
            if (PlacementUtils::isPointOnTrack(standPos2D, trackCenterline_, roadWidth_, GRANDSTAND_TRACK_MARGIN)) {
                continue;
            }
            
            // RULE 2: Check for overlap with OTHER GRANDSTANDS ONLY
            glm::vec3 standPos3D(standPos2D.x, 0.0f, standPos2D.y);
            if (PlacementUtils::isOverlappingExisting(standPos3D, GRANDSTAND_COLLISION_RADIUS, grandstandObjects_)) {
                continue;
            }
            
            // Position is valid - register grandstand
            grandstandObjects_.emplace_back(standPos3D, GRANDSTAND_COLLISION_RADIUS);
            placedCount++;
            placed = true;
            
            // Store grandstand in layout
            glm::vec2 toTrack = glm::normalize(trackCentroid - standPos2D);
            GrandstandPlacement grandstand;
            grandstand.position = standPos3D;
            grandstand.facingDir = glm::vec3(toTrack.x, 0.0f, toTrack.y);
            grandstand.width = baseSegmentLength;
            grandstand.depth = baseStandDepth;
            layout.grandstands.push_back(grandstand);
        }
    }
    
    std::cout << "[Grandstands] Layout: requested=" << requested
              << " target=" << target
              << " placed=" << placedCount << std::endl;
}

void TrackObjects::populateBillboards(const std::vector<glm::vec2>& controlPoints, WorldLayout& layout) {
    if (numBillboards <= 0) return;
    
    float trackWidth = roadWidth_;
    float offsetFromTrack = trackWidth * 1.3f;
    float billboardWidth = 0.15f;
    float billboardHeight = 0.10f;
    
    int requested = numBillboards;
    int target = std::min(requested, MAX_BILLBOARDS);
    int placedCount = 0;
    int maxAttempts = target * 5;
    
    size_t totalPoints = controlPoints.size();
    size_t baseInterval = totalPoints / (target + 1);
    
    for (int attempt = 0; attempt < maxAttempts && placedCount < target; attempt++) {
        int bb = placedCount;
        size_t shift = (totalPoints * 2) / 5;
        size_t i = (shift + (bb * baseInterval) + (attempt * 13)) % totalPoints;
        if (i >= totalPoints) i = totalPoints - 1;
        
        glm::vec2 current = controlPoints[i];
        glm::vec2 tangent;
        
        if (i == controlPoints.size() - 1) {
            tangent = glm::normalize(controlPoints[i] - controlPoints[i - 1]);
        } else {
            tangent = glm::normalize(controlPoints[i + 1] - controlPoints[i]);
        }
        
        glm::vec2 perpendicular(-tangent.y, tangent.x);
        glm::vec2 billboardPos2D = current + perpendicular * offsetFromTrack;
        
        // RULE 1: Check if position is on track (billboard-specific margin)
        if (PlacementUtils::isPointOnTrack(billboardPos2D, trackCenterline_, roadWidth_, BILLBOARD_TRACK_MARGIN)) {
            continue;
        }
        
        // RULE 2: Check for overlap with OTHER BILLBOARDS ONLY
        glm::vec3 billboardPos3D(billboardPos2D.x, 0.0f, billboardPos2D.y);
        if (PlacementUtils::isOverlappingExisting(billboardPos3D, BILLBOARD_COLLISION_RADIUS, billboardObjects_)) {
            continue;
        }
        
        // Position is valid - register billboard
        billboardObjects_.emplace_back(billboardPos3D, BILLBOARD_COLLISION_RADIUS);
        placedCount++;
        
        // Store billboard in layout
        BillboardPlacement billboard;
        billboard.position = billboardPos3D;
        billboard.normal = glm::vec3(-perpendicular.x, 0.0f, -perpendicular.y);
        billboard.width = billboardWidth;
        billboard.height = billboardHeight;
        layout.billboards.push_back(billboard);
    }
    
    std::cout << "[Billboards] Layout: requested=" << requested
              << " target=" << target
              << " placed=" << placedCount << std::endl;
}

// ========== Build Geometry from WorldLayout ==========

void TrackObjects::buildBarriersFromLayout(const WorldLayout& layout) {
    // Build tire barrier geometry from stored positions
    for (const auto& barrier : layout.barriers) {
        // Calculate properties from segment
        glm::vec3 direction = glm::normalize(barrier.end - barrier.start);
        float length = glm::length(barrier.end - barrier.start);
        glm::vec3 center = (barrier.start + barrier.end) * 0.5f;
        
        float tireRadius = length / 12.0f;
        float tireHeight = barrier.height * 0.4f;
        int tiresPerBarrier = std::max(3, static_cast<int>(length / (tireRadius * 2.2f)));
        float tireSpacing = length / tiresPerBarrier;
        
        glm::vec2 tangent2D(direction.x, direction.z);
        glm::vec2 perpendicular(-tangent2D.y, tangent2D.x);
        glm::vec2 barrierPos2D(center.x, center.z);
        
        int stackLayers = 2;
        
        for (int t = 0; t < tiresPerBarrier; t++) {
            float tireOffset = (t - (tiresPerBarrier - 1) / 2.0f) * tireSpacing;
            glm::vec2 tireCenter2D = barrierPos2D + tangent2D * tireOffset;
            
            for (int layer = 0; layer < stackLayers; layer++) {
                float yOffset = layer * tireHeight * 0.9f;
                float xzOffset = (layer % 2) * tireRadius * 0.3f;
                
                glm::vec2 layerCenter = tireCenter2D + perpendicular * xzOffset;
                glm::vec3 tireCenter3D(layerCenter.x, yOffset, layerCenter.y);
                
                int numSegments = 16;
                float angleStep = 2.0f * 3.14159f / numSegments;
                
                for (int seg = 0; seg < numSegments; seg++) {
                    float angle = seg * angleStep;
                    float nextAngle = (seg + 1) * angleStep;
                    
                    float cos1 = std::cos(angle);
                    float sin1 = std::sin(angle);
                    float cos2 = std::cos(nextAngle);
                    float sin2 = std::sin(nextAngle);
                    
                    unsigned int baseIdx = tireBarriers_.vertices.size();
                    
                    glm::vec3 p1 = tireCenter3D + glm::vec3(cos1 * tireRadius, 0, sin1 * tireRadius);
                    glm::vec3 p2 = tireCenter3D + glm::vec3(cos2 * tireRadius, 0, sin2 * tireRadius);
                    glm::vec3 p3 = tireCenter3D + glm::vec3(cos1 * tireRadius, tireHeight, sin1 * tireRadius);
                    glm::vec3 p4 = tireCenter3D + glm::vec3(cos2 * tireRadius, tireHeight, sin2 * tireRadius);
                    
                    glm::vec3 normal = glm::normalize(glm::vec3((cos1 + cos2) * 0.5f, 0, (sin1 + sin2) * 0.5f));
                    
                    tireBarriers_.vertices.push_back({p1, normal, glm::vec2(0, 0)});
                    tireBarriers_.vertices.push_back({p2, normal, glm::vec2(1, 0)});
                    tireBarriers_.vertices.push_back({p4, normal, glm::vec2(1, 1)});
                    tireBarriers_.vertices.push_back({p3, normal, glm::vec2(0, 1)});
                    
                    tireBarriers_.indices.insert(tireBarriers_.indices.end(), {
                        baseIdx+0, baseIdx+1, baseIdx+2, baseIdx+0, baseIdx+2, baseIdx+3
                    });
                }
            }
        }
    }
}

void TrackObjects::buildGrandstandsFromLayout(const WorldLayout& layout) {
    constexpr float STAND_VISUAL_SCALE = 1.3f;
    
    float baseSegmentLength = grandstandLength * 0.5f;
    float baseStandDepth = baseSegmentLength * 0.3f;
    
    float segmentLength = baseSegmentLength * STAND_VISUAL_SCALE;
    float standHeight = 0.025f * STAND_VISUAL_SCALE;
    float standDepth = baseStandDepth * STAND_VISUAL_SCALE;
    int numLevels = 3;
    float levelStepBack = 0.015f * STAND_VISUAL_SCALE;
    
    for (const auto& grandstand : layout.grandstands) {
        glm::vec2 standPos2D(grandstand.position.x, grandstand.position.z);
        glm::vec2 standTangent(grandstand.facingDir.x, grandstand.facingDir.z);
        glm::vec2 standPerpendicular(-standTangent.y, standTangent.x);
        
        for (int level = 0; level < numLevels; level++) {
            float heightOffset = level * standHeight;
            float depthOffset = level * levelStepBack;
            float currentDepth = standDepth - depthOffset;
            
            glm::vec2 levelFront = standPos2D - standTangent * depthOffset;
            glm::vec2 levelBack = levelFront - standTangent * currentDepth;
            
            unsigned int baseIdx = grandstands_.vertices.size();
            
            grandstands_.vertices.push_back({
                glm::vec3(levelFront.x - standPerpendicular.x * segmentLength * 0.5f, 
                         heightOffset, 
                         levelFront.y - standPerpendicular.y * segmentLength * 0.5f),
                glm::vec3(standTangent.x, 0, standTangent.y),
                glm::vec2(0, static_cast<float>(level) / numLevels)
            });
            
            grandstands_.vertices.push_back({
                glm::vec3(levelFront.x + standPerpendicular.x * segmentLength * 0.5f, 
                         heightOffset, 
                         levelFront.y + standPerpendicular.y * segmentLength * 0.5f),
                glm::vec3(standTangent.x, 0, standTangent.y),
                glm::vec2(1, static_cast<float>(level) / numLevels)
            });
            
            grandstands_.vertices.push_back({
                glm::vec3(levelBack.x - standPerpendicular.x * segmentLength * 0.5f, 
                         heightOffset + standHeight, 
                         levelBack.y - standPerpendicular.y * segmentLength * 0.5f),
                glm::vec3(-standTangent.x, 0, -standTangent.y),
                glm::vec2(0, static_cast<float>(level + 1) / numLevels)
            });
            
            grandstands_.vertices.push_back({
                glm::vec3(levelBack.x + standPerpendicular.x * segmentLength * 0.5f, 
                         heightOffset + standHeight, 
                         levelBack.y + standPerpendicular.y * segmentLength * 0.5f),
                glm::vec3(-standTangent.x, 0, -standTangent.y),
                glm::vec2(1, static_cast<float>(level + 1) / numLevels)
            });
            
            grandstands_.indices.push_back(baseIdx + 0);
            grandstands_.indices.push_back(baseIdx + 2);
            grandstands_.indices.push_back(baseIdx + 1);
            
            grandstands_.indices.push_back(baseIdx + 1);
            grandstands_.indices.push_back(baseIdx + 2);
            grandstands_.indices.push_back(baseIdx + 3);
        }
    }
}

void TrackObjects::buildBillboardsFromLayout(const WorldLayout& layout) {
    std::cout << "[Billboards3D] Building geometry from " << layout.billboards.size() << " placements" << std::endl;
    
    for (const auto& billboard : layout.billboards) {
        float baseHeight = 0.05f;
        glm::vec2 billboardPos2D(billboard.position.x, billboard.position.z);
        glm::vec2 normal2D(billboard.normal.x, billboard.normal.z);
        glm::vec2 tangent(normal2D.y, -normal2D.x);
        
        unsigned int baseIdx = billboards_.vertices.size();
        
        billboards_.vertices.push_back({
            glm::vec3(billboardPos2D.x - tangent.x * billboard.width * 0.5f, baseHeight, 
                     billboardPos2D.y - tangent.y * billboard.width * 0.5f),
            billboard.normal,
            glm::vec2(0, 0)
        });
        
        billboards_.vertices.push_back({
            glm::vec3(billboardPos2D.x + tangent.x * billboard.width * 0.5f, baseHeight, 
                     billboardPos2D.y + tangent.y * billboard.width * 0.5f),
            billboard.normal,
            glm::vec2(1, 0)
        });
        
        billboards_.vertices.push_back({
            glm::vec3(billboardPos2D.x - tangent.x * billboard.width * 0.5f, baseHeight + billboard.height, 
                     billboardPos2D.y - tangent.y * billboard.width * 0.5f),
            billboard.normal,
            glm::vec2(0, 1)
        });
        
        billboards_.vertices.push_back({
            glm::vec3(billboardPos2D.x + tangent.x * billboard.width * 0.5f, baseHeight + billboard.height, 
                     billboardPos2D.y + tangent.y * billboard.width * 0.5f),
            billboard.normal,
            glm::vec2(1, 1)
        });
        
        billboards_.indices.push_back(baseIdx + 0);
        billboards_.indices.push_back(baseIdx + 1);
        billboards_.indices.push_back(baseIdx + 2);
        
        billboards_.indices.push_back(baseIdx + 1);
        billboards_.indices.push_back(baseIdx + 3);
        billboards_.indices.push_back(baseIdx + 2);
    }
    
    std::cout << "[Billboards3D] Built vertices=" << billboards_.vertices.size()
              << " indices=" << billboards_.indices.size() << std::endl;
}

void TrackObjects::createTireBarrierTexture() {
    // Tire texture with different color options
    const int size = 256;
    unsigned char* data = new unsigned char[size * size * 3];
    
    // Color schemes: 0=Black, 1=Dark Gray, 2=Brown, 3=White
    int baseColors[4][3] = {
        {30, 30, 30},      // Black rubber
        {80, 80, 85},      // Dark gray
        {60, 40, 30},      // Brown rubber
        {200, 200, 210}    // White/light gray
    };
    
    int style = tireTextureStyle % 4;
    
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            int idx = (y * size + x) * 3;
            
            // Base color
            int r = baseColors[style][0];
            int g = baseColors[style][1];
            int b = baseColors[style][2];
            
            // Add tread pattern
            if ((y / 16) % 2 == 0 || (x / 16) % 2 == 0) {
                r += 15;
                g += 15;
                b += 15;
            }
            
            data[idx + 0] = r;
            data[idx + 1] = g;
            data[idx + 2] = b;
        }
    }
    
    glGenTextures(1, &tireBarrierTextureID_);
    glBindTexture(GL_TEXTURE_2D, tireBarrierTextureID_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    
    delete[] data;
}

void TrackObjects::createGrandstandTexture() {
    // Colorful grandstand with seats - multiple color schemes
    const int size = 256;
    unsigned char* data = new unsigned char[size * size * 3];
    
    // Color schemes for seats
    int seatColors[4][4][3] = {
        // Style 0: Red/Blue/Green/Yellow
        {{200, 50, 50}, {50, 50, 200}, {50, 200, 50}, {200, 200, 50}},
        // Style 1: Green/Yellow/Orange/Pink
        {{50, 180, 50}, {220, 220, 30}, {220, 120, 30}, {220, 50, 180}},
        // Style 2: Orange/Purple/Cyan/Magenta
        {{220, 120, 30}, {150, 50, 200}, {30, 200, 220}, {220, 30, 150}},
        // Style 3: Rainbow bright
        {{255, 50, 50}, {50, 255, 50}, {50, 50, 255}, {255, 255, 50}}
    };
    
    int style = grandstandTextureStyle % 4;
    
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            int idx = (y * size + x) * 3;
            
            // Create rows of colored seats
            int rowColor = (y / 16) % 4;
            
            if ((x / 8) % 2 == 0 && (y / 8) % 2 == 0) {
                // Seat pattern
                data[idx + 0] = seatColors[style][rowColor][0];
                data[idx + 1] = seatColors[style][rowColor][1];
                data[idx + 2] = seatColors[style][rowColor][2];
            } else {
                // Structure
                data[idx + 0] = 80;
                data[idx + 1] = 80;
                data[idx + 2] = 90;
            }
        }
    }
    
    glGenTextures(1, &grandstandTextureID_);
    glBindTexture(GL_TEXTURE_2D, grandstandTextureID_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    
    delete[] data;
}

void TrackObjects::createBillboardTexture() {
    // Sponsor billboard with logos - multiple color schemes
    const int size = 256;
    unsigned char* data = new unsigned char[size * size * 3];
    
    // Color schemes: 0=Red/Blue, 1=Green/Yellow, 2=Orange/White, 3=Multi-color
    int sponsorColors[4][4][3] = {
        // Style 0: Red/Blue/Green/Orange
        {{220, 30, 30}, {30, 30, 220}, {30, 180, 30}, {255, 140, 0}},
        // Style 1: Green/Yellow/Cyan/Lime
        {{30, 180, 30}, {220, 220, 30}, {30, 200, 220}, {150, 255, 30}},
        // Style 2: Orange/White/Purple/Pink
        {{255, 140, 0}, {230, 230, 230}, {150, 30, 200}, {255, 100, 180}},
        // Style 3: Vibrant multi-color
        {{255, 50, 100}, {100, 255, 50}, {50, 150, 255}, {255, 200, 50}}
    };
    
    int style = billboardTextureStyle % 4;
    
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            int idx = (y * size + x) * 3;
            
            // Create various sponsor patterns
            int section = x / 64;
            
            // Border
            if (x < 8 || x >= size - 8 || y < 8 || y >= size - 8) {
                data[idx + 0] = 255;
                data[idx + 1] = 255;
                data[idx + 2] = 255;
            }
            // Sponsor sections
            else {
                int colorIdx = section % 4;
                data[idx + 0] = sponsorColors[style][colorIdx][0];
                data[idx + 1] = sponsorColors[style][colorIdx][1];
                data[idx + 2] = sponsorColors[style][colorIdx][2];
                
                // Add pattern overlay
                if ((x / 8 + y / 8) % 2 == 0) {
                    data[idx + 0] = std::min(255, data[idx + 0] + 35);
                    data[idx + 1] = std::min(255, data[idx + 1] + 35);
                    data[idx + 2] = std::min(255, data[idx + 2] + 35);
                }
            }
        }
    }
    
    glGenTextures(1, &billboardTextureID_);
    glBindTexture(GL_TEXTURE_2D, billboardTextureID_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    
    delete[] data;
}

void TrackObjects::setupMesh(ObjectGroup& group) {
    if (group.vertices.empty()) return;
    
    glGenVertexArrays(1, &group.vao);
    glGenBuffers(1, &group.vbo);
    glGenBuffers(1, &group.ebo);
    
    glBindVertexArray(group.vao);
    
    glBindBuffer(GL_ARRAY_BUFFER, group.vbo);
    glBufferData(GL_ARRAY_BUFFER, group.vertices.size() * sizeof(Vertex), 
                 group.vertices.data(), GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, group.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, group.indices.size() * sizeof(unsigned int),
                 group.indices.data(), GL_STATIC_DRAW);
    
    // Position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    
    // Normal
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 
                          (void*)offsetof(Vertex, normal));
    
    // UV
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void*)offsetof(Vertex, uv));
    
    glBindVertexArray(0);
}

void TrackObjects::draw() const {
    if (!initialized_) return;
    
    // Draw tire barriers
    if (!tireBarriers_.vertices.empty()) {
        glBindTexture(GL_TEXTURE_2D, tireBarrierTextureID_);
        glBindVertexArray(tireBarriers_.vao);
        glDrawElements(GL_TRIANGLES, tireBarriers_.indices.size(), GL_UNSIGNED_INT, 0);
    }
    
    // Draw grandstands
    if (!grandstands_.vertices.empty()) {
        glBindTexture(GL_TEXTURE_2D, grandstandTextureID_);
        glBindVertexArray(grandstands_.vao);
        glDrawElements(GL_TRIANGLES, grandstands_.indices.size(), GL_UNSIGNED_INT, 0);
    }
    
    // Draw billboards
    if (!billboards_.vertices.empty()) {
        std::cout << "[Billboards3D] Drawing " << billboards_.indices.size() << " indices, VAO=" << billboards_.vao << std::endl;
        glBindTexture(GL_TEXTURE_2D, billboardTextureID_);
        glBindVertexArray(billboards_.vao);
        glDrawElements(GL_TRIANGLES, billboards_.indices.size(), GL_UNSIGNED_INT, 0);
    } else {
        std::cout << "[Billboards3D] Skipping draw - no vertices" << std::endl;
    }
    
    glBindVertexArray(0);
}

void TrackObjects::cleanup() {
    if (tireBarriers_.vao) glDeleteVertexArrays(1, &tireBarriers_.vao);
    if (tireBarriers_.vbo) glDeleteBuffers(1, &tireBarriers_.vbo);
    if (tireBarriers_.ebo) glDeleteBuffers(1, &tireBarriers_.ebo);
    if (grandstands_.vao) glDeleteVertexArrays(1, &grandstands_.vao);
    if (grandstands_.vbo) glDeleteBuffers(1, &grandstands_.vbo);
    if (grandstands_.ebo) glDeleteBuffers(1, &grandstands_.ebo);
    if (billboards_.vao) glDeleteVertexArrays(1, &billboards_.vao);
    if (billboards_.vbo) glDeleteBuffers(1, &billboards_.vbo);
    if (billboards_.ebo) glDeleteBuffers(1, &billboards_.ebo);
    
    if (tireBarrierTextureID_) glDeleteTextures(1, &tireBarrierTextureID_);
    if (grandstandTextureID_) glDeleteTextures(1, &grandstandTextureID_);
    if (billboardTextureID_) glDeleteTextures(1, &billboardTextureID_);
    
    tireBarriers_ = ObjectGroup();
    grandstands_ = ObjectGroup();
    billboards_ = ObjectGroup();
    tireBarrierTextureID_ = 0;
    grandstandTextureID_ = 0;
    billboardTextureID_ = 0;
    initialized_ = false;
}

void TrackObjects::updateTextures() {
    // Delete old textures
    if (tireBarrierTextureID_) glDeleteTextures(1, &tireBarrierTextureID_);
    if (grandstandTextureID_) glDeleteTextures(1, &grandstandTextureID_);
    if (billboardTextureID_) glDeleteTextures(1, &billboardTextureID_);
    
    // Recreate with new styles
    createTireBarrierTexture();
    createGrandstandTexture();
    createBillboardTexture();
}

