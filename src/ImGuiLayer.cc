#include "ImGuiLayer.hh"
#include "Application.hh"

#include "Renderer/Camera.hh"
#include "Renderer/FrameBuffer.hh"
#include <GL/gl.h>
#include <imgui.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#include <iostream>
#include <limits>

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

  Application::getInstance()->getWindow()->getScene()->Init();
}

void ImGuiLayer::OnUpdate() {}

void ImGuiLayer::OnImGuiRender() {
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

  hierarchy_.OnImGuiRender();

  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
  ImGui::Begin("Scene");

  ImVec2 imguiViewportSize = ImGui::GetContentRegionAvail();
  glm::vec2 viewportSize = {static_cast<int>(imguiViewportSize.x),
                            static_cast<int>(imguiViewportSize.y)};

  if (viewportSize_ != viewportSize && viewportSize.x > 0 &&
      viewportSize.y > 0) {
    scene->getFBO()->Resize(viewportSize.x, viewportSize.y);
    viewportSize_ = {viewportSize.x, viewportSize.y};

    scene->getMainCamera()->setViewportSize(viewportSize.x, viewportSize.y);
  }

  auto textureID = scene->getFBO()->GetColorTextureID();
  ImGui::Image((ImTextureID)textureID, ImVec2(viewportSize_.x, viewportSize_.y),
               ImVec2(0, 1), ImVec2(1, 0));

  // clicking to select objects
  // if (ImGui::IsItemHovered()) {
  //   if (ImGui::IsMouseClicked(0)) {
  //     ImVec2 imageSize = ImGui::GetWindowSize();
  //     ImVec2 imagePos = ImGui::GetCursorScreenPos();
  //     ImVec2 mousePos = ImGui::GetMousePos();

  //     glm::vec3 rayDir = scene->getMainCamera()->CalculateRayFromMouse(
  //         mousePos, imagePos, imageSize);

  //     Object *selected = nullptr;
  //     float closest = std::numeric_limits<float>::max();

  //     for (auto [obj, isSelected] : scene->getObjects()) {
  //       glm::vec3 min = obj->GetAABBMin();
  //       glm::vec3 max = obj->GetAABBMax();

  //       float t;

  //       if (RayIntersectsAABB(scene->getMainCamera()->getPos(), rayDir, min,
  //                             max, t)) {
  //         if (t < closest) {
  //           closest = t;
  //           selected = obj;
  //         }
  //       }
  //     }

  //     if (selected != nullptr) {
  //       std::cout << "Object: " << selected->getName() << std::endl;
  //     }
  //   }

  //   // if (ImGui::IsMouseDown(0)) { good but TEMP

  //   //   Window::isInScene = true;
  //   //   std::cout << "here" << std::endl;
  //   // } else {
  //   //   Window::isInScene = false;
  //   // }
  // } else {
  //   Window::isInScene = false;
  // }

  ImGui::End();
  ImGui::PopStyleVar();

  scene->Render();

  ImGui::ShowDemoWindow(&show_demo_window);
}

ImGuiLayer::~ImGuiLayer() {
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
}

void ImGuiLayer::Begin() {
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();
}

void ImGuiLayer::End() {
  ImGuiIO &io = ImGui::GetIO();
  auto window = Application::getInstance()->getWindow();
  io.DisplaySize = ImVec2(window->getWidth(), window->getHeight());

  // Rendering
  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

  if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
    GLFWwindow *backup_current_context = glfwGetCurrentContext();
    ImGui::UpdatePlatformWindows();
    ImGui::RenderPlatformWindowsDefault();
    glfwMakeContextCurrent(backup_current_context);
  }
}
