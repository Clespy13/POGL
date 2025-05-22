#pragma once

#include "Layer.hh"

class ImGuiLayer : public Layer {
public:
  ImGuiLayer();
  ~ImGuiLayer();

  virtual void OnUpdate() override;

private:
  bool show_demo_window = true;
};
