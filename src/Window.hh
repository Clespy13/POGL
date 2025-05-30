#pragma once

#include "Renderer/Scene.hh"
#include <GLFW/glfw3.h>
#include <string>

class Window {
public:
  Window();

  void CreateWindow(int width, int height, std::string title);
  void OnUpdate();

  static void WindowSizeCallback(GLFWwindow *window, int width, int height);
  static void CursorPosCallback(GLFWwindow *window, double xPos, double yPos);

  inline GLFWwindow *getNativeWindow() { return m_Window; }
  inline Scene *getScene() { return m_Scene; }

  static inline float getWidth() { return width_; }
  static inline float getHeight() { return height_; }

  ~Window();

  static bool isInScene;

private:
  GLFWwindow *m_Window;
  Scene *m_Scene = new Scene();

  static float width_;
  static float height_;
};
