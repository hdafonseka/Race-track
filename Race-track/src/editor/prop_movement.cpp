#include "track_editor.hpp"
#include "graphics/world_layout.hpp"
#include "graphics/placement_utils.hpp"
#include <iostream>

// Prop movement implementation for TrackEditor

bool TrackEditor::beginMoveProp(const glm::vec2& worldPos, WorldLayout& layout,
                                SelectedProp& selectedProp,
                                const std::vector<glm::vec2>& trackCenterline, float roadWidth) {
    selectedProp.clear();
    
    constexpr float PICK_RADIUS = 0.08f;
    
    // Try billboards first
    for (size_t i = 0; i < layout.billboards.size(); ++i) {
        glm::vec2 billPos2D(layout.billboards[i].position.x, layout.billboards[i].position.z);
        if (glm::distance(worldPos, billPos2D) < PICK_RADIUS) {
            selectedProp.type = PropType::Billboard;
            selectedProp.index = static_cast<int>(i);
            std::cout << "[PropMove] Selected billboard " << i << std::endl;
            return true;
        }
    }
    
    // Try grandstands
    for (size_t i = 0; i < layout.grandstands.size(); ++i) {
        glm::vec2 standPos2D(layout.grandstands[i].position.x, layout.grandstands[i].position.z);
        if (glm::distance(worldPos, standPos2D) < PICK_RADIUS) {
            selectedProp.type = PropType::Grandstand;
            selectedProp.index = static_cast<int>(i);
            std::cout << "[PropMove] Selected grandstand " << i << std::endl;
            return true;
        }
    }
    
    // Try barrier segments (test endpoints)
    for (size_t i = 0; i < layout.barriers.size(); ++i) {
        glm::vec2 start2D(layout.barriers[i].start.x, layout.barriers[i].start.z);
        glm::vec2 end2D(layout.barriers[i].end.x, layout.barriers[i].end.z);
        
        // Test distance to segment
        glm::vec2 segmentVec = end2D - start2D;
        float segmentLength = glm::length(segmentVec);
        if (segmentLength < 0.001f) continue;
        
        glm::vec2 segmentDir = segmentVec / segmentLength;
        glm::vec2 toPoint = worldPos - start2D;
        float projection = glm::dot(toPoint, segmentDir);
        projection = glm::clamp(projection, 0.0f, segmentLength);
        
        glm::vec2 closestPoint = start2D + segmentDir * projection;
        if (glm::distance(worldPos, closestPoint) < PICK_RADIUS) {
            selectedProp.type = PropType::BarrierSegment;
            selectedProp.index = static_cast<int>(i);
            std::cout << "[PropMove] Selected barrier segment " << i << std::endl;
            return true;
        }
    }
    
    return false;
}

void TrackEditor::movePropTo(const glm::vec2& worldPos, WorldLayout& layout,
                             const SelectedProp& selectedProp,
                             const std::vector<glm::vec2>& trackCenterline) {
    if (!selectedProp.isValid()) return;
    
    constexpr float TRACK_MARGIN = 0.03f;
    
    // Check if position is on track (basic validation)
    // For now, we'll allow movement - more complex validation can be added
    
    if (selectedProp.type == PropType::Billboard) {
        auto& bb = layout.billboards[selectedProp.index];
        bb.position = glm::vec3(worldPos.x, bb.position.y, worldPos.y);
    }
    else if (selectedProp.type == PropType::Grandstand) {
        auto& gs = layout.grandstands[selectedProp.index];
        gs.position = glm::vec3(worldPos.x, gs.position.y, worldPos.y);
        
        // Recompute facing direction toward track center
        if (!trackCenterline.empty()) {
            glm::vec2 trackCenter2D(0.0f);
            for (const auto& pt : trackCenterline) {
                trackCenter2D += pt;
            }
            trackCenter2D /= static_cast<float>(trackCenterline.size());
            
            glm::vec2 dir2D = glm::normalize(trackCenter2D - worldPos);
            gs.facingDir = glm::vec3(dir2D.x, 0.0f, dir2D.y);
        }
    }
    else if (selectedProp.type == PropType::BarrierSegment) {
        // For barriers, we need to track the mouse delta
        // This is a simple implementation - move both endpoints by the delta
        static glm::vec2 lastMousePos(0.0f);
        static bool firstMove = true;
        
        if (firstMove) {
            lastMousePos = worldPos;
            firstMove = false;
            return;
        }
        
        glm::vec2 delta = worldPos - lastMousePos;
        lastMousePos = worldPos;
        
        auto& seg = layout.barriers[selectedProp.index];
        seg.start.x += delta.x;
        seg.start.z += delta.y;
        seg.end.x += delta.x;
        seg.end.z += delta.y;
    }
}
