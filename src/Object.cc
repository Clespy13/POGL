#include "Object.hh"
#include "ImGuiLayer.hh"
#include "Renderer/Shader.hh"
#include "Renderer/VertexBuffer.hh"
#include "math/Math.hh"

// static int id = 0;

// Object::Object(std::string name, std::vector<Vertex> vertices)
//     : name_(name), vertices_(vertices) {
//   objectID_ = id++;
// }
//
// bool Object::InitObject(Shader *shader) {
//   if (isInit_)
//     return false;
//
//   vao_ = new VertexArray();
//   vao_->Bind();
//
//   new VertexBuffer(vertices_);
//
//   shader_ = shader;
//   shader->Use();
//
//   unsigned int attribLoc = glGetAttribLocation(shader->getID(), "pos");
//   glVertexAttribPointer(attribLoc, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
//                         (void *)offsetof(Vertex, position));
//   glEnableVertexAttribArray(attribLoc);
//
//   attribLoc = glGetAttribLocation(shader->getID(), "normal");
//   glVertexAttribPointer(attribLoc, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
//                         (void *)offsetof(Vertex, normal));
//   glEnableVertexAttribArray(attribLoc);
//
//   vao_->Unbind();
//   isInit_ = true;
//   return isInit_;
// }
//
// void Object::UpdateObject() {
//   shader_->Use();
//   vao_->Bind();
//
//   modelMatrix_ = math::mat4(1.0f);
//   modelMatrix_ = math::translate(modelMatrix_, pos_);
//   modelMatrix_ = modelMatrix_ * math::toMat4(rot_);
//   modelMatrix_ = math::scale(modelMatrix_, scale_);
//
//   unsigned int modelLoc = glGetUniformLocation(shader_->getID(), "model");
//   glUniformMatrix4fv(modelLoc, 1, GL_FALSE, math::ptr(modelMatrix_));
//
//   unsigned int attribLoc = glGetUniformLocation(shader_->getID(), "color");
//   glUniform3fv(attribLoc, 1, math::ptr(color_));
//
//   attribLoc = glGetUniformLocation(shader_->getID(), "entityID");
//   glUniform1i(attribLoc, objectID_);
// }
//
// void Object::BindObject() { vao_->Bind(); }
