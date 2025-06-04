#pragma once

#include "Layer.hh"
#include "Object.hh"
#include "Renderer/Camera.hh"
#include "Renderer/FrameBuffer.hh"
#include "Renderer/Shader.hh"

#include <algorithm>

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

  inline std::vector<Object *> getObjects() { return objects_; }
  inline Object *getHoveredObject() { return hoveredObject_; }

  inline void addObject(Object *obj) { objects_.push_back(obj); }

  inline void popObject(Object *obj) {
    objects_.erase(std::remove_if(objects_.begin(), objects_.end(),
                                  [obj](const Object *s) { return s == obj; }),
                   objects_.end());
  }

  static void ScrollCallback(GLFWwindow *window, double xoffset,
                             double yoffset);

private:
  bool show_demo_window = true;

  bool viewportHovered_ = false;
  bool guizmoHovered_ = false;
  Object *hoveredObject_ = nullptr;
  Object *selectedObject_ = nullptr;

  math::vec2 viewportSize_ = {0, 0};
  math::vec2 viewportBounds_[2];

  Camera *camera_;
  std::vector<Object *> objects_ = {};

  FrameBuffer *fbo_;
  Shader *shader_;

private:
  void HandleViewportInput();
  void RenderMainMenuBar();
  void SetupDockspace();
  void RenderHierarchyPanel();
  void RenderInspectorPanel();
  void RenderProjectPanel();
  // void RenderConsolePanel();
  void RenderStatsPanel();
  void RenderSceneViewport();
  // void RenderGameViewport();
  void RenderGizmos();
  void RenderViewportControls();

  int operationType_ = -1;
  int selectedRenderMode_ = 1;

  void SetupModernStyle();
  void RenderModeButtons(ImVec2 viewportOffset, ImVec2 viewportWindowSize);
  void StyledSeparator(const char *label = nullptr);

private:
  bool isPlayMode_ = false;
  bool showStats_ = true;
  bool showConsole_ = true;
  bool showInspector_ = true;
  bool showHierarchy_ = true;
  bool showProject_ = true;
};
