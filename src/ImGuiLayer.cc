#include "ImGuiLayer.hh"
#include "Application.hh"

#include "Renderer/Camera.hh"
#include "Renderer/FrameBuffer.hh"
#include <GL/gl.h>
#include <algorithm>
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

  hierarchy_ = HierarchyPanel{this};
}

void ImGuiLayer::OnAttach() {
  auto window = Application::getInstance()->getWindow();

  shader_ = new Shader("assets/shader.vs", "assets/shader.fs");
  shader_->Use();

  FrameBufferSpecifications specs;
  specs.Width = window->getWidth();
  specs.Height = window->getHeight();
  fbo_ = new FrameBuffer(specs);
  camera_ = new Camera();
}

void ImGuiLayer::OnUpdate() {
  fbo_->Bind();

  glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  fbo_->ClearAttachment(1, -1);

  for (auto [obj, isSelected] : objects_) {
    obj->InitObject(shader_);
    obj->UpdateObject(this);

    glDrawArrays(GL_TRIANGLES, 0, obj->getVertices().size());
  }

  auto [mx, my] = ImGui::GetMousePos();
  mx -= viewportBounds_[0].x;
  my -= viewportBounds_[0].y;

  glm::vec2 viewportSize = viewportBounds_[1] - viewportBounds_[0];
  my = viewportSize.y - my;

  int mouseX = (int)mx;
  int mouseY = (int)my;

  // check if in window
  if (mouseX >= 0 && mouseY >= 0 && mouseX <= (int)viewportSize.x &&
      mouseY <= (int)viewportSize.y) {
    int pixelData = fbo_->ReadPixel(1, mouseX, mouseY);
    hoveredObject_ = nullptr;

    if (pixelData != -1) {
      // find the id based on what pixel was read
      auto find = std::find_if(objects_.begin(), objects_.end(), [&](auto obj) {
        return obj.object->getID() == pixelData;
      });
      if (find != objects_.end())
        hoveredObject_ = find->object;
    }
  }

  if (viewportHovered_ && ImGui::IsMouseClicked(0)) {
    hierarchy_.setSelectedObject(hoveredObject_);
  }

  fbo_->Unbind();
}

void ImGuiLayer::OnImGuiRender() {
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

  hierarchy_.OnImGuiRender();

  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
  ImGui::Begin("Scene");
  viewportHovered_ = ImGui::IsWindowHovered();

  auto viewportMinRegion = ImGui::GetWindowContentRegionMin();
  auto viewportMaxRegion = ImGui::GetWindowContentRegionMax();
  auto viewportOffset = ImGui::GetWindowPos();
  viewportBounds_[0] = {viewportMinRegion.x + viewportOffset.x,
                        viewportMinRegion.y + viewportOffset.y};
  viewportBounds_[1] = {viewportMaxRegion.x + viewportOffset.x,
                        viewportMaxRegion.y + viewportOffset.y};

  ImVec2 imguiViewportSize = ImGui::GetContentRegionAvail();
  glm::vec2 viewportSize = {imguiViewportSize.x, imguiViewportSize.y};

  if (viewportSize_ != viewportSize && viewportSize.x > 0 &&
      viewportSize.y > 0) {
    fbo_->Resize(viewportSize.x, viewportSize.y);
    viewportSize_ = {viewportSize.x, viewportSize.y};

    camera_->setViewportSize(viewportSize.x, viewportSize.y);
  }

  auto textureID = fbo_->GetColorTextureID();
  ImGui::Image((ImTextureID)textureID, ImVec2(viewportSize_.x, viewportSize_.y),
               ImVec2(0, 1), ImVec2(1, 0));

  ImGui::End();
  ImGui::PopStyleVar();

  ImGui::End();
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
