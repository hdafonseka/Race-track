# 3D Prop Placement System

## Overview

This document describes the placement system for 3D props (barriers, billboards, grandstands) in the race track project. The system enforces two critical rules to ensure realistic and non-overlapping object placement.

## Placement Rules

### RULE 1: No Items On Track
**Requirement:** No 3D object may be placed on top of the track surface.

**Implementation:**
- Function: `PlacementUtils::isPointOnTrack()`
- Checks if a candidate position is within the forbidden zone around the track centerline
- Forbidden zone = road half-width + safety margin (0.05-0.1f)
- Uses segment-to-point distance calculation for accuracy

**How it works:**
1. Takes a 2D position (x, z) and track centerline points
2. Computes shortest distance to each track segment
3. Returns `true` if distance < (roadWidth * 0.5 + margin)

### RULE 2: Props Must Not Overlap
**Requirement:** All 3D props must not overlap or sit on top of each other.

**Implementation:**
- Function: `PlacementUtils::isOverlappingExisting()`
- Uses bounding sphere collision detection
- Maintains a registry of all placed objects with their positions and radii

**How it works:**
1. Takes a candidate 3D position and radius
2. Checks distance to all previously placed objects
3. Returns `true` if distance < (candidateRadius + existingRadius)

## Standard Bounding Radii

Defined in `PlacementUtils::StandardRadii`:

| Object Type      | Radius | Notes                           |
|------------------|--------|---------------------------------|
| Billboard        | 0.15f  | Rectangular signs               |
| Tire Barrier     | 0.10f  | Stacked tire groups             |
| Grandstand       | 0.50f  | Large seating structures        |
| Starting Gate    | 0.25f  | Start/finish line structure     |
| Rank Pole        | 0.30f  | Tall pole in center area        |

## Placement Algorithm

Each prop placement system follows this pattern:

```cpp
// 1. Calculate candidate position
glm::vec2 candidatePos2D = trackPoint + perpendicular * offset;

// 2. Check RULE 1: Is it on the track?
if (PlacementUtils::isPointOnTrack(candidatePos2D, centerline, roadWidth, margin)) {
    continue; // Skip this position
}

// 3. Check RULE 2: Does it overlap existing props?
glm::vec3 candidatePos3D(candidatePos2D.x, 0.0f, candidatePos2D.y);
if (PlacementUtils::isOverlappingExisting(candidatePos3D, radius, placedObjects)) {
    continue; // Skip this position
}

// 4. Position is valid - place the object and register it
placedObjects.emplace_back(candidatePos3D, radius);
// ... create geometry ...
```

## Adaptive Placement

To handle cases where many positions are rejected:

- Each system attempts up to 3x the requested number of objects
- If a position fails validation, try the next candidate
- Continue until desired count is reached or max attempts exhausted

Example:
```cpp
int placedCount = 0;
int maxAttempts = numBillboards * 3;

for (int attempt = 0; attempt < maxAttempts && placedCount < numBillboards; attempt++) {
    // Try position...
    if (valid) {
        placedCount++;
        // Place object
    }
}
```

## Files Modified

### New Files
- `src/graphics/placement_utils.hpp` - Utility functions and structures
- `src/graphics/placement_utils.cpp` - Implementation

### Modified Files
- `src/graphics/track_objects.hpp` - Added placement system integration
- `src/graphics/track_objects.cpp` - Updated barrier/grandstand/billboard placement
  - `createTireBarriers()` - Now validates positions before placement
  - `createGrandstands()` - Now validates positions before placement
  - `createBillboards()` - Now validates positions before placement

## Usage Example

When adding a new prop system:

```cpp
#include "placement_utils.hpp"

class MyNewPropSystem {
private:
    std::vector<PlacementUtils::PlacedObject> placedObjects_;
    std::vector<glm::vec2> trackCenterline_;
    float roadWidth_ = 0.12f;
    
public:
    void buildFromTrack(const std::vector<glm::vec2>& controlPoints) {
        placedObjects_.clear();
        trackCenterline_ = controlPoints;
        
        for (int i = 0; i < numProps; i++) {
            glm::vec2 pos2D = calculatePosition(i);
            
            // RULE 1: Check track
            if (PlacementUtils::isPointOnTrack(pos2D, trackCenterline_, 
                                               roadWidth_, 0.05f)) {
                continue;
            }
            
            // RULE 2: Check overlap
            glm::vec3 pos3D(pos2D.x, 0.0f, pos2D.y);
            float radius = PlacementUtils::StandardRadii::MY_PROP_TYPE;
            if (PlacementUtils::isOverlappingExisting(pos3D, radius, 
                                                      placedObjects_)) {
                continue;
            }
            
            // Place object
            placedObjects_.emplace_back(pos3D, radius);
            createGeometry(pos3D);
        }
    }
};
```

## Testing

To verify the placement system:

1. **Build the project:**
   ```bash
   cmake --build build -j
   ./build/bin/racetrack
   ```

2. **In 2D mode:**
   - Draw a track
   - Press Space to switch to 3D mode

3. **In 3D mode:**
   - Verify no barriers, billboards, or grandstands appear on the track
   - Verify all props are properly spaced with no overlaps
   - Press U to open settings panel and adjust prop counts
   - Verify new props still follow placement rules

## Performance Considerations

- Collision checks are O(n) where n = number of already placed objects
- For typical scenes (5-20 props), this is negligible
- Maximum attempts limit prevents infinite loops on difficult tracks
- Segment distance calculation is optimized with early termination

## Future Enhancements

Possible improvements:

1. **Spatial Partitioning:** Use a grid to speed up overlap checks for very dense scenes
2. **Minimum Spacing:** Add a minimum spacing parameter beyond just bounding sphere radius
3. **Priority System:** Allow certain prop types to take precedence over others
4. **Terrain Awareness:** Check terrain boundaries to prevent off-terrain placement
5. **Visual Debugging:** Add wireframe sphere rendering to visualize bounding volumes

## Summary

The placement system ensures:
- ✅ No props on track surface (safety margin enforced)
- ✅ No prop-to-prop overlaps (bounding sphere collision)
- ✅ Adaptive placement (tries multiple positions)
- ✅ Easy to integrate (simple API, clear rules)
- ✅ Configurable radii (per prop type)
- ✅ Maintains existing 2D editor functionality
