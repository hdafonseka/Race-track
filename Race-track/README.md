# Race Track Builder 3D (Phase 1 Skeleton)

Interactive tool to design a 2D race track (grid + control points + Bresenham line segments) with later conversion to textured 3D track.

## Current Status
- GLFW window + main loop scaffold.
- Orthographic conceptual camera (-1..1 space).
- Control point collection via mouse clicks.
- Bresenham & Midpoint Circle algorithms implemented (circle not yet integrated in UI).
- Temporary immediate-style drawing (needs upgrade to core profile VBO/VAO + shaders).

## Next Steps
1. Integrate GLAD loader & replace deprecated drawing with modern pipeline.
2. Add circle placement mode (center + radius drag) using midpointCircle.
3. Export designed track path for 3D extrusion.
4. Implement path smoothing (Catmull-Rom) before 3D generation.
5. Add simple car model & follow-camera.

## Building (Once Dependencies Available)
```bash
cmake -S . -B build -DUSE_FETCHCONTENT=ON
cmake --build build --config Release
./build/bin/racetrack
```

## Dependencies (Planned)
- GLFW (input/window)
- glad (OpenGL loader)
- glm (math)
- stb_image (future textures)
- tinyobjloader (future models)

## License
TBD.
