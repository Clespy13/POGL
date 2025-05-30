#pragma once

class Layer {
public:
  Layer() {};
  virtual ~Layer() = default;

  virtual void OnAttach() {};
  virtual void OnUpdate() {};
  virtual void OnImGuiRender() {};
  virtual void OnDetach() {};

private:
};
