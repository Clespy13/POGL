#include "ObjectReader.hh"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

std::vector<Vertex> ObjectReader::vertices_ = {};
int ObjectReader::id = 0;

Object *ObjectReader::readObject(const fs::path &filePath) {
  if (!fs::exists(filePath)) {
    throw std::runtime_error("File does not exist: " + filePath.string());
  }

  std::ifstream fileStream(filePath);
  if (!fileStream.is_open()) {
    throw std::runtime_error("Failed to open file: " + filePath.string());
  }

  vertices_.clear();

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

        vertices_.push_back(vertex);
      }
    }
  }

  if (name.empty())
    name = filePath.stem();

  fileStream.close();

  id++;
  return new Object(name, vertices_, id);
}
