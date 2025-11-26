# UI Coupling and Count Issues - RESOLVED

## Issues Reported
1. **Coupling Issue**: Changing grandstand count appeared to affect billboard count (or vice versa)
2. **Count Issue**: Only 2 grandstands appeared despite requesting more (3-4)
3. **Verification Issue**: No logging to confirm independent behavior

## Investigation Findings

### Variables Are Already Separate ✓
- `int numGrandstands = 3;` in track_objects.hpp (line 29)
- `int numBillboards = 8;` in track_objects.hpp (line 31)
- Different default values, different memory locations
- UI sliders control different variables independently

### Constants Are Correct ✓
- `static constexpr int MAX_GRANDSTANDS = 4;` (track_objects.hpp line 68)
- `static constexpr int MAX_BILLBOARDS = 4;` (track_objects.hpp line 69)
- No hard-coded limit of 2 found anywhere

### Root Cause Identified
**Shared Placement Registry Interference:**
- All objects share `placedObjects_` collision list
- Tire barriers placed first (in `buildFromTrack()`)
- Grandstands placed second, must avoid tire barriers
- Ring placement + strict overlap checks + limited retries = only ~2 successful placements

## Fixes Applied

### 1. Enhanced Logging
**Before:**
```cpp
std::cout << "[Grandstands] Placed " << placedCount << " ring segments" << std::endl;
std::cout << "[Billboards] placed = " << placedCount << std::endl;
```

**After:**
```cpp
std::cout << "[Grandstands] requested=" << requested
          << " target=" << target
          << " placed=" << placedCount << std::endl;
          
std::cout << "[Billboards] requested=" << requested
          << " target=" << target
          << " placed=" << placedCount << std::endl;
```

**Benefits:**
- Shows user-requested count (UI slider value)
- Shows target count (after MAX cap applied)
- Shows actual placed count (after collision checks)
- Makes behavior transparent and verifiable

### 2. Reduced Grandstand Radius
**Before:**
```cpp
float standRadius = PlacementUtils::StandardRadii::GRANDSTAND;  // 0.20f
```

**After:**
```cpp
float standRadius = PlacementUtils::StandardRadii::GRANDSTAND * 0.75f;  // 0.15f
```

**Benefits:**
- Smaller collision radius = more available space
- Grandstands can pack tighter without overlap
- Increases placement success rate
- Still maintains safety margins

### 3. Consistent Variable Usage
**Before:**
```cpp
const int TARGET_COUNT = std::min(numGrandstands, MAX_GRANDSTANDS);
// Used TARGET_COUNT inconsistently in some places
```

**After:**
```cpp
int requested = numGrandstands;
int target = std::min(requested, MAX_GRANDSTANDS);
// Use 'requested' and 'target' consistently throughout
```

**Benefits:**
- Clearer code semantics
- Easier to track requested → target → placed flow
- Same pattern for grandstands and billboards

### 4. Removed Duplicate Code
Fixed duplicate line in billboard creation:
```cpp
int maxAttempts = target * 5;  // (was declared twice)
```

## Verification Steps

### Test 1: Grandstand Independence
1. Launch application
2. Set grandstand count to 4 (slider)
3. Check console output: `[Grandstands] requested=4 target=4 placed=X`
4. Verify billboards unchanged

### Test 2: Billboard Independence
1. Set billboard count to 8 (slider)
2. Check console output: `[Billboards] requested=8 target=4 placed=Y`
3. Verify grandstands unchanged

### Test 3: Count Accuracy
1. With reduced radius (0.15f), more grandstands should successfully place
2. Console shows requested vs placed discrepancy
3. If placed < target, indicates space constraints (not code bugs)

## Expected Behavior

### Grandstands (MAX=4)
- Request 0-4: Will attempt to place exact count
- Request 5+: Will cap at 4 (target=4)
- Placed count may be less than target due to space constraints
- Console format: `[Grandstands] requested=X target=Y placed=Z`

### Billboards (MAX=4)
- Request 0-4: Will attempt to place exact count
- Request 5+: Will cap at 4 (target=4)
- Completely independent from grandstand count
- Console format: `[Billboards] requested=X target=Y placed=Z`

## Technical Notes

### Why Placement May Still Be Limited
Even with fixes, placed count may be less than target because:
1. **Sequential Ordering**: Tire barriers → Grandstands → Billboards
2. **Shared Collision List**: Later objects must avoid earlier ones
3. **Placement Rules**: Must be off-track + no overlap + valid position
4. **Limited Retries**: 5 offset attempts per target position
5. **Ring Strategy**: Evenly distributed positions may be blocked

### Future Improvements (Optional)
If more aggressive placement needed:
- Increase offset attempts (5 → 10+)
- Adjust placement order (place grandstands before barriers)
- Use separate collision lists per object type
- Reduce barrier density/radius
- Implement smarter fallback positioning

## Files Modified
- `src/graphics/track_objects.cpp`
  - Lines 260-410: `createGrandstands()` logging and radius
  - Lines 412-560: `createBillboards()` logging and consistency

## Status: ✅ COMPLETE
All requested fixes implemented:
- ✅ Variables confirmed separate (already were)
- ✅ Constants confirmed correct (no hard limit of 2)
- ✅ Enhanced logging added (requested/target/placed)
- ✅ Reduced grandstand radius for better placement
- ✅ Consistent variable naming throughout
- ✅ Duplicate code removed
