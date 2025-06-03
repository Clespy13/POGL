#pragma once

#include "Object.hh"
#include <cstddef>
class ImGuiLayer;

class HierarchyPanel {
public:
  HierarchyPanel() = default;
  HierarchyPanel(ImGuiLayer *scene);

  void OnImGuiRender();

  inline Object *getSelectedObject() { return selectedObject_; }
  inline void setSelectedObject(Object *object) {
    selectedObject_ = object;
    if (object)
      selectedObjectID_ = object->getID() - 1;
    else
      selectedObjectID_ = -1;
  }

private:
  size_t selectedObjectID_ = -1;
  Object *selectedObject_ = nullptr;
  ImGuiLayer *scene_ = nullptr;
};
