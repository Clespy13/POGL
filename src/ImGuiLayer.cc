#include "ImGuiLayer.hh"
#include "Application.hh"

#include "ImGuizmo/ImGuizmo.h"
#include "Renderer/Camera.hh"
#include "Renderer/FrameBuffer.hh"
#include "Renderer/Shader.hh"
#include <GL/gl.h>
#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>

#include <imgui.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <imgui/backends/imgui_impl_opengl3.h>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtx/quaternion.hpp>

#include "glm/gtc/type_ptr.hpp"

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

  auto specs = fbo_->getSpecs();
  if (viewportSize_.x > 0 && viewportSize_.y > 0 &&
      (specs.Width != viewportSize_.x || specs.Height != viewportSize_.y)) {
    fbo_->Resize(viewportSize_.x, viewportSize_.y);
    camera_->setViewportSize(viewportSize_.x, viewportSize_.y);
  }

  fbo_->Bind();

  glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glEnable(GL_DEPTH_TEST);

  switch (selectedRenderMode_) {
  case 1:
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    break;
  case 2:
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    break;
  case 3:
    glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);
    break;
  }

  fbo_->ClearAttachment(1, -1);

  for (auto obj : objects_) {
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
        return obj->getID() == pixelData;
      });
      if (find != objects_.end())
        hoveredObject_ = *find;
    }
  }

  if (ImGui::IsMouseClicked(0) && viewportHovered_ && !ImGuizmo::IsOver()) {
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
  auto viewportWindowSize = ImGui::GetWindowSize();

  viewportBounds_[0] = {viewportMinRegion.x + viewportOffset.x,
                        viewportMinRegion.y + viewportOffset.y};
  viewportBounds_[1] = {viewportMaxRegion.x + viewportOffset.x,
                        viewportMaxRegion.y + viewportOffset.y};

  ImVec2 imguiViewportSize = ImGui::GetContentRegionAvail();
  glm::vec2 viewportSize = {imguiViewportSize.x, imguiViewportSize.y};
  viewportSize_ = {viewportSize.x, viewportSize.y};

  ImVec2 imagePos = ImGui::GetCursorScreenPos();
  ImVec2 imageSize = ImVec2(viewportSize_.x, viewportSize_.y);

  auto textureID = fbo_->GetColorTextureID();
  ImGui::Image((ImTextureID)textureID, imageSize, ImVec2(0, 1), ImVec2(1, 0));

  Object *selectedObject = hierarchy_.getSelectedObject();
  if (selectedObject) {
    ImGuizmo::SetOrthographic(false);
    ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());

    ImGuizmo::SetRect(imagePos.x, imagePos.y, imageSize.x, imageSize.y);

    const glm::mat4 cameraProjection = camera_->getProjectionMatrix();
    const glm::mat4 cameraView = camera_->getViewMatrix();

    glm::mat4 transform = selectedObject->getTransform();

    // Set operation type
    operationType_ = ImGuizmo::OPERATION::UNIVERSAL;

    // Manipulate the object
    bool wasManipulated = ImGuizmo::Manipulate(
        glm::value_ptr(cameraView), glm::value_ptr(cameraProjection),
        (ImGuizmo::OPERATION)operationType_, ImGuizmo::LOCAL,
        glm::value_ptr(transform),
        nullptr, // deltaMatrix
        nullptr  // snap
    );

    if (wasManipulated) {
      glm::vec3 translation, rotation, scale;
      ImGuizmo::DecomposeMatrixToComponents(
          glm::value_ptr(transform), glm::value_ptr(translation),
          glm::value_ptr(rotation), glm::value_ptr(scale));

      selectedObject->setPos(translation);
      selectedObject->setRot(glm::radians(rotation));
      selectedObject->setScale(scale);
    }
  }
  ImGui::End();

  float buttonSize = 30.0f;

  ImGui::SetNextWindowPos(
      ImVec2(viewportOffset.x + viewportWindowSize.x - (buttonSize * 3 + 10),
             viewportOffset.y + 10));

  ImGui::SetNextWindowSize(ImVec2(buttonSize * 3 + 10, buttonSize + 10));
  ImGui::Begin("Button Panel", nullptr,
               ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                   ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                   ImGuiWindowFlags_NoScrollbar);

  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(5, 0));

  if (ImGui::Selectable("S", selectedRenderMode_ == 1, 0,
                        ImVec2(buttonSize, buttonSize)))
    selectedRenderMode_ = 1;
  if (ImGui::IsItemHovered())
    ImGui::SetTooltip("Solid Mode");

  ImGui::SameLine();

  if (ImGui::Selectable("W", selectedRenderMode_ == 2, 0,
                        ImVec2(buttonSize, buttonSize)))
    selectedRenderMode_ = 2;
  if (ImGui::IsItemHovered())
    ImGui::SetTooltip("Wireframe Mode");

  ImGui::SameLine();

  if (ImGui::Selectable("P", selectedRenderMode_ == 3, 0,
                        ImVec2(buttonSize, buttonSize)))
    selectedRenderMode_ = 3;
  if (ImGui::IsItemHovered())
    ImGui::SetTooltip("Point Mode");

  ImGui::PopStyleVar(2);
  ImGui::End();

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
  ImGuizmo::BeginFrame();
  ImGuizmo::Enable(true);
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
