#include "Input.hh"
#include "Application.hh"
#include "GLFW/glfw3.h"

bool Input::IsKeyPressed(int keyCode) {
  auto window = Application::getInstance()->getNativeWindow();
  auto state = glfwGetKey(window, keyCode);
  return state == GLFW_PRESS;
}

bool Input::IsMousePressed(int mouseCode) {
  auto window = Application::getInstance()->getNativeWindow();
  auto state = glfwGetMouseButton(window, mouseCode);
  return state == GLFW_PRESS;
}
