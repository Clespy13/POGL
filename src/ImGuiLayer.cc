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
#include "SceneManager.hh"
#include <algorithm>

#include <imgui.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#include <iostream>
#include <iterator>


ImGuiLayer::ImGuiLayer() {
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
  io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

  ImGui_ImplGlfw_InitForOpenGL(Application::getInstance()->getNativeWindow(),
                               true);
  ImGui_ImplOpenGL3_Init("#version 410");

  // Initialize editor state
  selectedRenderMode_ = 1; // Solid by default
  operationType_ = ImGuizmo::TRANSLATE;
  isPlayMode_ = false;
  showStats_ = true;
  showInspector_ = true;
  showHierarchy_ = true;
  showProject_ = true;

  entityManager_ = std::make_shared<entity::EntityManager>();
  componentManager_ = std::make_shared<entity::ComponentManager>();
  systemManager_ = std::make_shared<entity::SystemManager>();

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
  componentManager_->RegisterComponent<entity::TextureComponent>();
}

void ImGuiLayer::setupSystems() {
  transformSystem_ = systemManager_->RegisterSystem<entity::TransformSystem>(
      componentManager_.get());
  renderSystem_ = systemManager_->RegisterSystem<entity::RenderSystem>(
      componentManager_.get());
  lightSystem_ = systemManager_->RegisterSystem<entity::LightSystem>(
      componentManager_.get());

  renderSystem_->SetLightSystem(lightSystem_.get());
  lightSystem_->SetImGuiLayer(this);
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
  if (showStats_)
    RenderStatsPanel();

  RenderSceneViewport();
}

void ImGuiLayer::RenderMainMenuBar() {
  if (ImGui::BeginMainMenuBar()) {
    if (ImGui::BeginMenu("File")) {
      if (ImGui::MenuItem("New Scene", "Ctrl+N")) {
        SceneManager::NewScene(this);
      }
      if (ImGui::MenuItem("Open Scene", "Ctrl+O")) {
        IGFD::FileDialogConfig config;
        config.path = ".";
        ImGuiFileDialog::Instance()->OpenDialog(
            "OpenScene", "Open Scene", ".pogl", config);
      }
      if (ImGui::MenuItem("Save Scene", "Ctrl+S")) { 
        IGFD::FileDialogConfig config;
        config.path = ".";
        ImGuiFileDialog::Instance()->OpenDialog(
            "SaveScene", "Save Scene", ".pogl", config);
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Exit", "Alt+F4")) {
        glfwSetWindowShouldClose(Application::getInstance()->getNativeWindow(),
                                 true);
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
        if (ImGui::MenuItem("Directional Light")) {
          entity::Entity lightEntity = CreateDirectionalLight(
              math::vec3(1.0f, 1.0f, 1.0f),
              1.0f);
          componentManager_->getComponent<entity::TagComponent>(lightEntity)
              .tag = GenerateUniqueName("Directional Light");
          transformSystem_->entities.insert(lightEntity);
          lightSystem_->entities.insert(lightEntity);
        }
        if (ImGui::MenuItem("Point Light")) {
          entity::Entity lightEntity = CreatePointLight(
              math::vec3(1.0f, 1.0f, 1.0f),
              1.0f, 10.0f);
          componentManager_->getComponent<entity::TagComponent>(lightEntity)
              .tag = GenerateUniqueName("Point Light");
          transformSystem_->entities.insert(lightEntity);
          lightSystem_->entities.insert(lightEntity);
        }
        if (ImGui::MenuItem("Spot Light")) {
          entity::Entity lightEntity = CreateSpotLight(math::vec3(1.0f, 1.0f, 1.0f),
              1.0f, 10.0f);
          componentManager_->getComponent<entity::TagComponent>(lightEntity)
              .tag = GenerateUniqueName("Spot Light");
          transformSystem_->entities.insert(lightEntity);
          lightSystem_->entities.insert(lightEntity);
        }
        ImGui::EndMenu();
      }
      ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Window")) {
      ImGui::MenuItem("Hierarchy", nullptr, &showHierarchy_);
      ImGui::MenuItem("Inspector", nullptr, &showInspector_);
      ImGui::MenuItem("Project", nullptr, &showProject_);
      ImGui::MenuItem("Stats", nullptr, &showStats_);
      ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Help"))
    {
      if (ImGui::MenuItem("Debug")) {
        debug = !debug;
      }
      ImGui::EndMenu();

    }

    ImGui::EndMainMenuBar();
  }

  if (ImGuiFileDialog::Instance()->Display("SaveScene")) {
    if (ImGuiFileDialog::Instance()->IsOk()) {
      std::string filePath =
          ImGuiFileDialog::Instance()->GetFilePathName();
      SceneManager::SaveScene(filePath, this);
      ImGuiFileDialog::Instance()->Close();
    } else {
      ImGuiFileDialog::Instance()->Close();
    }
  }
  if (ImGuiFileDialog::Instance()->Display("OpenScene")) {
    if (ImGuiFileDialog::Instance()->IsOk()) {
      std::string filePath =
          ImGuiFileDialog::Instance()->GetFilePathName();
      SceneManager::LoadScene(filePath, this);
      ImGuiFileDialog::Instance()->Close();
    } else {
      ImGuiFileDialog::Instance()->Close();
    }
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

void ImGuiLayer::RenderHierarchyPanel() {
  ImGui::Begin("Hierarchy", &showHierarchy_);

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

    if (componentManager_->HasComponent<entity::MeshComponent>(selectedEntity_) &&
        ImGui::CollapsingHeader("Mesh", ImGuiTreeNodeFlags_DefaultOpen)) {
      auto &mesh =
          componentManager_->getComponent<entity::MeshComponent>(selectedEntity_);

      ImGui::Text("Vertices: %zu", mesh.vertices.size());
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

    if (componentManager_->HasComponent<entity::TextureComponent>(selectedEntity_) && ImGui::CollapsingHeader("Texture", ImGuiTreeNodeFlags_DefaultOpen)) {
      auto &texture =
          componentManager_->getComponent<entity::TextureComponent>(
              selectedEntity_);

      if (texture.texture) {
        ImGui::Text("Texture: %s", texture.filePath.stem().c_str());
        ImGui::SameLine();
        ImGui::Image(texture.texture->getID(),
                     ImVec2(25, 25));
      } else {
        ImGui::Text("No texture loaded");
      }

      if (ImGui::Button("Load Texture")) {
        IGFD::FileDialogConfig config;
        config.path = ".";
        ImGuiFileDialog::Instance()->OpenDialog("ChooseTextureDlgKey",
                                                "Choose Texture", ".png,.jpg",
                                                config);
      }

      if (ImGuiFileDialog::Instance()->Display("ChooseTextureDlgKey")) {
        if (ImGuiFileDialog::Instance()->IsOk()) {
          std::string filePathName =
              ImGuiFileDialog::Instance()->GetFilePathName();
          try {
            texture.LoadTexture(filePathName.c_str());
          } catch (std::runtime_error &e) {
            ImGui::Text("Error: %s", e.what());
          }
        }
        ImGuiFileDialog::Instance()->Close();
      }
    }

    if (componentManager_->HasComponent<entity::LightComponent>(selectedEntity_) && ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen)) {
      auto &light =
          componentManager_->getComponent<entity::LightComponent>(
              selectedEntity_);

      const char *lightTypes[] = {"Directional", "Point", "Spot"};
      const char *currentLightType = lightTypes[light.type];
      if (ImGui::BeginCombo("Light Type", currentLightType)) {
        for (int i = 0; i < 3; i++) {
          bool isSelected = (currentLightType == lightTypes[i]);
          if (ImGui::Selectable(lightTypes[i], isSelected)) {
            light.type = (entity::LightType)i;
            light.isDirty = true;
          }
          if (isSelected) {
            ImGui::SetItemDefaultFocus();
          }
        }
        ImGui::EndCombo();
      }

      ImGui::ColorEdit3("Color", math::ptr(light.color));
      ImGui::DragFloat("Intensity", &light.intensity, 0.1f, 0.0f, 100.0f);

      ImGui::DragFloat("Constant", &light.constant, 0.01f, 0.0f, 10.0f);
      ImGui::DragFloat("Linear", &light.linear, 0.01f, 0.0f, 10.0f);
      ImGui::DragFloat("Quadratic", &light.quadratic, 0.01f, 0.0f, 10.0f);
      ImGui::DragFloat("CutOff", &light.cutOff, 0.1f, 0.0f, 90.0f);
      ImGui::DragFloat("Outer CutOff", &light.outerCutOff, 0.1f, 0.0f,
                       90.0f);
    }

    ImGui::Separator();
    if (ImGui::Button("Add Component", ImVec2(-1, 0))) {
      ImGui::OpenPopup("AddComponentPopup");
    }

    if (ImGui::BeginPopup("AddComponentPopup")) {
      if (ImGui::MenuItem("Mesh")) {
        if (componentManager_->HasComponent<entity::MeshComponent>(selectedEntity_)) {
          ImGui::Text("Mesh component already exists");
        } 
        else {  
          componentManager_->AddComponent(selectedEntity_, entity::RenderableComponent());
          componentManager_->AddComponent(
              selectedEntity_, entity::MeshComponent(Renderer::DrawCube(1)));

          entity::MaterialComponent mat = entity::MaterialComponent();
          mat.shader = a;
          componentManager_->AddComponent(selectedEntity_, mat);

          renderSystem_->entities.insert(selectedEntity_);
        }
      }
      if (ImGui::MenuItem("Texture")) {
        if (componentManager_->HasComponent<entity::TextureComponent>(selectedEntity_)) {
          ImGui::Text("Texture component already exists");
        } else {
          componentManager_->AddComponent(selectedEntity_,
                                          entity::TextureComponent());
        }
      }
      if (ImGui::MenuItem("Light")) {
        if (componentManager_->HasComponent<entity::LightComponent>(selectedEntity_)) {
          ImGui::Text("Light component already exists");
        } else {
          componentManager_->AddComponent(selectedEntity_,
                                          entity::LightComponent());
          lightSystem_->entities.insert(selectedEntity_);
        }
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

void ImGuiLayer::RenderStatsPanel() {
  ImGui::Begin("Stats", &showStats_);

  int i = 0;
  auto ents = renderSystem_->entities;
  std::for_each(ents.begin(), ents.end(), [&](entity::Entity ent) {
    if (componentManager_->HasComponent<entity::MeshComponent>(ent))
      i += componentManager_->getComponent<entity::MeshComponent>(ent)
              .vertices.size();
  });

  ImGuiIO &io = ImGui::GetIO();
  // cacluclate FPS glfw
  ImGui::Text("OPENGL FPS: %.1f (%.3f ms)",
              glfwGetTime() > 0.0f ? 1.0f / glfwGetTime() : 0.0f,
              glfwGetTime() * 1000.0f);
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
