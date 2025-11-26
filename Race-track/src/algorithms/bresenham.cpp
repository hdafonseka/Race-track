#include "bresenham.hpp"

/**
 * Bresenham's Line Algorithm Implementation
 * 
 * Generates integer pixel coordinates for a line between two points.
 * This algorithm is used to create uniform road segments in the 3D track.
 * 
 * Algorithm: Uses an error accumulator to decide when to step in x vs y direction,
 * ensuring the line stays as close as possible to the true mathematical line.
 * 
 * @param p0 Starting point (integer coordinates)
 * @param p1 Ending point (integer coordinates)
 * @return Vector of all integer points along the line from p0 to p1
 */
std::vector<glm::ivec2> bresenhamLine(glm::ivec2 p0, glm::ivec2 p1) {
    std::vector<glm::ivec2> points;
    int x0 = p0.x; int y0 = p0.y;
    int x1 = p1.x; int y1 = p1.y;

    // Calculate absolute differences for x and y
    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);
    
    // Determine step direction (+1 or -1) for x and y
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    
    // Initialize error accumulator (decision parameter)
    int err = dx - dy;

    // Generate all points along the line
    while (true) {
        points.emplace_back(x0, y0);
        if (x0 == x1 && y0 == y1) break;  // Reached endpoint
        
        // Update error and step in appropriate direction
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }  // Step in x direction
        if (e2 < dx) { err += dx; y0 += sy; }   // Step in y direction
    }
    return points;
}
