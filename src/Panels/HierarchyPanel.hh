#pragma once

#include "Object.hh"
#include <cstddef>
class ImGuiLayer;

class HierarchyPanel {
public:
  HierarchyPanel() = default;
  HierarchyPanel(ImGuiLayer *scene);

  void OnImGuiRender();

  inline size_t getSelectedObject() { return selectedObject_; }
  inline void setSelectedObject(Object *object) {
    if (object)
      selectedObject_ = object->getID() - 1;
    else
      selectedObject_ = -1;
  }

private:
  size_t selectedObject_ = -1;
  ImGuiLayer *scene_ = nullptr;
};
