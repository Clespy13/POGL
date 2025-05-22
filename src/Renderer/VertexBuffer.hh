#pragma once

#include <vector>

class VertexBuffer {
public:
  VertexBuffer(float *vertices, size_t size);

  template <typename DATA_TYPE> VertexBuffer(std::vector<DATA_TYPE> vertices);
  ~VertexBuffer();

  void Bind();
  void Unbind();

private:
  unsigned int m_VBO;
};

#include "VertexBuffer.hxx"
