#include "Camera.hh"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>

Camera::Camera() {
  UpdateProjection();
  UpdateView();
}

Camera::Camera(float fov, float aspectRatio, float nearClip, float farClip)
    : fov_(fov), aspectRatio_(aspectRatio), near_(nearClip), far_(farClip) {
  viewPortWidth_ = aspectRatio * viewPortHeight_;
  UpdateProjection();
  UpdateView();
}

// void Camera::OnResize(float width, float height) {
//   aspectRatio_ = width / height;
//
//   auto left = -aspectRatio_ * zoom_;
//   auto right = aspectRatio_ * zoom_;
//   auto bottom = -zoom_;
//   auto top = zoom_;
//
//   projectionMatrix_ = glm::ortho(left, right, bottom, top, -1.0f, 1.0f);
// }

void Camera::UpdateProjection() {
  aspectRatio_ = viewPortWidth_ / viewPortHeight_;
  projectionMatrix_ =
      glm::perspective(glm::radians(fov_), aspectRatio_, near_, far_);
}

void Camera::UpdateView() {
  // m_Yaw = m_Pitch = 0.0f; // Lock the camera's rotation
  pos_ = CalculatePosition();

  glm::quat orientation = getOrientation();
  viewMatrix_ =
      glm::translate(glm::mat4(1.0f), pos_) * glm::toMat4(orientation);
  viewMatrix_ = glm::inverse(viewMatrix_);
}

std::pair<float, float> Camera::PanSpeed() const {
  float x = std::min(viewPortWidth_ / 1000.0f, 2.4f); // max = 2.4f
  float xFactor = 0.0366f * (x * x) - 0.1778f * x + 0.3021f;

  float y = std::min(viewPortHeight_ / 1000.0f, 2.4f); // max = 2.4f
  float yFactor = 0.0366f * (y * y) - 0.1778f * y + 0.3021f;

  return {xFactor, yFactor};
}

float Camera::RotationSpeed() const { return 0.8f; }

float Camera::ZoomSpeed() const {
  float distance = distance_ * 0.2f;
  distance = std::max(distance, 0.0f);
  float speed = distance * distance;
  speed = std::min(speed, 100.0f); // max speed = 100
  return speed;
}

// void Camera::MousePan(const glm::vec2 &delta) {
//   auto [xSpeed, ySpeed] = PanSpeed();
//   m_FocalPoint += -GetRightDirection() * delta.x * xSpeed * m_Distance;
//   m_FocalPoint += GetUpDirection() * delta.y * ySpeed * m_Distance;
// }
//
// void Camera::MouseRotate(const glm::vec2 &delta) {
//   float yawSign = GetUpDirection().y < 0 ? -1.0f : 1.0f;
//   m_Yaw += yawSign * delta.x * RotationSpeed();
//   m_Pitch += delta.y * RotationSpeed();
// }
//
// void Camera::MouseZoom(float delta) {
//   m_Distance -= delta * ZoomSpeed();
//   if (m_Distance < 1.0f) {
//     m_FocalPoint += GetForwardDirection();
//     m_Distance = 1.0f;
//   }
// }

glm::vec3 Camera::getUpDirection() const {
  return glm::rotate(getOrientation(), glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::vec3 Camera::getRightDirection() const {
  return glm::rotate(getOrientation(), glm::vec3(1.0f, 0.0f, 0.0f));
}

glm::vec3 Camera::getForwardDirection() const {
  return glm::rotate(getOrientation(), glm::vec3(0.0f, 0.0f, -1.0f));
}

glm::vec3 Camera::CalculatePosition() const {
  return focalPoint_ - getForwardDirection() * distance_;
}

glm::quat Camera::getOrientation() const {
  return glm::quat(glm::vec3(-pitch_, -yaw_, 0.0f));
}
