# Race Track Builder - Keyboard Shortcuts

## Drawing Modes
- **C** - Toggle Circle mode
- **F** - Toggle Free Draw mode
- **M** - Toggle Move Circle mode
- **G** - Toggle Prop Move mode (select and move billboards/grandstands/barriers with WASD)
- **ESC** - Cancel current operation / Exit mode / Exit 3D mode

## 3D View Mode
- **V** - Toggle 3D view mode (preserves manual prop positions)
- **Shift+V** - Toggle 3D and force regenerate all props (resets manual movements)
- **TAB** - Toggle mouse capture (free/capture mouse in 3D mode)
- **WASD** - Move camera in 3D mode (forward/left/backward/right)
- **Space** - Move camera up (3D mode)
- **Shift** - Move camera down (3D mode)
- **Mouse** - Look around (when mouse is captured in 3D mode)
- **ESC** - Exit 3D mode

## 2D Prop Movement (G Mode)
- **↑** - Move selected prop up (north)
- **←** - Move selected prop left (west)
- **↓** - Move selected prop down (south)
- **→** - Move selected prop right (east)
- **Left Click** - Select prop (billboard/grandstand/barrier)
- **Click Empty Space** - Deselect current prop

**Note:** Prop positions persist across 2D ↔ 3D mode switches

## File Operations
- **Ctrl+S** - Save track to `track_save.txt`
- **Ctrl+Shift+S** - Export track as SVG image to `track_export.svg`
- **Ctrl+E** - Export control points path with validation to `control_points_export.txt`
- **Ctrl+O** - Load track from `track_save.txt`

## Edit Operations
- **Ctrl+Z** - Undo
- **Ctrl+Y** or **Ctrl+Shift+Z** - Redo

## Delete Operations
- **Backspace** - Delete last control point
- **Delete** - Delete last circle
- **X** - Delete last free-draw path
- **Shift+Delete** - Clear entire track

## Track Width Adjustment
- **+** or **=** - Increase track width
- **-** - Decrease track width

## Validation & Debug
- **Ctrl+V** - Validate track (shows results in console)
- **D** - Toggle debug overlay (axes, grid corners, mouse cursor)

## Mouse Controls
- **Left Click** - Add control point (Normal mode) / Set circle center/radius (Circle mode) / Select circle (Move mode)
- **Click + Drag** - Free-draw continuous line (Free Draw mode) / Move circle (Move mode)
