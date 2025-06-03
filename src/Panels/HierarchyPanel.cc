#include "HierarchyPanel.hh"

#include <ImGuiFileDialog/ImGuiFileDialog.h>
#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>

#include "ImGuiLayer.hh"
#include "ObjectReader.hh"

HierarchyPanel::HierarchyPanel(ImGuiLayer *scene) : scene_(scene) {}

void HierarchyPanel::OnImGuiRender() {
  auto objects = scene_->getObjects();

  ImGui::Begin("Hierarchy");

  if (ImGui::Button("Add Object from File")) {
    IGFD::FileDialogConfig config;
    config.path = ".";
    ImGuiFileDialog::Instance()->OpenDialog("ChooseFileDlgKey", "Choose File",
                                            ".obj,.json,.txt", config);
  }

  if (ImGuiFileDialog::Instance()->Display("ChooseFileDlgKey")) {
    // action if OK
    if (ImGuiFileDialog::Instance()->IsOk()) {
      std::string filePathName = ImGuiFileDialog::Instance()->GetFilePathName();
      try {
        Object *object = ObjectReader::readObject(filePathName.c_str());
        scene_->addObject(object);
      } catch (std::runtime_error &e) {
        ImGui::Text("Error: %s", e.what());
      }
    }
    // close dialog
    ImGuiFileDialog::Instance()->Close();
  }

  if (ImGui::TreeNodeEx("Objects", ImGuiTreeNodeFlags_DefaultOpen)) {
    ImGuiTreeNodeFlags node_flags =
        ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanFullWidth;

    for (size_t n = 0; n < objects.size(); n++) {
      bool is_selected = (selectedObjectID_ == n);
      ImGuiTreeNodeFlags this_node_flags = node_flags |
                                           ImGuiTreeNodeFlags_Leaf |
                                           ImGuiTreeNodeFlags_NoTreePushOnOpen;

      if (is_selected)
        this_node_flags |= ImGuiTreeNodeFlags_Selected;

      ImGui::TreeNodeEx((void *)(intptr_t)n, this_node_flags, "%s",
                        objects[n]->getName().c_str());

      if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
        selectedObjectID_ = n;
        selectedObject_ = objects[n];
      }
    }

    ImGui::TreePop();
  }

  std::string name = "None";
  if (scene_->getHoveredObject())
    name = scene_->getHoveredObject()->getName();
  ImGui::Text("Hovered Object: %s", name.c_str());

  for (size_t n = 0; n < objects.size(); n++) {
    bool is_selected = (selectedObjectID_ == n);
    auto obj = objects[n];
    if (is_selected) {
      ImGui::DragFloat3("Position", glm::value_ptr(obj->getPos()), 0.005f);
      ImGui::DragFloat3("Rotation", glm::value_ptr(obj->getRot()), 0.005f);
      ImGui::DragFloat3("Scale", glm::value_ptr(obj->getScale()), 0.005f);
      ImGui::ColorEdit3("Color", glm::value_ptr(obj->getColor()));
      if (ImGui::Button("Delete Object")) {
        scene_->popObject(obj);
      }
    }
  }

  ImGui::End();
}
