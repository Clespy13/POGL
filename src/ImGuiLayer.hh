#pragma once

#include "ECS/components.hh"
#include "ECS/types.hh"
#include "Layer.hh"
#include "Object.hh"
#include "Renderer/Camera.hh"
#include "Renderer/FrameBuffer.hh"
#include "Renderer/Renderer.hh"
#include "Renderer/Shader.hh"
#include "SceneManager.hh"

#include <memory>
#include <string>

class ImGuiLayer : public Layer {
public:
  ImGuiLayer();
  ~ImGuiLayer();

  virtual void OnAttach() override;
  virtual void OnUpdate() override;
  virtual void OnImGuiRender() override;

  static void Begin();
  static void End();

  inline Camera *getMainCamera() const { return camera_; }

  inline std::string GenerateUniqueName(const std::string name) {
    std::string res = name;
    auto ents = transformSystem_->entities;
    for (auto it = ents.rbegin(); it != ents.rend(); it++) {
      auto entTag = componentManager_->getComponent<entity::TagComponent>(*it);
      int i = std::distance(ents.rbegin(), it);
      if (entTag.tag == name) {
        res = name + " (" + std::to_string(i) + ")";
        break;
      }
    }

    return res;
  }

  inline entity::Entity CreateEntity() {
    entity::Entity created = entityManager_->createEntity();
    componentManager_->AddComponent(created, entity::IDComponent());
    componentManager_->AddComponent(
        created, entity::TagComponent(GenerateUniqueName("Empty")));
    componentManager_->AddComponent(created, entity::TransformComponent());
    componentManager_->AddComponent(created, entity::HierarchyComponent());
    transformSystem_->entities.insert(created);
    return created;
  }

  inline void DeleteEntity(entity::Entity entity) {
    transformSystem_->entities.erase(entity);
    if (componentManager_->HasComponent<entity::RenderableComponent>(entity))
      renderSystem_->entities.erase(entity);
    if (componentManager_->HasComponent<entity::LightComponent>(entity))
      lightSystem_->entities.erase(entity);

    entityManager_->DestroyEntity(entity);
  }

  static void ScrollCallback(GLFWwindow *window, double xoffset,
                             double yoffset);


  entity::EntityManager& getEntityManager() const {
    return *entityManager_;
  }

  entity::ComponentManager* getComponentManager() const {
    return componentManager_.get();
  }

  entity::SystemManager& getSystemManager() const {
    return *systemManager_;
  }

  entity::TransformSystem& getTransformSystem() const {
    return *transformSystem_;
  }

  entity::RenderSystem& getRenderSystem() const {
    return *renderSystem_;
  }

  entity::LightSystem& getLightSystem() const {
    return *lightSystem_;
  }

  Shader* getShader() const {
    return a;
  }

  void registerComponents();
  void setupSystems();

  bool debug = false;

private:
  void RenderEntityNode(entity::Entity entity, int depth);
  void SetEntityParent(entity::Entity child, entity::Entity newParent);
  bool IsEntityChildOf(entity::Entity potential_child,
                       entity::Entity potential_parent);

  void MarkChildrenDirty(entity::Entity entity);
  math::mat4 GetLocalMatrix(entity::Entity entity);

protected:
  std::shared_ptr<entity::EntityManager> entityManager_;
  std::shared_ptr<entity::ComponentManager> componentManager_;
  std::shared_ptr<entity::SystemManager> systemManager_;

  std::shared_ptr<entity::TransformSystem> transformSystem_;
  std::shared_ptr<entity::RenderSystem> renderSystem_;
  std::shared_ptr<entity::LightSystem> lightSystem_;

  bool show_demo_window = true;

  bool viewportHovered_ = false;
  bool guizmoHovered_ = false;
  entity::Entity hoveredEntity_ = 0;
  entity::Entity selectedEntity_ = 0;

  math::vec2 viewportSize_ = {0, 0};
  math::vec2 viewportBounds_[2];

  Camera *camera_;

  FrameBuffer *fbo_;
  Shader *shader_;
  Shader *a = nullptr;

private:
  void HandleViewportInput();
  void RenderMainMenuBar();
  void SetupDockspace();
  void RenderHierarchyPanel();
  void RenderInspectorPanel();
  void RenderProjectPanel();
  void RenderStatsPanel();
  void RenderSceneViewport();
  void RenderGameViewport();
  void RenderGizmos();
  void RenderViewportControls();

  int operationType_ = -1;
  int selectedRenderMode_ = 1;

  void SetupModernStyle();
  void RenderModeButtons(ImVec2 viewportOffset, ImVec2 viewportWindowSize);
  void StyledSeparator(const char *label = nullptr);

private:
  bool isPlayMode_ = false;
  bool showStats_ = true;
  bool showInspector_ = true;
  bool showHierarchy_ = true;
  bool showProject_ = true;

private:
  entity::Entity duplicateEntity(entity::Entity sourceEntity) {
    // FIXME: TO FIX some flickering happening
    entity::EntityComponents sourceComponents =
        componentManager_->getComponents(sourceEntity);

    entity::Entity newEntity = entityManager_->createEntity();

    if (sourceComponents.transform.has_value())
      componentManager_->AddComponent(newEntity,
                                      sourceComponents.transform.value());

    if (sourceComponents.renderable.has_value())
      componentManager_->AddComponent(newEntity,
                                      sourceComponents.renderable.value());

    if (sourceComponents.mesh.has_value()) {
      entity::MeshComponent meshCopy = sourceComponents.mesh.value();
      meshCopy.vertices.clear();
      meshCopy.vertices.reserve(sourceComponents.mesh->vertices.size());
      for (const auto &vertex : sourceComponents.mesh->vertices) {
        meshCopy.vertices.push_back(vertex);
      }
      meshCopy.vao = nullptr;
      meshCopy.vbo = nullptr;
      meshCopy.isDirty = true;
      componentManager_->AddComponent(newEntity, meshCopy);
    }

    if (sourceComponents.material.has_value())
      componentManager_->AddComponent(newEntity,
                                      sourceComponents.material.value());

    if (sourceComponents.id.has_value())
      componentManager_->AddComponent(newEntity, entity::IDComponent());

    if (sourceComponents.tag.has_value()) {
      entity::TagComponent tag = sourceComponents.tag.value();
      tag.tag = GenerateUniqueName(tag.tag);
      componentManager_->AddComponent(newEntity, tag);
    }

    if (sourceComponents.light.has_value())
      componentManager_->AddComponent(newEntity,
                                      sourceComponents.light.value());

    if (sourceComponents.hierarchy.has_value()) {
      auto hierarchyCopy = sourceComponents.hierarchy.value();
      hierarchyCopy.children.clear();
      componentManager_->AddComponent(newEntity, hierarchyCopy);
    }

    return newEntity;
  }

  entity::Entity CreateDirectionalLight(math::vec3 color, float intensity) {
    entity::Entity lightEntity = CreateEntity();
    
    // Add light component
    entity::LightComponent light;
    light.type = entity::LightType::DIRECTIONAL;
    light.color = color;
    light.intensity = intensity;
    componentManager_->AddComponent(lightEntity, light);
    
    return lightEntity;
  }

  entity::Entity CreatePointLight(math::vec3 color, float intensity, float range) {
    entity::Entity lightEntity = CreateEntity();
    
    // Add light component
    entity::LightComponent light;
    light.type = entity::LightType::POINT;
    light.color = color;
    light.intensity = intensity;
    // Set attenuation based on desired range
    light.constant = 1.0f;
    light.linear = 4.5f / range;
    light.quadratic = 75.0f / (range * range);
    componentManager_->AddComponent(lightEntity, light);
    
    return lightEntity;
  }

  entity::Entity CreateSpotLight(math::vec3 color, float intensity, float range) {
    entity::Entity lightEntity = CreateEntity();
    
    entity::LightComponent light;
    light.type = entity::LightType::SPOT;
    light.color = color;
    light.intensity = intensity;
    light.constant = 1.0f;
    light.linear = 4.5f / range;
    light.quadratic = 75.0f / (range * range);
    componentManager_->AddComponent(lightEntity, light);
    
    return lightEntity;
  }
};
