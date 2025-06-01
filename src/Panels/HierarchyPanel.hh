#pragma once

class ImGuiLayer;

class HierarchyPanel {
public:
  HierarchyPanel() = default;
  HierarchyPanel(ImGuiLayer *scene);

  void OnImGuiRender();

private:
  ImGuiLayer *scene_ = nullptr;
};
