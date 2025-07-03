#pragma once

#include <string>
#include "ImGuiLayer.hh"

class SceneManager {
public:
    static void LoadScene(const std::string &fileName, const ImGuiLayer* imguiLayer);
    static void SaveScene(const std::string &fileName, const ImGuiLayer* imguiLayer);
    static void NewScene(ImGuiLayer* imguiLayer);
};