#pragma once
#include <vector>
#include <optional>
#include <memory>
#include <string>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <glm/vec2.hpp>
#include <glm/geometric.hpp>
#include "algorithms/bresenham.hpp"
#include "algorithms/midpoint_circle.hpp"

class TrackEditor {
public:
    struct PreviewCircle { glm::vec2 center; float radius; };
    enum class Mode { Normal, Circle, FreeDraw, MoveCircle, MoveProp };

    // Command interface for undo/redo
    struct Command {
        virtual ~Command() = default;
        virtual void execute(TrackEditor& editor) = 0;
        virtual void undo(TrackEditor& editor) = 0;
    };

    void addControlPoint(const glm::vec2& p) {
        if (mode_ != Mode::Normal) return;
        executeCommand(std::make_unique<AddControlPointCmd>(p));
    }

    void toggleCircleMode() {
        if (mode_ == Mode::Circle) {
            cancelCircle();
            mode_ = Mode::Normal;
        } else {
            cancelCircle();
            mode_ = Mode::Circle;
        }
    }

    void toggleFreeDrawMode() {
        if (mode_ == Mode::FreeDraw) {
            finalizeFreeDrawPath();
            mode_ = Mode::Normal;
        } else {
            finalizeFreeDrawPath();
            mode_ = Mode::FreeDraw;
        }
    }

    void toggleMoveCircleMode() {
        if (mode_ == Mode::MoveCircle) {
            endMoveCircle();
            mode_ = Mode::Normal;
        } else {
            endMoveCircle();
            mode_ = Mode::MoveCircle;
        }
    }

    void toggleMovePropMode() {
        if (mode_ == Mode::MoveProp) {
            endMoveProp();
            mode_ = Mode::Normal;
        } else {
            endMoveProp();
            mode_ = Mode::MoveProp;
        }
    }

    bool isCircleMode() const { return mode_ == Mode::Circle; }
    bool isFreeDrawMode() const { return mode_ == Mode::FreeDraw; }
    bool isMoveCircleMode() const { return mode_ == Mode::MoveCircle; }
    bool isMovePropMode() const { return mode_ == Mode::MoveProp; }
    bool hasCircleCenter() const { return circleCenter_.has_value(); }

    void startCircle(const glm::vec2& center) {
        circleCenter_ = center;
        previewRadius_ = 0.0f;
    }

    void updateCircleRadius(const glm::vec2& current) {
        if (!circleCenter_) return;
        previewRadius_ = glm::length(current - *circleCenter_);
    }

    void finalizeCircle(const glm::vec2& edgePoint) {
        if (!circleCenter_) return;
        updateCircleRadius(edgePoint);
        CircleInfo info; info.centerWorld = *circleCenter_; info.radiusWorld = previewRadius_;
        rebuildCirclePoints(info);
        executeCommand(std::make_unique<AddCircleCmd>(info));
        cancelCircle();
    }

    void cancelCircle() {
        circleCenter_.reset();
        previewRadius_ = 0.0f;
    }

    void startFreeDrawPath(const glm::vec2& startPos) {
        currentFreeDrawPath_.clear();
        currentFreeDrawPath_.push_back(startPos);
    }

    void addFreeDrawPoint(const glm::vec2& pos) {
        if (currentFreeDrawPath_.empty()) return;
        currentFreeDrawPath_.push_back(pos);
    }

    void finalizeFreeDrawPath() {
        if (currentFreeDrawPath_.size() >= 2) {
            executeCommand(std::make_unique<AddFreeDrawCmd>(currentFreeDrawPath_));
        }
        currentFreeDrawPath_.clear();
    }

    const std::vector<glm::vec2>& getCurrentFreeDrawPath() const { return currentFreeDrawPath_; }
    const std::vector< std::vector<glm::vec2> >& getFreeDrawPolylines() const { return freeDrawPolylines_; }

    std::optional<PreviewCircle> getPreviewCircle() const {
        if (mode_ == Mode::Circle && circleCenter_ && previewRadius_ > 0.0f) {
            return PreviewCircle{*circleCenter_, previewRadius_};
        }
        return std::nullopt;
    }

    const std::vector<glm::vec2>& getControlPoints() const { return controlPoints_; }
    const std::vector< std::vector<glm::ivec2> >& getSegments() const { return segments_; }
    const std::vector< std::vector<glm::ivec2> >& getCircles() const { return circles_; }

    // Circle moving API
    bool beginMoveCircle(const glm::vec2& worldPos) {
        // find circle whose center distance <= radius
        for (size_t i = 0; i < circleInfos_.size(); ++i) {
            float d = glm::distance(worldPos, circleInfos_[i].centerWorld);
            if (d <= circleInfos_[i].radiusWorld) {
                movingCircleIndex_ = static_cast<int>(i);
                moveOffset_ = circleInfos_[i].centerWorld - worldPos;
                originalCirclePos_ = circleInfos_[i].centerWorld; // store for undo
                return true;
            }
        }
        return false;
    }
    void moveCircleTo(const glm::vec2& worldPos) {
        if (movingCircleIndex_ < 0) return;
        auto &info = circleInfos_[movingCircleIndex_];
        info.centerWorld = worldPos + moveOffset_;
        rebuildCirclePoints(info);
        circles_[movingCircleIndex_] = info.points; // sync legacy container
    }
    void endMoveCircle() {
        if (movingCircleIndex_ >= 0) {
            glm::vec2 newPos = circleInfos_[movingCircleIndex_].centerWorld;
            if (glm::distance(newPos, originalCirclePos_) > 0.001f) {
                executeCommand(std::make_unique<MoveCircleCmd>(movingCircleIndex_, originalCirclePos_, newPos));
            }
        }
        movingCircleIndex_ = -1;
    }

    // Prop moving API (requires WorldLayout and placement_utils)
    bool beginMoveProp(const glm::vec2& worldPos, struct WorldLayout& layout, 
                       struct SelectedProp& selectedProp, 
                       const std::vector<glm::vec2>& trackCenterline, float roadWidth);
    
    void movePropTo(const glm::vec2& worldPos, struct WorldLayout& layout,
                    const struct SelectedProp& selectedProp,
                    const std::vector<glm::vec2>& trackCenterline);
    
    void endMoveProp() {
        // Implementation will handle undo command if needed
    }

    void undo() {
        if (undoStack_.empty()) return;
        auto cmd = std::move(undoStack_.back());
        undoStack_.pop_back();
        cmd->undo(*this);
        redoStack_.push_back(std::move(cmd));
    }

    void redo() {
        if (redoStack_.empty()) return;
        auto cmd = std::move(redoStack_.back());
        redoStack_.pop_back();
        cmd->execute(*this);
        undoStack_.push_back(std::move(cmd));
    }

    // Save/Load functionality
    bool saveToFile(const std::string& filename) const {
        std::ofstream file(filename);
        if (!file.is_open()) return false;
        
        file << "# Race Track Save File\n";
        file << "CONTROL_POINTS " << controlPoints_.size() << "\n";
        for (const auto& p : controlPoints_) {
            file << p.x << " " << p.y << "\n";
        }
        
        file << "CIRCLES " << circleInfos_.size() << "\n";
        for (const auto& c : circleInfos_) {
            file << c.centerWorld.x << " " << c.centerWorld.y << " " << c.radiusWorld << "\n";
        }
        
        file << "FREEDRAW " << freeDrawPolylines_.size() << "\n";
        for (const auto& polyline : freeDrawPolylines_) {
            file << polyline.size() << "\n";
            for (const auto& p : polyline) {
                file << p.x << " " << p.y << "\n";
            }
        }
        
        file << "TRACK_WIDTH " << trackWidth_ << "\n";
        return true;
    }

    // Export control points path with width and validation
    bool exportControlPointsPath(const std::string& filename) const {
        std::ofstream file(filename);
        if (!file.is_open()) return false;
        
        file << "# Control Points Path Export\n";
        file << "# ========================================\n\n";
        
        // Track width
        file << "TRACK_WIDTH: " << trackWidth_ << "\n\n";
        
        // Validation results
        auto validation = validateTrack();
        file << "# VALIDATION RESULTS\n";
        file << "Valid: " << (validation.isValid ? "YES" : "NO") << "\n";
        file << "Closed: " << (validation.isClosed ? "YES" : "NO") << "\n";
        file << "Total Length: " << validation.totalLength << "\n";
        
        if (!validation.errors.empty()) {
            file << "\nErrors:\n";
            for (const auto& err : validation.errors) {
                file << "  - " << err << "\n";
            }
        }
        
        if (!validation.warnings.empty()) {
            file << "\nWarnings:\n";
            for (const auto& warn : validation.warnings) {
                file << "  - " << warn << "\n";
            }
        }
        
        file << "\n# ========================================\n";
        file << "# CONTROL POINTS (" << controlPoints_.size() << " points)\n";
        file << "# Format: x y\n";
        file << "# ========================================\n\n";
        
        for (size_t i = 0; i < controlPoints_.size(); ++i) {
            file << controlPoints_[i].x << " " << controlPoints_[i].y;
            if (i == 0) file << "  # Start";
            else if (i == controlPoints_.size() - 1) file << "  # End";
            file << "\n";
        }
        
        return true;
    }

    // Export track as SVG image
    bool exportToSVG(const std::string& filename) const {
        std::ofstream file(filename);
        if (!file.is_open()) return false;
        
        // SVG canvas size (world coords -1..1 mapped to 800x800 pixels with margin)
        const int width = 1000;
        const int height = 1000;
        const int margin = 100;
        const int drawWidth = width - 2 * margin;
        const int drawHeight = height - 2 * margin;
        
        // Lambda to convert world coords to SVG coords
        auto worldToSVG = [&](const glm::vec2& p) -> std::pair<float, float> {
            float x = margin + (p.x + 1.0f) * 0.5f * drawWidth;
            float y = margin + (1.0f - (p.y + 1.0f) * 0.5f) * drawHeight; // flip Y
            return {x, y};
        };
        
        // SVG Header
        file << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
        file << "<svg width=\"" << width << "\" height=\"" << height << "\" ";
        file << "xmlns=\"http://www.w3.org/2000/svg\">\n";
        file << "  <title>Race Track Export</title>\n";
        file << "  <desc>Generated by Race Track Builder</desc>\n\n";
        
        // Background
        file << "  <rect width=\"" << width << "\" height=\"" << height << "\" fill=\"#14151e\"/>\n\n";
        
        // Grid
        file << "  <!-- Grid -->\n";
        file << "  <g stroke=\"#40414d\" stroke-width=\"1\" opacity=\"0.8\">\n";
        for (int i = 0; i <= 20; ++i) {
            float t = i / 20.0f;
            float x = margin + t * drawWidth;
            float y = margin + t * drawHeight;
            file << "    <line x1=\"" << x << "\" y1=\"" << margin << "\" x2=\"" << x << "\" y2=\"" << (margin + drawHeight) << "\"/>\n";
            file << "    <line x1=\"" << margin << "\" y1=\"" << y << "\" x2=\"" << (margin + drawWidth) << "\" y2=\"" << y << "\"/>\n";
        }
        file << "  </g>\n\n";
        
        // Track boundaries (yellow lines)
        if (controlPoints_.size() >= 2) {
            file << "  <!-- Track Boundaries -->\n";
            file << "  <g stroke=\"#e6e639\" stroke-width=\"2\" fill=\"none\">\n";
            for (size_t i = 0; i < controlPoints_.size() - 1; ++i) {
                glm::vec2 p0 = controlPoints_[i];
                glm::vec2 p1 = controlPoints_[i + 1];
                glm::vec2 dir = glm::normalize(p1 - p0);
                glm::vec2 normal(-dir.y, dir.x);
                
                auto [x0l, y0l] = worldToSVG(p0 + normal * trackWidth_);
                auto [x1l, y1l] = worldToSVG(p1 + normal * trackWidth_);
                auto [x0r, y0r] = worldToSVG(p0 - normal * trackWidth_);
                auto [x1r, y1r] = worldToSVG(p1 - normal * trackWidth_);
                
                file << "    <line x1=\"" << x0l << "\" y1=\"" << y0l << "\" x2=\"" << x1l << "\" y2=\"" << y1l << "\"/>\n";
                file << "    <line x1=\"" << x0r << "\" y1=\"" << y0r << "\" x2=\"" << x1r << "\" y2=\"" << y1r << "\"/>\n";
            }
            file << "  </g>\n\n";
        }
        
        // Control points segments (green lines)
        if (controlPoints_.size() >= 2) {
            file << "  <!-- Control Point Segments -->\n";
            file << "  <polyline points=\"";
            for (const auto& p : controlPoints_) {
                auto [x, y] = worldToSVG(p);
                file << x << "," << y << " ";
            }
            file << "\" stroke=\"#19cc4d\" stroke-width=\"2\" fill=\"none\"/>\n\n";
        }
        
        // Control points (red dots)
        if (!controlPoints_.empty()) {
            file << "  <!-- Control Points -->\n";
            file << "  <g fill=\"#e63333\">\n";
            for (const auto& p : controlPoints_) {
                auto [x, y] = worldToSVG(p);
                file << "    <circle cx=\"" << x << "\" cy=\"" << y << "\" r=\"6\"/>\n";
            }
            file << "  </g>\n\n";
        }
        
        // Circles (cyan/blue)
        if (!circleInfos_.empty()) {
            file << "  <!-- Circles -->\n";
            file << "  <g stroke=\"#339ae6\" stroke-width=\"2\" fill=\"none\">\n";
            for (const auto& info : circleInfos_) {
                auto [cx, cy] = worldToSVG(info.centerWorld);
                float r = info.radiusWorld * 0.5f * drawWidth; // scale radius
                file << "    <circle cx=\"" << cx << "\" cy=\"" << cy << "\" r=\"" << r << "\"/>\n";
            }
            file << "  </g>\n\n";
        }
        
        // Free-draw polylines (orange)
        if (!freeDrawPolylines_.empty()) {
            file << "  <!-- Free Draw Paths -->\n";
            file << "  <g stroke=\"#e67f19\" stroke-width=\"3\" fill=\"none\" stroke-linecap=\"round\" stroke-linejoin=\"round\">\n";
            for (const auto& polyline : freeDrawPolylines_) {
                if (polyline.size() < 2) continue;
                file << "    <polyline points=\"";
                for (const auto& p : polyline) {
                    auto [x, y] = worldToSVG(p);
                    file << x << "," << y << " ";
                }
                file << "\"/>\n";
            }
            file << "  </g>\n\n";
        }
        
        // Validation info text
        auto validation = validateTrack();
        file << "  <!-- Track Info -->\n";
        file << "  <g font-family=\"monospace\" font-size=\"14\" fill=\"#ffffff\">\n";
        file << "    <text x=\"10\" y=\"20\">Track Width: " << trackWidth_ << "</text>\n";
        file << "    <text x=\"10\" y=\"40\">Valid: " << (validation.isValid ? "YES" : "NO") << "</text>\n";
        file << "    <text x=\"10\" y=\"60\">Closed: " << (validation.isClosed ? "YES" : "NO") << "</text>\n";
        file << "    <text x=\"10\" y=\"80\">Length: " << std::fixed << std::setprecision(3) << validation.totalLength << "</text>\n";
        file << "    <text x=\"10\" y=\"100\">Points: " << controlPoints_.size() << "</text>\n";
        file << "    <text x=\"10\" y=\"120\">Circles: " << circleInfos_.size() << "</text>\n";
        file << "    <text x=\"10\" y=\"140\">Free Draws: " << freeDrawPolylines_.size() << "</text>\n";
        file << "  </g>\n\n";
        
        file << "</svg>\n";
        return true;
    }

    bool loadFromFile(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) return false;
        
        // Clear existing data
        controlPoints_.clear();
        circleInfos_.clear();
        circles_.clear();
        freeDrawPolylines_.clear();
        segments_.clear();
        undoStack_.clear();
        redoStack_.clear();
        
        std::string line;
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#') continue;
            
            std::istringstream iss(line);
            std::string type;
            iss >> type;
            
            if (type == "CONTROL_POINTS") {
                size_t count;
                iss >> count;
                for (size_t i = 0; i < count; ++i) {
                    glm::vec2 p;
                    file >> p.x >> p.y;
                    controlPoints_.push_back(p);
                }
                rebuildSegments();
            } else if (type == "CIRCLES") {
                size_t count;
                iss >> count;
                for (size_t i = 0; i < count; ++i) {
                    CircleInfo info;
                    file >> info.centerWorld.x >> info.centerWorld.y >> info.radiusWorld;
                    rebuildCirclePoints(info);
                    circleInfos_.push_back(info);
                    circles_.push_back(info.points);
                }
            } else if (type == "FREEDRAW") {
                size_t count;
                iss >> count;
                for (size_t i = 0; i < count; ++i) {
                    size_t numPoints;
                    file >> numPoints;
                    std::vector<glm::vec2> polyline;
                    for (size_t j = 0; j < numPoints; ++j) {
                        glm::vec2 p;
                        file >> p.x >> p.y;
                        polyline.push_back(p);
                    }
                    freeDrawPolylines_.push_back(polyline);
                }
            } else if (type == "TRACK_WIDTH") {
                iss >> trackWidth_;
            }
        }
        return true;
    }

    // Element deletion
    void deleteLastControlPoint() {
        if (!controlPoints_.empty()) {
            executeCommand(std::make_unique<DeleteControlPointCmd>(controlPoints_.size() - 1));
        }
    }

    void deleteLastCircle() {
        if (!circleInfos_.empty()) {
            executeCommand(std::make_unique<DeleteCircleCmd>(circleInfos_.size() - 1));
        }
    }

    void deleteLastFreeDrawPath() {
        if (!freeDrawPolylines_.empty()) {
            executeCommand(std::make_unique<DeleteFreeDrawCmd>(freeDrawPolylines_.size() - 1));
        }
    }

    void clearAll() {
        executeCommand(std::make_unique<ClearAllCmd>(
            controlPoints_, circleInfos_, freeDrawPolylines_
        ));
    }

    // Track validation
    struct ValidationResult {
        bool isValid{true};
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
        bool isClosed{false};
        float totalLength{0.0f};
    };

    ValidationResult validateTrack() const {
        ValidationResult result;
        
        // Check if we have any track elements
        if (controlPoints_.empty() && circleInfos_.empty() && freeDrawPolylines_.empty()) {
            result.isValid = false;
            result.errors.push_back("Track is empty");
            return result;
        }
        
        // Check control points track closure
        if (controlPoints_.size() >= 3) {
            float closeDist = glm::distance(controlPoints_.front(), controlPoints_.back());
            if (closeDist < 0.1f) {
                result.isClosed = true;
            } else {
                result.warnings.push_back("Control point track not closed (start/end distance: " + 
                                         std::to_string(closeDist) + ")");
            }
            
            // Calculate total length
            for (size_t i = 1; i < controlPoints_.size(); ++i) {
                result.totalLength += glm::distance(controlPoints_[i-1], controlPoints_[i]);
            }
        }
        
        // Check for minimum track length
        if (result.totalLength < 0.5f && controlPoints_.size() > 0) {
            result.warnings.push_back("Track may be too short for racing");
        }
        
        // Check for intersecting segments (basic check)
        if (controlPoints_.size() >= 4) {
            // Simple self-intersection detection could be added here
            result.warnings.push_back("Self-intersection check not implemented");
        }
        
        return result;
    }

    // Track width boundaries
    void setTrackWidth(float width) { 
        trackWidth_ = std::max(0.01f, std::min(width, 0.5f)); 
    }
    float getTrackWidth() const { return trackWidth_; }

    std::vector<glm::vec2> getTrackBoundaries() const {
        std::vector<glm::vec2> boundaries;
        if (controlPoints_.size() < 2) return boundaries;
        
        // Generate offset curves for track boundaries
        for (size_t i = 0; i < controlPoints_.size() - 1; ++i) {
            glm::vec2 p0 = controlPoints_[i];
            glm::vec2 p1 = controlPoints_[i + 1];
            glm::vec2 dir = glm::normalize(p1 - p0);
            glm::vec2 normal(-dir.y, dir.x); // perpendicular
            
            // Left boundary
            boundaries.push_back(p0 + normal * trackWidth_);
            boundaries.push_back(p1 + normal * trackWidth_);
            
            // Right boundary
            boundaries.push_back(p0 - normal * trackWidth_);
            boundaries.push_back(p1 - normal * trackWidth_);
        }
        
        return boundaries;
    }

private:
    struct CircleInfo {
        glm::vec2 centerWorld{};
        float radiusWorld{0.0f};
        std::vector<glm::ivec2> points; // grid points
    };

    // Command implementations
    struct AddControlPointCmd : Command {
        glm::vec2 point;
        explicit AddControlPointCmd(const glm::vec2& p) : point(p) {}
        void execute(TrackEditor& ed) override {
            ed.controlPoints_.push_back(point);
            ed.rebuildSegments();
        }
        void undo(TrackEditor& ed) override {
            ed.controlPoints_.pop_back();
            ed.rebuildSegments();
        }
    };

    struct AddCircleCmd : Command {
        CircleInfo info;
        explicit AddCircleCmd(const CircleInfo& i) : info(i) {}
        void execute(TrackEditor& ed) override {
            ed.circleInfos_.push_back(info);
            ed.circles_.push_back(info.points);
        }
        void undo(TrackEditor& ed) override {
            ed.circleInfos_.pop_back();
            ed.circles_.pop_back();
        }
    };

    struct AddFreeDrawCmd : Command {
        std::vector<glm::vec2> polyline;
        explicit AddFreeDrawCmd(const std::vector<glm::vec2>& pl) : polyline(pl) {}
        void execute(TrackEditor& ed) override {
            ed.freeDrawPolylines_.push_back(polyline);
        }
        void undo(TrackEditor& ed) override {
            ed.freeDrawPolylines_.pop_back();
        }
    };

    struct MoveCircleCmd : Command {
        int index;
        glm::vec2 oldPos, newPos;
        MoveCircleCmd(int idx, const glm::vec2& old, const glm::vec2& nw)
            : index(idx), oldPos(old), newPos(nw) {}
        void execute(TrackEditor& ed) override {
            ed.circleInfos_[index].centerWorld = newPos;
            ed.rebuildCirclePoints(ed.circleInfos_[index]);
            ed.circles_[index] = ed.circleInfos_[index].points;
        }
        void undo(TrackEditor& ed) override {
            ed.circleInfos_[index].centerWorld = oldPos;
            ed.rebuildCirclePoints(ed.circleInfos_[index]);
            ed.circles_[index] = ed.circleInfos_[index].points;
        }
    };

    struct DeleteControlPointCmd : Command {
        size_t index;
        glm::vec2 point;
        explicit DeleteControlPointCmd(size_t idx) : index(idx) {}
        void execute(TrackEditor& ed) override {
            point = ed.controlPoints_[index];
            ed.controlPoints_.erase(ed.controlPoints_.begin() + index);
            ed.rebuildSegments();
        }
        void undo(TrackEditor& ed) override {
            ed.controlPoints_.insert(ed.controlPoints_.begin() + index, point);
            ed.rebuildSegments();
        }
    };

    struct DeleteCircleCmd : Command {
        size_t index;
        CircleInfo info;
        explicit DeleteCircleCmd(size_t idx) : index(idx) {}
        void execute(TrackEditor& ed) override {
            info = ed.circleInfos_[index];
            ed.circleInfos_.erase(ed.circleInfos_.begin() + index);
            ed.circles_.erase(ed.circles_.begin() + index);
        }
        void undo(TrackEditor& ed) override {
            ed.circleInfos_.insert(ed.circleInfos_.begin() + index, info);
            ed.circles_.insert(ed.circles_.begin() + index, info.points);
        }
    };

    struct DeleteFreeDrawCmd : Command {
        size_t index;
        std::vector<glm::vec2> polyline;
        explicit DeleteFreeDrawCmd(size_t idx) : index(idx) {}
        void execute(TrackEditor& ed) override {
            polyline = ed.freeDrawPolylines_[index];
            ed.freeDrawPolylines_.erase(ed.freeDrawPolylines_.begin() + index);
        }
        void undo(TrackEditor& ed) override {
            ed.freeDrawPolylines_.insert(ed.freeDrawPolylines_.begin() + index, polyline);
        }
    };

    struct ClearAllCmd : Command {
        std::vector<glm::vec2> savedControlPoints;
        std::vector<CircleInfo> savedCircles;
        std::vector<std::vector<glm::vec2>> savedFreeDraws;
        
        ClearAllCmd(const std::vector<glm::vec2>& cp, 
                   const std::vector<CircleInfo>& ci,
                   const std::vector<std::vector<glm::vec2>>& fd)
            : savedControlPoints(cp), savedCircles(ci), savedFreeDraws(fd) {}
        
        void execute(TrackEditor& ed) override {
            ed.controlPoints_.clear();
            ed.circleInfos_.clear();
            ed.circles_.clear();
            ed.freeDrawPolylines_.clear();
            ed.segments_.clear();
        }
        void undo(TrackEditor& ed) override {
            ed.controlPoints_ = savedControlPoints;
            ed.circleInfos_ = savedCircles;
            ed.freeDrawPolylines_ = savedFreeDraws;
            ed.rebuildSegments();
            for (auto& info : ed.circleInfos_) {
                ed.circles_.push_back(info.points);
            }
        }
    };

    void executeCommand(std::unique_ptr<Command> cmd) {
        cmd->execute(*this);
        undoStack_.push_back(std::move(cmd));
        redoStack_.clear(); // clear redo on new action
    }

    Mode mode_{Mode::Normal};
    std::vector<glm::vec2> controlPoints_;
    std::vector< std::vector<glm::ivec2> > segments_;
    std::vector< std::vector<glm::ivec2> > circles_; // legacy render points
    std::vector<CircleInfo> circleInfos_;
    std::optional<glm::vec2> circleCenter_{};
    float previewRadius_{0.0f};
    std::vector<glm::vec2> currentFreeDrawPath_{}; // world coordinates
    std::vector< std::vector<glm::vec2> > freeDrawPolylines_{}; // finalized polylines in world coordinates
    int movingCircleIndex_{-1};
    glm::vec2 moveOffset_{0.0f};
    glm::vec2 originalCirclePos_{0.0f};
    float trackWidth_{0.05f}; // default track width

    // Undo/Redo stacks
    std::vector<std::unique_ptr<Command>> undoStack_;
    std::vector<std::unique_ptr<Command>> redoStack_;

    glm::ivec2 toGrid(const glm::vec2& p) const {
        // Map world (-1..1) square to grid assuming square scaling for consistency.
        int gx = static_cast<int>((p.x + 1.0f) * 640.0f);
        int gy = static_cast<int>((p.y + 1.0f) * 360.0f);
        return {gx, gy};
    }

    void rebuildSegments() {
        segments_.clear();
        if (controlPoints_.size() < 2) return;
        for (size_t i = 1; i < controlPoints_.size(); ++i) {
            auto p0 = toGrid(controlPoints_[i-1]);
            auto p1 = toGrid(controlPoints_[i]);
            segments_.push_back(bresenhamLine(p0, p1));
        }
    }

    void rebuildCirclePoints(CircleInfo &info) {
        int radiusGrid = std::max(1, static_cast<int>(info.radiusWorld * 360.0f + 0.5f));
        auto centerGrid = toGrid(info.centerWorld);
        info.points = midpointCircle(centerGrid, radiusGrid);
    }
};
