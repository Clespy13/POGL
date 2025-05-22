#include "ImGuiLayer.hh"
#include "Application.hh"
#include "Object.hh"
#include "ObjectReader.hh"

#include "ImGuiFileDialog/ImGuiFileDialog.h"
#include <imgui.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#include <iostream>
#include <stdexcept>

ImGuiLayer::ImGuiLayer() {
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.ConfigFlags |=
      ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls

  // Setup Dear ImGui style
  ImGui::StyleColorsDark();

  ImGui_ImplGlfw_InitForOpenGL(Application::getInstance()->getNativeWindow(),
                               true);
  ImGui_ImplOpenGL3_Init("#version 410");
}

char buf[1000] = {0};
void ImGuiLayer::OnUpdate() {
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();

  auto scene = Application::getInstance()->getWindow()->getScene();

  auto objects =
      Application::getInstance()->getWindow()->getScene()->getObjects();

  static size_t object_current = 0;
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
        scene->addObject(object);
      } catch (std::runtime_error &e) {
        ImGui::Text("Error: %s", e.what());
      }
    }
    // close dialog
    ImGuiFileDialog::Instance()->Close();
  }
  // ImGui::InputText("##Object", buf, 1000);
  // ImGui::SameLine();
  // if (ImGui::Button("Add Object")) {
  //   try {
  //     Object *object = ObjectReader::readObject(buf);
  //     scene->addObject(object);
  //   } catch (std::runtime_error e) {
  //     ImGui::Text("%s", e.what());
  //   }
  // }

  ImGui::Text("Objects");
  if (ImGui::BeginListBox("##Objects")) {
    for (size_t n = 0; n < objects.size(); n++) {
      bool is_selected = (object_current == n);
      if (ImGui::Selectable(objects[n]->getName().c_str(), is_selected)) {
        object_current = n;
      }
    }
    ImGui::EndListBox();
  }

  for (size_t n = 0; n < objects.size(); n++) {
    bool is_selected = (object_current == n);
    auto obj = objects[n];
    if (is_selected) {
      ImGui::DragFloat3("Position", glm::value_ptr(obj->getPos()), 0.005f);
      ImGui::DragFloat3("Rotation", glm::value_ptr(obj->getRot()), 0.005f);
      if (ImGui::Button("Delete Object")) {
        scene->popObject(obj);
      }
    }
  }

  ImGui::ShowDemoWindow(&show_demo_window);

  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

ImGuiLayer::~ImGuiLayer() {
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
}
