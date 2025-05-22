#pragma once

#include "LayerStack.hh"
#include "Window.hh"
#include <GLFW/glfw3.h>

class Application {
public:
  Application();
  ~Application();

  void Run();
  void PushLayer(Layer *layer);
  void PopLayer(Layer *layer);

  inline void setRunning(bool running) { m_Running = running; }
  static inline Application *getInstance() { return s_Instance; }
  Window *getWindow() { return m_Window; }
  GLFWwindow *getNativeWindow() { return m_Window->getNativeWindow(); }

private:
  Window *m_Window;
  static Application *s_Instance;
  bool m_Running = true;
  LayerStack m_LayerStack;
};
