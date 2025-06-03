#pragma once

#include "glm/ext/matrix_transform.hpp"
#include "imgui.h"
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/glm.hpp>
#include <glm/trigonometric.hpp>

class Camera {
public:
  Camera();
  Camera(float fov, float aspectRatio, float nearClip, float farClip);

  void OnUpdate();

  inline float getDistance() const { return distance_; }
  inline void setDistance(float distance) { distance_ = distance; }

  inline void setViewportSize(float width, float height) {
    viewPortWidth_ = width;
    viewPortHeight_ = height;
    UpdateProjection();
  }

  const glm::mat4 &getViewMatrix() const { return viewMatrix_; }

  glm::vec3 getUpDirection() const;
  glm::vec3 getRightDirection() const;
  glm::vec3 getForwardDirection() const;
  const glm::vec3 &getPosition() const { return pos_; }
  glm::quat getOrientation() const;

  float getPitch() const { return pitch_; }
  float getYaw() const { return yaw_; }

  inline glm::mat4 getProjectionMatrix() { return projectionMatrix_; }

  glm::vec3 CalculateRayFromMouse(ImVec2 mousePos, ImVec2 imagePos,
                                  ImVec2 imageSize);

private:
  void UpdateProjection();
  void UpdateView();

  void MousePan(const glm::vec2 &delta);
  void MouseRotate(const glm::vec2 &delta);
  void MouseZoom(float delta);

  glm::vec3 CalculatePosition() const;

  std::pair<float, float> PanSpeed() const;
  float RotationSpeed() const;
  float ZoomSpeed() const;

private:
  float fov_ = 45.0f;
  float yaw_ = 0.0f;
  float pitch_ = 0.0f;
  float aspectRatio_ = 1.778f;
  float near_ = 0.1f;
  float far_ = 1000.0f;
  float distance_ = 10.0f;

  bool first_mouse_ = true;

  glm::vec3 pos_ = {0, 0, 0};
  glm::vec3 focalPoint_ = {0.0f, 0.0f, 0.0f};

  // glm::vec3 front_ = {0, 0, -1.0f};
  // glm::vec3 up_ = {0, 1.0f, 0};

  glm::mat4 projectionMatrix_ = glm::mat4(1.0f);
  glm::mat4 viewMatrix_ = glm::mat4(1.0f);

  float viewPortWidth_ = 1920;
  float viewPortHeight_ = 1080;
};
