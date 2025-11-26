# Grandstand Visual Scale Enhancement

## Objective
Increase the visual size of grandstands without breaking placement logic or reducing the number of stands that can fit.

## Implementation Strategy

### Key Principle: Decouple Visual Scale from Collision Radius
- **Visual dimensions**: Scaled by `STAND_VISUAL_SCALE = 1.3f` (30% larger)
- **Collision radius**: Remains at `StandardRadii::GRANDSTAND * 0.75f` (unchanged)
- **Result**: Grandstands look bigger but still pack efficiently

## Changes Applied

### 1. Visual Scale Constant
```cpp
constexpr float STAND_VISUAL_SCALE = 1.3f;
```
- Applied in `createGrandstands()` function
- Multiplies all visual dimensions by 1.3x
- Does NOT affect collision detection

### 2. Dimension Separation
**Base Dimensions (for collision):**
```cpp
float baseSegmentLength = grandstandLength * 0.5f;
float baseStandDepth = baseSegmentLength * 0.3f;
```

**Visual Dimensions (for rendering):**
```cpp
float segmentLength = baseSegmentLength * STAND_VISUAL_SCALE;  // 1.3x larger
float standHeight = 0.025f * STAND_VISUAL_SCALE;               // 1.3x taller
float standDepth = baseStandDepth * STAND_VISUAL_SCALE;        // 1.3x deeper
float levelStepBack = 0.015f * STAND_VISUAL_SCALE;             // Scaled proportionally
```

### 3. Collision Radius (Unchanged)
```cpp
// This remains at 0.75x base radius - NOT scaled
float standRadius = PlacementUtils::StandardRadii::GRANDSTAND * 0.75f;
```
- Used in `isOverlappingExisting()` checks
- Ensures stands can still fit 3-4 around track
- Prevents regression to "only 2 stands" problem

### 4. Enhanced Logging
```cpp
std::cout << "[Grandstands] requested=" << requested
          << " target=" << target
          << " placed=" << placedCount
          << " (Visual scale = " << STAND_VISUAL_SCALE << ")" << std::endl;
```
- Shows scale factor in console for debugging
- Helps verify placement count remains high

## Technical Details

### Geometry Construction
All grandstand vertices are built using the **scaled** dimensions:
- `segmentLength` (width): Base × 1.3
- `standHeight` (tier height): Base × 1.3  
- `standDepth` (front-to-back): Base × 1.3
- `levelStepBack` (tier offset): Base × 1.3

**Example vertex creation:**
```cpp
grandstands_.vertices.push_back({
    glm::vec3(levelFront.x - standPerpendicular.x * segmentLength * 0.5f,  // Uses scaled length
             heightOffset, 
             levelFront.y - standPerpendicular.y * segmentLength * 0.5f),
    // ... normals and UVs
});
```

### Placement Logic (Unchanged)
The placement system still uses the **unscaled** collision radius:
```cpp
// RULE 1: Check if position is on track (uses centerline position)
if (PlacementUtils::isPointOnTrack(standPos2D, trackCenterline_, roadWidth_, 0.01f)) {
    continue;
}

// RULE 2: Check for overlap (uses SMALL radius, not scaled)
if (PlacementUtils::isOverlappingExisting(standPos3D, standRadius, placedObjects_)) {
    continue;
}
```

## Visual Impact

### Before (Scale = 1.0)
- Grandstands were small and hard to see
- Placement worked well (3-4 stands)
- Visual presence was minimal

### After (Scale = 1.3)
- **30% larger** in all dimensions:
  - Width: 1.3x
  - Height: 1.3x  
  - Depth: 1.3x
- Grandstands are more visually prominent
- Placement logic **unchanged** (still fits 3-4 stands)
- Collision footprint remains small

## Maintained Behaviors

✅ **Number of stands**: Still determined by UI slider (0-10, capped at 4)  
✅ **Placement strategy**: Ring distribution with even spacing  
✅ **Track facing**: All stands face track centroid  
✅ **Overlap checking**: Still uses small radius (0.75x base)  
✅ **Billboard independence**: Billboard count unaffected  
✅ **No-track-collision rule**: Still enforced  
✅ **Tire barrier avoidance**: Still active

## Testing Checklist

1. **Visual Verification**:
   - [ ] Launch application
   - [ ] Grandstands appear 30% larger
   - [ ] Proportions look good (not distorted)

2. **Placement Count**:
   - [ ] Set grandstand count to 4 (UI slider)
   - [ ] Verify 3-4 stands still place successfully
   - [ ] Console shows: `[Grandstands] requested=4 target=4 placed=3-4 (Visual scale = 1.3)`

3. **No Regressions**:
   - [ ] Billboard count still independent
   - [ ] Tire barriers still visible
   - [ ] No overlap between stands and other objects
   - [ ] Stands stay off the track surface

## Tuning the Scale

To adjust the visual size, modify the constant in `track_objects.cpp`:

```cpp
// Current value (30% increase)
constexpr float STAND_VISUAL_SCALE = 1.3f;

// For 25% increase:
constexpr float STAND_VISUAL_SCALE = 1.25f;

// For 50% increase:
constexpr float STAND_VISUAL_SCALE = 1.5f;
```

**Important**: Keep scale between 1.0 and 1.5 to avoid visual clipping or excessive overlap.

## Files Modified
- `src/graphics/track_objects.cpp`:
  - Added `STAND_VISUAL_SCALE` constant
  - Separated base dimensions from visual dimensions
  - Applied scale to all geometry construction
  - Updated logging to show scale factor

## Status: ✅ COMPLETE
- Visual scale implemented (1.3x)
- Collision radius unchanged (0.75x base)
- Placement logic preserved
- Build successful
- Ready for testing
