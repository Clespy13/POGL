#pragma once

#include <GLFW/glfw3.h>
#include <glad/glad.h>

class FrameBuffer {
public:
  FrameBuffer(unsigned int width, unsigned int height);
  ~FrameBuffer();

  void Bind() const;
  void Unbind() const;

  void Resize(unsigned int newWidth, unsigned int newHeight);

  GLuint GetTextureID() const { return colorTexture_; }
  GLuint GetFBO() const { return fbo_; }

private:
  GLuint fbo_;
  GLuint colorTexture_;
  GLuint rbo_;
  unsigned int width_, height_;

  void Init();
  void Cleanup();
};
