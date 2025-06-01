#include "FrameBuffer.hh"
#include "Renderer/Shader.hh"

#include <iostream>

FrameBuffer::FrameBuffer(const FrameBufferSpecifications &specs)
    : specs_(specs) {
  Create();
}

FrameBuffer::~FrameBuffer() { Cleanup(); }

void FrameBuffer::Cleanup() {
  glDeleteFramebuffers(1, &id_);
  glDeleteTextures(1, &colorTexture_);
  glDeleteTextures(1, &intTexture_);
  glDeleteTextures(1, &depthTexture_);
}

void FrameBuffer::Create() {
  glCreateFramebuffers(1, &id_);
  glBindFramebuffer(GL_FRAMEBUFFER, id_);

  glCreateTextures(GL_TEXTURE_2D, 1, &colorTexture_);
  glBindTexture(GL_TEXTURE_2D, colorTexture_);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, specs_.Width, specs_.Height, 0,
               GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                         colorTexture_, 0);

  glCreateTextures(GL_TEXTURE_2D, 1, &intTexture_);
  glBindTexture(GL_TEXTURE_2D, intTexture_);
  glTexStorage2D(GL_TEXTURE_2D, 1, GL_R32I, specs_.Width, specs_.Height);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D,
                         intTexture_, 0);

  glCreateTextures(GL_TEXTURE_2D, 1, &depthTexture_);
  glBindTexture(GL_TEXTURE_2D, depthTexture_);
  glTexStorage2D(GL_TEXTURE_2D, 1, GL_DEPTH24_STENCIL8, specs_.Width,
                 specs_.Height);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT,
                         GL_TEXTURE_2D, depthTexture_, 0);

  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    std::cerr << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!"
              << std::endl;

  GLenum buffers[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
  glDrawBuffers(2, buffers);

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void FrameBuffer::Bind() const {
  glBindFramebuffer(GL_FRAMEBUFFER, id_);
  glViewport(0, 0, specs_.Width, specs_.Height);
}

void FrameBuffer::ClearAttachment(int textureIndex, int value) {
  glClearTexImage(intTexture_, 0, GL_RED_INTEGER, GL_INT, &value);
}

void FrameBuffer::Unbind() const { glBindFramebuffer(GL_FRAMEBUFFER, 0); }

void FrameBuffer::Resize(unsigned int width, unsigned int height) {
  specs_.Width = width;
  specs_.Height = height;

  Cleanup();
  Create();
}

int FrameBuffer::ReadPixel(int textureIndex, int x, int y) {
  int pixelData;

  glReadBuffer(GL_COLOR_ATTACHMENT0 + textureIndex);
  glReadPixels(x, y, 1, 1, GL_RED_INTEGER, GL_INT, &pixelData);

  return pixelData;
}
