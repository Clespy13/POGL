#include "Application.hh"
#include "ImGuiLayer.hh"

int main() {
  Application *app = new Application();
  app->PushLayer(new ImGuiLayer());
  app->Run();

  return 0;
}
