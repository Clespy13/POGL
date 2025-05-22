#pragma once

#include <vector>

class IndexBuffer {
public:
  IndexBuffer(unsigned int *indices, size_t size);
  IndexBuffer(std::vector<unsigned int> indices);
  ~IndexBuffer();

  void Bind();
  void Unbind();

private:
  unsigned int m_EBO;
};
