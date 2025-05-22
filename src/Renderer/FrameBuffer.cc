#include "FrameBuffer.hh"

#include <iostream>

FrameBuffer::FrameBuffer(unsigned int width, unsigned int height)
    : fbo_(0), colorTexture_(0), rbo_(0), width_(width), height_(height) {
  Init();
}

FrameBuffer::~FrameBuffer() { Cleanup(); }

void FrameBuffer::Init() {
  // Generate framebuffer
  glGenFramebuffers(1, &fbo_);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo_);

  // Create color texture
  glGenTextures(1, &colorTexture_);
  glBindTexture(GL_TEXTURE_2D, colorTexture_);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width_, height_, 0, GL_RGB,
               GL_UNSIGNED_BYTE, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                         colorTexture_, 0);

  // Create renderbuffer for depth and stencil
  glGenRenderbuffers(1, &rbo_);
  glBindRenderbuffer(GL_RENDERBUFFER, rbo_);
  glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width_, height_);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT,
                            GL_RENDERBUFFER, rbo_);

  // Check framebuffer completeness
  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    std::cerr << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!"
              << std::endl;

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void FrameBuffer::Cleanup() {
  glDeleteFramebuffers(1, &fbo_);
  glDeleteTextures(1, &colorTexture_);
  glDeleteRenderbuffers(1, &rbo_);
}

void FrameBuffer::Resize(unsigned int newWidth, unsigned int newHeight) {
  if (newWidth == width_ && newHeight == height_)
    return;

  width_ = newWidth;
  height_ = newHeight;

  Cleanup();
  Init();
}

void FrameBuffer::Bind() const {
  glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
  glViewport(0, 0, width_, height_);
}

void FrameBuffer::Unbind() const { glBindFramebuffer(GL_FRAMEBUFFER, 0); }
