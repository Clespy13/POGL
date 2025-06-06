#pragma once

#include "fwd.hh"
#include <filesystem>
#include <vector>

namespace fs = std::filesystem;

// This is a class to manage reading of object files from blender and maybe more
// formats later
class ObjectReader {
public:
  static std::pair<std::string, std::vector<Vertex>>
  readObject(const fs::path &filePath);
};
