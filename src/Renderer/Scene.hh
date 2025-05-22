#pragma once

#include "Object.hh"
#include <vector>

class Scene {
public:
  inline std::vector<Object *> getObjects() { return objects_; }
  inline void addObject(Object *obj) { objects_.push_back(obj); }
  inline void popObject(Object *obj) {
    objects_.erase(std::remove(objects_.begin(), objects_.end(), obj),
                   objects_.end());
  }

private:
  std::vector<Object *> objects_ = {};
};
