#include "ObjectReader.hh"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

std::tuple<std::string, std::vector<Vertex>, entity::MaterialComponent>
ObjectReader::readObject(const fs::path &filePath) {
  if (!fs::exists(filePath)) {
    throw std::runtime_error("File does not exist: " + filePath.string());
  }

  std::ifstream fileStream(filePath);
  if (!fileStream.is_open()) {
    throw std::runtime_error("Failed to open file: " + filePath.string());
  }

  entity::MaterialComponent material;

  std::vector<Vertex> vertices;

  std::string line;

  std::string name;
  std::vector<math::vec3> tempPositions;
  std::vector<math::vec2> tempTexCoords;
  std::vector<math::vec3> tempNormals;

  while (std::getline(fileStream, line)) {
    std::istringstream ss(line);
    std::string type;
    ss >> type;

    if (type == "#")
      continue;

    if (type == "o")
      ss >> name;

    if (type == "v") {
      math::vec3 pos;
      ss >> pos.x() >> pos.y() >> pos.z();
      tempPositions.push_back(pos);
    }

    if (type == "vn") {
      math::vec3 norm;
      ss >> norm.x() >> norm.y() >> norm.z();
      tempNormals.push_back(norm);
    }

    if (type == "vt") {
      math::vec2 tex;
      ss >> tex.x() >> tex.y();
      tempTexCoords.push_back(tex);
    }

    // if (first == "s")
    //   smooth_shading_ = static_cast<bool>(std::stoi(splits[1]));

    if (type == "f") {
      std::string vertexString;
      for (int i = 0; i < 3; ++i) {
        ss >> vertexString;
        std::istringstream vs(vertexString);
        std::string indexStr;
        std::vector<int> indices;

        while (std::getline(vs, indexStr, '/')) {
          indices.push_back(indexStr.empty() ? 0 : std::stoi(indexStr));
        }

        Vertex vertex;
        vertex.position = tempPositions[indices[0] - 1];
        if (indices.size() > 1 && indices[1] > 0)
          vertex.texCoord = tempTexCoords[indices[1] - 1];
        if (indices.size() > 2 && indices[2] > 0)
          vertex.normal = tempNormals[indices[2] - 1];

        vertices.push_back(vertex);
      }
    }

    if (type == "mtllib") {
      std::string path;
      ss >> path;
      material = ObjectReader::readMaterial(filePath.parent_path().string() +
                                            "/" + path);
    }
  }

  if (name.empty())
    name = filePath.stem();

  fileStream.close();

  return std::make_tuple(name, vertices, material);
}

entity::MaterialComponent ObjectReader::readMaterial(const fs::path &filePath) {
  if (!fs::exists(filePath)) {
    throw std::runtime_error("File does not exist: " + filePath.string());
  }

  std::ifstream fileStream(filePath);
  if (!fileStream.is_open()) {
    throw std::runtime_error("Failed to open file: " + filePath.string());
  }

  entity::MaterialComponent material;

  std::string line;

  std::string name;

  while (std::getline(fileStream, line)) {
    std::istringstream ss(line);
    std::string type;
    ss >> type;

    if (type == "newmtl")
      ss >> name;

    if (type == "Ns")
      ss >> material.shininess;

    if (type == "Ka")
      ss >> material.ambient.x() >> material.ambient.y() >>
          material.ambient.z();

    if (type == "Kd")
      ss >> material.diffuse.x() >> material.diffuse.y() >>
          material.diffuse.z();

    if (type == "Ks")
      ss >> material.specular.x() >> material.specular.y() >>
          material.specular.z();

    if (type == "Ke")
      ss >> material.emissive.x() >> material.emissive.y() >>
          material.emissive.z();

    if (type == "Ni")
      ss >> material.indexOfRefraction;

    if (type == "d")
      ss >> material.alpha;

    if (type == "illum")
      ss >> material.illuminationModel;
  }

  if (name.empty())
    name = filePath.stem();

  return material;
}
