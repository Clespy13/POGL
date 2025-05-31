#pragma once

#include "Renderer/Shader.hh"
#include "Renderer/VertexArray.hh"
#include "fwd.hh"
#include "glm/fwd.hpp"
#include <string>
#include <vector>

struct ImGuiLayer;

class Object {
public:
  Object(std::string name, std::vector<Vertex> vertices);

  bool InitObject(Shader *shader);
  void BindObject();
  void UpdateObject(ImGuiLayer *scene);

  inline std::string getName() { return name_; }
  inline std::vector<Vertex> getVertices() { return vertices_; }

  inline glm::vec3 &getPos() { return pos_; }
  inline glm::vec3 &getRot() { return rot_; }
  inline glm::vec3 &getColor() { return color_; }

  glm::vec3 GetAABBMin() const;
  glm::vec3 GetAABBMax() const;

private:
  std::string name_;
  std::vector<Vertex> vertices_ = {};

  glm::vec3 color_ = {1.0f, 0, 0};
  glm::vec3 pos_ = {0, 0, 0};
  glm::vec3 rot_ = {0, 0, 0};

  VertexArray *vao_;
  Shader *shader_;
  bool isInit_ = false;

  glm::vec3 localAABBMin_; // AABB in model space
  glm::vec3 localAABBMax_;
  glm::mat4 modelMatrix_; // World transform
};
