#pragma once

#include "fwd.hh"
#include <cmath>
#include <vector>

class Renderer {
public:
  static std::vector<Vertex> DrawCube(float width);
  static std::vector<Vertex> DrawRect(float width, float height,
                                      float depth = 1.0f);
  static std::vector<Vertex> DrawPlane(float width, float height);
  static std::vector<Vertex> DrawCylinder(float height, float radius,
                                          int segments);
  static std::vector<Vertex> DrawSphere(float radius, int latSegments,
                                        int lonSegments);
};
