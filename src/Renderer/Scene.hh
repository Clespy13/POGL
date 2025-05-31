#pragma once

#include "Object.hh"
#include "Renderer/Camera.hh"
#include "Renderer/FrameBuffer.hh"
#include "Renderer/Shader.hh"
#include <vector>

// struct SceneObject {
//   Object *object;
//   bool isSelected;
// };

// class Scene {
// public:
//   void Init();
//   void Render();
//
//   inline std::vector<SceneObject> getObjects() { return objects_; }
//
//   inline void addObject(Object *obj) {
//     objects_.push_back({.object = obj, .isSelected = false});
//   }
//
//   inline void popObject(Object *obj) {
//     objects_.erase(
//         std::remove_if(objects_.begin(), objects_.end(),
//                        [obj](const SceneObject &s) { return s.object == obj;
//                        }),
//         objects_.end());
//   }
//
//   inline Camera *getMainCamera() { return camera_; }
//
//   inline FrameBuffer *getFBO() { return fbo_; }
//
// private:
//   Camera *camera_;
//   std::vector<SceneObject> objects_ = {};
//
//   FrameBuffer *fbo_;
//   Shader *shader_;
// };
