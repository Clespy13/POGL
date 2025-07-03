#pragma once

#include "Renderer/Shader.hh"
#include "Renderer/VertexBuffer.hh"
#include "components.hh"
#include "math/Math.hh"
#include "Renderer/Camera.hh"
#include "types.hh"
#include "Renderer/Renderer.hh"

#include <algorithm>
#include <iostream>
#include <set>
#include <stdexcept>
#include <typeindex>
#include <vector>

struct ImGuiLayer;

namespace entity {

class System {
public:
  std::set<Entity> entities;

  virtual ~System() = default;
  virtual void Update(float deltaTime, Camera*) = 0;
};

class SystemManager {
public:
  template <typename T>
  std::shared_ptr<T> RegisterSystem(ComponentManager *cm) {
    std::type_index typeName = std::type_index(typeid(T));

    if (systems_.find(typeName) != systems_.end())
      throw std::runtime_error("Registering system more than once");

    auto system = std::make_shared<T>(cm);
    systems_[typeName] = system;
    return system;
  }

  void EntityDestroyed(Entity entity) {
    for (auto const &pair : systems_) {
      auto const &system = pair.second;
      system->entities.erase(entity);
    }
  }

  template <typename T> std::shared_ptr<T> GetSystem() {
    std::type_index typeName = std::type_index(typeid(T));
    return std::static_pointer_cast<T>(systems_[typeName]);
  }

  void UpdateAllSystems(float deltaTime, Camera* camera = nullptr) {
    for (auto const &pair : systems_) {
      pair.second->Update(deltaTime, camera);
    }
  }

private:
  std::map<std::type_index, std::shared_ptr<System>> systems_;
};

class TransformSystem : public System {
public:
  TransformSystem(ComponentManager *cm) : componentManager_(cm) {}

  void Update(float, Camera*) override {
    for (auto const &entity : entities) {
      auto &transform =
          componentManager_->getComponent<TransformComponent>(entity);

      if (transform.isDirty) {
        UpdateWorldMatrix(entity, transform);
        transform.isDirty = false;
      }
    }
  }

private:
  ComponentManager *componentManager_;

private:
  void UpdateWorldMatrix(Entity entity, TransformComponent &transform) {
    transform.worldMatrix = math::mat4(1.0f);
    transform.worldMatrix =
        math::translate(transform.worldMatrix, transform.position);
    transform.worldMatrix =
        transform.worldMatrix * math::toMat4(transform.rotation);
    transform.worldMatrix = math::scale(transform.worldMatrix, transform.scale);

    if (componentManager_->HasComponent<HierarchyComponent>(entity)) {
      auto &hierarchy =
          componentManager_->getComponent<HierarchyComponent>(entity);

      if (hierarchy.parent != UINT32_MAX &&
          componentManager_->HasComponent<TransformComponent>(
              hierarchy.parent)) {
        auto &parentTransform =
            componentManager_->getComponent<TransformComponent>(
                hierarchy.parent);

        if (parentTransform.isDirty) {
          UpdateWorldMatrix(hierarchy.parent, parentTransform);
          parentTransform.isDirty = false;
        }

        transform.worldMatrix =
            parentTransform.worldMatrix * transform.worldMatrix;
      }
    }
  }
};

class LightSystem : public System {
public:
  struct LightData {
    math::vec3 position;
    math::vec3 direction;
    math::vec3 color;
    float intensity;
    int type; // 0=directional, 1=point, 2=spot
    float constant;
    float linear;
    float quadratic;
    float cutOff;
    float outerCutOff;
  };


  LightSystem(ComponentManager *cm) : componentManager_(cm) {}

  void Update(float, Camera*) override {
    CollectLights();
  }

  const std::vector<LightData>& GetLightData() const {
    return lightData_;
  }

  void SetLightUniforms(unsigned int shaderID) const {
    // Set number of lights
    unsigned int numLightsLoc = glGetUniformLocation(shaderID, "numLights");
    glUniform1i(numLightsLoc, std::min((int)lightData_.size(), MAX_LIGHTS));

    // Set each light's data
    for (size_t i = 0; i < std::min(lightData_.size(), (size_t)MAX_LIGHTS); ++i) {
      const auto& light = lightData_[i];
      
      std::string base = "lights[" + std::to_string(i) + "].";
      
      unsigned int posLoc = glGetUniformLocation(shaderID, (base + "position").c_str());
      glUniform3fv(posLoc, 1, math::ptr(light.position));
      
      unsigned int dirLoc = glGetUniformLocation(shaderID, (base + "direction").c_str());
      glUniform3fv(dirLoc, 1, math::ptr(light.direction));
      
      unsigned int colorLoc = glGetUniformLocation(shaderID, (base + "color").c_str());
      glUniform3fv(colorLoc, 1, math::ptr(light.color));
      
      unsigned int intensityLoc = glGetUniformLocation(shaderID, (base + "intensity").c_str());
      glUniform1f(intensityLoc, light.intensity);
      
      unsigned int typeLoc = glGetUniformLocation(shaderID, (base + "type").c_str());
      glUniform1i(typeLoc, light.type);
      
      unsigned int constantLoc = glGetUniformLocation(shaderID, (base + "constant").c_str());
      glUniform1f(constantLoc, light.constant);
      
      unsigned int linearLoc = glGetUniformLocation(shaderID, (base + "linear").c_str());
      glUniform1f(linearLoc, light.linear);
      
      unsigned int quadraticLoc = glGetUniformLocation(shaderID, (base + "quadratic").c_str());
      glUniform1f(quadraticLoc, light.quadratic);
      
      unsigned int cutOffLoc = glGetUniformLocation(shaderID, (base + "cutOff").c_str());
      glUniform1f(cutOffLoc, light.cutOff);
      
      unsigned int outerCutOffLoc = glGetUniformLocation(shaderID, (base + "outerCutOff").c_str());
      glUniform1f(outerCutOffLoc, light.outerCutOff);
    }
  }

  void SetImGuiLayer(ImGuiLayer* imguiLayer) {
    imguiLayer_ = imguiLayer;
  }

private:
  static constexpr int MAX_LIGHTS = 32;
  ComponentManager *componentManager_;
  std::vector<LightData> lightData_;
  ImGuiLayer* imguiLayer_ = nullptr;
  void CollectLights();
};


class RenderSystem : public System {
public:
  RenderSystem(ComponentManager *cm) : componentManager_(cm) {}

  void Update(float, Camera* camera) override {
    std::vector<Entity> sortedEntities(entities.begin(), entities.end());
    std::sort(sortedEntities.begin(), sortedEntities.end(),
              [this](Entity a, Entity b) {
                auto &renderableA =
                    componentManager_->getComponent<RenderableComponent>(a);
                auto &renderableB =
                    componentManager_->getComponent<RenderableComponent>(b);
                return renderableA.renderLayer < renderableB.renderLayer;
              });

    // Take into account transparent objects so we sort them by distance to the camera
    std::map<float, Entity> sorted;
    for (unsigned int i = 0; i < sortedEntities.size(); i++)
    {
      auto entity = sortedEntities[i];
      auto transform = componentManager_->getComponent<TransformComponent>(entity);
      float distance = math::length(camera->getPosition() - transform.position);
      sorted[distance] = entity;
    }

    for (auto it = sorted.rbegin(); it != sorted.rend(); ++it)
      RenderEntity((*it).second);
  }

  void SetLightSystem(LightSystem *lightSystem) {
    lightSystem_ = lightSystem;
  }

private:
  ComponentManager *componentManager_;
  LightSystem *lightSystem_ = nullptr;

private:
  void RenderEntity(Entity entity) {
    auto &renderable =
        componentManager_->getComponent<RenderableComponent>(entity);

    if (!renderable.visible)
      return;

    auto &mesh = componentManager_->getComponent<MeshComponent>(entity);
    auto &material = componentManager_->getComponent<MaterialComponent>(entity);
    auto &transform =
        componentManager_->getComponent<TransformComponent>(entity);

    if (mesh.isDirty) {
      UpdateMeshGPUData(mesh);
      mesh.isDirty = false;
    }

    if (material.shader) {
      material.shader->Use();

      auto shaderID = material.shader->getID();

      unsigned int modelLoc = glGetUniformLocation(shaderID, "model");
      glUniformMatrix4fv(modelLoc, 1, GL_FALSE,
                         math::ptr(transform.worldMatrix));

      if (componentManager_->HasComponent<IDComponent>(entity)) {
        auto &id = componentManager_->getComponent<IDComponent>(entity);
        unsigned int idLoc = glGetUniformLocation(shaderID, "entityID");
        glUniform1i(idLoc, id.id);
      }

      unsigned int ambientLoc =
          glGetUniformLocation(shaderID, "material.ambient");
      glUniform3fv(ambientLoc, 1, math::ptr(material.ambient));

      unsigned int diffuseLoc =
          glGetUniformLocation(shaderID, "material.diffuse");
      glUniform3fv(diffuseLoc, 1, math::ptr(material.diffuse));

      unsigned int specularLoc =
          glGetUniformLocation(shaderID, "material.specular");
      glUniform3fv(specularLoc, 1, math::ptr(material.specular));

      unsigned int emissiveLoc =
          glGetUniformLocation(shaderID, "material.emissive");
      glUniform3fv(emissiveLoc, 1, math::ptr(material.emissive));

      unsigned int shininessLoc =
          glGetUniformLocation(shaderID, "material.shininess");
      glUniform1f(shininessLoc, material.shininess);

      unsigned int alphaLoc = glGetUniformLocation(shaderID, "material.alpha");
      glUniform1f(alphaLoc, material.alpha);

      bool hasTexture = false;
      if (componentManager_->HasComponent<TextureComponent>(entity)) {
        auto &texture = componentManager_->getComponent<TextureComponent>(entity);
        
        if (texture.isLoaded && texture.texture->getID() != 0) {
          texture.texture->Bind(0); // Bind to texture unit 0
          
          unsigned int textureLoc = glGetUniformLocation(shaderID, "material.diffuseTexture");
          glUniform1i(textureLoc, 0); // Tell shader to use texture unit 0
          
          unsigned int hasTextureLoc = glGetUniformLocation(shaderID, "material.hasTexture");
          glUniform1i(hasTextureLoc, 1);
          
          hasTexture = true;
        }
      }
      
      if (!hasTexture) {
        unsigned int hasTextureLoc = glGetUniformLocation(shaderID, "material.hasTexture");
        glUniform1i(hasTextureLoc, 0);
      }

      if (lightSystem_)
        lightSystem_->SetLightUniforms(shaderID);
    }

    if (mesh.vao) {
      mesh.vao->Bind();

      glDrawArrays(GL_TRIANGLES, 0, mesh.vertices.size());
    }
  }

  void UpdateMeshGPUData(MeshComponent &mesh) {
    if (!mesh.vao)
      mesh.vao = new VertexArray();

    mesh.vao->Bind();

    if (!mesh.vbo)
      mesh.vbo = new VertexBuffer(mesh.vertices);

    mesh.vbo->Bind();

    // Set up vertex attributes
    // Position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void *)offsetof(Vertex, position));
    glEnableVertexAttribArray(0);

    // Texture coordinates
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void *)offsetof(Vertex, texCoord));
    glEnableVertexAttribArray(2);

    // Normal
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void *)offsetof(Vertex, normal));
    glEnableVertexAttribArray(3);

    mesh.vao->Unbind();
  }
};

} // namespace entity
