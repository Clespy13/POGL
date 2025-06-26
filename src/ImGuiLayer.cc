#include "ImGuiLayer.hh"
#include "Application.hh"

#include "ECS/components.hh"
#include "ECS/core.hh"
#include "ECS/types.hh"
#include "GLFW/glfw3.h"
#include "ImGuiFileDialog.h"
#include "ImGuizmo/ImGuizmo.h"
#include "Object.hh"
#include "ObjectReader.hh"
#include "Renderer/Camera.hh"
#include "Renderer/FrameBuffer.hh"
#include "Renderer/Renderer.hh"
#include "Renderer/Shader.hh"
#include "math/Math.hh"
#include "math/Vector.hh"
#include <algorithm>

#include <imgui.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#include <iostream>
#include <iterator>

Shader *a = nullptr;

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

  entityManager_ = std::make_unique<entity::EntityManager>();
  componentManager_ = std::make_unique<entity::ComponentManager>();
  systemManager_ = std::make_unique<entity::SystemManager>();

  registerComponents();
  setupSystems();
  a = new Shader("assets/shader.vs", "assets/shader.fs");
}

void ImGuiLayer::registerComponents() {
  componentManager_->RegisterComponent<entity::TransformComponent>();
  componentManager_->RegisterComponent<entity::RenderableComponent>();
  componentManager_->RegisterComponent<entity::MeshComponent>();
  componentManager_->RegisterComponent<entity::MaterialComponent>();
  componentManager_->RegisterComponent<entity::IDComponent>();
  componentManager_->RegisterComponent<entity::TagComponent>();
  componentManager_->RegisterComponent<entity::LightComponent>();
  componentManager_->RegisterComponent<entity::HierarchyComponent>();
}

void ImGuiLayer::setupSystems() {
  transformSystem_ = systemManager_->RegisterSystem<entity::TransformSystem>(
      componentManager_.get());
  renderSystem_ = systemManager_->RegisterSystem<entity::RenderSystem>(
      componentManager_.get());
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
  glEnable(GL_CULL_FACE);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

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

  // unsigned int lightDir =
  //     glGetUniformLocation(shader_->getID(), "lightDirection");
  // glUniform3f(lightDir, -1, -1, -1);

  // unsigned int lightColor =
  //     glGetUniformLocation(shader_->getID(), "lightColor");
  // glUniform3f(lightColor, 1, 1, 1);

  // Render objects
  systemManager_->UpdateAllSystems(1.0f, camera_);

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
    hoveredEntity_ = pixelData == -1 ? 0 : entity::Entity(pixelData);
  }

  bool validation =
      viewportHovered_ && !ImGuizmo::IsOver() && !ImGuizmo::IsUsing();

  if (ImGui::IsMouseClicked(0) && validation) {
    selectedEntity_ = hoveredEntity_;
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
      if (ImGui::MenuItem("Exit", "Alt+F4")) {
        glfwSetWindowShouldClose(Application::getInstance()->getNativeWindow(),
                                 true);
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
      if (ImGui::MenuItem("Create Empty")) {
        CreateEntity();
      }
      ImGui::Separator();
      if (ImGui::BeginMenu("3D Object")) {
        if (ImGui::MenuItem("Cube")) {
          entity::Entity entity = CreateEntity();

          componentManager_->getComponent<entity::TagComponent>(entity).tag =
              GenerateUniqueName("Cube");

          componentManager_->AddComponent(entity,
                                          entity::RenderableComponent());
          entity::MeshComponent mesh =
              entity::MeshComponent(Renderer::DrawCube(2));
          componentManager_->AddComponent(entity, mesh);

          entity::MaterialComponent mat = entity::MaterialComponent();
          mat.shader = a;
          componentManager_->AddComponent(entity, mat);

          transformSystem_->entities.insert(entity);
          renderSystem_->entities.insert(entity);
        }
        if (ImGui::MenuItem("Sphere")) {
          entity::Entity entity = CreateEntity();

          componentManager_->getComponent<entity::TagComponent>(entity).tag =
              GenerateUniqueName("Sphere");

          componentManager_->AddComponent(entity,
                                          entity::RenderableComponent());
          entity::MeshComponent mesh =
              entity::MeshComponent(Renderer::DrawSphere(2, 32, 32));
          componentManager_->AddComponent(entity, mesh);

          entity::MaterialComponent mat = entity::MaterialComponent();
          mat.shader = a; // new Shader("assets/shader.vs", "assets/shader.fs");
          componentManager_->AddComponent(entity, mat);

          transformSystem_->entities.insert(entity);
          renderSystem_->entities.insert(entity);
        }
        if (ImGui::MenuItem("Cylinder")) {
          entity::Entity entity = CreateEntity();

          componentManager_->getComponent<entity::TagComponent>(entity).tag =
              GenerateUniqueName("Cylinder");

          componentManager_->AddComponent(entity,
                                          entity::RenderableComponent());
          entity::MeshComponent mesh =
              entity::MeshComponent(Renderer::DrawCylinder(5, 2, 20));
          componentManager_->AddComponent(entity, mesh);

          entity::MaterialComponent mat = entity::MaterialComponent();
          mat.shader = a; // new Shader("assets/shader.vs", "assets/shader.fs");
          componentManager_->AddComponent(entity, mat);

          transformSystem_->entities.insert(entity);
          renderSystem_->entities.insert(entity);
        }
        if (ImGui::MenuItem("Plane")) {
          entity::Entity entity = CreateEntity();

          componentManager_->getComponent<entity::TagComponent>(entity).tag =
              GenerateUniqueName("Plane");

          componentManager_->AddComponent(entity,
                                          entity::RenderableComponent());
          entity::MeshComponent mesh =
              entity::MeshComponent(Renderer::DrawPlane(2, 2));
          componentManager_->AddComponent(entity, mesh);

          entity::MaterialComponent mat = entity::MaterialComponent();
          mat.shader = a; // new Shader("assets/shader.vs", "assets/shader.fs");
          componentManager_->AddComponent(entity, mat);

          transformSystem_->entities.insert(entity);
          renderSystem_->entities.insert(entity);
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

    if (ImGui::Button(isPlayMode_ ? "Stop" : "Play", ImVec2(50, 0))) {
      isPlayMode_ = !isPlayMode_;
    }
    ImGui::PopStyleColor();

    ImGui::SameLine();
    if (ImGui::Button("Pause", ImVec2(50, 0))) {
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
  ImGui::DockSpace(dockspaceId, ImVec2(0.0f, 0.0f),
                   ImGuiDockNodeFlags_PassthruCentralNode);

  ImGui::End();
}

// void ImGuiLayer::RenderHierarchyPanel() {
//   ImGui::Begin("Hierarchy", &showHierarchy_);
//
//   // Search bar
//   static char searchBuffer[256] = "";
//   ImGui::SetNextItemWidth(-1);
//   ImGui::InputTextWithHint("##search", "Search...", searchBuffer,
//                            sizeof(searchBuffer));
//
//   ImGui::Separator();
//
//   if (ImGui::TreeNodeEx("Scene", ImGuiTreeNodeFlags_DefaultOpen |
//                                      ImGuiTreeNodeFlags_FramePadding)) {
//     auto system = systemManager_->GetSystem<entity::TransformSystem>();
//     for (auto entity : system->entities) {
//       ImGuiTreeNodeFlags nodeFlags =
//           ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_FramePadding;
//
//       if (selectedEntity_ == entity) {
//         nodeFlags |= ImGuiTreeNodeFlags_Selected;
//       }
//
//       auto tag =
//       componentManager_->getComponent<entity::TagComponent>(entity); bool
//       nodeOpen = ImGui::TreeNodeEx(tag.tag.c_str(), nodeFlags);
//
//       if (ImGui::IsItemClicked()) {
//         selectedEntity_ = entity;
//       }
//
//       if (ImGui::BeginPopupContextItem("##Item")) {
//         if (ImGui::MenuItem("Delete")) {
//           if (selectedEntity_ == entity)
//             selectedEntity_ = -1;
//           DeleteEntity(entity);
//         }
//         if (ImGui::MenuItem("Duplicate")) {
//           auto ent = duplicateEntity(selectedEntity_);
//           transformSystem_->entities.insert(ent);
//           renderSystem_->entities.insert(ent);
//         }
//         ImGui::EndPopup();
//       }
//
//       if (nodeOpen) {
//         ImGui::TreePop();
//       }
//     }
//     ImGui::TreePop();
//   }
//
//   ImGui::End();
// }

void ImGuiLayer::RenderHierarchyPanel() {
  ImGui::Begin("Hierarchy", &showHierarchy_);

  // Search bar
  static char searchBuffer[256] = "";
  ImGui::SetNextItemWidth(-1);
  ImGui::InputTextWithHint("##search", "Search...", searchBuffer,
                           sizeof(searchBuffer));
  ImGui::Separator();

  if (ImGui::TreeNodeEx("Scene", ImGuiTreeNodeFlags_DefaultOpen |
                                     ImGuiTreeNodeFlags_FramePadding)) {

    auto system = systemManager_->GetSystem<entity::TransformSystem>();

    for (auto entity : system->entities) {
      auto hierarchy =
          componentManager_->getComponent<entity::HierarchyComponent>(entity);
      if (hierarchy.parent == UINT32_MAX) { // Root entity
        RenderEntityNode(entity, 0);
      }
    }

    if (ImGui::BeginDragDropTarget()) {
      if (const ImGuiPayload *payload =
              ImGui::AcceptDragDropPayload("ENTITY_DRAG")) {
        entity::Entity draggedEntity = *(entity::Entity *)payload->Data;
        SetEntityParent(draggedEntity, UINT32_MAX); // Make it root
      }
      ImGui::EndDragDropTarget();
    }

    ImGui::TreePop();
  }
  ImGui::End();
}

void ImGuiLayer::MarkChildrenDirty(entity::Entity entity) {
  auto hierarchy =
      componentManager_->getComponent<entity::HierarchyComponent>(entity);

  for (entity::Entity child : hierarchy.children) {
    auto &childTransform =
        componentManager_->getComponent<entity::TransformComponent>(child);
    childTransform.isDirty = true;

    MarkChildrenDirty(child);
  }
}

void ImGuiLayer::RenderInspectorPanel() {
  ImGui::Begin("Inspector", &showInspector_);

  if (selectedEntity_) {
    static char nameBuffer[256];
    auto &tag =
        componentManager_->getComponent<entity::TagComponent>(selectedEntity_);
    strcpy(nameBuffer, tag.tag.c_str());
    if (ImGui::InputText("Name", nameBuffer, sizeof(nameBuffer))) {
      tag.tag = std::string(nameBuffer);
    }

    ImGui::Separator();

    if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
      auto &transform =
          componentManager_->getComponent<entity::TransformComponent>(
              selectedEntity_);
      math::vec3 &pos = transform.position;
      math::quat &rot = transform.rotation;
      math::vec3 rotation = {rot.x, rot.y, rot.z};
      math::vec3 &scale = transform.scale;

      auto hierarchy =
          componentManager_->getComponent<entity::HierarchyComponent>(
              selectedEntity_);

      if (ImGui::DragFloat3("Position", math::ptr(pos), 0.1f)) {
        transform.isDirty = true;
        MarkChildrenDirty(selectedEntity_);
      }
      if (ImGui::DragFloat3("Rotation", math::ptr(rotation), 0.1f)) {
        transform.isDirty = true;
        transform.rotation = {rot.w, rotation.x(), rotation.y(), rotation.z()};
        MarkChildrenDirty(selectedEntity_);
      }
      if (ImGui::DragFloat3("Scale", math::ptr(scale), 0.1f, 0.01f)) {
        transform.isDirty = true;
        MarkChildrenDirty(selectedEntity_);
      }
    }

    if (componentManager_->HasComponent<entity::MaterialComponent>(selectedEntity_) && ImGui::CollapsingHeader("Material", ImGuiTreeNodeFlags_DefaultOpen)) {
      auto &material =
          componentManager_->getComponent<entity::MaterialComponent>(
              selectedEntity_);

      math::vec3 &ambient = material.ambient;
      math::vec3 &diffuse = material.diffuse;
      math::vec3 &specular = material.specular;
      math::vec3 &emissive = material.emissive;

      float &shininess = material.shininess;
      float &alpha = material.alpha;

      ImGui::ColorEdit3("Ambient", math::ptr(ambient));
      ImGui::ColorEdit3("Diffuse", math::ptr(diffuse));
      ImGui::ColorEdit3("Specular", math::ptr(specular));
      ImGui::ColorEdit3("Emissive", math::ptr(emissive));

      ImGui::DragFloat("Shininess", &shininess, 0.1f);
      ImGui::DragFloat("Alpha", &alpha, 0.1f, 0, 1);
    }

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

  if (ImGui::Button("Import")) {
    IGFD::FileDialogConfig config;
    config.path = ".";
    ImGuiFileDialog::Instance()->OpenDialog("ChooseFileDlgKey", "Choose File",
                                            ".obj,.json,.txt", config);
  }

  if (ImGuiFileDialog::Instance()->Display("ChooseFileDlgKey")) {
    if (ImGuiFileDialog::Instance()->IsOk()) {
      std::string filePathName = ImGuiFileDialog::Instance()->GetFilePathName();
      try {
        std::tuple<std::string, std::vector<Vertex>, entity::MaterialComponent>
            data = ObjectReader::readObject(filePathName.c_str());

        entity::Entity entity = CreateEntity();
        componentManager_->getComponent<entity::TagComponent>(entity).tag =
            GenerateUniqueName(std::get<std::string>(data));

        componentManager_->AddComponent(entity, entity::RenderableComponent());
        componentManager_->AddComponent(
            entity, entity::MeshComponent(std::get<std::vector<Vertex>>(data)));

        entity::MaterialComponent mat =
            std::get<entity::MaterialComponent>(data);
        mat.shader = a;
        componentManager_->AddComponent(entity, mat);
        a->Use();

        // FIXME TEMPORARY
        unsigned int viewPos = glGetUniformLocation(a->getID(), "viewPos");
        glUniformMatrix3fv(viewPos, 1, GL_FALSE,
                           math::ptr(camera_->getPosition()));

        transformSystem_->entities.insert(entity);
        renderSystem_->entities.insert(entity);
      } catch (std::runtime_error &e) {
        ImGui::Text("Error: %s", e.what());
      }
    }
    ImGuiFileDialog::Instance()->Close();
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
  auto ents = renderSystem_->entities;
  std::for_each(ents.begin(), ents.end(), [&](entity::Entity ent) {
    i += componentManager_->getComponent<entity::MeshComponent>(ent)
             .vertices.size();
  });

  ImGuiIO &io = ImGui::GetIO();
  ImGui::Text("FPS: %.1f (%.3f ms)", io.Framerate, 1000.0f / io.Framerate);
  ImGui::Text("Objects: %d", entityManager_->getLivingEntityCount());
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

  auto textureID = fbo_->GetColorTextureID();
  ImGui::Image((ImTextureID)textureID, imguiViewportSize, ImVec2(0, 1),
               ImVec2(1, 0));

  RenderGizmos();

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
  if (!selectedEntity_)
    return;

  ImGuizmo::SetOrthographic(false);
  ImGuizmo::SetDrawlist(ImGui::GetWindowDrawList());
  ImVec2 windowPos = ImGui::GetWindowPos();
  ImVec2 windowSize = ImGui::GetWindowSize();
  ImGuizmo::SetRect(windowPos.x, windowPos.y, windowSize.x, windowSize.y);

  const math::mat4 cameraProjection = camera_->getProjectionMatrix();
  const math::mat4 cameraView = camera_->getViewMatrix();

  auto &transformComp =
      componentManager_->getComponent<entity::TransformComponent>(
          selectedEntity_);

  math::mat4 localMatrix = GetLocalMatrix(selectedEntity_);

  bool wasManipulated =
      ImGuizmo::Manipulate(math::ptr(cameraView), math::ptr(cameraProjection),
                           (ImGuizmo::OPERATION)operationType_, ImGuizmo::LOCAL,
                           math::ptr(localMatrix));

  if (wasManipulated) {

    math::vec3 translation, scale, rotation;
    math::decomposeTransform(localMatrix, translation, rotation, scale);

    transformComp.position = translation;
    transformComp.scale = scale;

    math::vec3 eulerRad =
        math::vec3(math::radians(rotation[0]), math::radians(rotation[1]),
                   math::radians(rotation[2]));
    transformComp.rotation = math::EulerToQuaternion(eulerRad);

    transformComp.isDirty = true;

    MarkChildrenDirty(selectedEntity_);
  }
}

math::mat4 ImGuiLayer::GetLocalMatrix(entity::Entity entity) {
  auto &transformComp =
      componentManager_->getComponent<entity::TransformComponent>(entity);

  math::mat4 localMatrix = math::mat4(1.0f);
  localMatrix = math::translate(localMatrix, transformComp.position);
  localMatrix = localMatrix * math::toMat4(transformComp.rotation);
  localMatrix = math::scale(localMatrix, transformComp.scale);

  return localMatrix;
}

void ImGuiLayer::RenderViewportControls() {
  ImVec2 windowPos = ImGui::GetWindowPos();
  ImVec2 windowSize = ImGui::GetWindowSize();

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

  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

  if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
    GLFWwindow *backup_current_context = glfwGetCurrentContext();
    ImGui::UpdatePlatformWindows();
    ImGui::RenderPlatformWindowsDefault();
    glfwMakeContextCurrent(backup_current_context);
  }
}

void ImGuiLayer::RenderEntityNode(entity::Entity entity, int depth) {
  auto tag = componentManager_->getComponent<entity::TagComponent>(entity);
  auto hierarchy =
      componentManager_->getComponent<entity::HierarchyComponent>(entity);

  ImGuiTreeNodeFlags nodeFlags = ImGuiTreeNodeFlags_FramePadding;

  if (hierarchy.children.empty()) {
    nodeFlags |= ImGuiTreeNodeFlags_Leaf;
  } else {
    nodeFlags |= ImGuiTreeNodeFlags_DefaultOpen;
  }

  if (selectedEntity_ == entity) {
    nodeFlags |= ImGuiTreeNodeFlags_Selected;
  }

  ImGui::PushID(entity);

  bool nodeOpen = ImGui::TreeNodeEx(tag.tag.c_str(), nodeFlags);

  if (ImGui::IsItemClicked()) {
    selectedEntity_ = entity;
  }

  if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) {
    ImGui::SetDragDropPayload("ENTITY_DRAG", &entity, sizeof(entity::Entity));
    ImGui::Text("Moving: %s", tag.tag.c_str());
    ImGui::EndDragDropSource();
  }

  if (ImGui::BeginDragDropTarget()) {
    if (const ImGuiPayload *payload =
            ImGui::AcceptDragDropPayload("ENTITY_DRAG")) {
      entity::Entity draggedEntity = *(entity::Entity *)payload->Data;

      if (draggedEntity != entity && !IsEntityChildOf(draggedEntity, entity)) {
        SetEntityParent(draggedEntity, entity);
      }
    }
    ImGui::EndDragDropTarget();
  }

  if (ImGui::BeginPopupContextItem("##Item")) {
    if (ImGui::MenuItem("Delete")) {
      if (selectedEntity_ == entity)
        selectedEntity_ = 0;
      DeleteEntity(entity);
    }
    if (ImGui::MenuItem("Duplicate")) {
      auto ent = duplicateEntity(entity);
      transformSystem_->entities.insert(ent);
      renderSystem_->entities.insert(ent);

      if (hierarchy.parent != UINT32_MAX) {
        SetEntityParent(ent, hierarchy.parent);
      }
    }
    if (ImGui::MenuItem("Unparent") && hierarchy.parent != UINT32_MAX) {
      SetEntityParent(entity, UINT32_MAX);
    }
    ImGui::EndPopup();
  }

  if (nodeOpen) {
    for (entity::Entity child : hierarchy.children) {
      RenderEntityNode(child, depth + 1);
    }
    ImGui::TreePop();
  }

  ImGui::PopID();
}

void ImGuiLayer::SetEntityParent(entity::Entity child,
                                 entity::Entity newParent) {
  auto &childHierarchy =
      componentManager_->getComponent<entity::HierarchyComponent>(child);

  if (childHierarchy.parent != UINT32_MAX) {
    auto &oldParentHierarchy =
        componentManager_->getComponent<entity::HierarchyComponent>(
            childHierarchy.parent);
    oldParentHierarchy.RemoveChild(child);
  }

  childHierarchy.parent = newParent;

  if (newParent != UINT32_MAX) {
    auto &newParentHierarchy =
        componentManager_->getComponent<entity::HierarchyComponent>(newParent);
    newParentHierarchy.AddChild(child);
  }
}

bool ImGuiLayer::IsEntityChildOf(entity::Entity potential_child,
                                 entity::Entity potential_parent) {
  auto &hierarchy = componentManager_->getComponent<entity::HierarchyComponent>(
      potential_child);
  entity::Entity current = hierarchy.parent;

  while (current != UINT32_MAX) {
    if (current == potential_parent) {
      return true;
    }
    auto &currentHierarchy =
        componentManager_->getComponent<entity::HierarchyComponent>(current);
    current = currentHierarchy.parent;
  }

  return false;
}
