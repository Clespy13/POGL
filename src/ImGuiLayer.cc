#include "ImGuiLayer.hh"
#include "Application.hh"

#include "ImGuizmo/ImGuizmo.h"
#include "ObjectReader.hh"
#include "Renderer/Camera.hh"
#include "Renderer/FrameBuffer.hh"
#include "Renderer/Shader.hh"
#include "math/Math.hh"
#include <GL/gl.h>
#include <algorithm>

#include <imgui.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#include <iostream>

ImGuiLayer::ImGuiLayer() {
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
  io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

  // SetupUnityStyle();

  ImGui_ImplGlfw_InitForOpenGL(Application::getInstance()->getNativeWindow(),
                               true);
  ImGui_ImplOpenGL3_Init("#version 410");

  // Initialize editor state
  selectedRenderMode_ = 1; // Solid by default
  operationType_ = ImGuizmo::TRANSLATE;
  isPlayMode_ = false;
  showStats_ = true;
  showConsole_ = true;
  showInspector_ = true;
  showHierarchy_ = true;
  showProject_ = true;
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

  objects_.emplace_back(ObjectReader::readObject("assets/test.obj"));
}

void ImGuiLayer::ScrollCallback(GLFWwindow *, double xoffset, double yoffset) {
  ImGuiIO &io = ImGui::GetIO();
  io.MouseWheelH += (float)xoffset;
  io.MouseWheel += (float)yoffset;
}

void ImGuiLayer::OnUpdate() {
  auto specs = fbo_->getSpecs();
  if (viewportSize_.x() > 0 && viewportSize_.y() > 0 &&
      (specs.Width != viewportSize_.x() || specs.Height != viewportSize_.y())) {
    fbo_->Resize(viewportSize_.x(), viewportSize_.y());
    camera_->setViewportSize(viewportSize_.x(), viewportSize_.y());
  }

  fbo_->Bind();

  glClearColor(0.15f, 0.15f, 0.15f, 1.0f);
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

  // Update uniforms
  unsigned int viewLoc = glGetUniformLocation(shader_->getID(), "view");
  glUniformMatrix4fv(viewLoc, 1, GL_FALSE, math::ptr(camera_->getViewMatrix()));

  unsigned int projectionLoc =
      glGetUniformLocation(shader_->getID(), "projection");
  glUniformMatrix4fv(projectionLoc, 1, GL_FALSE,
                     math::ptr(camera_->getProjectionMatrix()));

  unsigned int lightDir =
      glGetUniformLocation(shader_->getID(), "lightDirection");
  glUniform3f(lightDir, -1, -1, -1);

  unsigned int lightColor =
      glGetUniformLocation(shader_->getID(), "lightColor");
  glUniform3f(lightColor, 1, 1, 1);

  // Render objects
  for (auto obj : objects_) {
    obj->InitObject(shader_);
    obj->UpdateObject();
    glDrawArrays(GL_TRIANGLES, 0, obj->getVertices().size());
  }

  HandleViewportInput();
  fbo_->Unbind();
}

void ImGuiLayer::HandleViewportInput() {
  auto [mx, my] = ImGui::GetMousePos();
  mx -= viewportBounds_[0].x();
  my -= viewportBounds_[0].y();

  math::vec2 viewportSize = viewportBounds_[1] - viewportBounds_[0];
  my = viewportSize.y() - my;

  int mouseX = (int)mx;
  int mouseY = (int)my;

  if (mouseX >= 0 && mouseY >= 0 && mouseX <= (int)viewportSize.x() &&
      mouseY <= (int)viewportSize.y()) {
    int pixelData = fbo_->ReadPixel(1, mouseX, mouseY);
    hoveredObject_ = nullptr;

    if (pixelData != -1) {
      auto find = std::find_if(objects_.begin(), objects_.end(), [&](auto obj) {
        return obj->getID() == pixelData;
      });
      if (find != objects_.end())
        hoveredObject_ = *find;
    }
  }

  bool validation =
      viewportHovered_ && !ImGuizmo::IsOver() && !ImGuizmo::IsUsing();

  if (ImGui::IsMouseClicked(0) && validation) {
    selectedObject_ = hoveredObject_;
  }

  if (ImGui::IsMouseDown(0) && validation) {
    ImVec2 delta = ImGui::GetMouseDragDelta(0, 1.0f);
    if (delta.x != 0.0f || delta.y != 0.0f) {
      camera_->MousePan({delta.x, delta.y});
      ImGui::ResetMouseDragDelta(0);
    }
  }

  if (ImGui::IsMouseDown(1) && validation) {
    ImVec2 delta = ImGui::GetMouseDragDelta(1, 1.0f);
    if (delta.x != 0.0f || delta.y != 0.0f) {
      camera_->MouseRotate({math::radians(delta.x), math::radians(delta.y)});
      ImGui::ResetMouseDragDelta(1);
    }
  }

  ImGuiIO &io = ImGui::GetIO();
  if (io.MouseWheel != 0.0f)
    camera_->MouseZoom(io.MouseWheel);
}

void ImGuiLayer::OnImGuiRender() {
  RenderMainMenuBar();
  SetupDockspace();

  if (showHierarchy_)
    RenderHierarchyPanel();
  if (showInspector_)
    RenderInspectorPanel();
  if (showProject_)
    RenderProjectPanel();
  // if (showConsole_)
  //   RenderConsolePanel();
  if (showStats_)
    RenderStatsPanel();

  RenderSceneViewport();
  // RenderGameViewport();
}

void ImGuiLayer::RenderMainMenuBar() {
  if (ImGui::BeginMainMenuBar()) {
    if (ImGui::BeginMenu("File")) {
      if (ImGui::MenuItem("New Scene", "Ctrl+N")) { /* TODO: Implement */
      }
      if (ImGui::MenuItem("Open Scene", "Ctrl+O")) { /* TODO: Implement */
      }
      if (ImGui::MenuItem("Save Scene", "Ctrl+S")) { /* TODO: Implement */
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Exit", "Alt+F4")) { /* TODO: Implement */
      }
      ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Edit")) {
      if (ImGui::MenuItem("Undo", "Ctrl+Z")) { /* TODO: Implement */
      }
      if (ImGui::MenuItem("Redo", "Ctrl+Y")) { /* TODO: Implement */
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Select All", "Ctrl+A")) { /* TODO: Implement */
      }
      ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("GameObject")) {
      if (ImGui::MenuItem("Create Empty")) { /* TODO: Implement */
      }
      ImGui::Separator();
      if (ImGui::BeginMenu("3D Object")) {
        if (ImGui::MenuItem("Cube")) { /* TODO: Implement */
        }
        if (ImGui::MenuItem("Sphere")) { /* TODO: Implement */
        }
        if (ImGui::MenuItem("Cylinder")) { /* TODO: Implement */
        }
        if (ImGui::MenuItem("Plane")) { /* TODO: Implement */
        }
        ImGui::EndMenu();
      }
      if (ImGui::BeginMenu("Light")) {
        if (ImGui::MenuItem("Directional Light")) { /* TODO: Implement */
        }
        if (ImGui::MenuItem("Point Light")) { /* TODO: Implement */
        }
        if (ImGui::MenuItem("Spot Light")) { /* TODO: Implement */
        }
        ImGui::EndMenu();
      }
      ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Window")) {
      ImGui::MenuItem("Hierarchy", nullptr, &showHierarchy_);
      ImGui::MenuItem("Inspector", nullptr, &showInspector_);
      ImGui::MenuItem("Project", nullptr, &showProject_);
      ImGui::MenuItem("Console", nullptr, &showConsole_);
      ImGui::MenuItem("Stats", nullptr, &showStats_);
      ImGui::EndMenu();
    }

    // Play controls in the center
    ImVec2 menuSize = ImGui::GetWindowSize();
    float playButtonWidth = 120.0f;
    ImGui::SetCursorPosX((menuSize.x - playButtonWidth) * 0.5f);

    ImGui::PushStyleColor(ImGuiCol_Button,
                          isPlayMode_ ? ImVec4(0.2f, 0.7f, 0.2f, 1.0f)
                                      : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));

    if (ImGui::Button(isPlayMode_ ? "■ Stop" : "▶ Play", ImVec2(50, 0))) {
      isPlayMode_ = !isPlayMode_;
    }
    ImGui::PopStyleColor();

    ImGui::SameLine();
    if (ImGui::Button("⏸ Pause", ImVec2(50, 0))) {
      // TODO: Implement pause
    }

    ImGui::EndMainMenuBar();
  }
}

void ImGuiLayer::SetupDockspace() {
  ImGuiViewport *viewport = ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(viewport->WorkPos);
  ImGui::SetNextWindowSize(viewport->WorkSize);
  ImGui::SetNextWindowViewport(viewport->ID);

  ImGuiWindowFlags windowFlags =
      ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
  windowFlags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse;
  windowFlags |= ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
  windowFlags |=
      ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

  ImGui::Begin("DockSpace Demo", nullptr, windowFlags);
  ImGui::PopStyleVar(3);

  ImGuiID dockspaceId = ImGui::GetID("MyDockSpace");
  ImGui::DockSpace(dockspaceId, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);

  ImGui::End();
}

void ImGuiLayer::RenderHierarchyPanel() {
  ImGui::Begin("Hierarchy", &showHierarchy_);

  // Search bar
  static char searchBuffer[256] = "";
  ImGui::SetNextItemWidth(-1);
  ImGui::InputTextWithHint("##search", "Search...", searchBuffer,
                           sizeof(searchBuffer));

  ImGui::Separator();

  // Scene tree
  if (ImGui::TreeNodeEx("Scene", ImGuiTreeNodeFlags_DefaultOpen |
                                     ImGuiTreeNodeFlags_FramePadding)) {
    for (auto &obj : objects_) {
      ImGuiTreeNodeFlags nodeFlags =
          ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_FramePadding;

      if (selectedObject_ == obj) {
        nodeFlags |= ImGuiTreeNodeFlags_Selected;
      }

      bool nodeOpen = ImGui::TreeNodeEx(obj->getName().c_str(), nodeFlags);

      if (ImGui::IsItemClicked()) {
        selectedObject_ = obj;
      }

      // Context menu
      if (ImGui::BeginPopupContextItem()) {
        if (ImGui::MenuItem("Delete")) {
          if (selectedObject_ == obj)
            selectedObject_ = nullptr;
          popObject(obj);
        }
        if (ImGui::MenuItem("Duplicate")) {
          // TODO: Duplicate object
        }
        if (ImGui::MenuItem("Rename")) {
          // TODO: Rename object
        }
        ImGui::EndPopup();
      }

      if (nodeOpen) {
        ImGui::TreePop();
      }
    }
    ImGui::TreePop();
  }

  ImGui::End();
}

void ImGuiLayer::RenderInspectorPanel() {
  ImGui::Begin("Inspector", &showInspector_);

  if (selectedObject_) {
    // Object name
    static char nameBuffer[256];
    strcpy(nameBuffer, selectedObject_->getName().c_str());
    if (ImGui::InputText("Name", nameBuffer, sizeof(nameBuffer))) {
      selectedObject_->setName(std::string(nameBuffer));
    }

    ImGui::Separator();

    // Transform component
    if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
      math::vec3 &pos = selectedObject_->getPos();
      math::quat &rot = selectedObject_->getRot();
      math::vec3 rotation = {rot.x, rot.y, rot.z};
      math::vec3 &scale = selectedObject_->getScale();

      ImGui::DragFloat3("Position", math::ptr(pos), 0.1f);
      if (ImGui::DragFloat3("Rotation", math::ptr(rotation), 0.1f)) {
        selectedObject_->setRot(
            {rot.w, rotation.x(), rotation.y(), rotation.z()});
      }
      ImGui::DragFloat3("Scale", math::ptr(scale), 0.1f, 0.01f);
    }

    // Renderer component
    if (ImGui::CollapsingHeader("Mesh Renderer",
                                ImGuiTreeNodeFlags_DefaultOpen)) {
      math::vec3 &color = selectedObject_->getColor();
      ImGui::ColorEdit3("Color", math::ptr(color));
    }

    // Add Component button
    ImGui::Separator();
    if (ImGui::Button("Add Component", ImVec2(-1, 0))) {
      ImGui::OpenPopup("AddComponentPopup");
    }

    if (ImGui::BeginPopup("AddComponentPopup")) {
      if (ImGui::MenuItem("Mesh Filter")) { /* TODO */
      }
      if (ImGui::MenuItem("Collider")) { /* TODO */
      }
      if (ImGui::MenuItem("Rigidbody")) { /* TODO */
      }
      if (ImGui::MenuItem("Script")) { /* TODO */
      }
      ImGui::EndPopup();
    }

  } else {
    ImGui::TextDisabled("No object selected");
  }

  ImGui::End();
}

void ImGuiLayer::RenderProjectPanel() {
  ImGui::Begin("Project", &showProject_);

  // Toolbar
  if (ImGui::Button("Import")) { /* TODO: Import assets */
  }
  ImGui::SameLine();
  if (ImGui::Button("Create")) {
    ImGui::OpenPopup("CreateAssetPopup");
  }

  if (ImGui::BeginPopup("CreateAssetPopup")) {
    if (ImGui::MenuItem("Folder")) { /* TODO */
    }
    if (ImGui::MenuItem("Material")) { /* TODO */
    }
    if (ImGui::MenuItem("Script")) { /* TODO */
    }
    ImGui::EndPopup();
  }

  ImGui::Separator();

  // Asset browser
  static int selectedAsset = -1;

  // Example assets (you'd load these from your project folder)
  const char *assets[] = {"📁 Materials", "📁 Models",    "📁 Textures",
                          "📁 Scripts",   "🎯 shader.vs", "🎯 shader.fs"};

  for (int i = 0; i < IM_ARRAYSIZE(assets); i++) {
    if (ImGui::Selectable(assets[i], selectedAsset == i)) {
      selectedAsset = i;
    }

    if (ImGui::BeginDragDropSource()) {
      ImGui::SetDragDropPayload("ASSET", &i, sizeof(int));
      ImGui::Text("Dragging %s", assets[i]);
      ImGui::EndDragDropSource();
    }
  }

  ImGui::End();
}

// void ImGuiLayer::RenderConsolePanel() {
//   ImGui::Begin("Console", &showConsole_);
//
//   // Console toolbar
//   if (ImGui::Button("Clear")) {
//     consoleMessages_.clear();
//   }
//   ImGui::SameLine();
//
//   static bool showInfo = true, showWarnings = true, showErrors = true;
//   ImGui::Checkbox("Info", &showInfo);
//   ImGui::SameLine();
//   ImGui::Checkbox("Warnings", &showWarnings);
//   ImGui::SameLine();
//   ImGui::Checkbox("Errors", &showErrors);
//
//   ImGui::Separator();
//
//   // Console messages
//   ImGui::BeginChild("ConsoleMessages");
//   for (const auto &msg : consoleMessages_) {
//     ImVec4 color = ImVec4(1, 1, 1, 1);
//     switch (msg.type) {
//     case ConsoleMessageType::Warning:
//       color = ImVec4(1, 1, 0, 1);
//       break;
//     case ConsoleMessageType::Error:
//       color = ImVec4(1, 0, 0, 1);
//       break;
//     }
//
//     ImGui::PushStyleColor(ImGuiCol_Text, color);
//     ImGui::TextWrapped("%s", msg.message.c_str());
//     ImGui::PopStyleColor();
//   }
//   ImGui::EndChild();
//
//   ImGui::End();
// }

void ImGuiLayer::RenderStatsPanel() {
  ImGui::Begin("Stats", &showStats_);

  int i = 0;
  std::for_each(objects_.begin(), objects_.end(),
                [&](Object *obj) { i += obj->getVertices().size(); });

  ImGuiIO &io = ImGui::GetIO();
  ImGui::Text("FPS: %.1f (%.3f ms)", io.Framerate, 1000.0f / io.Framerate);
  ImGui::Text("Objects: %d", (int)objects_.size());
  ImGui::Text("Vertices: %d", i);

  ImGui::Separator();
  ImGui::Text("Camera Position: (%.1f, %.1f, %.1f)", camera_->getPosition().x(),
              camera_->getPosition().y(), camera_->getPosition().z());

  ImGui::End();
}

void ImGuiLayer::RenderSceneViewport() {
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
  viewportSize_ = {imguiViewportSize.x, imguiViewportSize.y};

  // Render viewport
  auto textureID = fbo_->GetColorTextureID();
  ImGui::Image((ImTextureID)textureID, imguiViewportSize, ImVec2(0, 1),
               ImVec2(1, 0));

  // Gizmos
  RenderGizmos();

  // Viewport controls overlay
  RenderViewportControls();

  ImGui::End();
  ImGui::PopStyleVar();
}

// void ImGuiLayer::RenderGameViewport() {
//   ImGui::Begin("Game");
//
//   ImVec2 gameViewportSize = ImGui::GetContentRegionAvail();
//   auto textureID = fbo_->GetColorTextureID();
//   ImGui::Image((ImTextureID)textureID, gameViewportSize, ImVec2(0, 1),
//                ImVec2(1, 0));
//
//   ImGui::End();
// }

void ImGuiLayer::RenderGizmos() {
  if (selectedObject_) {
    ImGuizmo::SetOrthographic(false);
    ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());

    ImVec2 windowPos = ImGui::GetWindowPos();
    ImVec2 windowSize = ImGui::GetWindowSize();
    ImGuizmo::SetRect(windowPos.x, windowPos.y, windowSize.x, windowSize.y);

    const math::mat4 cameraProjection = camera_->getProjectionMatrix();
    const math::mat4 cameraView = camera_->getViewMatrix();
    math::mat4 transform = selectedObject_->getTransform();

    bool wasManipulated =
        ImGuizmo::Manipulate(math::ptr(cameraView), math::ptr(cameraProjection),
                             (ImGuizmo::OPERATION)operationType_,
                             ImGuizmo::LOCAL, math::ptr(transform));

    if (wasManipulated) {
      math::quat previous_quat = selectedObject_->getRot();
      math::vec3 translation, scale;
      math::quat rotation;
      math::decomposeTransform(transform, translation, rotation, scale);

      if (dot(rotation, previous_quat) < 0) {
        rotation =
            math::quat(-rotation.w, -rotation.x, -rotation.y, -rotation.z);
      }

      std::cout << rotation << std::endl;

      selectedObject_->setPos(translation);
      selectedObject_->setScale(scale);
      selectedObject_->setRot(rotation);
    }
  }
}

void ImGuiLayer::RenderViewportControls() {
  ImVec2 windowPos = ImGui::GetWindowPos();
  ImVec2 windowSize = ImGui::GetWindowSize();

  // Gizmo mode buttons (top-left)
  ImGui::SetNextWindowPos(ImVec2(windowPos.x + 10, windowPos.y + 10));
  ImGui::SetNextWindowBgAlpha(0.8f);

  if (ImGui::Begin("GizmoControls", nullptr,
                   ImGuiWindowFlags_NoTitleBar |
                       ImGuiWindowFlags_AlwaysAutoResize |
                       ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(2, 0));

    if (ImGui::Button("T", ImVec2(25, 25)))
      operationType_ = ImGuizmo::TRANSLATE;
    ImGui::SameLine();
    if (ImGui::Button("R", ImVec2(25, 25)))
      operationType_ = ImGuizmo::ROTATE;
    ImGui::SameLine();
    if (ImGui::Button("S", ImVec2(25, 25)))
      operationType_ = ImGuizmo::SCALE;

    ImGui::PopStyleVar();
  }
  ImGui::End();

  // Render mode buttons (top-right)
  ImGui::SetNextWindowPos(
      ImVec2(windowPos.x + windowSize.x - 120, windowPos.y + 10));
  ImGui::SetNextWindowBgAlpha(0.8f);

  if (ImGui::Begin("RenderModeControls", nullptr,
                   ImGuiWindowFlags_NoTitleBar |
                       ImGuiWindowFlags_AlwaysAutoResize |
                       ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(2, 0));

    ImGui::PushStyleColor(ImGuiCol_Button,
                          selectedRenderMode_ == 1
                              ? ImVec4(0.26f, 0.59f, 0.98f, 1.0f)
                              : ImVec4(0.2f, 0.2f, 0.25f, 1.0f));
    if (ImGui::Button("Solid", ImVec2(35, 25)))
      selectedRenderMode_ = 1;
    ImGui::PopStyleColor();

    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button,
                          selectedRenderMode_ == 2
                              ? ImVec4(0.26f, 0.59f, 0.98f, 1.0f)
                              : ImVec4(0.2f, 0.2f, 0.25f, 1.0f));
    if (ImGui::Button("Wire", ImVec2(35, 25)))
      selectedRenderMode_ = 2;
    ImGui::PopStyleColor();

    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button,
                          selectedRenderMode_ == 3
                              ? ImVec4(0.26f, 0.59f, 0.98f, 1.0f)
                              : ImVec4(0.2f, 0.2f, 0.25f, 1.0f));
    if (ImGui::Button("Point", ImVec2(35, 25)))
      selectedRenderMode_ = 3;
    ImGui::PopStyleColor();

    ImGui::PopStyleVar();
  }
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
