#include "Scene.hh"
#include "Application.hh"
#include "Renderer/Camera.hh"
#include "Renderer/FrameBuffer.hh"

void Scene::Init() {
  auto window = Application::getInstance()->getWindow();

  shader_ = new Shader("assets/shader.vs", "assets/shader.fs");
  shader_->Use();

  FrameBufferSpecifications specs;
  specs.Width = window->getWidth();
  specs.Height = window->getHeight();
  fbo_ = new FrameBuffer(specs);
  camera_ = new Camera();
}

void Scene::Render() {
  fbo_->Bind();

  glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  for (auto [obj, isSelected] : objects_) {
    obj->InitObject(shader_);
    obj->UpdateObject();

    glDrawArrays(GL_TRIANGLES, 0, obj->getVertices().size());
  }

  fbo_->Unbind();
}
