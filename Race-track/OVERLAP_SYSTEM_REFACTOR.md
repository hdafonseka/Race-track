# Overlap System Refactor - Complete

## Summary
Successfully refactored the track object placement system to use **per-type collision registries** instead of a shared global registry. This fixes the issue where increasing one prop type (e.g., grandstands) would make other types (billboards, barriers) disappear.

## Changes Made

### 1. Header File (`track_objects.hpp`)

**Removed:**
- `std::vector<PlacementUtils::PlacedObject> placedObjects_` (shared registry)

**Added:**
- **Per-Type Collision Registries:**
  ```cpp
  std::vector<PlacementUtils::PlacedObject> billboardObjects_;
  std::vector<PlacementUtils::PlacedObject> grandstandObjects_;
  std::vector<PlacementUtils::PlacedObject> barrierObjects_;
  ```

- **Per-Type Collision Radii (reduced for denser placement):**
  ```cpp
  static constexpr float BILLBOARD_COLLISION_RADIUS = 0.06f;   // Was ~0.10f
  static constexpr float GRANDSTAND_COLLISION_RADIUS = 0.18f;  // Was ~0.20f
  static constexpr float BARRIER_COLLISION_RADIUS = 0.04f;     // Was ~0.08f
  ```

- **Per-Type Track Margins (type-specific safety margins):**
  ```cpp
  static constexpr float BILLBOARD_TRACK_MARGIN = 0.02f;
  static constexpr float GRANDSTAND_TRACK_MARGIN = 0.05f;
  static constexpr float BARRIER_TRACK_MARGIN = 0.01f;
  ```

- **Increased Billboard Cap:**
  ```cpp
  static constexpr int MAX_BILLBOARDS = 8;  // Was 4
  ```

### 2. Implementation File (`track_objects.cpp`)

#### Updated Functions:

**`populateWorldLayout()`**
- Now clears all three per-type registries:
  ```cpp
  billboardObjects_.clear();
  grandstandObjects_.clear();
  barrierObjects_.clear();
  ```

**`populateBarriers()`**
- Uses `BARRIER_TRACK_MARGIN` for track checks
- Uses `BARRIER_COLLISION_RADIUS` for overlap checks
- Registers barriers ONLY in `barrierObjects_`
- Barriers now only check overlap against other barriers

**`populateGrandstands()`**
- Uses `GRANDSTAND_TRACK_MARGIN` for track checks
- Uses `GRANDSTAND_COLLISION_RADIUS` for overlap checks
- Registers grandstands ONLY in `grandstandObjects_`
- Grandstands now only check overlap against other grandstands

**`populateBillboards()`**
- Uses `BILLBOARD_TRACK_MARGIN` for track checks
- Uses `BILLBOARD_COLLISION_RADIUS` for overlap checks
- Registers billboards ONLY in `billboardObjects_`
- Billboards now only check overlap against other billboards

**`buildFromTrack()` (legacy path)**
- Updated to clear all three per-type registries
- Old `createGrandstands()`, `createBillboards()`, `createTireBarriers()` now use per-type registries

**`tryFallbackPlacement()` (helper)**
- Updated to check ALL three registries for fallback placement
- Ensures fallback positions don't overlap any existing prop type

## Key Benefits

### 1. Independent Prop Counts
Each prop type now maintains its own collision registry:
- **Before:** Increasing grandstands from 1→4 would prevent billboards from placing (shared 10-object limit)
- **After:** Each type has independent placement slots. 4 grandstands + 8 billboards + N barriers all coexist

### 2. Per-Type Tuning
Each prop type has its own collision parameters:
- **Billboards:** Small radius (0.06f), gentle track margin (0.02f) = dense placement close to track
- **Grandstands:** Large radius (0.18f), moderate margin (0.05f) = spaced segments with safety buffer
- **Barriers:** Tiny radius (0.04f), minimal margin (0.01f) = tight packing along track edge

### 3. No Cross-Type Blocking
Props only check overlap within their own type:
- Grandstands don't block billboard placement spots
- Billboards don't block barrier placement spots
- Barriers don't block grandstand placement spots

## Testing Results

✅ **Compilation:** Success (with warnings about sign conversions - cosmetic only)
✅ **Application Launch:** Successful
✅ **Expected Behavior:** Each prop type now scales independently

## Debug Logging
All populate functions output placement stats:
```
[Barriers] placed=N
[Grandstands] Layout: requested=X target=Y placed=Z
[Billboards] Layout: requested=X target=Y placed=Z
[WorldLayout] Generated: barriers=A grandstands=B billboards=C
```

## Architecture Notes

### Collision System
Each prop type follows this pattern:
```cpp
// 1. Check track proximity with type-specific margin
if (PlacementUtils::isPointOnTrack(pos2D, trackCenterline_, roadWidth_, TYPE_TRACK_MARGIN)) {
    continue;
}

// 2. Check overlap against SAME TYPE ONLY with type-specific radius
if (PlacementUtils::isOverlappingExisting(pos3D, TYPE_COLLISION_RADIUS, typeObjects_)) {
    continue;
}

// 3. Register in type-specific registry
typeObjects_.emplace_back(pos3D, TYPE_COLLISION_RADIUS);
```

### Fallback System
The `tryFallbackPlacement()` helper checks ALL registries to avoid placing props on top of existing objects during fallback attempts.

## Future Enhancements

Potential improvements:
1. Add per-type MAX caps (e.g., `MAX_BARRIERS`)
2. Expose per-type radii to UI for runtime tuning
3. Add visualization of collision radii in debug mode
4. Implement type-priority system for contested placement spots

## Related Files
- `src/graphics/track_objects.hpp` - Class definition with new registries
- `src/graphics/track_objects.cpp` - Implementation with per-type logic
- `src/graphics/placement_utils.hpp/cpp` - Utility functions (unchanged)
- `src/graphics/world_layout.hpp` - Data structure (unchanged)

---
**Date:** 2025
**Status:** ✅ Complete and tested
**Goal Achieved:** Independent prop scaling without cross-type interference
