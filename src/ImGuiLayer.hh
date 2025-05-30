#pragma once

#include "Layer.hh"
#include "Panels/HierarchyPanel.hh"
#include <glm/glm.hpp>

class ImGuiLayer : public Layer {
public:
  ImGuiLayer();
  ~ImGuiLayer();

  virtual void OnUpdate() override;
  virtual void OnImGuiRender() override;

  static void Begin();
  static void End();

private:
  bool show_demo_window = true;

  HierarchyPanel hierarchy_;

  glm::vec2 viewportSize_ = {0, 0};
};
