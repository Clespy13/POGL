#include "Renderer.hh"
#include <vector>

#include "VertexBuffer.hh"
#include "VertexArray.hh"
#include "ImGuiLayer.hh"

std::vector<Vertex> Renderer::DrawCube(float width) {
  std::vector<Vertex> vertices;
  float half = width / 2.0f;

  struct FaceVertex {
    math::vec3 pos;
    math::vec3 normal;
    math::vec2 texCoord;
  };

  std::vector<FaceVertex> front = {{{-half, -half, half}, {0, 0, 1}, {0, 0}},
                                   {{half, -half, half}, {0, 0, 1}, {1, 0}},
                                   {{half, half, half}, {0, 0, 1}, {1, 1}},
                                   {{-half, half, half}, {0, 0, 1}, {0, 1}}};

  std::vector<FaceVertex> back = {{{half, -half, -half}, {0, 0, -1}, {0, 0}},
                                  {{-half, -half, -half}, {0, 0, -1}, {1, 0}},
                                  {{-half, half, -half}, {0, 0, -1}, {1, 1}},
                                  {{half, half, -half}, {0, 0, -1}, {0, 1}}};

  std::vector<FaceVertex> left = {{{-half, -half, -half}, {-1, 0, 0}, {0, 0}},
                                  {{-half, -half, half}, {-1, 0, 0}, {1, 0}},
                                  {{-half, half, half}, {-1, 0, 0}, {1, 1}},
                                  {{-half, half, -half}, {-1, 0, 0}, {0, 1}}};

  std::vector<FaceVertex> right = {{{half, -half, half}, {1, 0, 0}, {0, 0}},
                                   {{half, -half, -half}, {1, 0, 0}, {1, 0}},
                                   {{half, half, -half}, {1, 0, 0}, {1, 1}},
                                   {{half, half, half}, {1, 0, 0}, {0, 1}}};

  std::vector<FaceVertex> top = {{{-half, half, half}, {0, 1, 0}, {0, 0}},
                                 {{half, half, half}, {0, 1, 0}, {1, 0}},
                                 {{half, half, -half}, {0, 1, 0}, {1, 1}},
                                 {{-half, half, -half}, {0, 1, 0}, {0, 1}}};

  std::vector<FaceVertex> bottom = {{{-half, -half, -half}, {0, -1, 0}, {0, 0}},
                                    {{half, -half, -half}, {0, -1, 0}, {1, 0}},
                                    {{half, -half, half}, {0, -1, 0}, {1, 1}},
                                    {{-half, -half, half}, {0, -1, 0}, {0, 1}}};

  std::vector<std::vector<FaceVertex>> faces = {front, back, left,
                                                right, top,  bottom};

  for (const auto &face : faces) {
    for (int i : {0, 1, 2}) {
      Vertex v;
      v.position = face[i].pos;
      v.normal = face[i].normal;
      v.texCoord = face[i].texCoord;
      v.color = {1.0f, 1.0f, 1.0f};
      vertices.push_back(v);
    }
    for (int i : {0, 2, 3}) {
      Vertex v;
      v.position = face[i].pos;
      v.normal = face[i].normal;
      v.texCoord = face[i].texCoord;
      v.color = {1.0f, 1.0f, 1.0f};
      vertices.push_back(v);
    }
  }

  return vertices;
}

std::vector<Vertex> Renderer::DrawRect(float width, float height, float depth) {
  std::vector<Vertex> vertices;
  float halfW = width / 2.0f;
  float halfH = height / 2.0f;
  float halfD = depth / 2.0f;

  struct FaceVertex {
    math::vec3 pos;
    math::vec3 normal;
    math::vec2 texCoord;
  };

  std::vector<FaceVertex> front = {{{-halfW, -halfH, halfD}, {0, 0, 1}, {0, 0}},
                                   {{halfW, -halfH, halfD}, {0, 0, 1}, {1, 0}},
                                   {{halfW, halfH, halfD}, {0, 0, 1}, {1, 1}},
                                   {{-halfW, halfH, halfD}, {0, 0, 1}, {0, 1}}};

  std::vector<FaceVertex> back = {
      {{halfW, -halfH, -halfD}, {0, 0, -1}, {0, 0}},
      {{-halfW, -halfH, -halfD}, {0, 0, -1}, {1, 0}},
      {{-halfW, halfH, -halfD}, {0, 0, -1}, {1, 1}},
      {{halfW, halfH, -halfD}, {0, 0, -1}, {0, 1}}};

  std::vector<FaceVertex> left = {
      {{-halfW, -halfH, -halfD}, {-1, 0, 0}, {0, 0}},
      {{-halfW, -halfH, halfD}, {-1, 0, 0}, {1, 0}},
      {{-halfW, halfH, halfD}, {-1, 0, 0}, {1, 1}},
      {{-halfW, halfH, -halfD}, {-1, 0, 0}, {0, 1}}};

  std::vector<FaceVertex> right = {{{halfW, -halfH, halfD}, {1, 0, 0}, {0, 0}},
                                   {{halfW, -halfH, -halfD}, {1, 0, 0}, {1, 0}},
                                   {{halfW, halfH, -halfD}, {1, 0, 0}, {1, 1}},
                                   {{halfW, halfH, halfD}, {1, 0, 0}, {0, 1}}};

  std::vector<FaceVertex> top = {{{-halfW, halfH, halfD}, {0, 1, 0}, {0, 0}},
                                 {{halfW, halfH, halfD}, {0, 1, 0}, {1, 0}},
                                 {{halfW, halfH, -halfD}, {0, 1, 0}, {1, 1}},
                                 {{-halfW, halfH, -halfD}, {0, 1, 0}, {0, 1}}};

  std::vector<FaceVertex> bottom = {
      {{-halfW, -halfH, -halfD}, {0, -1, 0}, {0, 0}},
      {{halfW, -halfH, -halfD}, {0, -1, 0}, {1, 0}},
      {{halfW, -halfH, halfD}, {0, -1, 0}, {1, 1}},
      {{-halfW, -halfH, halfD}, {0, -1, 0}, {0, 1}}};

  std::vector<std::vector<FaceVertex>> faces = {front, back, left,
                                                right, top,  bottom};

  for (const auto &face : faces) {
    for (int i : {0, 1, 2}) {
      Vertex v;
      v.position = face[i].pos;
      v.normal = face[i].normal;
      v.texCoord = face[i].texCoord;
      v.color = {1.0f, 1.0f, 1.0f};
      vertices.push_back(v);
    }
    for (int i : {0, 2, 3}) {
      Vertex v;
      v.position = face[i].pos;
      v.normal = face[i].normal;
      v.texCoord = face[i].texCoord;
      v.color = {1.0f, 1.0f, 1.0f};
      vertices.push_back(v);
    }
  }

  return vertices;
}

std::vector<Vertex> Renderer::DrawPlane(float width, float height) {
  return DrawRect(width, height, 0.01f);
}

std::vector<Vertex> Renderer::DrawCylinder(float height, float radius,
                                           int segments) {
  std::vector<Vertex> vertices;
  float halfHeight = height / 2.0f;
  float angleStep = 2.0f * M_PI / segments;

  for (int i = 0; i < segments; ++i) {
    float angle1 = i * angleStep;
    float angle2 = (i + 1) * angleStep;
    float x1 = radius * cos(angle1);
    float z1 = radius * sin(angle1);
    float x2 = radius * cos(angle2);
    float z2 = radius * sin(angle2);

    float nx1 = cos(angle1);
    float nz1 = sin(angle1);
    float nx2 = cos(angle2);
    float nz2 = sin(angle2);

    float u1 = (float)i / segments;
    float u2 = (float)(i + 1) / segments;

    Vertex v1 = {{x1, -halfHeight, z1},
                 {1.0f, 1.0f, 1.0f},
                 {u1, 0.0f},
                 {nx1, 0.0f, nz1}};
    Vertex v2 = {
        {x1, halfHeight, z1}, {1.0f, 1.0f, 1.0f}, {u1, 1.0f}, {nx1, 0.0f, nz1}};
    Vertex v3 = {
        {x2, halfHeight, z2}, {1.0f, 1.0f, 1.0f}, {u2, 1.0f}, {nx2, 0.0f, nz2}};
    vertices.insert(vertices.end(), {v1, v2, v3});

    Vertex v4 = {{x1, -halfHeight, z1},
                 {1.0f, 1.0f, 1.0f},
                 {u1, 0.0f},
                 {nx1, 0.0f, nz1}};
    Vertex v5 = {
        {x2, halfHeight, z2}, {1.0f, 1.0f, 1.0f}, {u2, 1.0f}, {nx2, 0.0f, nz2}};
    Vertex v6 = {{x2, -halfHeight, z2},
                 {1.0f, 1.0f, 1.0f},
                 {u2, 0.0f},
                 {nx2, 0.0f, nz2}};
    vertices.insert(vertices.end(), {v4, v5, v6});
  }

  Vertex topCenter = {
      {0, halfHeight, 0}, {1.0f, 1.0f, 1.0f}, {0.5f, 0.5f}, {0, 1, 0}};
  for (int i = 0; i < segments; ++i) {
    float angle1 = i * angleStep;
    float angle2 = (i + 1) * angleStep;
    float x1 = radius * cos(angle1);
    float z1 = radius * sin(angle1);
    float x2 = radius * cos(angle2);
    float z2 = radius * sin(angle2);

    Vertex v1 = {{x1, halfHeight, z1},
                 {1.0f, 1.0f, 1.0f},
                 {(float)(0.5f + 0.5f * cos(angle1)),
                  (float)(0.5f + 0.5f * sin(angle1))},
                 {0, 1, 0}};
    Vertex v2 = {{x2, halfHeight, z2},
                 {1.0f, 1.0f, 1.0f},
                 {(float)(0.5f + 0.5f * cos(angle2)),
                  (float)(0.5f + 0.5f * sin(angle2))},
                 {0, 1, 0}};

    vertices.insert(vertices.end(), {topCenter, v1, v2});
  }

  Vertex bottomCenter = {
      {0, -halfHeight, 0}, {1.0f, 1.0f, 1.0f}, {0.5f, 0.5f}, {0, -1, 0}};
  for (int i = 0; i < segments; ++i) {
    float angle1 = i * angleStep;
    float angle2 = (i + 1) * angleStep;
    float x1 = radius * cos(angle1);
    float z1 = radius * sin(angle1);
    float x2 = radius * cos(angle2);
    float z2 = radius * sin(angle2);

    Vertex v1 = {{x1, -halfHeight, z1},
                 {1.0f, 1.0f, 1.0f},
                 {(float)(0.5f + 0.5f * cos(angle1)),
                  (float)(0.5f + 0.5f * sin(angle1))},
                 {0, -1, 0}};
    Vertex v2 = {{x2, -halfHeight, z2},
                 {1.0f, 1.0f, 1.0f},
                 {(float)(0.5f + 0.5f * cos(angle2)),
                  (float)(0.5f + 0.5f * sin(angle2))},
                 {0, -1, 0}};

    vertices.insert(vertices.end(), {bottomCenter, v2, v1});
  }

  return vertices;
}

std::vector<Vertex> Renderer::DrawSphere(float radius, int latSegments,
                                         int lonSegments) {
  std::vector<Vertex> vertices;

  for (int lat = 0; lat <= latSegments; ++lat) {
    float theta = lat * M_PI / latSegments;
    float sinTheta = sin(theta);
    float cosTheta = cos(theta);

    for (int lon = 0; lon <= lonSegments; ++lon) {
      float phi = lon * 2 * M_PI / lonSegments;
      float sinPhi = sin(phi);
      float cosPhi = cos(phi);

      float x = radius * sinTheta * cosPhi;
      float y = radius * cosTheta;
      float z = radius * sinTheta * sinPhi;

      math::vec3 normal = {sinTheta * cosPhi, cosTheta, sinTheta * sinPhi};

      float u = (float)lon / lonSegments;
      float v = (float)lat / latSegments;

      if (lat < latSegments && lon < lonSegments) {
        int current = lat * (lonSegments + 1) + lon;
        int next = current + lonSegments + 1;

        auto getVertex = [&](int latIdx, int lonIdx) -> Vertex {
          float t = latIdx * M_PI / latSegments;
          float p = lonIdx * 2 * M_PI / lonSegments;
          float st = sin(t), ct = cos(t), sp = sin(p), cp = cos(p);

          Vertex v;
          v.position = {radius * st * cp, radius * ct, radius * st * sp};
          v.normal = {st * cp, ct, st * sp};
          v.texCoord = {(float)lonIdx / lonSegments,
                        (float)latIdx / latSegments};
          v.color = {1.0f, 1.0f, 1.0f};
          return v;
        };

        Vertex v1 = getVertex(lat, lon);
        Vertex v2 = getVertex(lat, lon + 1);
        Vertex v3 = getVertex(lat + 1, lon + 1);
        Vertex v4 = getVertex(lat + 1, lon);

        vertices.insert(vertices.end(), {v1, v2, v3});
        vertices.insert(vertices.end(), {v1, v3, v4});
      }
    }
  }

  return vertices;
}

void Renderer::DrawLine(const math::vec3 &start,
                                        const math::vec3 &end,
                                        const math::vec3 &color, ImGuiLayer* imguiLayer) {
  Vertex v1;
  v1.position = start;
  v1.color = color;
  v1.texCoord = {0.0f, 0.0f};
  v1.normal = {0.0f, 0.0f, 0.0f};

  Vertex v2;
  v2.position = end;
  v2.color = color;
  v2.texCoord = {1.0f, 1.0f};
  v2.normal = {0.0f, 0.0f, 0.0f};

  // actually draw the line using the vertices using gl
  auto vao = new VertexArray();
  vao->Bind();

  std::vector<Vertex> vertices = {v1, v2};
  auto vbo = new VertexBuffer(vertices);
  vbo->Bind();

  Shader* shader = new Shader("assets/line.vs", "assets/line.fs");
  shader->Use();

  glEnableVertexAttribArray(0); // aPos
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));

  glUniformMatrix4fv(glGetUniformLocation(shader->getID(), "u_ViewProjection"),
                     1, GL_FALSE, math::ptr(imguiLayer->getMainCamera()->getProjectionMatrix() * imguiLayer->getMainCamera()->getViewMatrix()));

  glUniform3f(glGetUniformLocation(shader->getID(), "u_Color"), color.x(),
              color.y(), color.z());

  glLineWidth(2.0f); 

  glDrawArrays(GL_LINES, 0, 2);
  vbo->Unbind();
  vao->Unbind();
  delete vbo;
  delete vao;
}