#pragma once

#include <GLFW/glfw3.h>
#include <glad/glad.h>
#include <glm/glm.hpp>

struct FrameBufferSpecifications {
  unsigned int Width, Height;
  unsigned int Samples = 1;
};

class FrameBuffer {
public:
  FrameBuffer(const FrameBufferSpecifications &specs);
  ~FrameBuffer();

  void Bind() const;
  void Unbind() const;

  void Create();
  void Resize(unsigned int width, unsigned int height);

  void ClearAttachment(int textureIndex, int value);

  int ReadPixel(int textureIndex, int x, int y);

  GLuint GetColorTextureID() const { return colorTexture_; }
  GLuint GetDepthTextureID() const { return depthTexture_; }
  GLuint GetID() const { return id_; }

  unsigned int GetWidth() { return width_; }
  unsigned int GetHeight() { return height_; }

  inline FrameBufferSpecifications &getSpecs() { return specs_; }

private:
  FrameBufferSpecifications specs_;
  GLuint id_;
  GLuint colorTexture_;
  GLuint intTexture_;
  GLuint depthTexture_;
  unsigned int width_, height_;

  void Cleanup();
};
