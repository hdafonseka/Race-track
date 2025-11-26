#pragma once
#include <vector>
#include <glm/vec2.hpp>

// Midpoint circle algorithm returning integer points of the circumference.
std::vector<glm::ivec2> midpointCircle(glm::ivec2 center, int radius);
