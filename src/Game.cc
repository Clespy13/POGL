#include "Game.hh"
#include "Application.hh"
#include "Renderer/Shader.hh"
#include "Window.hh"

#include <filesystem>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stb/stb_image.h>

Game::Game() {}

Game::~Game() {}

void Game::OnAttach() {
  m_Shader = new Shader("assets/shader.vs", "assets/shader.fs");
  m_Shader->Use();

  m_Texture = new Texture("assets/wall.jpg");
}

void Game::OnUpdate() {
  // glDisable(GL_CULL_FACE);
  // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

  // auto app = Application::getInstance();
  // auto scene = app->getWindow()->getScene();

  // m_Texture->Bind(GL_TEXTURE0);
  // m_Shader->Use();

  // for (auto [obj, isSelected] : scene->getObjects()) {
  //   obj->InitObject(m_Shader);
  //   obj->UpdateObject();
  //   obj->BindObject();

  //   glDrawArrays(GL_TRIANGLES, 0, obj->getVertices().size());
  // }
}

void Game::OnDetach() {}
