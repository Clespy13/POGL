#include "ImGuiLayer.hh"
#include "Application.hh"
#include "ObjectReader.hh"

#include "ImGuiFileDialog/ImGuiFileDialog.h"
#include "Renderer/FrameBuffer.hh"
#include "imgui_internal.h"
#include <GL/gl.h>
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
  io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

  // Setup Dear ImGui style
  ImGui::StyleColorsDark();

  ImGui_ImplGlfw_InitForOpenGL(Application::getInstance()->getNativeWindow(),
                               true);
  ImGui_ImplOpenGL3_Init("#version 410");
}

void ImGuiLayer::OnAttach() {
  auto window = Application::getInstance()->getWindow();

  m_Shader = new Shader("assets/shader.vs", "assets/shader.fs");
  m_Shader->Use();

  fbo_ = new FrameBuffer(window->getWidth(), window->getHeight());
}

char buf[1000] = {0};
void ImGuiLayer::OnUpdate() {
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();

  auto window = Application::getInstance()->getWindow();
  auto scene = window->getScene();

  auto objects =
      Application::getInstance()->getWindow()->getScene()->getObjects();

  ImGuiViewport *viewport = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(viewport->Pos);
  ImGui::SetNextWindowSize(viewport->Size);
  ImGui::SetNextWindowViewport(viewport->ID);

  ImGui::Begin("Docking", nullptr,
               ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoTitleBar |
                   ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize |
                   ImGuiWindowFlags_NoMove |
                   ImGuiWindowFlags_NoBringToFrontOnFocus |
                   ImGuiWindowFlags_NoNavFocus);

  ImGuiID dockspace_id = ImGui::GetID("DockSpace");
  ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f),
                   ImGuiDockNodeFlags_PassthruCentralNode);

  ImGui::End();

  ImGui::Begin("Hierarchy");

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

  ImGui::End();

  fbo_->Bind();

  glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  m_Shader->Use();

  for (auto obj : scene->getObjects()) {
    obj->InitObject(m_Shader);
    obj->UpdateObject();
    obj->BindObject();

    glDrawArrays(GL_TRIANGLES, 0, obj->getVertices().size());
  }

  fbo_->Resize(window->getWidth(), window->getHeight());

  fbo_->Unbind();

  ImGui::Begin("Scene");

  ImGui::Image((ImTextureID)fbo_->GetTextureID(), ImGui::GetWindowSize(),
               ImVec2(0, 1), ImVec2(1, 0));

  ImGui::End();

  ImGui::ShowDemoWindow(&show_demo_window);

  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

ImGuiLayer::~ImGuiLayer() {
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
}
