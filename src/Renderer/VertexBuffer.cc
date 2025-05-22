#include "VertexBuffer.hh"

#include <glad/glad.h>

VertexBuffer::VertexBuffer(float *vertices, size_t size) {
  glGenBuffers(1, &m_VBO);
  Bind();
  glBufferData(GL_ARRAY_BUFFER, size * sizeof(float), vertices, GL_STATIC_DRAW);
}

VertexBuffer::~VertexBuffer() { glDeleteBuffers(1, &m_VBO); }

void VertexBuffer::Bind() { glBindBuffer(GL_ARRAY_BUFFER, m_VBO); }

void VertexBuffer::Unbind() { glBindBuffer(GL_ARRAY_BUFFER, 0); }
