#pragma once

#include "ECS/core.hh"
#include "fwd.hh"
#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// This is a class to manage reading of object files from blender and maybe more
// formats later
class ObjectReader {
public:
  static std::tuple<std::string, std::vector<Vertex>, entity::MaterialComponent>
  readObject(const fs::path &filePath);

  static entity::MaterialComponent readMaterial(const fs::path &filePath);
};
