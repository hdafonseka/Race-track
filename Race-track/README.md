# Race Track Builder 3D

Interactive OpenGL application for designing custom race tracks with real-time 3D visualization and automatic track object placement.

## Features

### Track Design
- **Drawing Modes**: Circle-based, free-draw polylines, or point-by-point editing
- **Live Editing**: Move circles, delete points, adjust track width dynamically
- **Undo/Redo**: Full edit history support
- **Validation**: Automatic track validation with self-intersection detection

### 3D Visualization
- **Real-Time Preview**: Instant 3D view with textured surfaces
- **Fly-Through Camera**: WASD movement with mouse look controls
- **Auto-Generated Objects**:
  - Grandstands (configurable count, independent placement)
  - Billboards (up to 8, per-type collision system)
  - Tire Barriers (safety barriers around track)
  - Pit Lane (with custom textures)
  - Stadium & Rank Pole (centered inside track)
  - Track Fences (inner/outer boundaries)

### Customization
- **Texture Selection**: Multiple styles for roads, pit lanes, center area, and objects
- **Object Counts**: Independent control for grandstands, billboards, barriers
- **Visual Scales**: Adjustable sizes for all track elements
- **Per-Type Collision**: Independent placement systems prevent object interference

### Export Options
- **Track Save**: Save/load complete track state (`.txt`)
- **SVG Export**: 2D vector graphics (Ctrl+Shift+S)
- **Control Points**: Export validated path data (Ctrl+E)

## Quick Start

### Build
```bash
mkdir build && cd build
cmake ..
make -j4
./bin/racetrack
```

### Requirements
- C++17 compiler
- CMake 3.10+
- OpenGL 3.3+

Dependencies (auto-fetched via CMake):
- GLFW 3.3+
- GLM
- ImGui
- GLAD (OpenGL loader)

## Controls

### Drawing
- **C** - Circle mode (click center, drag radius)
- **F** - Free-draw mode (click and drag)
- **M** - Move circle mode (select and reposition)
- **Left Click** - Add control point / draw
- **ESC** - Cancel operation

### 3D View
- **V** - Toggle 3D mode
- **WASD** - Fly camera (forward/left/back/right)
- **Space/Shift** - Move up/down
- **Mouse** - Look around (when captured)
- **TAB** - Toggle mouse capture

### File Operations
- **Ctrl+S** - Save track
- **Ctrl+Shift+S** - Export SVG
- **Ctrl+E** - Export control points
- **Ctrl+O** - Load track

### Edit
- **Ctrl+Z** - Undo
- **Ctrl+Y** - Redo
- **Backspace** - Delete last point
- **Delete** - Delete last circle
- **X** - Delete last free-draw path
- **Shift+Delete** - Clear track

### View
- **+/-** - Adjust track width
- **D** - Toggle debug overlay

See [KEYBOARD_SHORTCUTS.md](KEYBOARD_SHORTCUTS.md) for complete reference.

## Project Structure

```
Race-track/
├── src/
│   ├── main.cpp                    # Application entry, UI, main loop
│   ├── algorithms/                 # Bresenham, midpoint circle
│   ├── editor/                     # Track editor logic
│   │   └── track_editor.hpp
│   └── graphics/                   # Rendering systems
│       ├── renderer.*              # Main renderer
│       ├── camera.*                # 2D/3D cameras
│       ├── shader.*                # Shader management
│       ├── road_mesh.*             # Track surface generation
│       ├── track_objects.*         # Grandstands, billboards, barriers
│       ├── stadium.*               # Central stadium
│       ├── rank_pole.*             # Position marker
│       ├── pit_lane.*              # Pit lane mesh
│       ├── track_fence.*           # Boundary fences
│       ├── center_area.*           # Interior surface
│       ├── terrain.*               # Ground plane
│       ├── gate_model.*            # Start/finish gate
│       ├── placement_utils.*       # Collision detection
│       └── world_layout.hpp        # Scene data structure
├── shaders/                        # GLSL shaders
│   ├── basic.vert/frag             # Simple shader
│   ├── road.vert/frag              # Track shader
│   └── model.vert/frag             # Object shader
├── external/glad/                  # OpenGL loader
├── FEATURES.md                     # Detailed feature list
├── KEYBOARD_SHORTCUTS.md           # Complete key bindings
└── OVERLAP_SYSTEM_REFACTOR.md      # Per-type collision system docs
```

## Architecture

### Rendering Pipeline
1. **2D Mode**: Orthographic view with ImGui controls
2. **3D Mode**: Perspective view with fly camera
3. **Object Generation**: Two-phase system (populate layout → build geometry)
4. **Collision System**: Per-type registries (billboards/grandstands/barriers)

### Key Systems
- **Track Editor**: Circle and polyline-based track creation
- **Road Mesh**: Catmull-Rom smoothing with width extrusion
- **World Layout**: Centralized scene description for 2D/3D rendering
- **Placement Utils**: Collision detection and track avoidance
- **Texture System**: Procedural texture generation for variety

## Documentation

- **[FEATURES.md](FEATURES.md)** - Complete feature breakdown
- **[KEYBOARD_SHORTCUTS.md](KEYBOARD_SHORTCUTS.md)** - All keyboard controls
- **[PLACEMENT_RULES_QUICK_REF.md](PLACEMENT_RULES_QUICK_REF.md)** - Object placement logic
- **[OVERLAP_SYSTEM_REFACTOR.md](OVERLAP_SYSTEM_REFACTOR.md)** - Per-type collision system
- **[USER_GUIDE.md](USER_GUIDE.md)** - Step-by-step usage guide

## Technical Details

### Per-Type Collision System
Independent collision detection for each object type:
- **Billboards**: 0.06 radius, 8 max, checks only other billboards
- **Grandstands**: 0.18 radius, 4 max, checks only other grandstands
- **Barriers**: 0.04 radius, unlimited, checks only other barriers

This prevents cross-type interference - increasing grandstands won't block billboard placement.

### Rendering Features
- Modern OpenGL (3.3 Core Profile)
- VBO/VAO-based geometry
- Texture coordinate generation
- Per-object shader programs
- Depth testing and blending

## License
Open source educational project.

---
**Built with**: C++17, OpenGL 3.3, GLFW, ImGui, GLM
