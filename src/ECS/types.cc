#include "types.hh"

entity::EntityComponents
entity::ComponentManager::getComponents(const Entity& entity) {
  EntityComponents components;

  if (HasComponent<entity::TransformComponent>(entity)) {
    components.transform = getComponent<entity::TransformComponent>(entity);
  }

  if (HasComponent<entity::RenderableComponent>(entity)) {
    components.renderable = getComponent<entity::RenderableComponent>(entity);
  }

  if (HasComponent<entity::MeshComponent>(entity)) {
    components.mesh = getComponent<entity::MeshComponent>(entity);
  }

  if (HasComponent<entity::MaterialComponent>(entity)) {
    components.material = getComponent<entity::MaterialComponent>(entity);
  }

  if (HasComponent<entity::IDComponent>(entity)) {
    components.id = getComponent<entity::IDComponent>(entity);
  }

  if (HasComponent<entity::TagComponent>(entity)) {
    components.tag = getComponent<entity::TagComponent>(entity);
  }

  if (HasComponent<entity::LightComponent>(entity)) {
    components.light = getComponent<entity::LightComponent>(entity);
  }

  if (HasComponent<entity::HierarchyComponent>(entity)) {
    components.hierarchy = getComponent<entity::HierarchyComponent>(entity);
  }

  if (HasComponent<entity::TextureComponent>(entity)) {
    components.texture = getComponent<entity::TextureComponent>(entity);
  }

  return components;
}
