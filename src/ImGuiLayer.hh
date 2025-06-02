#pragma once

#include "Layer.hh"
#include "Object.hh"
#include "Panels/HierarchyPanel.hh"
#include "Renderer/Camera.hh"
#include "Renderer/FrameBuffer.hh"
#include "Renderer/Shader.hh"
#include <glm/glm.hpp>

struct SceneObject {
  Object *object;
  bool isSelected;
};

class ImGuiLayer : public Layer {
public:
  ImGuiLayer();
  ~ImGuiLayer();

  virtual void OnAttach() override;
  virtual void OnUpdate() override;
  virtual void OnImGuiRender() override;

  static void Begin();
  static void End();

  inline Camera *getMainCamera() { return camera_; }

  inline std::vector<SceneObject> getObjects() { return objects_; }
  inline Object *getHoveredObject() { return hoveredObject_; }

  inline void addObject(Object *obj) {
    objects_.push_back({.object = obj, .isSelected = false});
  }

  inline void popObject(Object *obj) {
    objects_.erase(
        std::remove_if(objects_.begin(), objects_.end(),
                       [obj](const SceneObject &s) { return s.object == obj; }),
        objects_.end());
  }

private:
  bool show_demo_window = true;

  HierarchyPanel hierarchy_;
  bool viewportHovered_ = false;
  Object *hoveredObject_ = nullptr;

  glm::vec2 viewportSize_ = {0, 0};
  glm::vec2 viewportBounds_[2];

  Camera *camera_;
  std::vector<SceneObject> objects_ = {};

  FrameBuffer *fbo_;
  Shader *shader_;
};
