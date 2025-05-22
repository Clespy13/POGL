#pragma once

#include "Renderer/Shader.hh"
#include "VertexBuffer.hh"

template <typename DATA_TYPE>
VertexBuffer::VertexBuffer(std::vector<DATA_TYPE> vertices) {
  glGenBuffers(1, &m_VBO);
  Bind();
  glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(DATA_TYPE),
               vertices.data(), GL_STATIC_DRAW);
}
