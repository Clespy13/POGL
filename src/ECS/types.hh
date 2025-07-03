#pragma once

#include "components.hh"
#include "utils.hh"
#include <cstdint>
#include <iostream>
#include <memory>
#include <optional>
#include <queue>
#include <stdexcept>
#include <typeindex>

namespace entity {

class ComponentRegistry {
private:
  static ComponentType nextComponentType_;
  static std::map<std::type_index, ComponentType> componentTypes_;

public:
  template <typename T> static ComponentType getComponentType() {
    std::type_index typeIndex = std::type_index(typeid(T));

    if (componentTypes_.find(typeIndex) == componentTypes_.end()) {
      componentTypes_[typeIndex] = nextComponentType_++;
    }

    return componentTypes_[typeIndex];
  }
};

class EntityManager {
public:
  EntityManager() {
    for (Entity entity = 1; entity < MAX_ENTITIES; entity++)
      availableEntities_.push(entity);
  }

  Entity createEntity() {
    if (availableEntities_.empty())
      throw std::runtime_error("No more entities available");

    Entity id = availableEntities_.front();
    availableEntities_.pop();
    livingEntityCount_++;
    return id;
  }

  void DestroyEntity(Entity entity) {
    if (entity >= MAX_ENTITIES)
      throw std::runtime_error("Entity out of range");

    availableEntities_.push(entity);
    livingEntityCount_--;
  }

  void Clear() {
    while (!availableEntities_.empty()) {
      availableEntities_.pop();
    }
    livingEntityCount_ = 0;
    for (Entity entity = 1; entity < MAX_ENTITIES; entity++) {
      availableEntities_.push(entity);
    }
  }

  std::uint32_t getLivingEntityCount() { return livingEntityCount_; }

  std::vector<Entity> getAllEntities() {
    std::vector<Entity> entities;
    for (Entity entity = 1; entity < MAX_ENTITIES; entity++) {
      if (availableEntities_.empty() ||(
          std::find(entities.begin(), entities.end(), entity) ==
              entities.end() && entities.size() < livingEntityCount_)) {
        entities.push_back(entity);
      }
    }
    return entities;
  }

private:
  std::queue<Entity> availableEntities_;
  std::uint32_t livingEntityCount_ = 0;
};

class IComponentArray {
public:
  virtual ~IComponentArray() = default;
  virtual void EntityDestroyed(Entity entity) = 0;
};

template <typename T> class ComponentArray : public IComponentArray {
public:
  ComponentArray() : size_(0) {}

  void InsertData(Entity entity, T component) {
    if (entityToIndex_.find(entity) != entityToIndex_.end()) {
      throw std::runtime_error(
          "Component added to same entity more than once.");
    }

    size_t newIndex = size_;
    entityToIndex_[entity] = newIndex;
    indexToEntity_[newIndex] = entity;
    componentArray_[newIndex] = component;
    ++size_;
  }

  void RemoveData(Entity entity) {
    if (entityToIndex_.find(entity) == entityToIndex_.end()) {
      throw std::runtime_error("Removing non-existent component.");
    }

    size_t indexOfRemovedEntity = entityToIndex_[entity];
    size_t indexOfLastElement = size_ - 1;

    // Move last component to fill the gap
    componentArray_[indexOfRemovedEntity] = componentArray_[indexOfLastElement];

    // Update mappings for the moved component
    Entity entityOfLastElement = indexToEntity_[indexOfLastElement];
    entityToIndex_[entityOfLastElement] = indexOfRemovedEntity;
    indexToEntity_[indexOfRemovedEntity] = entityOfLastElement;

    // Remove the destroyed entity's mappings
    entityToIndex_.erase(entity);
    indexToEntity_.erase(indexOfLastElement);

    --size_;
  }

  T &GetData(Entity entity) {
    if (entityToIndex_.find(entity) == entityToIndex_.end()) {
      throw std::runtime_error("Retrieving non-existent component.");
    }
    return componentArray_[entityToIndex_[entity]];
  }

  void EntityDestroyed(Entity entity) override {
    if (entityToIndex_.find(entity) != entityToIndex_.end()) {
      RemoveData(entity);
    }
  }

  bool HasComponent(Entity entity) const {
    return entityToIndex_.find(entity) != entityToIndex_.end();
  }

  size_t Size() const { return size_; }

private:
  std::array<T, MAX_ENTITIES> componentArray_;
  std::map<Entity, size_t> entityToIndex_;
  std::map<size_t, Entity> indexToEntity_;
  size_t size_;
};

struct EntityComponents {
  std::optional<entity::TransformComponent> transform;
  std::optional<entity::RenderableComponent> renderable;
  std::optional<entity::MeshComponent> mesh;
  std::optional<entity::MaterialComponent> material;
  std::optional<entity::IDComponent> id;
  std::optional<entity::TagComponent> tag;
  std::optional<entity::LightComponent> light;
  std::optional<entity::HierarchyComponent> hierarchy;
  std::optional<entity::TextureComponent> texture;
};

class ComponentManager {
public:
  template <typename T> void RegisterComponent() {
    std::type_index typeName = std::type_index(typeid(T));
    if (componentArrays_.find(typeName) != componentArrays_.end()) {
      throw std::runtime_error("Registering component type more than once.");
    }
    componentArrays_[typeName] = std::make_shared<ComponentArray<T>>();
  }

  template <typename T> ComponentType getComponentType() {
    return ComponentRegistry::getComponentType<T>();
  }

  template <typename T> void AddComponent(Entity entity, T component) {
    getComponentArray<T>()->InsertData(entity, component);
  }

  template <typename T> void RemoveComponent(Entity entity) {
    getComponentArray<T>()->RemoveData(entity);
  }

  template <typename T> T &getComponent(Entity entity) {
    return getComponentArray<T>()->GetData(entity);
  }

  EntityComponents getComponents(const Entity& entity);

  template <typename T> bool HasComponent(Entity entity) {
    return getComponentArray<T>()->HasComponent(entity);
  }

  void EntityDestroyed(Entity entity) {
    for (auto const &pair : componentArrays_) {
      auto const &component = pair.second;
      component->EntityDestroyed(entity);
    }
  }

  void Clear() {
    componentArrays_.clear();
  }

private:
  std::map<std::type_index, std::shared_ptr<IComponentArray>> componentArrays_;

  template <typename T> std::shared_ptr<ComponentArray<T>> getComponentArray() {
    std::type_index typeName = std::type_index(typeid(T));

    if (componentArrays_.find(typeName) == componentArrays_.end()) {
      componentArrays_[typeName] = std::make_shared<ComponentArray<T>>();
    }

    return std::static_pointer_cast<ComponentArray<T>>(
        componentArrays_[typeName]);
  }
};

} // namespace entity
