#pragma once

#include "Renderer/Shader.hh"
#include "Renderer/VertexArray.hh"
#include "fwd.hh"
#include "glm/fwd.hpp"
#include "glm/gtc/type_ptr.hpp"
#include <string>
#include <vector>

class Object {
public:
  Object(std::string name, std::vector<Vertex> vertices);

  bool InitObject(Shader *shader);
  void BindObject();
  void UpdateObject();

  inline std::string getName() { return name_; }
  inline std::vector<Vertex> getVertices() { return vertices_; }

  inline glm::vec3 &getPos() { return pos_; }
  inline glm::vec3 &getRot() { return rot_; }

private:
  std::string name_;
  std::vector<Vertex> vertices_ = {};

  glm::vec3 pos_ = {0, 0, 0};
  glm::vec3 rot_ = {0, 0, 0};

  VertexArray *vao_;
  Shader *shader_;
  bool isInit_ = false;
};
