#include "Window.hh"
#include "Application.hh"
#include <GLFW/glfw3.h>
#include <cstdlib>
#include <glad/glad.h>

float Window::width_ = 0.;
float Window::height_ = 0.;
bool Window::isInScene = false;

Window::Window() {
  if (!glfwInit())
    exit(-1);

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
}

Window::~Window() {
  glfwDestroyWindow(m_Window);
  glfwTerminate();
}

void KeyCallback(GLFWwindow *window, int key, int scancode, int action,
                 int mods) {
  if ((key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) ||
      glfwWindowShouldClose(window)) {
    Application::getInstance()->setRunning(false);
  }
}

void Window::WindowSizeCallback(GLFWwindow *window, int width, int height) {
  width_ = width;
  height_ = height;

  glViewport(0, 0, width, height);
}

void Window::CursorPosCallback(GLFWwindow *window, double xPos, double yPos) {
  if (!isInScene)
    return;
  // auto *scene = Application::getInstance()->getWindow()->getScene();
  // scene->getMainCamera()->UpdateCamera(xPos, yPos);
}

void Window::CreateWindow(int width, int height, std::string title) {
  width_ = width;
  height_ = height;
  m_Window = glfwCreateWindow(width, height, title.c_str(), NULL, NULL);

  if (!m_Window)
    exit(-1);

  glfwMakeContextCurrent(m_Window);

  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    exit(-1);

  glfwSetKeyCallback(m_Window, KeyCallback);
  glfwSetFramebufferSizeCallback(m_Window, WindowSizeCallback);
  glfwSetCursorPosCallback(m_Window, CursorPosCallback);

  glViewport(0, 0, width, height);

  glEnable(GL_DEPTH_TEST);
}

void Window::OnUpdate() {
  glfwPollEvents();

  glfwSwapBuffers(m_Window);
}
