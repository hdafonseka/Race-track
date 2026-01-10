/**
 * Race Track Builder 3D - Main Application
 * 
 * Interactive 2D track editor with real-time 3D visualization.
 * Implements Bresenham's line algorithm and Midpoint Circle algorithm
 * for geometric construction and track generation.
 * 
 * Features:
 * - 2D track design with control points, circles, and free-draw
 * - Real-time 3D track generation with camera navigation
 * - User-configurable track decorations (barriers, grandstands, billboards)
 * - Multiple texture styles for each object type
 * - Save/load functionality for track designs
 * - ImGui interface for easy configuration
 * 
 * Controls:
 * - 2D Mode: Mouse to draw, U for UI, V to build 3D
 * - 3D Mode: WASD+QE to move, Mouse to look, ESC to release cursor
 * 
 * @author Race Track Builder Team
 * @date 2025
 */

// Main entry for Race Track Builder (Phase 1 & 2: 2D editor + 3D view)
#include <iostream>
#include <vector>
#include <cmath>
#include <optional>
#include <fstream>

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "algorithms/bresenham.hpp"
#include "algorithms/midpoint_circle.hpp"
#include "editor/track_editor.hpp"
#include "graphics/camera.hpp"
#include "graphics/camera3d.hpp"
#include "graphics/renderer.hpp"
#include "graphics/road_mesh.hpp"
#include "graphics/gate_model.hpp"
#include "graphics/pit_lane.hpp"
#include "graphics/stadium.hpp"
#include "graphics/rank_pole.hpp"
#include "graphics/terrain.hpp"
#include "graphics/track_objects.hpp"
#include "graphics/track_fence.hpp"
#include "graphics/world_layout.hpp"

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>

static int WINDOW_WIDTH  = 1280;
static int WINDOW_HEIGHT = 720;

// NEW: actual framebuffer size (can differ from window size, esp. on Retina)
static int g_fbWidth  = WINDOW_WIDTH;
static int g_fbHeight = WINDOW_HEIGHT;

TrackEditor g_editor;
Renderer g_renderer;
Camera2D g_camera;
Camera3D g_camera3d;
RoadMesh g_roadMesh;
GateModel g_gateModel;
PitLane g_pitLane;
Stadium g_stadium;
RankPole g_rankPole;
Terrain g_terrain;
TrackObjects g_trackObjects;
TrackFence g_fence;
WorldLayout g_worldLayout;
SelectedProp g_selectedProp;  // For prop move mode

bool g_is3DMode = false;
bool g_showUI = false; // UI mode for configuring track objects in 2D
bool g_mouseCapture = true; // Mouse capture enabled by default in 3D mode
bool g_firstMouse = true;
double g_lastMouseX = WINDOW_WIDTH / 2.0;
double g_lastMouseY = WINDOW_HEIGHT / 2.0;
glm::vec2 g_lastMouseWorld = glm::vec2(0.0f, 0.0f);  // Last mouse position in world coords for delta
float g_deltaTime = 0.0f;
float g_lastFrame = 0.0f;

// Convert window pixel coordinates to square world coords (-1..1)
// NOTE: this still uses logical window size; that's fine for the UI.
// (GLFW cursor pos is in window coordinates, not framebuffer coords.)
static glm::vec2 screenToWorld(double x, double y) {
    float nx = static_cast<float>(x / WINDOW_WIDTH) * 2.0f - 1.0f;
    float ny = 1.0f - static_cast<float>(y / WINDOW_HEIGHT) * 2.0f; // invert y
    return {nx, ny};
}

static bool draggingCircle = false;
static bool draggingFreeDraw = false;
static bool draggingMoveCircle = false;
static bool draggingMoveProp = false;

// Prop movement configuration
constexpr float PROP_MOVE_STEP = 0.02f;  // Movement step per frame for WASD prop movement

static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (g_is3DMode) return; // Disable 2D mouse interactions in 3D mode
    
    // Don't interact with track if mouse is over ImGui window
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) return;
    
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    if (action == GLFW_PRESS) {
        double x, y; glfwGetCursorPos(window, &x, &y);
        glm::vec2 world = screenToWorld(x, y);
        if (g_editor.isMovePropMode()) {
            // Try to select a prop
            if (g_editor.beginMoveProp(world, g_worldLayout, g_selectedProp, 
                                      g_editor.getControlPoints(), g_editor.getTrackWidth())) {
                draggingMoveProp = true;
                std::cout << "[PropMove] Selected " 
                          << (g_selectedProp.type == PropType::Billboard ? "Billboard" : 
                              g_selectedProp.type == PropType::Grandstand ? "Grandstand" : "Barrier")
                          << " #" << g_selectedProp.index << " - Use ARROW KEYS to move" << std::endl;
            } else {
                // Clicked on empty space - deselect
                g_selectedProp.clear();
                std::cout << "[PropMove] Deselected (clicked empty space)" << std::endl;
            }
        } else if (g_editor.isFreeDrawMode()) {
            g_editor.startFreeDrawPath(world);
            draggingFreeDraw = true;
        } else if (g_editor.isCircleMode()) {
            if (!g_editor.hasCircleCenter()) {
                g_editor.startCircle(world);
                draggingCircle = true;
            } else {
                g_editor.finalizeCircle(world);
                draggingCircle = false;
            }
        } else if (g_editor.isMoveCircleMode()) {
            if (g_editor.beginMoveCircle(world)) {
                draggingMoveCircle = true;
            }
        } else {
            g_editor.addControlPoint(world);
        }
    } else if (action == GLFW_RELEASE) {
        if (draggingFreeDraw) {
            g_editor.finalizeFreeDrawPath();
            draggingFreeDraw = false;
        }
        draggingCircle = false;
        if (draggingMoveCircle) {
            g_editor.endMoveCircle();
            draggingMoveCircle = false;
        }
        if (draggingMoveProp) {
            g_editor.endMoveProp();
            draggingMoveProp = false;
            // Selection remains active for continued WASD movement
        }
    }
}

static void cursorPosCallback(GLFWwindow* window, double x, double y) {
    if (g_is3DMode && g_mouseCapture) {
        // 3D camera mouse look
        if (g_firstMouse) {
            g_lastMouseX = x;
            g_lastMouseY = y;
            g_firstMouse = false;
        }
        
        float xoffset = static_cast<float>(x - g_lastMouseX);
        float yoffset = static_cast<float>(g_lastMouseY - y); // reversed since y-coordinates go from bottom to top
        
        g_lastMouseX = x;
        g_lastMouseY = y;
        
        g_camera3d.processMouseMovement(xoffset, yoffset);
        return;
    }
    
    // Don't interact with track if mouse is over ImGui window
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) return;
    
    // 2D mode mouse handling
    glm::vec2 world = screenToWorld(x, y);
    
    // Note: Prop movement is now handled via WASD keys in main loop, not mouse drag
    
    g_lastMouseWorld = world;
    
    // Auto-start and continue free draw while button held in FreeDraw mode.
    if (g_editor.isFreeDrawMode()) {
        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
            if (!draggingFreeDraw) {
                g_editor.startFreeDrawPath(world);
                draggingFreeDraw = true;
            }
            g_editor.addFreeDrawPoint(world);
        } else if (draggingFreeDraw) {
            g_editor.finalizeFreeDrawPath();
            draggingFreeDraw = false;
        }
    } else if (g_editor.isCircleMode() && draggingCircle && g_editor.hasCircleCenter()) {
        g_editor.updateCircleRadius(world);
    } else if (g_editor.isMoveCircleMode() && draggingMoveCircle) {
        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
            g_editor.moveCircleTo(world);
        } else {
            g_editor.endMoveCircle();
            draggingMoveCircle = false;
        }
    }
}

static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        // UI mode toggle (U key) - Configure track objects before building 3D
        if (key == GLFW_KEY_U) {
            g_showUI = !g_showUI;
            std::cout << (g_showUI ? "UI Settings Mode ON (Press U to hide, V to build 3D)" : "UI Settings Mode OFF") << std::endl;
            return;
        }
        
        // Mode toggle
        if (key == GLFW_KEY_V) {
            g_is3DMode = !g_is3DMode;
            std::cout << (g_is3DMode ? "Switched to 3D mode" : "Switched to 2D mode") << std::endl;
            if (g_is3DMode) {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
                g_firstMouse = true;
                
                // Build 3D meshes from editor data
                g_roadMesh.buildFromControlPoints(g_editor.getControlPoints(), 0.12f);
                
                // Build pit lane alongside track
                g_pitLane.buildFromTrack(g_editor.getControlPoints(), 0.12f, 0.05f);
                
                // Build stadium and rank pole
                g_stadium.buildFromTrack(g_editor.getControlPoints());
                g_rankPole.buildFromTrack(g_editor.getControlPoints());
                
                // Build terrain (2 units)
                g_terrain.buildFromTrack(g_editor.getControlPoints(), 2.0f);
                
                // Build world layout (centralized placement for all props)
                // ONLY populate if WorldLayout is empty (first build), otherwise preserve manual edits
                // Hold SHIFT+V to force regeneration (useful if you want to reset prop positions)
                bool forceRegenerate = (mods & GLFW_MOD_SHIFT);
                if (forceRegenerate || (g_worldLayout.billboards.empty() && g_worldLayout.grandstands.empty() && g_worldLayout.barriers.empty())) {
                    if (forceRegenerate) {
                        std::cout << "[3D Build] SHIFT+V: Force regenerating WorldLayout (resetting all prop positions)..." << std::endl;
                    } else {
                        std::cout << "[3D Build] Generating new WorldLayout from track..." << std::endl;
                    }
                    g_trackObjects.populateWorldLayout(g_editor.getControlPoints(), g_worldLayout);
                } else {
                    std::cout << "[3D Build] Using existing WorldLayout (preserving manual prop movements)" << std::endl;
                }
                
                // Build track objects 3D geometry from world layout (always rebuild geometry)
                g_trackObjects.buildFromWorldLayout(g_worldLayout);
                
                // Build fence around terrain perimeter using Bresenham
                // Extract terrain corners for fence placement
                if (g_editor.getControlPoints().size() >= 4) {
                    // Calculate terrain bounds
                    const auto& pts = g_editor.getControlPoints();
                    float minX = pts[0].x, maxX = pts[0].x;
                    float minY = pts[0].y, maxY = pts[0].y;
                    
                    for (const auto& pt : pts) {
                        minX = std::min(minX, pt.x);
                        maxX = std::max(maxX, pt.x);
                        minY = std::min(minY, pt.y);
                        maxY = std::max(maxY, pt.y);
                    }
                    
                    // Add padding (same as terrain)
                    float padding = 2.0f * 0.5f + 1.0f;
                    float terrainWidth = (maxX - minX) + padding;
                    float terrainHeight = (maxY - minY) + padding;
                    
                    // Calculate centroid
                    glm::vec2 center(0.0f);
                    for (const auto& p : pts) center += p;
                    center /= static_cast<float>(pts.size());
                    
                    float halfWidth = terrainWidth / 2.0f;
                    float halfHeight = terrainHeight / 2.0f;
                    
                    // Terrain corners (clockwise)
                    std::vector<glm::vec2> terrainCorners = {
                        glm::vec2(center.x - halfWidth, center.y - halfHeight),
                        glm::vec2(center.x + halfWidth, center.y - halfHeight),
                        glm::vec2(center.x + halfWidth, center.y + halfHeight),
                        glm::vec2(center.x - halfWidth, center.y + halfHeight)
                    };
                    
                    g_fence.buildFromTerrain(terrainCorners, g_editor.getControlPoints(), 0.12f);
                }
                
                // Initialize gate at first control point
                if (!g_editor.getControlPoints().empty()) {
                    glm::vec2 start2D = g_editor.getControlPoints()[0];
                    glm::vec3 startPos(start2D.x, 0.0f, start2D.y);
                    
                    glm::vec2 direction(0, 1);
                    if (g_editor.getControlPoints().size() >= 2) {
                        glm::vec2 next = g_editor.getControlPoints()[1];
                        direction = glm::normalize(next - start2D);
                    }
                    
                    g_gateModel.initialize(startPos, direction);
                }
            } else {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            }
            return;
        }
        
        // 2D mode controls
        if (!g_is3DMode) {
        // Undo/Redo
        if (key == GLFW_KEY_Z && (mods & GLFW_MOD_CONTROL)) {
            if (mods & GLFW_MOD_SHIFT) {
                g_editor.redo(); // Ctrl+Shift+Z for redo
            } else {
                g_editor.undo(); // Ctrl+Z for undo
            }
            return;
        }
        if (key == GLFW_KEY_Y && (mods & GLFW_MOD_CONTROL)) {
            g_editor.redo(); // Ctrl+Y for redo (alternative)
            return;
        }
        
        // Save/Load
        if (key == GLFW_KEY_S && (mods & GLFW_MOD_CONTROL)) {
            if (mods & GLFW_MOD_SHIFT) {
                // Ctrl+Shift+S for SVG export
                if (g_editor.exportToSVG("track_export.svg")) {
                    std::cout << "Track exported to SVG: track_export.svg" << std::endl;
                } else {
                    std::cout << "Failed to export SVG" << std::endl;
                }
            } else {
                // Ctrl+S for normal save
                if (g_editor.saveToFile("track_save.txt")) {
                    std::cout << "Track saved to track_save.txt" << std::endl;
                } else {
                    std::cout << "Failed to save track" << std::endl;
                }
            }
            return;
        }
        if (key == GLFW_KEY_E && (mods & GLFW_MOD_CONTROL)) {
            if (g_editor.exportControlPointsPath("control_points_export.txt")) {
                std::cout << "Control points path exported to control_points_export.txt" << std::endl;
            } else {
                std::cout << "Failed to export control points" << std::endl;
            }
            return;
        }
        if (key == GLFW_KEY_O && (mods & GLFW_MOD_CONTROL)) {
            if (g_editor.loadFromFile("track_save.txt")) {
                std::cout << "Track loaded from track_save.txt" << std::endl;
            } else {
                std::cout << "Failed to load track" << std::endl;
            }
            return;
        }
        
        // Deletion
        if (key == GLFW_KEY_BACKSPACE) {
            g_editor.deleteLastControlPoint();
            return;
        }
        if (key == GLFW_KEY_DELETE) {
            if (mods & GLFW_MOD_SHIFT) {
                g_editor.clearAll();
                std::cout << "Track cleared" << std::endl;
            } else {
                g_editor.deleteLastCircle();
            }
            return;
        }
        if (key == GLFW_KEY_X && !(mods & GLFW_MOD_CONTROL)) {
            g_editor.deleteLastFreeDrawPath();
            return;
        }
        
        // Track width adjustment
        if (key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD) {
            g_editor.setTrackWidth(g_editor.getTrackWidth() + 0.01f);
            std::cout << "Track width: " << g_editor.getTrackWidth() << std::endl;
            return;
        }
        if (key == GLFW_KEY_MINUS || key == GLFW_KEY_KP_SUBTRACT) {
            g_editor.setTrackWidth(g_editor.getTrackWidth() - 0.01f);
            std::cout << "Track width: " << g_editor.getTrackWidth() << std::endl;
            return;
        }
        
        // Validation
        if (key == GLFW_KEY_V && (mods & GLFW_MOD_CONTROL)) {
            auto result = g_editor.validateTrack();
            std::cout << "\n=== Track Validation ===\n";
            std::cout << "Valid: " << (result.isValid ? "YES" : "NO") << "\n";
            std::cout << "Closed: " << (result.isClosed ? "YES" : "NO") << "\n";
            std::cout << "Total Length: " << result.totalLength << "\n";
            if (!result.errors.empty()) {
                std::cout << "Errors:\n";
                for (const auto& err : result.errors) std::cout << "  - " << err << "\n";
            }
            if (!result.warnings.empty()) {
                std::cout << "Warnings:\n";
                for (const auto& warn : result.warnings) std::cout << "  - " << warn << "\n";
            }
            std::cout << "=======================\n\n";
            return;
        }
        
        if (key == GLFW_KEY_C) {
            g_editor.toggleCircleMode();
            std::cout << (g_editor.isCircleMode() ? "Circle mode ON" : "Circle mode OFF (Normal drawing)") << std::endl;
        }
        if (key == GLFW_KEY_F) {
            g_editor.toggleFreeDrawMode();
            std::cout << (g_editor.isFreeDrawMode() ? "Free draw mode ON" : "Free draw mode OFF (Normal drawing)") << std::endl;
        }
        if (key == GLFW_KEY_D) {
            g_renderer.setDebug(!g_renderer.debugEnabled());
        }
        if (key == GLFW_KEY_M) {
            g_editor.toggleMoveCircleMode();
            std::cout << (g_editor.isMoveCircleMode() ? "Move circle mode ON" : "Move circle mode OFF (Normal drawing)") << std::endl;
        }
        if (key == GLFW_KEY_G) {
            g_editor.toggleMovePropMode();
            std::cout << (g_editor.isMovePropMode() ? "Prop move mode ON (drag billboards/grandstands/barriers)" : "Prop move mode OFF (Normal drawing)") << std::endl;
        }
        if (key == GLFW_KEY_TAB) {
            if (g_is3DMode) {
                g_mouseCapture = !g_mouseCapture;
                glfwSetInputMode(window, GLFW_CURSOR, g_mouseCapture ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
                g_firstMouse = true; // Reset to avoid camera jump
                std::cout << "Mouse capture " << (g_mouseCapture ? "enabled" : "disabled") << std::endl;
            }
            return;
        }
        if (key == GLFW_KEY_ESCAPE) {
            if (g_is3DMode) {
                g_is3DMode = false;
                g_mouseCapture = true; // Reset mouse capture for next time
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
                std::cout << "Returned to 2D mode" << std::endl;
                return;
            }
            if (g_editor.isCircleMode()) {
                g_editor.cancelCircle();
                std::cout << "Circle cancelled (Press C again to exit circle mode)" << std::endl;
            } else if (g_editor.isFreeDrawMode()) {
                g_editor.finalizeFreeDrawPath();
                std::cout << "Free draw path finalized (Press F again to exit free draw mode)" << std::endl;
            } else if (g_editor.isMoveCircleMode()) {
                g_editor.toggleMoveCircleMode();
                std::cout << "Exited move circle mode" << std::endl;
            }
        }
        } // end if (!g_is3DMode)
    }
}

// NEW: framebuffer-size callback to keep viewport full-window
static void framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    g_fbWidth  = width;
    g_fbHeight = height;
    glViewport(0, 0, g_fbWidth, g_fbHeight);
    
    // Update 2D camera bounds on resize
    float aspect = static_cast<float>(g_fbWidth) / static_cast<float>(g_fbHeight);
    if (aspect > 1.0f) {
        g_camera.setOrthoBounds(-aspect, aspect, -1.0f, 1.0f);
    } else {
        g_camera.setOrthoBounds(-1.0f, 1.0f, -1.0f/aspect, 1.0f/aspect);
    }
}

int main() {
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return 1;
    }
#ifdef _APPLE_
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Race Track Builder", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create window" << std::endl;
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to load OpenGL functions via GLAD" << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // Set callbacks
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    // Initialize framebuffer size + viewport once
    glfwGetFramebufferSize(window, &g_fbWidth, &g_fbHeight);
    glViewport(0, 0, g_fbWidth, g_fbHeight);

    g_renderer.initialize();
    g_renderer.initialize3D();
    
    // Initialize ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");
    
    // Set camera bounds with proper aspect ratio to avoid stretching
    float aspect = static_cast<float>(g_fbWidth) / static_cast<float>(g_fbHeight);
    if (aspect > 1.0f) {
        // Wider than tall - extend horizontally
        g_camera.setOrthoBounds(-aspect, aspect, -1.0f, 1.0f);
    } else {
        // Taller than wide - extend vertically
        g_camera.setOrthoBounds(-1.0f, 1.0f, -1.0f/aspect, 1.0f/aspect);
    }

    // Delta time tracking
    float lastFrameTime = 0.0f;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        // Calculate delta time
        float currentFrameTime = static_cast<float>(glfwGetTime());
        float deltaTime = currentFrameTime - lastFrameTime;
        lastFrameTime = currentFrameTime;

        // Process continuous keyboard input for 3D camera movement
        if (g_is3DMode) {
            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
                g_camera3d.processKeyboard(CameraMovement::FORWARD, deltaTime);
            if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
                g_camera3d.processKeyboard(CameraMovement::BACKWARD, deltaTime);
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
                g_camera3d.processKeyboard(CameraMovement::LEFT, deltaTime);
            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
                g_camera3d.processKeyboard(CameraMovement::RIGHT, deltaTime);
            if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
                g_camera3d.processKeyboard(CameraMovement::UP, deltaTime);
            if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
                g_camera3d.processKeyboard(CameraMovement::DOWN, deltaTime);
        }
        
        // Process arrow key movement for selected props in 2D MoveProp mode
        if (!g_is3DMode && g_editor.isMovePropMode() && g_selectedProp.isValid()) {
            glm::vec2 moveDir(0.0f);
            
            if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) {
                moveDir.y += 1.0f;   // up in world coordinates
            }
            if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) {
                moveDir.y -= 1.0f;   // down
            }
            if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) {
                moveDir.x -= 1.0f;   // left
            }
            if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) {
                moveDir.x += 1.0f;   // right
            }
            
            if (moveDir.x != 0.0f || moveDir.y != 0.0f) {
                moveDir = glm::normalize(moveDir);
                glm::vec2 delta = moveDir * PROP_MOVE_STEP;
                
                // Apply movement to the selected prop in WorldLayout
                if (g_selectedProp.type == PropType::Billboard) {
                    auto& bb = g_worldLayout.billboards[g_selectedProp.index];
                    bb.position.x += delta.x;
                    bb.position.z += delta.y;
                }
                else if (g_selectedProp.type == PropType::Grandstand) {
                    auto& gs = g_worldLayout.grandstands[g_selectedProp.index];
                    gs.position.x += delta.x;
                    gs.position.z += delta.y;
                    
                    // Recompute facing direction toward track center
                    if (!g_editor.getControlPoints().empty()) {
                        glm::vec2 trackCenter2D(0.0f);
                        for (const auto& pt : g_editor.getControlPoints()) {
                            trackCenter2D += pt;
                        }
                        trackCenter2D /= static_cast<float>(g_editor.getControlPoints().size());
                        
                        glm::vec2 pos2D(gs.position.x, gs.position.z);
                        glm::vec2 dir2D = glm::normalize(trackCenter2D - pos2D);
                        gs.facingDir = glm::vec3(dir2D.x, 0.0f, dir2D.y);
                    }
                }
                else if (g_selectedProp.type == PropType::BarrierSegment) {
                    auto& seg = g_worldLayout.barriers[g_selectedProp.index];
                    seg.start.x += delta.x;
                    seg.start.z += delta.y;
                    seg.end.x += delta.x;
                    seg.end.z += delta.y;
                }
            }
        }

        // ALWAYS render to the full framebuffer
        glViewport(0, 0, g_fbWidth, g_fbHeight);
        glClearColor(0.08f, 0.09f, 0.12f, 1.0f);
        
        // Start ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        
        // Track Objects UI (shown in UI mode or 3D mode)
        if (g_showUI || g_is3DMode) {
            ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSize(ImVec2(350, 400), ImGuiCond_FirstUseEver);
            ImGui::Begin("Track Objects Settings");
            
            if (!g_is3DMode) {
                ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "Configure before building 3D (Press V)");
            } else {
                ImGui::Text("Configure track decorations");
            }
            ImGui::Separator();
            
            bool needRebuild = false;
            bool needTextureUpdate = false;
            
            // Tire Barriers
            ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.2f, 0.2f, 0.25f, 1.0f));
            if (ImGui::CollapsingHeader("Tire Barriers", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Indent();
                if (ImGui::SliderInt("Number##Tires", &g_trackObjects.numTireBarriers, 0, 20)) {
                    needRebuild = true;
                }
                if (ImGui::SliderFloat("Length##Tires", &g_trackObjects.tireBarrierLength, 0.05f, 0.5f, "%.2f")) {
                    needRebuild = true;
                }
                
                // Texture selection
                const char* tireStyles[] = {"Black Rubber", "Dark Gray", "Brown Rubber", "White/Light"};
                if (ImGui::Combo("Texture##Tires", &g_trackObjects.tireTextureStyle, tireStyles, 4)) {
                    needTextureUpdate = true;
                }
                
                ImGui::TextWrapped("Stacked tire barriers for safety");
                ImGui::Unindent();
            }
            ImGui::PopStyleColor();
            
            ImGui::Spacing();
            
            // Grandstands
            ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.2f, 0.2f, 0.25f, 1.0f));
            if (ImGui::CollapsingHeader("Grandstands", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Indent();
                if (ImGui::SliderInt("Number##Stands", &g_trackObjects.numGrandstands, 0, 10)) {
                    needRebuild = true;
                }
                if (ImGui::SliderFloat("Length##Stands", &g_trackObjects.grandstandLength, 0.1f, 0.8f, "%.2f")) {
                    needRebuild = true;
                }
                
                // Texture selection
                const char* standStyles[] = {"Red/Blue/Green/Yellow", "Green/Yellow/Orange/Pink", "Orange/Purple/Cyan", "Rainbow Bright"};
                if (ImGui::Combo("Texture##Stands", &g_trackObjects.grandstandTextureStyle, standStyles, 4)) {
                    needTextureUpdate = true;
                }
                
                ImGui::TextWrapped("Tiered seating with colorful seats");
                ImGui::Unindent();
            }
            ImGui::PopStyleColor();
            
            ImGui::Spacing();
            
            // Billboards
            ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.2f, 0.2f, 0.25f, 1.0f));
            if (ImGui::CollapsingHeader("Sponsor Billboards", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Indent();
                if (ImGui::SliderInt("Number##Billboards", &g_trackObjects.numBillboards, 0, 20)) {
                    needRebuild = true;
                }
                
                // Texture selection
                const char* billboardStyles[] = {"Red/Blue/Green/Orange", "Green/Yellow/Cyan", "Orange/Purple/Pink", "Vibrant Multi-color"};
                if (ImGui::Combo("Texture##Billboards", &g_trackObjects.billboardTextureStyle, billboardStyles, 4)) {
                    needTextureUpdate = true;
                }
                
                ImGui::TextWrapped("Sponsor signs with vibrant colors");
                ImGui::Unindent();
            }
            ImGui::PopStyleColor();
            
            ImGui::Spacing();
            ImGui::Separator();
            
            if (g_is3DMode) {
                if (ImGui::Button("Apply Changes", ImVec2(-1, 30))) {
                    needRebuild = true;
                }
                
                if (needRebuild && !g_editor.getControlPoints().empty()) {
                    std::cout << "[Apply Changes] Regenerating WorldLayout - manual prop movements will be lost!" << std::endl;
                    g_trackObjects.populateWorldLayout(g_editor.getControlPoints(), g_worldLayout);
                    g_trackObjects.buildFromWorldLayout(g_worldLayout);
                }
                
                if (needTextureUpdate) {
                    g_trackObjects.updateTextures();
                }
            } else {
                ImGui::TextColored(ImVec4(0.5f, 1.0f, 0.5f, 1.0f), "Settings ready!");
                ImGui::TextWrapped("Press V to build 3D track with these settings.");
            }
            
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.6f, 0.8f, 1.0f, 1.0f), "Texture Options:");
            ImGui::BulletText("Change textures using dropdowns above");
            ImGui::BulletText("Each object has 4 different styles");
            ImGui::BulletText("Textures update instantly in 3D mode");
            
            ImGui::End();
        }

        if (g_is3DMode) {
            // 3D rendering mode
            glEnable(GL_DEPTH_TEST);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            float aspectRatio = static_cast<float>(g_fbWidth) / static_cast<float>(g_fbHeight);
            g_camera3d.setAspectRatio(aspectRatio);
            g_renderer.draw3DScene(g_camera3d, g_roadMesh, g_gateModel, g_pitLane, g_stadium, g_rankPole, g_terrain, g_trackObjects);
            
            // Draw fence after road and before objects
            g_renderer.drawFence3D(g_camera3d, g_fence);
        } else {
            // 2D editor mode
            glDisable(GL_DEPTH_TEST);
            glClear(GL_COLOR_BUFFER_BIT);
            g_renderer.drawGrid(g_camera, 20);
            
            // Draw stadium and pit lane if track is completed
            auto validation = g_editor.validateTrack();
            if (validation.isValid && validation.isClosed) {
                // Calculate stadium position (centroid of track)
                const auto& controlPoints = g_editor.getControlPoints();
                if (controlPoints.size() >= 3) {
                    glm::vec2 centroid(0.0f, 0.0f);
                    for (const auto& pt : controlPoints) {
                        centroid += pt;
                    }
                    centroid /= static_cast<float>(controlPoints.size());
                    
                    float trackWidth = 0.12f;  // Standard track width
                    float stadiumRadius = trackWidth * 3.0f;
                    g_renderer.drawStadium2D(centroid, stadiumRadius);
                    
                    // Calculate pit lane position (parallel to first segment)
                    if (controlPoints.size() >= 2) {
                        glm::vec2 A = controlPoints[0];
                        glm::vec2 B = controlPoints[1];
                        glm::vec2 direction = glm::normalize(B - A);
                        glm::vec2 normal(-direction.y, direction.x);  // Perpendicular
                        
                        float pitOffset = trackWidth * 0.8f;
                        glm::vec2 pitOrigin = A + normal * pitOffset;
                        
                        float pitLength = trackWidth * 4.0f;
                        float pitWidth = trackWidth * 0.8f;
                        
                        // Calculate 4 corners of pit lane rectangle
                        std::vector<glm::vec2> pitCorners = {
                            pitOrigin,
                            pitOrigin + direction * pitLength,
                            pitOrigin + direction * pitLength + normal * pitWidth,
                            pitOrigin + normal * pitWidth
                        };
                        
                        g_renderer.drawPitLane2D(pitCorners);
                    }
                    
                    // Draw countdown tower with upward offset to avoid stadium overlap
                    glm::vec2 towerPos = centroid + glm::vec2(0.0f, 0.05f);
                    g_renderer.drawCountdownTower2D(towerPos);
                    
                    // NOTE: Do NOT call populateWorldLayout here!
                    // WorldLayout is populated once when building 3D (line ~249) or when applying changes.
                    // Calling it every frame in 2D overwrites manual prop movements from MoveProp mode.
                    
                    // Draw rank pole
                    glm::vec2 rankPolePos2D(g_worldLayout.rankPolePos.x, g_worldLayout.rankPolePos.z);
                    g_renderer.drawRankPole2D(rankPolePos2D);
                    
                    // Draw all props in 2D
                    g_renderer.drawBarriers2D(g_worldLayout);
                    g_renderer.drawGrandstands2D(g_worldLayout);
                    g_renderer.drawBillboards2D(g_worldLayout);
                    
                    // Draw selection highlight if in prop move mode
                    if (g_editor.isMovePropMode()) {
                        g_renderer.drawSelectedPropHighlight2D(g_worldLayout, g_selectedProp);
                    }
                }
            }
            
            g_renderer.drawControlPoints(g_editor.getControlPoints());
            g_renderer.drawTrackSegments(g_editor.getSegments());
            g_renderer.drawCircles(g_editor.getCircles(), g_editor.getPreviewCircle());
            g_renderer.drawFreeDrawPaths(g_editor.getFreeDrawPolylines(), g_editor.getCurrentFreeDrawPath());
            g_renderer.drawTrackBoundaries(g_editor.getTrackBoundaries());
            g_renderer.drawDebugOverlay(1.0f);
            g_renderer.drawMouseCursor(g_lastMouseWorld);
        }
        
        // Render ImGui
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    // Cleanup ImGui
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}