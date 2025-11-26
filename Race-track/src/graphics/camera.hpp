#pragma once
#include <glm/mat4x4.hpp>

class Camera2D {
public:
    void setOrthoBounds(float l, float r, float b, float t) {
        left_ = l; right_ = r; bottom_ = b; top_ = t;
    }
    float left() const { return left_; }
    float right() const { return right_; }
    float bottom() const { return bottom_; }
    float top() const { return top_; }
private:
    float left_{-1.0f}, right_{1.0f}, bottom_{-1.0f}, top_{1.0f};
};
