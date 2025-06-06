#pragma once

#include "math/Vector.hh"

struct Vertex {
  math::vec3 position;
  math::vec3 color;
  math::vec2 texCoord;
  math::vec3 normal;
};

#include <cstdint>

namespace entity {

using Entity = std::uint32_t;
using ComponentType = std::uint8_t;

const Entity MAX_ENTITIES = 5000;
const ComponentType MAX_COMPONENTS = 32; // 32 components per entity

} // namespace entity
