#include "Application.hh"
#include "ImGuiLayer.hh"
#include <GLFW/glfw3.h>

Application *Application::s_Instance = nullptr;

Application::Application() {
  s_Instance = this;

  m_Window = new Window();
  m_Window->CreateWindow(1920, 1080, "Game");
}

Application::~Application() {}

void Application::Run() {
  while (m_Running) {
    glClearColor(0.2f, 0.3f, 0.4f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    for (Layer *layer : m_LayerStack)
      layer->OnUpdate();

    ImGuiLayer::Begin();
    for (Layer *layer : m_LayerStack)
      layer->OnImGuiRender();
    ImGuiLayer::End();

    m_Window->OnUpdate();
  }
}

void Application::PushLayer(Layer *layer) {
  m_LayerStack.PushLayer(layer);
  layer->OnAttach();
}

void Application::PopLayer(Layer *layer) {
  layer->OnDetach();
  m_LayerStack.PopLayer(layer);
}
