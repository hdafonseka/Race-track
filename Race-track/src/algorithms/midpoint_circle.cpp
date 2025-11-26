#include "midpoint_circle.hpp"

/**
 * Midpoint Circle Algorithm (Bresenham's Circle Algorithm)
 * 
 * Generates integer pixel coordinates for points on a circle's circumference.
 * Used for creating cylindrical structures (stadium, rank pole, tire barriers).
 * 
 * Algorithm: Uses 8-way symmetry to efficiently compute circle points.
 * Only calculates one octant, then mirrors to get all 8 octants.
 * Decision parameter determines whether to move diagonally or horizontally.
 * 
 * @param center Center point of the circle (integer coordinates)
 * @param radius Radius of the circle in pixels
 * @return Vector of all integer points on the circle circumference
 */
std::vector<glm::ivec2> midpointCircle(glm::ivec2 center, int radius) {
    std::vector<glm::ivec2> pts;
    int x = radius;
    int y = 0;
    int decision = 1 - x;  // Decision parameter for midpoint test

    // Generate points using 8-way symmetry
    while (y <= x) {
        // Add 8 symmetric points for current (x, y)
        pts.emplace_back(center.x + x, center.y + y);  // Octant 1
        pts.emplace_back(center.x + y, center.y + x);  // Octant 2
        pts.emplace_back(center.x - x, center.y + y);  // Octant 4
        pts.emplace_back(center.x - y, center.y + x);  // Octant 3
        pts.emplace_back(center.x - x, center.y - y);  // Octant 5
        pts.emplace_back(center.x - y, center.y - x);  // Octant 6
        pts.emplace_back(center.x + x, center.y - y);  // Octant 8
        pts.emplace_back(center.x + y, center.y - x);  // Octant 7
        
        y++;
        if (decision <= 0) {
            // Midpoint inside circle - move horizontally
            decision += 2 * y + 1;
        } else {
            // Midpoint outside circle - move diagonally
            x--;
            decision += 2 * (y - x) + 1;
        }
    }
    return pts;
}
