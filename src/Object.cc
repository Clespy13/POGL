#include "Object.hh"
#include "Renderer/VertexBuffer.hh"
#include "Window.hh"

Object::Object(std::string name, std::vector<Vertex> vertices)
    : name_(name), vertices_(vertices) {}

bool Object::InitObject(Shader *shader) {
  if (isInit_)
    return false;

  vao_ = new VertexArray();
  vao_->Bind();

  new VertexBuffer(vertices_);

  shader_ = shader;
  shader->Use();

  unsigned int attribLoc = glGetAttribLocation(shader->getID(), "aPos");
  glVertexAttribPointer(attribLoc, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, position));
  glEnableVertexAttribArray(attribLoc);

  attribLoc = glGetAttribLocation(shader->getID(), "aTex");
  glVertexAttribPointer(attribLoc, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        (void *)offsetof(Vertex, texCoord));
  glEnableVertexAttribArray(attribLoc);

  UpdateObject();

  glm::mat4 model = glm::mat4(1.0f);
  glm::mat4 view = glm::mat4(1.0f);
  // note that we're translating the scene in the reverse direction of where
  // we want to move
  view = glm::translate(view, glm::vec3(0.0f, 0.0f, -3.0f));

  glm::mat4 projection;
  projection =
      glm::perspective(glm::radians(45.0f),
                       Window::getWidth() / Window::getHeight(), 0.1f, 1000.0f);

  unsigned int modelLoc = glGetUniformLocation(shader->getID(), "model");
  glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

  unsigned int viewLoc = glGetUniformLocation(shader->getID(), "view");
  glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

  unsigned int projectionLoc =
      glGetUniformLocation(shader->getID(), "projection");
  glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

  vao_->Unbind();
  isInit_ = true;
  return isInit_;
}

void Object::UpdateObject() {
  glm::mat4 model = glm::mat4(1.0f);
  model = glm::translate(model, pos_);
  model = glm::rotate(model, glm::radians(-55.0f), glm::vec3(1.0f, 0.0f, 0.0f));
  model = glm::rotate(model, glm::radians(90 * rot_.x),
                      glm::vec3(1.0f, 0.0f, 0.0f));
  model = glm::rotate(model, glm::radians(90 * rot_.y),
                      glm::vec3(0.0f, 1.0f, 0.0f));
  model = glm::rotate(model, glm::radians(90 * rot_.z),
                      glm::vec3(0.0f, 0.0f, 1.0f));

  unsigned int modelLoc = glGetUniformLocation(shader_->getID(), "model");
  glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
}

void Object::BindObject() { vao_->Bind(); }
