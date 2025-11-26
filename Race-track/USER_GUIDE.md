# Race Track Builder 3D - Complete User Guide

## Quick Start

### Building the Project

#### Prerequisites
- C++17 compatible compiler (GCC/Clang/MSVC)
- CMake 3.15 or higher
- OpenGL 3.3+ support

#### Build Commands
```bash
# Clean build (recommended first time)
rm -rf build
cmake -S . -B build -DUSE_FETCHCONTENT=ON
cmake --build build --config Release

# Quick rebuild (after code changes)
cmake --build build -j

# Run the application
./build/bin/racetrack
```

#### Build Output
- Executable: `build/bin/racetrack`
- Libraries: `build/lib/`
- Dependencies: Automatically fetched (GLFW, GLM, ImGui, GLAD)

---

## Complete Keyboard Controls

### 2D Editor Mode

#### Drawing & Editing
| Key | Function |
|-----|----------|
| **Left Click** | Place control point (Normal mode) |
| **Click + Drag** | Free-draw continuous line (Free Draw mode) |
| **C** | Toggle Circle mode (click center, then radius) |
| **F** | Toggle Free Draw mode |
| **M** | Toggle Move Circle mode (click and drag circles) |
| **ESC** | Cancel current operation / Exit mode |

#### File Operations
| Key | Function |
|-----|----------|
| **Ctrl+S** | Save track to `track_save.txt` |
| **Ctrl+O** | Load track from `track_save.txt` |

#### Undo/Redo
| Key | Function |
|-----|----------|
| **Ctrl+Z** | Undo last action |
| **Ctrl+Y** | Redo (alternative: Ctrl+Shift+Z) |

#### Delete Operations
| Key | Function |
|-----|----------|
| **Backspace** | Delete last control point |
| **Delete** | Delete last circle |
| **X** | Delete last free-draw path |
| **Shift+Delete** | Clear entire track (warning: no undo!) |

#### Track Customization
| Key | Function |
|-----|----------|
| **+** or **=** | Increase track width |
| **-** | Decrease track width |

#### Display & Debug
| Key | Function |
|-----|----------|
| **D** | Toggle debug overlay (grid axes, mouse position) |
| **Ctrl+V** | Validate track (console output) |

#### Mode Switching
| Key | Function |
|-----|----------|
| **U** | Toggle UI Settings panel (configure before 3D) |
| **V** | Build 3D mode from current track design |

---

### 3D Visualization Mode

#### Camera Movement
| Key | Function |
|-----|----------|
| **W** | Move forward |
| **S** | Move backward |
| **A** | Move left (strafe) |
| **D** | Move right (strafe) |
| **Q** | Move down (descend) |
| **E** | Move up (ascend) |
| **Mouse Move** | Look around (rotate camera) |
| **ESC** | Release mouse capture (access UI) |

#### Mode Switching
| Key | Function |
|-----|----------|
| **V** | Return to 2D editor mode |
| **U** | Toggle UI Settings panel (adjust in real-time) |

---

## UI Settings Panel (Press U)

### Access
- **2D Mode**: Press **U** to configure before building 3D
- **3D Mode**: Press **U** to adjust settings in real-time

### Tire Barriers Section
- **Number Slider**: 0-20 barriers
- **Length Slider**: 0.05-0.50 units
- **Texture Dropdown**: 
  - Black Rubber (default)
  - Dark Gray
  - Brown Rubber
  - White/Light

### Grandstands Section
- **Number Slider**: 0-10 grandstands
- **Length Slider**: 0.1-0.8 units
- **Texture Dropdown**:
  - Red/Blue/Green/Yellow (default)
  - Green/Yellow/Orange/Pink
  - Orange/Purple/Cyan/Magenta
  - Rainbow Bright

### Sponsor Billboards Section
- **Number Slider**: 0-20 billboards
- **Texture Dropdown**:
  - Red/Blue/Green/Orange (default)
  - Green/Yellow/Cyan/Lime
  - Orange/White/Purple/Pink
  - Vibrant Multi-color

### Actions
- **Apply Changes Button** (3D mode only): Rebuild objects with new settings
- Texture changes: Update instantly without rebuilding
- **2D Mode Message**: "Settings ready! Press V to build 3D track"

---

## Complete Feature Functions

### 2D Track Design Functions

#### 1. **Control Point Placement**
```
Function: Place waypoints for track path
Usage: Left click anywhere on grid
Result: Yellow dot appears, track segments connect points
Algorithm: Bresenham's line between points
```

#### 2. **Circle Placement Mode**
```
Function: Add circular track sections
Usage: 
  1. Press C to enter circle mode
  2. Click to set center (cyan marker)
  3. Move mouse and click to set radius
Result: Circle outline drawn, integrated into track
Algorithm: Midpoint Circle algorithm
Cancel: Press ESC
```

#### 3. **Free Draw Mode**
```
Function: Draw freehand track paths
Usage:
  1. Press F to enter free draw mode
  2. Click and hold left mouse button
  3. Drag to draw continuous path
  4. Release to finish
Result: Green polyline follows mouse movement
Cancel: Press ESC
```

#### 4. **Move Circle Mode**
```
Function: Reposition existing circles
Usage:
  1. Press M to enter move mode
  2. Click on a circle (near center)
  3. Drag to new position
  4. Release to place
Result: Circle moves to new location
Cancel: Press ESC
```

#### 5. **Track Width Adjustment**
```
Function: Change road width in real-time
Usage: Press + to increase, - to decrease
Result: Track width adjusts immediately
Range: 0.05 to 0.30 units
Visual: Yellow guide circles show width
```

#### 6. **Save Track**
```
Function: Export track design to file
Usage: Press Ctrl+S
File: track_save.txt (project directory)
Format: Plain text with coordinates
Includes: Control points, circles, free-draw paths
```

#### 7. **Load Track**
```
Function: Import previously saved track
Usage: Press Ctrl+O
File: track_save.txt (project directory)
Result: Track completely restored
Note: Overwrites current design
```

#### 8. **Undo/Redo**
```
Function: Step backward/forward through edit history
Usage: Ctrl+Z (undo), Ctrl+Y (redo)
Tracks: Point placement, circle creation, deletions
Limit: Full history (memory permitting)
```

#### 9. **Debug Overlay**
```
Function: Show technical information
Usage: Press D to toggle
Displays:
  - Grid coordinate axes (red X, green Y)
  - Grid corner markers
  - Real-time mouse cursor position
  - Coordinate values
```

#### 10. **Track Validation**
```
Function: Check track requirements
Usage: Press Ctrl+V
Output: Console window shows:
  - Number of control points
  - Number of circles
  - Track width
  - Validation status
```

---

### 3D Visualization Functions

#### 1. **Build 3D Mode**
```
Function: Generate 3D track from 2D design
Usage: Press V in 2D mode
Process:
  1. Applies Bresenham algorithm to all segments
  2. Creates uniform 3D road mesh
  3. Generates pit lane (20% of track)
  4. Builds stadium (55% of track radius)
  5. Places rank pole (50% of track radius)
  6. Positions start/finish gate
  7. Creates dynamic terrain
  8. Generates track objects (barriers, stands, billboards)
Result: Enters 3D navigation mode
Requirements: Minimum 2 control points
```

#### 2. **Free Camera Navigation**
```
Function: Explore 3D track freely
Movement Controls:
  - W/S: Forward/backward along view direction
  - A/D: Strafe left/right
  - Q/E: Vertical up/down movement
  - Mouse: Rotate view (yaw and pitch)
  - ESC: Release mouse (access UI)
Speed: Adjustable (hardcoded, can modify in Camera3D)
Collision: None (free fly-through)
```

#### 3. **Dynamic Object Configuration**
```
Function: Adjust track decorations in real-time
Usage: Press U to open settings panel
Changes:
  - Number of objects: Requires "Apply Changes"
  - Size/length: Requires "Apply Changes"
  - Textures: Updates instantly
Result: Objects rebuild/retexture immediately
Note: Does not affect track geometry
```

#### 4. **Texture Style Selection**
```
Function: Change visual appearance of objects
Usage: Select from dropdown in UI panel
Objects:
  - Tire Barriers: 4 color variations
  - Grandstands: 4 seating color schemes
  - Billboards: 4 sponsor color patterns
Update: Instant (no rebuild needed)
```

#### 5. **Return to 2D Editor**
```
Function: Go back to design mode
Usage: Press V in 3D mode
Result: Returns to 2D editor view
Preservation: Track design intact, 3D objects cleared
Re-build: Press V again to regenerate 3D
```

---

## 3D Track Components

### Automatically Generated Objects

#### 1. **Main Road Track**
```
Generation: Bresenham algorithm for uniform segments
Width: User-adjustable (default 0.12 units)
Mesh: Quad strip with indexed triangles
Texture: Road surface with markings
Shader: Road shader with texture toggle
```

#### 2. **Pit Lane**
```
Location: First 20% of track path
Structure: Enclosed cuboid building
Components:
  - Back wall (solid)
  - Roof (covered)
  - Left end wall
  - Right end wall
  - Open front (facing track)
Texture: Concrete/asphalt pattern
```

#### 3. **Stadium**
```
Location: Center of track area
Size: 55% of minimum track radius
Shape: Cylindrical with windows
Roof: Domed/conical structure
Height: Rises 0.05 units above walls
Texture: Concrete with window pattern
Generation: Midpoint Circle algorithm
```

#### 4. **Rank Pole**
```
Location: Geometric center of track
Size: 50% of minimum track radius  
Shape: Tall cylinder
Texture: Metallic silver finish
Purpose: Central landmark/finish marker
Generation: Midpoint Circle algorithm
```

#### 5. **Start/Finish Gate**
```
Location: First control point
Orientation: Perpendicular to track direction
Structure: Archway spanning track width
Texture: Checkered flag pattern
```

#### 6. **Terrain**
```
Size: Dynamic (calculated from track bounds)
Coverage: Track + 2 units padding
Ensures: All objects within boundaries
Texture: Grass/ground pattern
Mesh: Large quad (2 triangles)
```

#### 7. **Tire Barriers**
```
Structure: 3 stacked cylindrical tires
Generation: Midpoint Circle algorithm
Distribution: Prime offset (×7) for spacing
Position: 1.5× track width outside
Count: 0-20 (user configurable)
Length: 0.05-0.50 (user configurable)
Textures: 4 color variations
```

#### 8. **Grandstands**
```
Structure: 4-level tiered seating
Design: Each level stepped back 0.02 units
Distribution: Starts at 1/5 track, prime offset (×11)
Position: 2.0× track width outside
Count: 0-10 (user configurable)
Length: 0.1-0.8 (user configurable)
Textures: 4 color schemes
```

#### 9. **Sponsor Billboards**
```
Structure: Flat rectangular signs
Orientation: Facing toward track
Distribution: Starts at 2/5 track, prime offset (×13)
Position: 1.3× track width outside (closest)
Count: 0-20 (user configurable)
Textures: 4 sponsor patterns
```

---

## Technical Implementation

### Algorithms Used

#### Bresenham's Line Algorithm
```
Purpose: Generate integer pixel coordinates between points
Application: Create uniform road segments
Advantage: No floating-point errors, consistent spacing
File: src/algorithms/bresenham.cpp
Scaling: Uses 1000.0f scale factor for precision
```

#### Midpoint Circle Algorithm
```
Purpose: Generate circle circumference points
Application: Stadium, rank pole, tire barriers (cylinders)
Optimization: 8-way symmetry (calculate 1/8, mirror rest)
File: src/algorithms/midpoint_circle.cpp
Method: Decision parameter determines step direction
```

### Rendering Pipeline

```
Order of Rendering (back to front):
1. Terrain (base ground layer)
2. Road mesh (track surface)
3. Pit lane (enclosed structure)
4. Stadium (cylindrical building)
5. Rank pole (center marker)
6. Start gate (archway)
7. Track objects (barriers, grandstands, billboards)

Depth Testing: Enabled (proper occlusion)
Culling: Back-face culling enabled
Blending: Disabled (all opaque objects)
```

### Shader System

#### Road Shader (road.vert/frag)
```
Features:
  - Texture toggle (textured or solid color)
  - Simple diffuse lighting
  - UV mapping for road surface
Used For: Terrain, road surface, pit lane
```

#### Model Shader (model.vert/frag)
```
Features:
  - Phong lighting (ambient + diffuse + specular)
  - Directional light source
  - View-dependent specular highlights
  - Normal-based shading
Used For: Stadium, rank pole, gate, track objects
Uniforms: model, view, projection, lightDir, viewPos
```

### Texture System

```
Generation: Procedural (no external files)
Format: RGB, 256×256 pixels
Update: Can change without rebuilding geometry
Types:
  - Tire barriers: 4 variations (black, gray, brown, white)
  - Grandstands: 4 color schemes (seat patterns)
  - Billboards: 4 sponsor patterns (colored sections)
  - Stadium: Windows on concrete
  - Terrain: Grass texture
  - Road: Asphalt with markings
```

---

## File Formats

### Track Save Format (track_save.txt)
```
Plain text format:
Line 1: Number of control points
Lines 2-N: Control point coordinates (x y)
Line N+1: Number of circles
Lines N+2-M: Circle data (center_x center_y radius)
Line M+1: Number of free-draw paths
Lines M+2-end: Path data (point count, then x y pairs)

Example:
4
-0.5 -0.5
0.5 -0.5
0.5 0.5
-0.5 0.5
1
0.0 0.0 0.3
0
```

---

## Project Structure

```
Race-track/
├── build/                  # Build output directory
│   ├── bin/
│   │   └── racetrack      # Executable
│   ├── lib/               # Compiled libraries
│   └── _deps/             # Fetched dependencies
├── src/
│   ├── main.cpp           # Application entry point
│   ├── algorithms/
│   │   ├── bresenham.cpp  # Line algorithm
│   │   └── midpoint_circle.cpp  # Circle algorithm
│   ├── editor/
│   │   └── track_editor.hpp     # 2D editor logic
│   ├── graphics/
│   │   ├── renderer.cpp         # OpenGL rendering
│   │   ├── camera3d.cpp         # 3D camera
│   │   ├── road_mesh.cpp        # Track geometry
│   │   ├── pit_lane.cpp         # Pit structure
│   │   ├── stadium.cpp          # Stadium building
│   │   ├── rank_pole.cpp        # Center pole
│   │   ├── gate_model.cpp       # Start gate
│   │   ├── terrain.cpp          # Ground plane
│   │   └── track_objects.cpp    # Decorations
│   └── ui/                      # ImGui integration
├── shaders/
│   ├── road.vert/frag     # Road rendering
│   └── model.vert/frag    # Model rendering
├── external/              # External libraries (GLAD)
├── CMakeLists.txt         # Build configuration
├── README.md              # Project overview
├── FEATURES.md            # Complete feature list
├── KEYBOARD_SHORTCUTS.md  # Control reference
└── USER_GUIDE.md          # This file
```

---

## Troubleshooting

### Build Issues

**Problem**: CMake not found
```bash
Solution: Install CMake 3.15+
macOS: brew install cmake
Linux: sudo apt install cmake
Windows: Download from cmake.org
```

**Problem**: OpenGL not found
```bash
Solution: Install graphics drivers
macOS: Built-in (no action needed)
Linux: sudo apt install libgl1-mesa-dev
Windows: Update graphics drivers
```

**Problem**: Compilation errors
```bash
Solution: Clean rebuild
rm -rf build
cmake -S . -B build -DUSE_FETCHCONTENT=ON
cmake --build build
```

### Runtime Issues

**Problem**: Window doesn't open
```
Check: OpenGL 3.3+ support on GPU
Solution: Update graphics drivers
```

**Problem**: Mouse doesn't work in 3D
```
Check: Mouse capture enabled
Solution: Click window, move mouse
Release: Press ESC
```

**Problem**: Track objects don't appear
```
Check: UI settings (press U)
Ensure: Number of objects > 0
Solution: Press "Apply Changes" button
```

**Problem**: Textures look wrong
```
Check: Correct texture style selected
Solution: Change dropdown in UI, update instantly
```

---

## Performance Tips

### Optimal Settings
- Keep control points < 100 for smooth performance
- Tire barriers: 5-10 recommended
- Grandstands: 3-5 recommended  
- Billboards: 8-15 recommended

### Frame Rate
- Expected: 60+ FPS on modern hardware
- Heavy tracks: 30+ FPS acceptable
- Reduce objects if experiencing lag

---

## Advanced Usage

### Custom Track Width
```
Default: 0.12 units
Range: 0.05 - 0.30 units
Adjust: Use +/- keys in 2D mode
Effect: Changes road width and object spacing
```

### Object Placement Algorithm
```
Distribution uses prime offsets to prevent clustering:
- Tire barriers: base_interval + (index × 7)
- Grandstands: (track_length / 5) + (index × 11)
- Billboards: (track_length × 2 / 5) + (index × 13)

Result: Natural, varied placement around track
```

### Camera Speed Adjustment
```
File: src/graphics/camera3d.cpp
Modify: movementSpeed_ variable
Default: 2.5f
Recommended: 1.0f (slow) to 5.0f (fast)
```

---

## Credits

### Libraries Used
- **GLFW**: Window and input management
- **GLAD**: OpenGL function loader
- **GLM**: Mathematics library
- **ImGui**: Immediate mode GUI
- **stb_image**: Image loading (future use)

### Algorithms
- Bresenham's Line Algorithm (1965)
- Midpoint Circle Algorithm / Bresenham's Circle

---

## License
TBD

## Version
1.0.0 - November 2025
