#pragma once
#include <vector>
#include <optional>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/mat4x4.hpp>
#include <glad/glad.h>

#include "graphics/camera.hpp"
#include "graphics/camera3d.hpp"
#include "graphics/road_mesh.hpp"
#include "graphics/gate_model.hpp"
#include "graphics/pit_lane.hpp"
#include "graphics/stadium.hpp"
#include "graphics/rank_pole.hpp"
#include "graphics/world_layout.hpp"
#include "graphics/terrain.hpp"
#include "graphics/track_objects.hpp"
#include "graphics/track_fence.hpp"
#include "algorithms/bresenham.hpp"
#include "graphics/shader.hpp"
#include "editor/track_editor.hpp"

using PreviewCircle = TrackEditor::PreviewCircle;

class Renderer {
public:
    void initialize();
    
    // 2D rendering methods
    void drawGrid(const Camera2D& cam, int divisions);
    void drawControlPoints(const std::vector<glm::vec2>& pts);
    void drawTrackSegments(const std::vector< std::vector<glm::ivec2> >& segments);
    void drawCircles(const std::vector< std::vector<glm::ivec2> >& circles,
                     const std::optional<PreviewCircle>& preview);
    void drawFreeDrawPaths(const std::vector< std::vector<glm::vec2> >& polylines,
                          const std::vector<glm::vec2>& currentPath);
    void drawDebugOverlay(float aspect);
    void drawTrackBoundaries(const std::vector<glm::vec2>& boundaries);
    void drawMouseCursor(const glm::vec2& worldPos);
    
    // 2D visualization for completed tracks
    void drawStadium2D(const glm::vec2& center, float radius);
    void drawPitLane2D(const std::vector<glm::vec2>& corners);
    void drawCountdownTower2D(const glm::vec2& pos);
    void drawRankPole2D(const glm::vec2& pos);
    void drawBillboards2D(const WorldLayout& layout);
    void drawGrandstands2D(const WorldLayout& layout);
    void drawBarriers2D(const WorldLayout& layout);
    void drawSelectedPropHighlight2D(const WorldLayout& layout, const struct SelectedProp& sel);
    
    // 3D rendering methods
    void initialize3D();
    void draw3DScene(const Camera3D& cam, const RoadMesh& road, const GateModel& gate, 
                     const PitLane& pitLane, const Stadium& stadium, 
                     const RankPole& rankPole, const Terrain& terrain,
                     const TrackObjects& trackObjects);
    void drawFence3D(const Camera3D& cam, const TrackFence& fence);
    
    void setDebug(bool enabled) { debug_ = enabled; }
    bool debugEnabled() const { return debug_; }
    
private:
    struct Vertex { glm::vec2 pos; glm::vec3 color; };
    
    // 2D resources
    ShaderProgram basicShader_{};
    GLuint vao_{0};
    GLuint vbo_{0};
    void uploadAndDraw(const std::vector<Vertex>& verts, GLenum mode);
    glm::vec2 gridToNorm(const glm::ivec2& p) const;
    bool debug_{false};
    
    // 3D resources
    ShaderProgram roadShader_{};
    ShaderProgram modelShader_{};
    bool initialized3D_{false};
};
