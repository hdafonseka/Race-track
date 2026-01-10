/**
 * Renderer - Modern OpenGL rendering implementation
 * 
 * Handles all OpenGL drawing operations for both 2D editor and 3D visualization.
 * Uses VAO/VBO/EBO for efficient geometry rendering with custom shaders.
 * 
 * Components:
 * - 2D grid and control points for track editing
 * - 3D terrain, road, pit lane, stadium, and decorations
 * - Shader management for different material types
 * - Texture toggling and lighting calculations
 * 
 * Rendering Pipeline:
 * 1. Terrain (base ground)
 * 2. Road mesh (track surface)
 * 3. Pit lane (covered structure)
 * 4. Stadium (cylindrical with dome)
 * 5. Rank pole (center marker)
 * 6. Start gate
 * 7. Track objects (barriers, stands, billboards)
 */

// Modern OpenGL implementation of grid, control points, track segments, and circles.
#include "renderer.hpp"
#include "../algorithms/bresenham.hpp"
#include "../algorithms/midpoint_circle.hpp"
#include <iostream>
#include <vector>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

glm::vec2 Renderer::gridToNorm(const glm::ivec2& p) const {
    // Square mapping (legacy): grid halves 640,360 -> -1..1
    float nx = static_cast<float>(p.x) / 640.0f - 1.0f;
    float ny = static_cast<float>(p.y) / 360.0f - 1.0f;
    return {nx, ny};
}

void Renderer::initialize() {
    // Compile basic shader
    const char* vertPath = "shaders/basic.vert";
    const char* fragPath = "shaders/basic.frag";
    basicShader_.loadFromFiles(vertPath, fragPath);
    basicShader_.use();
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glEnableVertexAttribArray(0); // position
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(1); // color
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(sizeof(glm::vec2)));
    glPointSize(6.0f);
}

void Renderer::uploadAndDraw(const std::vector<Vertex>& verts, GLenum mode) {
    if (verts.empty()) return;
    basicShader_.use();
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(Vertex), verts.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(mode, 0, static_cast<GLsizei>(verts.size()));
}

void Renderer::drawGrid(const Camera2D& cam, int divisions) {
    float left = cam.left();
    float right = cam.right();
    float bottom = cam.bottom();
    float top = cam.top();
    float dx = (right - left) / divisions;
    float dy = (top - bottom) / divisions;
    std::vector<Vertex> verts;
    verts.reserve((divisions + 1) * 4);
    glm::vec3 col(0.25f, 0.25f, 0.30f);
    for (int i = 0; i <= divisions; ++i) {
        float x = left + i * dx;
        verts.push_back({{x, bottom}, col});
        verts.push_back({{x, top}, col});
    }
    for (int j = 0; j <= divisions; ++j) {
        float y = bottom + j * dy;
        verts.push_back({{left, y}, col});
        verts.push_back({{right, y}, col});
    }
    uploadAndDraw(verts, GL_LINES);
}

void Renderer::drawControlPoints(const std::vector<glm::vec2>& pts) {
    if (pts.empty()) return;
    std::vector<Vertex> pointVerts; pointVerts.reserve(pts.size());
    glm::vec3 col(0.9f, 0.2f, 0.2f);
    for (auto &p : pts) pointVerts.push_back({p, col});
    uploadAndDraw(pointVerts, GL_POINTS);
    // Lines between control points
    if (pts.size() >= 2) {
        std::vector<Vertex> lineVerts; lineVerts.reserve((pts.size()-1)*2);
        for (size_t i = 1; i < pts.size(); ++i) {
            lineVerts.push_back({pts[i-1], col});
            lineVerts.push_back({pts[i], col});
        }
        uploadAndDraw(lineVerts, GL_LINES);
    }
}

void Renderer::drawTrackSegments(const std::vector< std::vector<glm::ivec2> >& segments) {
    if (segments.empty()) return;
    std::vector<Vertex> verts;
    glm::vec3 col(0.1f, 0.8f, 0.3f);
    for (auto &seg : segments) {
        for (auto &p : seg) verts.push_back({gridToNorm(p), col});
    }
    uploadAndDraw(verts, GL_POINTS);
}

void Renderer::drawCircles(const std::vector< std::vector<glm::ivec2> >& circles,
                           const std::optional<PreviewCircle>& preview) {
    std::vector<Vertex> verts;
    glm::vec3 colFinal(0.2f, 0.6f, 0.9f);
    for (auto &c : circles) {
        for (auto &p : c) verts.push_back({gridToNorm(p), colFinal});
    }
    if (!verts.empty()) uploadAndDraw(verts, GL_POINTS);
    if (preview) {
        // Draw preview circle as points (approx sample using midpoint algorithm style step)
        glm::vec3 colPrev(0.2f, 0.6f, 0.9f);
        std::vector<Vertex> prevVerts;
        int samples = 128;
        float r = preview->radius;
        for (int i = 0; i < samples; ++i) {
            float t = (float)i / samples * 2.0f * 3.1415926f;
            glm::vec2 pos = preview->center + glm::vec2(std::cos(t)*r, std::sin(t)*r);
            prevVerts.push_back({pos, colPrev});
        }
        uploadAndDraw(prevVerts, GL_POINTS);
    }
}

void Renderer::drawFreeDrawPaths(const std::vector< std::vector<glm::vec2> >& polylines,
                                 const std::vector<glm::vec2>& currentPath) {
    // Draw finalized polylines
    if (!polylines.empty()) {
        glm::vec3 colLine(0.9f, 0.5f, 0.1f);
        for (auto &line : polylines) {
            if (line.size() < 2) continue;
            std::vector<Vertex> verts;
            verts.reserve(line.size());
            for (auto &p : line) verts.push_back({p, colLine});
            glLineWidth(2.0f);
            uploadAndDraw(verts, GL_LINE_STRIP);
        }
        glLineWidth(1.0f);
    }
    // Current path preview
    if (currentPath.size() >= 2) {
        std::vector<Vertex> verts;
        verts.reserve(currentPath.size());
        glm::vec3 colPrev(0.9f, 0.7f, 0.3f);
        for (auto &p : currentPath) verts.push_back({p, colPrev});
        glLineWidth(3.0f);
        uploadAndDraw(verts, GL_LINE_STRIP);
        glLineWidth(1.0f);
    }
}

void Renderer::drawStadium2D(const glm::vec2& center, float radius) {
    std::vector<Vertex> verts;
    const int segments = 64;  // Smooth circle
    
    // Draw outer grey circle (stadium structure)
    for (int i = 0; i <= segments; ++i) {
        float angle = (static_cast<float>(i) / segments) * 2.0f * 3.14159265f;
        glm::vec2 pos = center + glm::vec2(cos(angle), sin(angle)) * radius;
        verts.push_back({pos, glm::vec3(0.4f, 0.4f, 0.4f)});  // Grey
    }
    uploadAndDraw(verts, GL_LINE_LOOP);
    
    // Draw inner green field
    verts.clear();
    float innerRadius = radius * 0.85f;
    for (int i = 0; i <= segments; ++i) {
        float angle = (static_cast<float>(i) / segments) * 2.0f * 3.14159265f;
        glm::vec2 pos = center + glm::vec2(cos(angle), sin(angle)) * innerRadius;
        verts.push_back({pos, glm::vec3(0.2f, 0.6f, 0.2f)});  // Green
    }
    uploadAndDraw(verts, GL_LINE_LOOP);
}

void Renderer::drawPitLane2D(const std::vector<glm::vec2>& corners) {
    if (corners.size() != 4) return;
    
    std::vector<Vertex> verts;
    
    // Draw filled pit lane (light grey)
    verts.push_back({corners[0], glm::vec3(0.7f, 0.7f, 0.7f)});
    verts.push_back({corners[1], glm::vec3(0.7f, 0.7f, 0.7f)});
    verts.push_back({corners[2], glm::vec3(0.7f, 0.7f, 0.7f)});
    verts.push_back({corners[3], glm::vec3(0.7f, 0.7f, 0.7f)});
    uploadAndDraw(verts, GL_TRIANGLE_FAN);
    
    // Draw dark outline
    verts.clear();
    verts.push_back({corners[0], glm::vec3(0.2f, 0.2f, 0.2f)});
    verts.push_back({corners[1], glm::vec3(0.2f, 0.2f, 0.2f)});
    verts.push_back({corners[2], glm::vec3(0.2f, 0.2f, 0.2f)});
    verts.push_back({corners[3], glm::vec3(0.2f, 0.2f, 0.2f)});
    uploadAndDraw(verts, GL_LINE_LOOP);
}

void Renderer::drawCountdownTower2D(const glm::vec2& pos) {
    std::vector<Vertex> verts;
    
    // === TOWER BODY using Bresenham ===
    // Draw vertical pole using Bresenham line algorithm
    const float TOWER_WIDTH = 0.02f;
    const float TOWER_HEIGHT = 0.15f;
    
    // Convert to grid space for Bresenham
    const float GRID_SCALE = 1000.0f;
    glm::ivec2 poleBottom(static_cast<int>(pos.x * GRID_SCALE), 
                          static_cast<int>(pos.y * GRID_SCALE));
    glm::ivec2 poleTop(static_cast<int>(pos.x * GRID_SCALE), 
                       static_cast<int>((pos.y + TOWER_HEIGHT) * GRID_SCALE));
    
    std::vector<glm::ivec2> polePoints = bresenhamLine(poleBottom, poleTop);
    
    // Draw the vertical pole segments as triangles (2 triangles per rectangle)
    glm::vec3 poleColor(0.3f, 0.3f, 0.3f);  // Dark grey
    for (const auto& gridPt : polePoints) {
        glm::vec2 worldPt(static_cast<float>(gridPt.x) / GRID_SCALE,
                          static_cast<float>(gridPt.y) / GRID_SCALE);
        
        // Draw small rectangle at each point for thickness (as 2 triangles)
        glm::vec2 v0 = worldPt + glm::vec2(-TOWER_WIDTH, -0.001f);
        glm::vec2 v1 = worldPt + glm::vec2(TOWER_WIDTH, -0.001f);
        glm::vec2 v2 = worldPt + glm::vec2(TOWER_WIDTH, 0.001f);
        glm::vec2 v3 = worldPt + glm::vec2(-TOWER_WIDTH, 0.001f);
        
        // Triangle 1
        verts.push_back({v0, poleColor});
        verts.push_back({v1, poleColor});
        verts.push_back({v2, poleColor});
        
        // Triangle 2
        verts.push_back({v0, poleColor});
        verts.push_back({v2, poleColor});
        verts.push_back({v3, poleColor});
    }
    uploadAndDraw(verts, GL_TRIANGLES);
    
    // === COUNTDOWN LIGHTS using Midpoint Circle ===
    // Three circular lights stacked vertically
    const float LIGHT_RADIUS = 0.025f;
    const float LIGHT_SPACING = 0.04f;
    
    glm::vec3 lightColors[3] = {
        glm::vec3(1.0f, 0.0f, 0.0f),  // Red (top)
        glm::vec3(1.0f, 1.0f, 0.0f),  // Yellow (middle)
        glm::vec3(0.0f, 1.0f, 0.0f)   // Green (bottom)
    };
    
    for (int i = 0; i < 3; ++i) {
        verts.clear();
        
        // Position light from top to bottom
        float lightY = pos.y + TOWER_HEIGHT - (i + 0.5f) * LIGHT_SPACING;
        glm::vec2 lightCenter(pos.x, lightY);
        
        // Use Midpoint Circle algorithm to generate circle points
        glm::ivec2 centerGrid(static_cast<int>(lightCenter.x * GRID_SCALE),
                              static_cast<int>(lightCenter.y * GRID_SCALE));
        int radiusGrid = static_cast<int>(LIGHT_RADIUS * GRID_SCALE);
        
        std::vector<glm::ivec2> circlePoints = midpointCircle(centerGrid, radiusGrid);
        
        // Convert circle points to world space
        for (const auto& gridPt : circlePoints) {
            glm::vec2 worldPt(static_cast<float>(gridPt.x) / GRID_SCALE,
                              static_cast<float>(gridPt.y) / GRID_SCALE);
            verts.push_back({worldPt, lightColors[i]});
        }
        
        // Draw filled circle using triangle fan
        if (!verts.empty()) {
            std::vector<Vertex> fanVerts;
            fanVerts.push_back({lightCenter, lightColors[i]});  // Center
            for (const auto& v : verts) {
                fanVerts.push_back(v);
            }
            if (!fanVerts.empty()) {
                fanVerts.push_back(verts[0]);  // Close the fan
            }
            uploadAndDraw(fanVerts, GL_TRIANGLE_FAN);
        }
        
        // Draw circle outline (darker)
        for (auto& v : verts) {
            v.color *= 0.5f;  // Darken outline
        }
        uploadAndDraw(verts, GL_LINE_LOOP);
    }
}

void Renderer::drawRankPole2D(const glm::vec2& pos) {
    std::vector<Vertex> verts;
    glm::vec3 poleColor(1.0f, 1.0f, 0.0f); // Yellow
    
    // Simple vertical line with marker at top
    float height = 0.08f;
    float width = 0.01f;
    
    // Pole rectangle
    verts.push_back({{pos.x - width, pos.y}, poleColor});
    verts.push_back({{pos.x + width, pos.y}, poleColor});
    verts.push_back({{pos.x + width, pos.y + height}, poleColor});
    
    verts.push_back({{pos.x - width, pos.y}, poleColor});
    verts.push_back({{pos.x + width, pos.y + height}, poleColor});
    verts.push_back({{pos.x - width, pos.y + height}, poleColor});
    
    // Flag/marker at top
    glm::vec3 flagColor(1.0f, 0.5f, 0.0f);
    float flagWidth = 0.025f;
    verts.push_back({{pos.x + width, pos.y + height}, flagColor});
    verts.push_back({{pos.x + width + flagWidth, pos.y + height - 0.015f}, flagColor});
    verts.push_back({{pos.x + width, pos.y + height - 0.03f}, flagColor});
    
    uploadAndDraw(verts, GL_TRIANGLES);
}

void Renderer::drawBillboards2D(const WorldLayout& layout) {
    if (layout.billboards.empty()) return;
    
    std::vector<Vertex> verts;
    glm::vec3 billboardColor(0.2f, 0.5f, 1.0f); // Blue
    
    for (const auto& billboard : layout.billboards) {
        glm::vec2 pos(billboard.position.x, billboard.position.z);
        float halfWidth = billboard.width * 0.5f;
        
        // Calculate orientation from normal
        glm::vec2 normal2D(billboard.normal.x, billboard.normal.z);
        glm::vec2 tangent(-normal2D.y, normal2D.x);
        
        // Small rectangle
        glm::vec2 v0 = pos - tangent * halfWidth;
        glm::vec2 v1 = pos + tangent * halfWidth;
        glm::vec2 v2 = v1 + normal2D * 0.005f;
        glm::vec2 v3 = v0 + normal2D * 0.005f;
        
        verts.push_back({v0, billboardColor});
        verts.push_back({v1, billboardColor});
        verts.push_back({v2, billboardColor});
        
        verts.push_back({v0, billboardColor});
        verts.push_back({v2, billboardColor});
        verts.push_back({v3, billboardColor});
    }
    
    uploadAndDraw(verts, GL_TRIANGLES);
}

void Renderer::drawGrandstands2D(const WorldLayout& layout) {
    if (layout.grandstands.empty()) return;
    
    std::vector<Vertex> verts;
    glm::vec3 grandstandColor(0.6f, 0.4f, 0.8f); // Purple/grey
    
    for (const auto& grandstand : layout.grandstands) {
        glm::vec2 pos(grandstand.position.x, grandstand.position.z);
        glm::vec2 facing(grandstand.facingDir.x, grandstand.facingDir.z);
        glm::vec2 perpendicular(-facing.y, facing.x);
        
        float halfWidth = grandstand.width * 0.5f;
        float depth = grandstand.depth;
        
        // Trapezoid shape (wider at back, narrower at front)
        glm::vec2 frontLeft = pos + perpendicular * halfWidth * 0.8f;
        glm::vec2 frontRight = pos - perpendicular * halfWidth * 0.8f;
        glm::vec2 backLeft = (pos - facing * depth) + perpendicular * halfWidth;
        glm::vec2 backRight = (pos - facing * depth) - perpendicular * halfWidth;
        
        verts.push_back({frontLeft, grandstandColor});
        verts.push_back({frontRight, grandstandColor});
        verts.push_back({backRight, grandstandColor});
        
        verts.push_back({frontLeft, grandstandColor});
        verts.push_back({backRight, grandstandColor});
        verts.push_back({backLeft, grandstandColor});
    }
    
    uploadAndDraw(verts, GL_TRIANGLES);
}

void Renderer::drawBarriers2D(const WorldLayout& layout) {
    if (layout.barriers.empty()) return;
    
    std::vector<Vertex> verts;
    glm::vec3 barrierColor(0.3f, 0.3f, 0.3f); // Dark grey
    
    for (const auto& barrier : layout.barriers) {
        glm::vec2 start(barrier.start.x, barrier.start.z);
        glm::vec2 end(barrier.end.x, barrier.end.z);
        
        // Thick line (as small rectangle)
        glm::vec2 direction = glm::normalize(end - start);
        glm::vec2 perpendicular(-direction.y, direction.x);
        float thickness = 0.008f;
        
        glm::vec2 v0 = start - perpendicular * thickness;
        glm::vec2 v1 = start + perpendicular * thickness;
        glm::vec2 v2 = end + perpendicular * thickness;
        glm::vec2 v3 = end - perpendicular * thickness;
        
        verts.push_back({v0, barrierColor});
        verts.push_back({v1, barrierColor});
        verts.push_back({v2, barrierColor});
        
        verts.push_back({v0, barrierColor});
        verts.push_back({v2, barrierColor});
        verts.push_back({v3, barrierColor});
    }
    
    uploadAndDraw(verts, GL_TRIANGLES);
}

void Renderer::drawSelectedPropHighlight2D(const WorldLayout& layout, const SelectedProp& sel) {
    if (!sel.isValid()) return;
    
    std::vector<Vertex> verts;
    glm::vec3 highlightColor(1.0f, 1.0f, 0.0f); // Bright yellow
    
    if (sel.type == PropType::Billboard && sel.index < static_cast<int>(layout.billboards.size())) {
        const auto& billboard = layout.billboards[sel.index];
        glm::vec2 pos(billboard.position.x, billboard.position.z);
        float radius = 0.015f;
        
        // Draw circle outline around billboard
        int segments = 16;
        for (int i = 0; i < segments; ++i) {
            float angle1 = (i / float(segments)) * 2.0f * 3.14159f;
            float angle2 = ((i + 1) / float(segments)) * 2.0f * 3.14159f;
            
            glm::vec2 p1 = pos + glm::vec2(cos(angle1), sin(angle1)) * radius;
            glm::vec2 p2 = pos + glm::vec2(cos(angle2), sin(angle2)) * radius;
            
            verts.push_back({pos, highlightColor});
            verts.push_back({p1, highlightColor});
            verts.push_back({p2, highlightColor});
        }
    }
    else if (sel.type == PropType::Grandstand && sel.index < static_cast<int>(layout.grandstands.size())) {
        const auto& grandstand = layout.grandstands[sel.index];
        glm::vec2 pos(grandstand.position.x, grandstand.position.z);
        glm::vec2 facing(grandstand.facingDir.x, grandstand.facingDir.z);
        glm::vec2 perpendicular(-facing.y, facing.x);
        
        float halfWidth = grandstand.width * 0.5f + 0.01f;
        float depth = grandstand.depth + 0.01f;
        
        // Outline rectangle
        glm::vec2 corners[4] = {
            pos + perpendicular * halfWidth,
            pos - perpendicular * halfWidth,
            (pos - facing * depth) - perpendicular * halfWidth,
            (pos - facing * depth) + perpendicular * halfWidth
        };
        
        for (int i = 0; i < 4; ++i) {
            glm::vec2 p1 = corners[i];
            glm::vec2 p2 = corners[(i + 1) % 4];
            glm::vec2 direction = glm::normalize(p2 - p1);
            glm::vec2 perp(-direction.y, direction.x);
            float thickness = 0.003f;
            
            verts.push_back({p1 - perp * thickness, highlightColor});
            verts.push_back({p1 + perp * thickness, highlightColor});
            verts.push_back({p2 + perp * thickness, highlightColor});
            
            verts.push_back({p1 - perp * thickness, highlightColor});
            verts.push_back({p2 + perp * thickness, highlightColor});
            verts.push_back({p2 - perp * thickness, highlightColor});
        }
    }
    else if (sel.type == PropType::BarrierSegment && sel.index < static_cast<int>(layout.barriers.size())) {
        const auto& barrier = layout.barriers[sel.index];
        glm::vec2 start(barrier.start.x, barrier.start.z);
        glm::vec2 end(barrier.end.x, barrier.end.z);
        
        // Thicker highlighted line
        glm::vec2 direction = glm::normalize(end - start);
        glm::vec2 perpendicular(-direction.y, direction.x);
        float thickness = 0.012f;
        
        glm::vec2 v0 = start - perpendicular * thickness;
        glm::vec2 v1 = start + perpendicular * thickness;
        glm::vec2 v2 = end + perpendicular * thickness;
        glm::vec2 v3 = end - perpendicular * thickness;
        
        verts.push_back({v0, highlightColor});
        verts.push_back({v1, highlightColor});
        verts.push_back({v2, highlightColor});
        
        verts.push_back({v0, highlightColor});
        verts.push_back({v2, highlightColor});
        verts.push_back({v3, highlightColor});
    }
    
    if (!verts.empty()) {
        uploadAndDraw(verts, GL_TRIANGLES);
    }
}

void Renderer::drawDebugOverlay(float aspect) {
    if (!debug_) return;
    std::vector<Vertex> axes;
    glm::vec3 axisCol(0.5f, 0.5f, 0.2f);
    // X axis (square world)
    axes.push_back({{-1.0f, 0.0f}, axisCol});
    axes.push_back({{ 1.0f, 0.0f}, axisCol});
    // Y axis
    axes.push_back({{0.0f, -1.0f}, axisCol});
    axes.push_back({{0.0f,  1.0f}, axisCol});
    uploadAndDraw(axes, GL_LINES);
    std::vector<Vertex> corners;
    glm::vec3 cornerCol(0.8f, 0.2f, 0.8f);
    corners.push_back({{-1.0f, -1.0f}, cornerCol});
    corners.push_back({{-1.0f,  1.0f}, cornerCol});
    corners.push_back({{ 1.0f, -1.0f}, cornerCol});
    corners.push_back({{ 1.0f,  1.0f}, cornerCol});
    uploadAndDraw(corners, GL_POINTS);
}

void Renderer::drawMouseCursor(const glm::vec2& worldPos) {
    if (!debug_) return;
    glm::vec3 col(0.2f, 0.9f, 0.2f);
    float s = 0.02f;
    std::vector<Vertex> verts = {
        {{worldPos.x - s, worldPos.y}, col}, {{worldPos.x + s, worldPos.y}, col},
        {{worldPos.x, worldPos.y - s}, col}, {{worldPos.x, worldPos.y + s}, col}
    };
    uploadAndDraw(verts, GL_LINES);
}

void Renderer::drawTrackBoundaries(const std::vector<glm::vec2>& boundaries) {
    if (boundaries.empty()) return;
    std::vector<Vertex> verts;
    verts.reserve(boundaries.size());
    glm::vec3 col(0.9f, 0.9f, 0.2f); // yellow boundaries
    for (const auto& p : boundaries) {
        verts.push_back({p, col});
    }
    glLineWidth(2.0f);
    uploadAndDraw(verts, GL_LINES);
    glLineWidth(1.0f);
}

void Renderer::initialize3D() {
    if (initialized3D_) return;
    
    // Load 3D shaders
    roadShader_.loadFromFiles("shaders/road.vert", "shaders/road.frag");
    modelShader_.loadFromFiles("shaders/model.vert", "shaders/model.frag");
    
    initialized3D_ = true;
}

void Renderer::draw3DScene(const Camera3D& cam, const RoadMesh& road, const GateModel& gate,
                          const PitLane& pitLane, const Stadium& stadium,
                          const RankPole& rankPole, const Terrain& terrain,
                          const TrackObjects& trackObjects) {
    if (!initialized3D_) initialize3D();
    
    glEnable(GL_DEPTH_TEST);
    glClear(GL_DEPTH_BUFFER_BIT);
    
    // Setup lighting
    glm::vec3 lightDir(0.3f, -1.0f, 0.5f);
    glm::vec3 lightColor(1.0f, 1.0f, 1.0f);
    
    // Get camera matrices
    glm::mat4 view = cam.getViewMatrix();
    glm::mat4 projection = cam.getProjectionMatrix(16.0f / 9.0f); // aspect ratio
    
    // Draw terrain first
    roadShader_.use();
    glm::mat4 terrainModel(1.0f);
    roadShader_.setMat4("model", terrainModel);
    roadShader_.setMat4("view", view);
    roadShader_.setMat4("projection", projection);
    roadShader_.setVec3("lightDir", lightDir);
    roadShader_.setVec3("lightColor", lightColor);
    roadShader_.setVec3("viewPos", cam.getPosition());
    roadShader_.setBool("useTexture", true);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, terrain.getTextureID());
    roadShader_.setInt("roadTexture", 0);
    
    terrain.draw();
    
    // Draw road
    if (!road.isEmpty()) {
        roadShader_.use();
        
        glm::mat4 model(1.0f);
        roadShader_.setMat4("model", model);
        roadShader_.setMat4("view", view);
        roadShader_.setMat4("projection", projection);
        roadShader_.setVec3("lightDir", lightDir);
        roadShader_.setVec3("lightColor", lightColor);
        roadShader_.setVec3("viewPos", cam.getPosition());
        roadShader_.setBool("useTexture", false);
        
        road.draw();
    }
    
    // Draw pit lane
    roadShader_.use();
    glm::mat4 pitModel(1.0f);
    roadShader_.setMat4("model", pitModel);
    roadShader_.setMat4("view", view);
    roadShader_.setMat4("projection", projection);
    roadShader_.setVec3("lightDir", lightDir);
    roadShader_.setVec3("lightColor", lightColor);
    roadShader_.setVec3("viewPos", cam.getPosition());
    roadShader_.setBool("useTexture", true);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, pitLane.getTextureID());
    roadShader_.setInt("roadTexture", 0);
    
    pitLane.draw();
    
    // Draw stadium
    modelShader_.use();
    glm::mat4 stadiumModel(1.0f);
    modelShader_.setMat4("model", stadiumModel);
    modelShader_.setMat4("view", view);
    modelShader_.setMat4("projection", projection);
    modelShader_.setVec3("lightDir", lightDir);
    modelShader_.setVec3("lightColor", lightColor);
    modelShader_.setVec3("viewPos", cam.getPosition());
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, stadium.getTextureID());
    modelShader_.setInt("modelTexture", 0);
    
    stadium.draw();
    
    // Draw rank pole
    modelShader_.use();
    glm::mat4 poleModel(1.0f);
    modelShader_.setMat4("model", poleModel);
    modelShader_.setMat4("view", view);
    modelShader_.setMat4("projection", projection);
    modelShader_.setVec3("lightDir", lightDir);
    modelShader_.setVec3("lightColor", lightColor);
    modelShader_.setVec3("viewPos", cam.getPosition());
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, rankPole.getTextureID());
    modelShader_.setInt("modelTexture", 0);
    
    rankPole.draw();
    
    // Draw track objects (tire barriers, grandstands, billboards)
    // Objects handle their own texture binding internally
    modelShader_.use();
    glm::mat4 objectsModel(1.0f);
    modelShader_.setMat4("model", objectsModel);
    modelShader_.setMat4("view", view);
    modelShader_.setMat4("projection", projection);
    modelShader_.setVec3("lightDir", lightDir);
    modelShader_.setVec3("lightColor", lightColor);
    modelShader_.setVec3("viewPos", cam.getPosition());
    modelShader_.setInt("modelTexture", 0);
    
    glActiveTexture(GL_TEXTURE0);
    trackObjects.draw();
    
    // Draw gate
    modelShader_.use();
    
    glm::mat4 gateModel = gate.getModelMatrix();
    modelShader_.setMat4("model", gateModel);
    modelShader_.setMat4("view", view);
    modelShader_.setMat4("projection", projection);
    modelShader_.setVec3("lightDir", lightDir);
    modelShader_.setVec3("lightColor", lightColor);
    modelShader_.setVec3("viewPos", cam.getPosition());
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gate.getTextureID());
    modelShader_.setInt("modelTexture", 0);
    
    gate.draw();
}

void Renderer::drawFence3D(const Camera3D& cam, const TrackFence& fence) {
    if (!fence.isInitialized()) return;
    
    // Use model shader for fence rendering
    modelShader_.use();
    
    glm::mat4 model(1.0f);
    glm::mat4 view = cam.getViewMatrix();
    glm::mat4 projection = cam.getProjectionMatrix(16.0f / 9.0f);
    
    modelShader_.setMat4("model", model);
    modelShader_.setMat4("view", view);
    modelShader_.setMat4("projection", projection);
    
    // Simple lighting for fence
    glm::vec3 lightDir(0.3f, -1.0f, 0.5f);
    glm::vec3 lightColor(1.0f, 1.0f, 1.0f);
    modelShader_.setVec3("lightDir", lightDir);
    modelShader_.setVec3("lightColor", lightColor);
    modelShader_.setVec3("viewPos", cam.getPosition());
    
    // Fence uses vertex colors, no texture needed
    modelShader_.setInt("modelTexture", 0);
    
    fence.draw();
}
