#include "Texture.hh"

#include <glad/glad.h>
#include <iostream>
#include <stb/stb_image.h>

Texture::Texture(fs::path filename) {
  // tell stb_image.h to flip loaded texture's on the y-axis.
  stbi_set_flip_vertically_on_load(true);

  unsigned char *data =
      stbi_load(filename.c_str(), &m_Width, &m_Height, &m_Channels, 0);

  if (!data) {
    std::cout << "Failed to load texture" << std::endl;
    return;
  }
  GLenum dataFormat = 0;

  if (m_Channels == 4)
    dataFormat = GL_RGBA;
  else if (m_Channels == 3)
    dataFormat = GL_RGB;

  glGenTextures(1, &m_ID);
  glBindTexture(GL_TEXTURE_2D, m_ID);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, m_Width, m_Height, 0, dataFormat,
               GL_UNSIGNED_BYTE, data);
  glGenerateMipmap(GL_TEXTURE_2D);

  stbi_image_free(data);
}

Texture::Texture(fs::path filename, int wrapS, int wrapT, int minFilter, int magFilter)
{
  // tell stb_image.h to flip loaded texture's on the y-axis.
  stbi_set_flip_vertically_on_load(true);

  unsigned char *data =
      stbi_load(filename.c_str(), &m_Width, &m_Height, &m_Channels, 0);

  if (!data) {
    std::cout << "Failed to load texture" << std::endl;
    return;
  }
  GLenum dataFormat = 0;

  if (m_Channels == 4)
    dataFormat = GL_RGBA;
  else if (m_Channels == 3)
    dataFormat = GL_RGB;

  glGenTextures(1, &m_ID);
  glBindTexture(GL_TEXTURE_2D, m_ID);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapS);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapT);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magFilter);

  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, m_Width, m_Height, 0, dataFormat,
               GL_UNSIGNED_BYTE, data);
  glGenerateMipmap(GL_TEXTURE_2D);

  stbi_image_free(data);
}


Texture::~Texture() { glDeleteTextures(1, &m_ID); }

void Texture::Bind(uint32_t slot) {
  glActiveTexture(GL_TEXTURE0 + slot);
  glBindTexture(GL_TEXTURE_2D, m_ID);
}
