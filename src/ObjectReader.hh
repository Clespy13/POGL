#pragma once

#include "Object.hh"
#include "fwd.hh"
#include <filesystem>
#include <glm/glm.hpp>
#include <vector>

namespace fs = std::filesystem;

// This is a class to manage reading of object files from blender and maybe more
// formats later
class ObjectReader {
private:
  static std::vector<Vertex> vertices_;
  static int id;

public:
  static Object *readObject(const fs::path &filePath);
};
