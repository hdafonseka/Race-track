# Build Guide

## Prerequisites
- C++17 compatible compiler (GCC 7+, Clang 5+, MSVC 2017+)
- CMake 3.10 or higher
- OpenGL 3.3+ support

## Build Steps

### macOS / Linux
```bash
# Clone or navigate to project
cd Race-track

# Create build directory
mkdir build && cd build

# Configure with CMake
cmake ..

# Build (use -j for parallel compilation)
make -j4

# Run
./bin/racetrack
```

### Alternative: Out-of-source build
```bash
cmake -S . -B build
cmake --build build -j4
./build/bin/racetrack
```

### Clean rebuild
```bash
rm -rf build
mkdir build && cd build
cmake .. && make -j4
```

## Troubleshooting

### OpenGL version issues
Ensure your system supports OpenGL 3.3 Core Profile:
```bash
glxinfo | grep "OpenGL version"  # Linux
# macOS: OpenGL 3.3+ is standard on 10.9+
```

### Missing dependencies
All dependencies (GLFW, GLM, ImGui, GLAD) are automatically fetched by CMake via FetchContent. No manual installation needed.

### Compilation errors
- Verify C++17 support: `g++ --version` or `clang++ --version`
- Update CMake: `cmake --version` (need 3.10+)
- Clear CMake cache: `rm -rf build/CMakeCache.txt`

## Build Options

### Debug build
```bash
cmake -DCMAKE_BUILD_TYPE=Debug ..
make -j4
```

### Release build (optimized)
```bash
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j4
```

### Verbose build output
```bash
make VERBOSE=1
```

## Running

### From build directory
```bash
cd build
./bin/racetrack
```

### From project root
```bash
./build/bin/racetrack
```

### With saved track
Place `track_save.txt` in the project root or build directory, then use Ctrl+O to load.

## Performance

Release builds run significantly faster than debug builds:
- **Debug**: ~30-60 FPS (with debugging symbols)
- **Release**: ~200+ FPS (optimized)

Use Release builds for normal usage, Debug only for development.
