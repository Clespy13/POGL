#pragma once

#include "Renderer/Shader.hh"
#include "Renderer/VertexArray.hh"
#include "fwd.hh"
#include "glm/fwd.hpp"
#include <string>
#include <vector>

class ImGuiLayer;

class Object {
public:
  Object(std::string name, std::vector<Vertex> vertices);
  Object(std::string name, std::vector<Vertex> vertices, const int &objectID);

  bool InitObject(Shader *shader);
  void BindObject();
  void UpdateObject(ImGuiLayer *scene);

  inline std::string getName() { return name_; }
  inline std::vector<Vertex> getVertices() { return vertices_; }

  inline glm::vec3 &getPos() { return pos_; }
  inline glm::vec3 &getRot() { return rot_; }
  inline glm::vec3 &getScale() { return scale_; }
  inline glm::vec3 &getColor() { return color_; }
  inline glm::mat4 &getTransform() { return modelMatrix_; }

  inline void setPos(glm::vec3 pos) { pos_ = pos; }
  inline void setRot(glm::vec3 rot) { rot_ = rot; }
  inline void addRot(glm::vec3 rot) { rot_ += rot; }
  inline void setScale(glm::vec3 scale) { scale_ = scale; }
  inline int getID() const { return objectID_; }

  glm::vec3 GetAABBMin() const;
  glm::vec3 GetAABBMax() const;

private:
  std::string name_;
  std::vector<Vertex> vertices_ = {};
  int objectID_ = 0;

  glm::vec3 color_ = {1.0f, 0, 0};
  glm::vec3 pos_ = {0, 0, 0};
  glm::vec3 rot_ = {0, 0, 0};
  glm::vec3 scale_ = {1.0f, 1.0f, 1.0f};

  VertexArray *vao_;
  Shader *shader_;
  bool isInit_ = false;

  glm::vec3 localAABBMin_; // AABB in model space
  glm::vec3 localAABBMax_;
  glm::mat4 modelMatrix_; // World transform
};
