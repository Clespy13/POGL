#include "IndexBuffer.hh"

#include <glad/glad.h>

IndexBuffer::IndexBuffer(unsigned int *indices, size_t size) {
  glGenBuffers(1, &m_EBO);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_EBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, size * sizeof(unsigned int), indices,
               GL_STATIC_DRAW);
}

IndexBuffer::IndexBuffer(std::vector<unsigned int> indices) {
  IndexBuffer(indices.data(), indices.size());
}

IndexBuffer::~IndexBuffer() {}
void IndexBuffer::Bind() { glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_EBO); }

void IndexBuffer::Unbind() { glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0); }
