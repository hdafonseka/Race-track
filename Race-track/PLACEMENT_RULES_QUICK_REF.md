# Quick Reference - Placement Rules

## What Changed?

All 3D props (barriers, billboards, grandstands) now follow strict placement rules:

### ✅ RULE 1: No items on track
- Props stay clear of the road surface
- Safety margin enforced around track centerline

### ✅ RULE 2: No overlapping props
- All props maintain minimum spacing
- Bounding sphere collision detection prevents overlap

### ✅ Extended terrain
- Terrain extended by 1 unit for more prop space
- Props have more room around track edges

## Files Added

```
src/graphics/placement_utils.hpp    - Placement validation functions
src/graphics/placement_utils.cpp    - Implementation
PLACEMENT_SYSTEM.md                 - Full documentation
PLACEMENT_RULES_IMPLEMENTATION.md   - Implementation summary
```

## Files Modified

```
src/graphics/track_objects.hpp      - Added placement system integration
src/graphics/track_objects.cpp      - Updated all prop placement logic
src/graphics/terrain.cpp            - Extended terrain by 1 unit
```

## How It Works

Before placing any prop:

1. **Check track distance:** `isPointOnTrack()` ensures prop is not on road
2. **Check overlap:** `isOverlappingExisting()` ensures no collision with other props
3. **Place and register:** If both checks pass, place the prop and register its position

## Adaptive Placement

- Each system tries up to 3x requested prop count
- If position invalid, tries next candidate
- Handles difficult track layouts gracefully

## Standard Bounding Radii

| Prop Type       | Radius | 
|-----------------|--------|
| Billboard       | 0.15f  |
| Tire Barrier    | 0.10f  |
| Grandstand      | 0.50f  |

## Build & Test

```bash
# Clean build
cmake --build build --clean-first -j

# Run application
./build/bin/racetrack
```

**In 2D mode:**
- Draw track → Press Space

**In 3D mode:**
- Verify no props on track
- Verify no prop overlaps
- Press U for settings panel

## Example Usage (for new props)

```cpp
#include "placement_utils.hpp"

// 1. Store centerline
trackCenterline_ = controlPoints;

// 2. For each prop position:
glm::vec2 pos2D = calculatePosition();

// 3. Check track (RULE 1)
if (PlacementUtils::isPointOnTrack(pos2D, trackCenterline_, 
                                   roadWidth_, 0.05f)) {
    continue; // Skip
}

// 4. Check overlap (RULE 2)
glm::vec3 pos3D(pos2D.x, 0.0f, pos2D.y);
if (PlacementUtils::isOverlappingExisting(pos3D, radius, 
                                          placedObjects_)) {
    continue; // Skip
}

// 5. Place and register
placedObjects_.emplace_back(pos3D, radius);
createGeometry(pos3D);
```

## Key Points

✅ Stadium/rank pole unchanged (placed at center, inside track)  
✅ Gate unchanged (intentionally on track at start/finish)  
✅ 2D editor functionality preserved  
✅ Build successful (0 errors)  
✅ Easy to extend for future props  

## Documentation

- **Full details:** `PLACEMENT_SYSTEM.md`
- **Summary:** `PLACEMENT_RULES_IMPLEMENTATION.md`
- **This guide:** `PLACEMENT_RULES_QUICK_REF.md`
