#pragma once

#include "Layer.hh"
#include "Renderer/IndexBuffer.hh"
#include "Renderer/Shader.hh"
#include "Renderer/Texture.hh"

#include "Renderer/VertexArray.hh"

class Game : public Layer {
public:
  Game();
  ~Game();

  virtual void OnAttach() override;
  virtual void OnUpdate() override;
  virtual void OnDetach() override;

private:
  Shader *m_Shader;
  VertexArray *m_VAO;
  IndexBuffer *m_EBO;

  unsigned int EBO;
  Texture *m_Texture;
};
