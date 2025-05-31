#pragma once

struct ImGuiLayer;

class HierarchyPanel {
public:
  HierarchyPanel() = default;
  HierarchyPanel(ImGuiLayer *scene);

  void OnImGuiRender();

private:
  ImGuiLayer *scene_ = nullptr;
};
