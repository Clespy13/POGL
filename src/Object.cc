#include "Object.hh"
#include "Application.hh"
#include "ImGuiLayer.hh"
#include "Renderer/Shader.hh"
#include "Renderer/VertexBuffer.hh"
#include "Window.hh"
#include "glm/gtc/type_ptr.hpp"
#include <iostream>

Object::Object(std::string name, std::vector<Vertex> vertices)
    : name_(name), vertices_(vertices), objectID_(10) {
  glm::vec3 localMin = glm::vec3(FLT_MAX);
  glm::vec3 localMax = glm::vec3(-FLT_MAX);

  for (auto vertex : vertices) {
    const glm::vec3 &v = vertex.position;
    localMin = glm::min(localMin, v);
    localMax = glm::max(localMax, v);
  }

  localAABBMin_ = localMin;
  localAABBMax_ = localMax;
}

Object::Object(std::string name, std::vector<Vertex> vertices,
               const int &objectID)
    : name_(name), vertices_(vertices), objectID_(objectID) {

  glm::vec3 localMin = glm::vec3(FLT_MAX);
  glm::vec3 localMax = glm::vec3(-FLT_MAX);

  for (auto vertex : vertices) {
    const glm::vec3 &v = vertex.position;
    localMin = glm::min(localMin, v);
    localMax = glm::max(localMax, v);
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

  vao_->Unbind();
  isInit_ = true;
  return isInit_;
}

void Object::UpdateObject(ImGuiLayer *scene) {
  Camera *mainCamera = scene->getMainCamera();

  shader_->Use();
  vao_->Bind();

  modelMatrix_ = glm::mat4(1.0f);
  modelMatrix_ = glm::translate(modelMatrix_, pos_);
  // modelMatrix_ = glm::rotate(modelMatrix_, glm::radians(-55.0f),
  //                            glm::vec3(1.0f, 0.0f, 0.0f));
  modelMatrix_ = glm::rotate(modelMatrix_, glm::radians(90 * rot_.x),
                             glm::vec3(1.0f, 0.0f, 0.0f));
  modelMatrix_ = glm::rotate(modelMatrix_, glm::radians(90 * rot_.y),
                             glm::vec3(0.0f, 1.0f, 0.0f));
  modelMatrix_ = glm::rotate(modelMatrix_, glm::radians(90 * rot_.z),
                             glm::vec3(0.0f, 0.0f, 1.0f));

  unsigned int modelLoc = glGetUniformLocation(shader_->getID(), "model");
  glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelMatrix_));

  unsigned int viewLoc = glGetUniformLocation(shader_->getID(), "view");
  glUniformMatrix4fv(viewLoc, 1, GL_FALSE,
                     glm::value_ptr(mainCamera->getViewMatrix()));

  unsigned int projectionLoc =
      glGetUniformLocation(shader_->getID(), "projection");
  glUniformMatrix4fv(projectionLoc, 1, GL_FALSE,
                     glm::value_ptr(mainCamera->getProjectionMatrix()));

  unsigned int attribLoc = glGetUniformLocation(shader_->getID(), "color");
  glUniform3fv(attribLoc, 1, glm::value_ptr(color_));

  attribLoc = glGetUniformLocation(shader_->getID(), "entityID");
  glUniform1i(attribLoc, objectID_);
}

void Object::BindObject() { vao_->Bind(); }

void TransformAABB(const glm::mat4 &mat, const glm::vec3 &localMin,
                   const glm::vec3 &localMax, glm::vec3 &outMin,
                   glm::vec3 &outMax) {
  glm::vec3 corners[8] = {glm::vec3(localMin.x, localMin.y, localMin.z),
                          glm::vec3(localMin.x, localMin.y, localMax.z),
                          glm::vec3(localMin.x, localMax.y, localMin.z),
                          glm::vec3(localMin.x, localMax.y, localMax.z),
                          glm::vec3(localMax.x, localMin.y, localMin.z),
                          glm::vec3(localMax.x, localMin.y, localMax.z),
                          glm::vec3(localMax.x, localMax.y, localMin.z),
                          glm::vec3(localMax.x, localMax.y, localMax.z)};

  outMin = glm::vec3(std::numeric_limits<float>::max());
  outMax = glm::vec3(std::numeric_limits<float>::lowest());

  for (int i = 0; i < 8; ++i) {
    glm::vec3 world = glm::vec3(mat * glm::vec4(corners[i], 1.0f));
    outMin = glm::min(outMin, world);
    outMax = glm::max(outMax, world);
  }
}

glm::vec3 Object::GetAABBMin() const {
  glm::vec3 min, max;
  TransformAABB(modelMatrix_, localAABBMin_, localAABBMax_, min, max);
  return min;
}

glm::vec3 Object::GetAABBMax() const {
  glm::vec3 min, max;
  TransformAABB(modelMatrix_, localAABBMin_, localAABBMax_, min, max);
  return max;
}
