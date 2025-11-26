#include "camera3d.hpp"
#include <cmath>

Camera3D::Camera3D()
    : position_(0.0f, 0.8f, 1.5f)
    , front_(0.0f, 0.0f, -1.0f)
    , worldUp_(0.0f, 1.0f, 0.0f)
    , yaw_(-90.0f)
    , pitch_(-15.0f)
    , movementSpeed_(2.5f)
    , mouseSensitivity_(0.1f)
    , fov_(45.0f)
    , aspectRatio_(1.0f)
{
    updateCameraVectors();
}

Camera3D::Camera3D(const glm::vec3& pos, const glm::vec3& worldUp)
    : position_(pos)
    , front_(0.0f, 0.0f, -1.0f)
    , worldUp_(worldUp)
    , yaw_(-90.0f)
    , pitch_(0.0f)
    , movementSpeed_(2.5f)
    , mouseSensitivity_(0.1f)
    , fov_(45.0f)
    , aspectRatio_(1.0f)
{
    updateCameraVectors();
}

glm::mat4 Camera3D::getViewMatrix() const {
    return glm::lookAt(position_, position_ + front_, up_);
}

glm::mat4 Camera3D::getProjectionMatrix(float aspect) const {
    return glm::perspective(glm::radians(fov_), aspect, 0.1f, 100.0f);
}

void Camera3D::processKeyboard(CameraMovement direction, float deltaTime) {
    float velocity = movementSpeed_ * deltaTime;
    
    switch (direction) {
        case CameraMovement::FORWARD:
            position_ += front_ * velocity;
            break;
        case CameraMovement::BACKWARD:
            position_ -= front_ * velocity;
            break;
        case CameraMovement::LEFT:
            position_ -= right_ * velocity;
            break;
        case CameraMovement::RIGHT:
            position_ += right_ * velocity;
            break;
        case CameraMovement::UP:
            position_ += worldUp_ * velocity;
            break;
        case CameraMovement::DOWN:
            position_ -= worldUp_ * velocity;
            break;
    }
}

void Camera3D::processMouseMovement(float xoffset, float yoffset, bool constrainPitch) {
    xoffset *= mouseSensitivity_;
    yoffset *= mouseSensitivity_;

    yaw_ += xoffset;
    pitch_ += yoffset;

    if (constrainPitch) {
        if (pitch_ > 89.0f)
            pitch_ = 89.0f;
        if (pitch_ < -89.0f)
            pitch_ = -89.0f;
    }

    updateCameraVectors();
}

void Camera3D::processMouseScroll(float yoffset) {
    fov_ -= yoffset;
    if (fov_ < 1.0f)
        fov_ = 1.0f;
    if (fov_ > 45.0f)
        fov_ = 45.0f;
}

void Camera3D::lookAt(const glm::vec3& target) {
    glm::vec3 direction = glm::normalize(target - position_);
    
    // Calculate yaw and pitch from direction vector
    yaw_ = glm::degrees(atan2(direction.z, direction.x));
    pitch_ = glm::degrees(asin(direction.y));
    
    updateCameraVectors();
}

void Camera3D::updateCameraVectors() {
    glm::vec3 front;
    front.x = cos(glm::radians(yaw_)) * cos(glm::radians(pitch_));
    front.y = sin(glm::radians(pitch_));
    front.z = sin(glm::radians(yaw_)) * cos(glm::radians(pitch_));
    front_ = glm::normalize(front);
    
    right_ = glm::normalize(glm::cross(front_, worldUp_));
    up_ = glm::normalize(glm::cross(right_, front_));
}
