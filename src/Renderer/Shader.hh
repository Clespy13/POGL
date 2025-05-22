#pragma once

#include <filesystem>
#include <glad/glad.h>
#include <string>

namespace fs = std::filesystem;

class Shader {
public:
  Shader(fs::path vertexPath, fs::path fragmentPath);
  ~Shader();

  unsigned int getID() { return m_ID; }

  void Use();

  void setBool(const std::string &name, bool value) const;
  void setInt(const std::string &name, int value) const;
  void setFloat(const std::string &name, float value) const;

private:
  unsigned int m_ID;
};
