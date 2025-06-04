#include "Object.hh"
#include "ImGuiLayer.hh"
#include "Renderer/Shader.hh"
#include "Renderer/VertexBuffer.hh"
#include "math/Math.hh"

Object::Object(std::string name, std::vector<Vertex> vertices)
    : name_(name), vertices_(vertices), objectID_(10) {
  math::vec3 localMin = math::vec3(FLT_MAX);
  math::vec3 localMax = math::vec3(-FLT_MAX);

  for (auto vertex : vertices) {
    const math::vec3 &v = vertex.position;
    localMin = math::min(localMin, v);
    localMax = math::max(localMax, v);
  }

  localAABBMin_ = localMin;
  localAABBMax_ = localMax;
}

Object::Object(std::string name, std::vector<Vertex> vertices,
               const int &objectID)
    : name_(name), vertices_(vertices), objectID_(objectID) {

  math::vec3 localMin = math::vec3(FLT_MAX);
  math::vec3 localMax = math::vec3(-FLT_MAX);

  for (auto vertex : vertices) {
    const math::vec3 &v = vertex.position;
    localMin = math::min(localMin, v);
    localMax = math::max(localMax, v);
  }

  localAABBMin_ = localMin;
  localAABBMax_ = localMax;
}

bool Object::InitObject(Shader *shader) {
  if (isInit_)
    return false;

  vao_ = new VertexArray();
  vao_->Bind();

  new VertexBuffer(vertices_);

  shader_ = shader;
  shader->Use();

  unsigned int attribLoc = glGetAttribLocation(shader->getID(), "pos");
  glVertexAttribPointer(attribLoc, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, position));
  glEnableVertexAttribArray(attribLoc);

  attribLoc = glGetAttribLocation(shader->getID(), "normal");
  glVertexAttribPointer(attribLoc, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, normal));
  glEnableVertexAttribArray(attribLoc);

  vao_->Unbind();
  isInit_ = true;
  return isInit_;
}

void Object::UpdateObject() {
  shader_->Use();
  vao_->Bind();

  modelMatrix_ = math::mat4(1.0f);
  modelMatrix_ = math::translate(modelMatrix_, pos_);
  modelMatrix_ = modelMatrix_ * math::toMat4(rot_);
  modelMatrix_ = math::scale(modelMatrix_, scale_);

  unsigned int modelLoc = glGetUniformLocation(shader_->getID(), "model");
  glUniformMatrix4fv(modelLoc, 1, GL_FALSE, math::ptr(modelMatrix_));

  unsigned int attribLoc = glGetUniformLocation(shader_->getID(), "color");
  glUniform3fv(attribLoc, 1, math::ptr(color_));

  attribLoc = glGetUniformLocation(shader_->getID(), "entityID");
  glUniform1i(attribLoc, objectID_);
}

void Object::BindObject() { vao_->Bind(); }

void TransformAABB(const math::mat4 &mat, const math::vec3 &localMin,
                   const math::vec3 &localMax, math::vec3 &outMin,
                   math::vec3 &outMax) {
  math::vec3 corners[8] = {
      math::vec3(localMin.x(), localMin.y(), localMin.z()),
      math::vec3(localMin.x(), localMin.y(), localMax.z()),
      math::vec3(localMin.x(), localMax.y(), localMin.z()),
      math::vec3(localMin.x(), localMax.y(), localMax.z()),
      math::vec3(localMax.x(), localMin.y(), localMin.z()),
      math::vec3(localMax.x(), localMin.y(), localMax.z()),
      math::vec3(localMax.x(), localMax.y(), localMin.z()),
      math::vec3(localMax.x(), localMax.y(), localMax.z())};

  outMin = math::vec3(std::numeric_limits<float>::max());
  outMax = math::vec3(std::numeric_limits<float>::lowest());

  for (int i = 0; i < 8; ++i) {
    math::vec3 world = math::vec3(mat * math::vec4(corners[i], 1.0f));
    outMin = math::min(outMin, world);
    outMax = math::max(outMax, world);
  }
}

math::vec3 Object::GetAABBMin() const {
  math::vec3 min, max;
  TransformAABB(modelMatrix_, localAABBMin_, localAABBMax_, min, max);
  return min;
}

math::vec3 Object::GetAABBMax() const {
  math::vec3 min, max;
  TransformAABB(modelMatrix_, localAABBMin_, localAABBMax_, min, max);
  return max;
}
