#pragma once

#include <cstdint>
#include <filesystem>

namespace fs = std::filesystem;

class Texture {
public:
  Texture(fs::path filename);
  ~Texture();

  void Bind(uint32_t slot);

private:
  unsigned int m_ID;
  int m_Width, m_Height, m_Channels;
};
