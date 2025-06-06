#pragma once

#include "ECS/core.hh"
#include "ECS/types.hh"
#include "Renderer/Shader.hh"
#include "Renderer/VertexArray.hh"
#include "fwd.hh"
#include "math/Matrix.hh"
#include "math/Quaternion.hh"
#include <string>
#include <vector>

class ImGuiLayer;

class Object {
public:
  Object(const std::string &name, entity::EntityManager *entityManager,
         entity::ComponentManager *componentManager)
      : componentManager_(componentManager), entityManager_(entityManager),
        name_(name) {

    entityID_ = entityManager_->createEntity();

    setupDefaultComponents();
  }

  ~Object() {
    if (entityManager_ && componentManager_) {
      componentManager_->EntityDestroyed(entityID_);
      entityManager_->DestroyEntity(entityID_);
    }
  }

  entity::Entity GetEntityID() const { return entityID_; }
  const std::string &GetName() const { return name_; }

  template <typename T> void AddComponent(const T &component) const {
    componentManager_->AddComponent(entityID_, component);
  }

  template <typename T> void RemoveComponent() const {
    componentManager_->RemoveComponent<T>(entityID_);
  }

  template <typename T> T &GetComponent() const {
    return componentManager_->getComponent<T>(entityID_);
  }

  template <typename T> bool HasComponent() const {
    return componentManager_->HasComponent<T>(entityID_);
  }

  void SetMesh(const std::vector<Vertex> &vertices) {
    if (HasComponent<entity::MeshComponent>()) {
      auto &mesh = GetComponent<entity::MeshComponent>();
      mesh.vertices = vertices;
      mesh.isDirty = true;
    } else {
      entity::MeshComponent mesh(vertices);
      AddComponent(mesh);
    }
  }

  void SetPosition(const math::vec3 &position) {
    auto &transform = GetComponent<entity::TransformComponent>();
    transform.position = position;
    transform.isDirty = true;
  }

  math::vec3 GetPosition() const {
    if (HasComponent<entity::TransformComponent>()) {
      return GetComponent<entity::TransformComponent>().position;
    }
    return math::vec3(0, 0, 0);
  }

  void SetRotation(const math::quat &rotation) {
    auto &transform = GetComponent<entity::TransformComponent>();
    transform.rotation = rotation;
    transform.isDirty = true;
  }

  math::quat GetRotation() const {
    if (HasComponent<entity::TransformComponent>()) {
      return GetComponent<entity::TransformComponent>().rotation;
    }
    return math::quat(1, 0, 0, 0);
  }

  void SetScale(const math::vec3 &scale) {
    auto &transform = GetComponent<entity::TransformComponent>();
    transform.scale = scale;
    transform.isDirty = true;
  }

  math::vec3 GetScale() const {
    if (HasComponent<entity::TransformComponent>()) {
      return GetComponent<entity::TransformComponent>().scale;
    }
    return math::vec3(1, 1, 1);
  }

  void SetColor(const math::vec3 &color) {
    auto &renderable = GetComponent<entity::RenderableComponent>();
    renderable.color = color;
  }

  math::vec3 GetColor() const {
    if (HasComponent<entity::RenderableComponent>()) {
      return GetComponent<entity::RenderableComponent>().color;
    }
    return math::vec3(1, 1, 1);
  }

  void SetVisible(bool visible) {
    auto &renderable = GetComponent<entity::RenderableComponent>();
    renderable.visible = visible;
  }

  bool IsVisible() const {
    if (HasComponent<entity::RenderableComponent>()) {
      return GetComponent<entity::RenderableComponent>().visible;
    }
    return false;
  }

  void SetRenderLayer(int layer) {
    auto &renderable = GetComponent<entity::RenderableComponent>();
    renderable.renderLayer = layer;
  }

  void SetShader(Shader *shader) {
    auto &material = GetComponent<entity::MaterialComponent>();
    material.shader = shader;
  }

  Shader *GetShader() const {
    if (HasComponent<entity::MaterialComponent>()) {
      return GetComponent<entity::MaterialComponent>().shader;
    }
    return nullptr;
  }

  // Hierarchy operations
  void SetParent(Object *parent) {
    if (!HasComponent<entity::HierarchyComponent>()) {
      AddComponent(entity::HierarchyComponent{});
    }

    auto &hierarchy = GetComponent<entity::HierarchyComponent>();

    // Remove from old parent
    if (hierarchy.parent != UINT32_MAX && parent) {
      // Implementation would remove this entity from old parent's children
    }

    if (parent) {
      hierarchy.parent = parent->GetEntityID();

      // Add to new parent's children
      if (!parent->HasComponent<entity::HierarchyComponent>()) {
        parent->AddComponent(entity::HierarchyComponent{});
      }
      auto &parentHierarchy =
          parent->GetComponent<entity::HierarchyComponent>();
      parentHierarchy.AddChild(entityID_);
    } else {
      hierarchy.parent = UINT32_MAX;
    }
  }

  void AddChild(Object *child) {
    if (child) {
      child->SetParent(this);
    }
  }

  // Transform operations
  void Translate(const math::vec3 &translation) {
    auto &transform = GetComponent<entity::TransformComponent>();
    transform.position += translation;
    transform.isDirty = true;
  }

  void Rotate(const math::quat &rotation) {
    auto &transform = GetComponent<entity::TransformComponent>();
    transform.rotation = transform.rotation * rotation;
    transform.isDirty = true;
  }

  void Scale(const math::vec3 &scale) {
    auto &transform = GetComponent<entity::TransformComponent>();
    transform.scale = transform.scale * scale;
    transform.isDirty = true;
  }

  math::mat4 GetWorldMatrix() const {
    if (HasComponent<entity::TransformComponent>()) {
      return GetComponent<entity::TransformComponent>().worldMatrix;
    }
    return math::mat4(1.0f);
  }

private:
  entity::Entity entityID_;
  entity::ComponentManager *componentManager_;
  entity::EntityManager *entityManager_;
  std::string name_;

private:
  void setupDefaultComponents() {
    entity::TransformComponent transform;
    AddComponent(transform);

    entity::RenderableComponent renderable;
    AddComponent(renderable);

    entity::MaterialComponent material;
    AddComponent(material);

    entity::IDComponent id;
    AddComponent(id);

    entity::TagComponent tag(name_);
    AddComponent(tag);
  }
};

//   bool InitObject(Shader *shader);
//   void BindObject();
//   void UpdateObject();
//
//   inline std::string getName() { return name_; }
//   inline std::vector<Vertex> getVertices() { return vertices_; }
//
//   inline math::vec3 &getPos() { return pos_; }
//   inline math::quat &getRot() { return rot_; }
//   inline math::vec3 &getScale() { return scale_; }
//   inline math::vec3 &getColor() { return color_; }
//   inline math::mat4 &getTransform() { return modelMatrix_; }
//
//   inline void setName(const std::string &name) { name_ = name; }
//   inline void setPos(const math::vec3 &pos) { pos_ = pos; }
//   inline void setRot(const math::quat &rot) { rot_ = rot; }
//   inline void setScale(const math::vec3 &scale) { scale_ = scale; }
//   inline int getID() const { return objectID_; }
//
// private:
//   // std::vector<Vertex> vertices_ = {};
//   // int objectID_;
//
//   // math::vec3 color_ = {1.0f, 0, 0};
//   // math::vec3 pos_ = {0, 0, 0};
//   // math::quat rot_ = {1.0, 0, 0, 0};
//   // math::vec3 scale_ = {1.0f, 1.0f, 1.0f};
//
//   // VertexArray *vao_;
//   // Shader *shader_;
//   // bool isInit_ = false;
//
//   // math::mat4 modelMatrix_; // World transform
// };
