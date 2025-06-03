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
  // ImGui::StyleColorsDark();
  SetupModernStyle();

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

  RenderModeButtons(viewportOffset, viewportWindowSize);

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

void ImGuiLayer::SetupModernStyle() {
  ImGuiStyle &style = ImGui::GetStyle();
  ImVec4 *colors = style.Colors;

  // Main colors
  const ImVec4 bg_dark = ImVec4(0.12f, 0.12f, 0.15f, 1.0f); // Dark background
  const ImVec4 bg_medium =
      ImVec4(0.18f, 0.18f, 0.22f, 1.0f); // Medium background
  const ImVec4 bg_light = ImVec4(0.25f, 0.25f, 0.30f, 1.0f); // Light background
  const ImVec4 accent_blue =
      ImVec4(0.26f, 0.59f, 0.98f, 1.0f); // Bright blue accent
  const ImVec4 accent_orange =
      ImVec4(1.0f, 0.43f, 0.35f, 1.0f); // Orange accent
  const ImVec4 text_primary = ImVec4(0.95f, 0.95f, 0.95f, 1.0f); // Primary text
  const ImVec4 text_secondary =
      ImVec4(0.7f, 0.7f, 0.7f, 1.0f);                          // Secondary text
  const ImVec4 border_color = ImVec4(0.4f, 0.4f, 0.45f, 1.0f); // Border color
  const ImVec4 hover_color = ImVec4(0.35f, 0.35f, 0.4f, 1.0f); // Hover state
  const ImVec4 active_color = ImVec4(0.45f, 0.45f, 0.5f, 1.0f); // Active state

  // Window and background colors
  colors[ImGuiCol_WindowBg] = bg_dark;
  colors[ImGuiCol_ChildBg] = bg_medium;
  colors[ImGuiCol_PopupBg] = ImVec4(0.08f, 0.08f, 0.11f, 0.94f);
  colors[ImGuiCol_Border] = border_color;
  colors[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);

  // Frame backgrounds (inputs, combo boxes, etc.)
  colors[ImGuiCol_FrameBg] = bg_medium;
  colors[ImGuiCol_FrameBgHovered] = hover_color;
  colors[ImGuiCol_FrameBgActive] = active_color;

  // Title bar
  colors[ImGuiCol_TitleBg] = bg_dark;
  colors[ImGuiCol_TitleBgActive] = ImVec4(0.16f, 0.16f, 0.21f, 1.0f);
  colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.0f, 0.0f, 0.0f, 0.51f);

  // Menu bar
  colors[ImGuiCol_MenuBarBg] = bg_medium;

  // Scrollbars
  colors[ImGuiCol_ScrollbarBg] = ImVec4(0.02f, 0.02f, 0.02f, 0.53f);
  colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.31f, 0.31f, 0.31f, 1.0f);
  colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.41f, 0.41f, 0.41f, 1.0f);
  colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.51f, 0.51f, 0.51f, 1.0f);

  // Check marks and radio buttons
  colors[ImGuiCol_CheckMark] = accent_blue;

  // Sliders
  colors[ImGuiCol_SliderGrab] = accent_blue;
  colors[ImGuiCol_SliderGrabActive] = ImVec4(0.36f, 0.69f, 1.0f, 1.0f);

  // Buttons
  colors[ImGuiCol_Button] = ImVec4(0.2f, 0.2f, 0.25f, 1.0f);
  colors[ImGuiCol_ButtonHovered] = accent_blue;
  colors[ImGuiCol_ButtonActive] = ImVec4(0.15f, 0.45f, 0.85f, 1.0f);

  // Headers (collapsing headers, selectables)
  colors[ImGuiCol_Header] = ImVec4(0.2f, 0.2f, 0.25f, 1.0f);
  colors[ImGuiCol_HeaderHovered] = accent_blue;
  colors[ImGuiCol_HeaderActive] = ImVec4(0.15f, 0.45f, 0.85f, 1.0f);

  // Separators
  colors[ImGuiCol_Separator] = border_color;
  colors[ImGuiCol_SeparatorHovered] = accent_orange;
  colors[ImGuiCol_SeparatorActive] = ImVec4(1.0f, 0.5f, 0.4f, 1.0f);

  // Resize grips
  colors[ImGuiCol_ResizeGrip] = ImVec4(0.26f, 0.59f, 0.98f, 0.20f);
  colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.26f, 0.59f, 0.98f, 0.67f);
  colors[ImGuiCol_ResizeGripActive] = ImVec4(0.26f, 0.59f, 0.98f, 0.95f);

  // Tabs
  colors[ImGuiCol_Tab] = ImVec4(0.15f, 0.15f, 0.20f, 1.0f);
  colors[ImGuiCol_TabHovered] = accent_blue;
  colors[ImGuiCol_TabActive] = ImVec4(0.20f, 0.50f, 0.90f, 1.0f);
  colors[ImGuiCol_TabUnfocused] = ImVec4(0.12f, 0.12f, 0.15f, 1.0f);
  colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.15f, 0.35f, 0.70f, 1.0f);

  // Docking
  colors[ImGuiCol_DockingPreview] = ImVec4(0.26f, 0.59f, 0.98f, 0.70f);
  colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.20f, 0.20f, 0.20f, 1.0f);

  // Plot colors
  colors[ImGuiCol_PlotLines] = accent_blue;
  colors[ImGuiCol_PlotLinesHovered] = accent_orange;
  colors[ImGuiCol_PlotHistogram] = accent_orange;
  colors[ImGuiCol_PlotHistogramHovered] = ImVec4(1.0f, 0.6f, 0.0f, 1.0f);

  // Table colors
  colors[ImGuiCol_TableHeaderBg] = ImVec4(0.19f, 0.19f, 0.20f, 1.0f);
  colors[ImGuiCol_TableBorderStrong] = ImVec4(0.31f, 0.31f, 0.35f, 1.0f);
  colors[ImGuiCol_TableBorderLight] = ImVec4(0.23f, 0.23f, 0.25f, 1.0f);
  colors[ImGuiCol_TableRowBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
  colors[ImGuiCol_TableRowBgAlt] = ImVec4(1.0f, 1.0f, 1.0f, 0.06f);

  // Text colors
  colors[ImGuiCol_Text] = text_primary;
  colors[ImGuiCol_TextDisabled] = text_secondary;
  colors[ImGuiCol_TextSelectedBg] = ImVec4(0.26f, 0.59f, 0.98f, 0.35f);

  // Drag and drop
  colors[ImGuiCol_DragDropTarget] = ImVec4(1.0f, 1.0f, 0.0f, 0.90f);

  // Navigation
  colors[ImGuiCol_NavHighlight] = accent_blue;
  colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.0f, 1.0f, 1.0f, 0.70f);
  colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.20f);
  colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.35f);

  // Style properties for modern look
  style.WindowPadding = ImVec2(12.0f, 12.0f);
  style.WindowRounding = 8.0f;
  style.WindowBorderSize = 1.0f;
  style.WindowMinSize = ImVec2(32.0f, 32.0f);
  style.WindowTitleAlign = ImVec2(0.0f, 0.5f);
  style.WindowMenuButtonPosition = ImGuiDir_Left;

  style.ChildRounding = 6.0f;
  style.ChildBorderSize = 1.0f;

  style.PopupRounding = 6.0f;
  style.PopupBorderSize = 1.0f;

  style.FramePadding = ImVec2(8.0f, 6.0f);
  style.FrameRounding = 4.0f;
  style.FrameBorderSize = 0.0f;

  style.ItemSpacing = ImVec2(8.0f, 6.0f);
  style.ItemInnerSpacing = ImVec2(6.0f, 4.0f);
  style.CellPadding = ImVec2(6.0f, 4.0f);

  style.IndentSpacing = 20.0f;
  style.ColumnsMinSpacing = 6.0f;

  style.ScrollbarSize = 14.0f;
  style.ScrollbarRounding = 8.0f;

  style.GrabMinSize = 12.0f;
  style.GrabRounding = 4.0f;

  style.TabRounding = 4.0f;
  style.TabBorderSize = 0.0f;
  // style.TabMinWidthForCloseButton = 0.0f;

  style.ButtonTextAlign = ImVec2(0.5f, 0.5f);
  style.SelectableTextAlign = ImVec2(0.0f, 0.0f);

  // Anti-aliasing
  style.AntiAliasedLines = true;
  style.AntiAliasedLinesUseTex = true;
  style.AntiAliasedFill = true;
}

// Enhanced button styling for the render mode buttons
void ImGuiLayer::RenderModeButtons(ImVec2 viewportOffset,
                                   ImVec2 viewportWindowSize) {
  float buttonSize = 35.0f;
  ImVec2 buttonPos =
      ImVec2(viewportOffset.x + viewportWindowSize.x - (buttonSize * 3 + 20),
             viewportOffset.y + 15);

  ImGui::SetNextWindowPos(buttonPos);
  ImGui::SetNextWindowSize(ImVec2(buttonSize * 3 + 20, buttonSize + 15));

  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 7));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
  ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.12f, 0.12f, 0.15f, 0.95f));

  ImGui::Begin("Render Mode", nullptr,
               ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                   ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                   ImGuiWindowFlags_NoScrollbar |
                   ImGuiWindowFlags_AlwaysAutoResize);

  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8, 0));
  ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);

  // Solid mode button
  ImGui::PushStyleColor(ImGuiCol_Button, selectedRenderMode_ == 1
                                             ? ImVec4(0.26f, 0.59f, 0.98f, 1.0f)
                                             : ImVec4(0.2f, 0.2f, 0.25f, 1.0f));
  if (ImGui::Button("S", ImVec2(buttonSize, buttonSize))) {
    selectedRenderMode_ = 1;
  }
  if (ImGui::IsItemHovered()) {
    ImGui::SetTooltip("Solid Mode");
  }
  ImGui::PopStyleColor();

  ImGui::SameLine();

  // Wireframe mode button
  ImGui::PushStyleColor(ImGuiCol_Button, selectedRenderMode_ == 2
                                             ? ImVec4(0.26f, 0.59f, 0.98f, 1.0f)
                                             : ImVec4(0.2f, 0.2f, 0.25f, 1.0f));
  if (ImGui::Button("W", ImVec2(buttonSize, buttonSize))) {
    selectedRenderMode_ = 2;
  }
  if (ImGui::IsItemHovered()) {
    ImGui::SetTooltip("Wireframe Mode");
  }
  ImGui::PopStyleColor();

  ImGui::SameLine();

  // Point mode button
  ImGui::PushStyleColor(ImGuiCol_Button, selectedRenderMode_ == 3
                                             ? ImVec4(0.26f, 0.59f, 0.98f, 1.0f)
                                             : ImVec4(0.2f, 0.2f, 0.25f, 1.0f));
  if (ImGui::Button("P", ImVec2(buttonSize, buttonSize))) {
    selectedRenderMode_ = 3;
  }
  if (ImGui::IsItemHovered()) {
    ImGui::SetTooltip("Point Mode");
  }
  ImGui::PopStyleColor();

  ImGui::PopStyleVar(4);
  ImGui::PopStyleColor();
  ImGui::End();
}

// Additional utility function for creating styled separators
void ImGuiLayer::StyledSeparator(const char *label) {
  if (label) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
    ImGui::Text("%s", label);
    ImGui::PopStyleColor();
  }

  ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.4f, 0.4f, 0.45f, 1.0f));
  ImGui::Separator();
  ImGui::PopStyleColor();
}
