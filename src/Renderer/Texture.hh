#pragma once

#include <cstdint>
#include <filesystem>

namespace fs = std::filesystem;

class Texture {
public:
  Texture() = default;
  Texture(fs::path filename);
  Texture(fs::path filename, int wrapS, int wrapT, int minFilter, int magFilter);
  ~Texture();

  void Bind(uint32_t slot = 0);

  unsigned int getID() const { return m_ID; }

private:
  unsigned int m_ID;
  int m_Width, m_Height, m_Channels;
};
