#pragma once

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
  Object(std::string name, std::vector<Vertex> vertices);
  Object(std::string name, std::vector<Vertex> vertices, const int &objectID);

  bool InitObject(Shader *shader);
  void BindObject();
  void UpdateObject();

  inline std::string getName() { return name_; }
  inline std::vector<Vertex> getVertices() { return vertices_; }

  inline math::vec3 &getPos() { return pos_; }
  inline math::quat &getRot() { return rot_; }
  inline math::vec3 &getScale() { return scale_; }
  inline math::vec3 &getColor() { return color_; }
  inline math::mat4 &getTransform() { return modelMatrix_; }

  inline void setName(const std::string &name) { name_ = name; }
  inline void setPos(const math::vec3 &pos) { pos_ = pos; }
  inline void setRot(const math::quat &rot) { rot_ = rot; }
  inline void setScale(const math::vec3 &scale) { scale_ = scale; }
  inline int getID() const { return objectID_; }

  math::vec3 GetAABBMin() const;
  math::vec3 GetAABBMax() const;

private:
  std::string name_;
  std::vector<Vertex> vertices_ = {};
  int objectID_ = 0;

  math::vec3 color_ = {1.0f, 0, 0};
  math::vec3 pos_ = {0, 0, 0};
  math::quat rot_ = {1.0, 0, 0, 0};
  math::vec3 scale_ = {1.0f, 1.0f, 1.0f};

  VertexArray *vao_;
  Shader *shader_;
  bool isInit_ = false;

  math::vec3 localAABBMin_; // AABB in model space
  math::vec3 localAABBMax_;
  math::mat4 modelMatrix_; // World transform
};
