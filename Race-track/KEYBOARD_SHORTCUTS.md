# Race Track Builder - Keyboard Shortcuts

## Drawing Modes
- **C** - Toggle Circle mode
- **F** - Toggle Free Draw mode
- **M** - Toggle Move Circle mode
- **ESC** - Cancel current operation / Exit mode / Exit 3D mode

## 3D View Mode
- **V** - Toggle 3D view mode
- **TAB** - Toggle mouse capture (free/capture mouse in 3D mode)
- **WASD** - Move camera (forward/left/backward/right)
- **Space** - Move camera up
- **Shift** - Move camera down
- **Mouse** - Look around (when mouse is captured)
- **ESC** - Exit 3D mode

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
