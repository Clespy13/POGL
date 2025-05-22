#pragma once

#include "Layer.hh"
#include "Renderer/FrameBuffer.hh"
#include "Renderer/Shader.hh"

class ImGuiLayer : public Layer {
public:
  ImGuiLayer();
  ~ImGuiLayer();

  virtual void OnAttach() override;
  virtual void OnUpdate() override;

private:
  bool show_demo_window = true;

  Shader *m_Shader;
  FrameBuffer *fbo_;
};
