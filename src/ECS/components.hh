#pragma once

#include "Renderer/VertexArray.hh"
#include "Renderer/VertexBuffer.hh"
#include "fwd.hh"
#include "math/Matrix.hh"
#include "math/Quaternion.hh"
#include "math/Vector.hh"
#include "Renderer/Texture.hh"

#include <string>
#include <algorithm>
#include <vector>
#include <iostream>

namespace entity {
struct TransformComponent {
  math::vec3 position{0, 0, 0};
  math::quat rotation{1, 0, 0, 0};
  math::vec3 scale{1, 1, 1};

  math::mat4 worldMatrix{1.0f};
  bool isDirty = true;
  bool updateHierarchy = true;
};

struct RenderableComponent {
  math::vec3 color{1, 1, 1};
  bool visible = true;
  int renderLayer = 0;
};

struct MeshComponent {
  std::vector<Vertex> vertices;

  VertexArray *vao = nullptr;
  VertexBuffer *vbo = nullptr;

  bool isDirty = true;

  MeshComponent() = default;
  MeshComponent(const std::vector<Vertex> &verts) : vertices(verts) {}

  ~MeshComponent() {
    if (vao)
      delete vao;
    if (vbo)
      delete vbo;
  }
};

struct MaterialComponent {
  Shader *shader = nullptr;

  math::vec3 ambient{0.1f, 0.1f, 0.1f};
  math::vec3 diffuse{0.8f, 0.8f, 0.8f};
  math::vec3 specular{1.0f, 1.0f, 1.0f};
  math::vec3 emissive{0.0f, 0.0f, 0.0f}; // Ke

  float shininess = 32.0f;
  float alpha = 1.0f;             // d/Tr
  float indexOfRefraction = 1.0f; // Ni
  int illuminationModel = 2;
};

struct TagComponent {
  std::string tag;

  TagComponent() = default;
  TagComponent(const std::string &t) : tag(t) {}
};

struct IDComponent {
  int id;
  static inline int nextID = 1;

  IDComponent() : id(nextID - 5000) { nextID++; }
  IDComponent(int customID) : id(customID) {}
};

struct LightComponent {
  enum Type { DIRECTIONAL, POINT, SPOT } type = POINT;

  math::vec3 color{1.0f, 1.0f, 1.0f};
  float intensity = 1.0f;

  float constant = 1.0f;
  float linear = 0.09f;
  float quadratic = 0.032f;

  float cutOff = 12.5f;
  float outerCutOff = 17.5f;
};

struct HierarchyComponent {
  Entity parent = UINT32_MAX; // UINT32_MAX means no parent
  std::vector<Entity> children;

  void AddChild(Entity child) { children.push_back(child); }

  void RemoveChild(Entity child) {
    children.erase(std::remove(children.begin(), children.end(), child),
                   children.end());
  }
};

struct TextureComponent {
  fs::path filePath;
  Texture* texture = nullptr;
  bool isLoaded = false;
  
  int wrapS = GL_REPEAT;       // GL_REPEAT, GL_MIRRORED_REPEAT, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_BORDER
  int wrapT = GL_REPEAT;
  int minFilter = GL_LINEAR; // GL_NEAREST, GL_LINEAR, GL_LINEAR_MIPMAP_LINEAR.
  int magFilter = GL_LINEAR;   // GL_NEAREST, GL_LINEAR
  
  TextureComponent() : filePath(""), texture(nullptr), isLoaded(false) {};
  TextureComponent(const std::string &path) : filePath(path) {
    texture = new Texture(path, wrapS, wrapT, minFilter, magFilter); isLoaded = true;
  }

  bool LoadTexture(std::string path = "") {
    if (texture)
      delete texture;
    
    filePath = path;

    if (filePath.empty()) {
      std::cerr << "Error: No file path provided for texture." << std::endl;
      return false;
    }

    texture = new Texture(filePath, wrapS, wrapT, minFilter, magFilter);
    isLoaded = true;
    return texture->getID() != 0; // Check if texture loaded successfully
  }
};

struct ScriptComponent {
  std::string scriptName;
  Entity entity;

  ScriptComponent() {}
  virtual ~ScriptComponent() = default;
  
  // Called every frame
  virtual void Update(float deltaTime) = 0;
  
  // Optional lifecycle methods
  virtual void Start() {}
  virtual void OnDestroy() {}
};

} // namespace entity
