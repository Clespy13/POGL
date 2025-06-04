#include "Camera.hh"
#include "math/Math.hh"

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

void Camera::UpdateProjection() {
  aspectRatio_ = viewPortWidth_ / viewPortHeight_;
  projectionMatrix_ =
      math::perspective(math::radians(fov_), aspectRatio_, near_, far_);
}

void Camera::UpdateView() {
  pos_ = CalculatePosition();

  math::quat orientation = getOrientation();
  viewMatrix_ =
      math::translate(math::mat4(1.0f), pos_) * math::toMat4(orientation);
  viewMatrix_ = math::inverse(viewMatrix_);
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

void Camera::MousePan(const math::vec2 &delta) {
  auto [xSpeed, ySpeed] = PanSpeed();
  float panSensitivity = 0.005f;
  focalPoint_ +=
      -getRightDirection() * delta.x() * xSpeed * distance_ * panSensitivity;
  focalPoint_ +=
      getUpDirection() * delta.y() * ySpeed * distance_ * panSensitivity;

  UpdateView();
}

void Camera::MouseRotate(const math::vec2 &delta) {
  float yawSign = getUpDirection().y() < 0 ? -1.0f : 1.0f;
  yaw_ += yawSign * delta.x() * RotationSpeed();
  pitch_ += delta.y() * RotationSpeed();

  UpdateView();
}

void Camera::MouseZoom(float delta) {
  float zoomSensitivity = 0.001f;
  distance_ -= delta * ZoomSpeed();
  if (distance_ < 1.0f) {
    focalPoint_ += getForwardDirection() * zoomSensitivity;
    distance_ = 1.0f;
  }

  UpdateView();
}

math::vec3 Camera::getUpDirection() const {
  return math::rotate(getOrientation(), math::vec3(0.0f, 1.0f, 0.0f));
}

math::vec3 Camera::getRightDirection() const {
  return math::rotate(getOrientation(), math::vec3(1.0f, 0.0f, 0.0f));
}

math::vec3 Camera::getForwardDirection() const {
  return math::rotate(getOrientation(), math::vec3(0.0f, 0.0f, -1.0f));
}

math::vec3 Camera::CalculatePosition() const {
  return focalPoint_ - getForwardDirection() * distance_;
}

math::quat Camera::getOrientation() const {
  return math::quat(math::vec3(-pitch_, -yaw_, 0.0f));
}
