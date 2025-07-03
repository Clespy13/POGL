#include "ECS/core.hh"

#include "ImGuiLayer.hh"

namespace entity {
void LightSystem::CollectLights() {
    lightData_.clear();
    
    for (auto const &entity : entities) {
      if (!componentManager_->HasComponent<LightComponent>(entity))
        continue;

      auto &light = componentManager_->getComponent<LightComponent>(entity);
      
      LightData data;
      data.color = light.color;
      data.intensity = light.intensity;
      data.type = static_cast<int>(light.type);
      data.constant = light.constant;
      data.linear = light.linear;
      data.quadratic = light.quadratic;
      data.cutOff = math::cos(math::radians(light.cutOff));
      data.outerCutOff = math::cos(math::radians(light.outerCutOff));
      
      // Get transform if it exists
      if (componentManager_->HasComponent<TransformComponent>(entity)) {
        auto &transform = componentManager_->getComponent<TransformComponent>(entity);
        data.position = transform.position;
        
        math::vec3 forward = math::vec3(0, 0, -1);
        data.direction = math::normalize(math::rotate(transform.rotation, forward));
      } else {
        data.position = math::vec3(0, 0, 0);
        data.direction = math::vec3(0, -1, 0);
      }
      
      lightData_.push_back(data);

      if (data.type == 2 && imguiLayer_->debug) {
        math::vec3 end = data.position + data.direction * 3.0f;

        Renderer::DrawLine(data.position, end, math::vec3(1.0f, 0.5f, 0.0f), imguiLayer_); // orange
      }

      light.isDirty = false;
    }
  }
}