#pragma once

#include "imgui.h"

#include "math/Math.hh"

class Camera {
public:
  Camera();
  Camera(float fov, float aspectRatio, float nearClip, float farClip);

  void OnUpdate();

  void Reset() {
    fov_ = 45.0f;
    yaw_ = 0.0f;
    pitch_ = 0.0f;
    near_ = 0.1f;
    far_ = 1000.0f;
    distance_ = 10.0f;
    first_mouse_ = true;
    pos_ = {0, 0, 0};
    focalPoint_ = {0.0f, 0.0f, 0.0f};
    projectionMatrix_ = math::mat4(1.0f);
    viewMatrix_ = math::mat4(1.0f);
    UpdateProjection();
    UpdateView();
  }

  inline float getDistance() const { return distance_; }
  inline void setDistance(float distance) { distance_ = distance; }

  inline void setViewportSize(float width, float height) {
    viewPortWidth_ = width;
    viewPortHeight_ = height;
    UpdateProjection();
  }

  const math::mat4 &getViewMatrix() const { return viewMatrix_; }

  math::vec3 getUpDirection() const;
  math::vec3 getRightDirection() const;
  math::vec3 getForwardDirection() const;
  const math::vec3 &getPosition() const { return pos_; }
  math::quat getOrientation() const;

  float getPitch() const { return pitch_; }
  float getYaw() const { return yaw_; }

  inline math::mat4 getProjectionMatrix() { return projectionMatrix_; }

  math::vec3 CalculateRayFromMouse(ImVec2 mousePos, ImVec2 imagePos,
                                   ImVec2 imageSize);

  void MousePan(const math::vec2 &delta);
  void MouseRotate(const math::vec2 &delta);
  void MouseZoom(float delta);

private:
  void UpdateProjection();
  void UpdateView();

  math::vec3 CalculatePosition() const;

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

  math::vec3 pos_ = {0, 0, 0};
  math::vec3 focalPoint_ = {0.0f, 0.0f, 0.0f};

  math::mat4 projectionMatrix_ = math::mat4(1.0f);
  math::mat4 viewMatrix_ = math::mat4(1.0f);

  float viewPortWidth_ = 1920;
  float viewPortHeight_ = 1080;
};
