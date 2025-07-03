#pragma once

#include "Vector.hh"
#include <cmath>

namespace math {

class quat {
public:
  float w, x, y, z;

  quat() : w(float(1)), x(float(0)), y(float(0)), z(float(0)) {}
  quat(float w, float x, float y, float z) : w(w), x(x), y(y), z(z) {}
  quat(float scalar, const vec<3, float> &v)
      : w(scalar), x(v.x()), y(v.y()), z(v.z()) {}

  quat(const vec3 &euler) {
    float roll = euler.x();  // X axis (roll)
    float pitch = euler.y(); // Y axis (pitch)
    float yaw = euler.z();   // Z axis (yaw)

    float cy = cos(yaw * 0.5f);
    float sy = sin(yaw * 0.5f);
    float cp = cos(pitch * 0.5f);
    float sp = sin(pitch * 0.5f);
    float cr = cos(roll * 0.5f);
    float sr = sin(roll * 0.5f);

    w = cr * cp * cy + sr * sp * sy;
    x = sr * cp * cy - cr * sp * sy;
    y = cr * sp * cy + sr * cp * sy;
    z = cr * cp * sy - sr * sp * cy;

    normalize();
    // float roll = euler.z();  // Z-axis rotation
    // float pitch = euler.x(); // X-axis rotation
    // float yaw = euler.y();   // Y-axis rotation

    // float cr = cos(roll * 0.5f);
    // float sr = sin(roll * 0.5f);
    // float cp = cos(pitch * 0.5f);
    // float sp = sin(pitch * 0.5f);
    // float cy = cos(yaw * 0.5f);
    // float sy = sin(yaw * 0.5f);

    // // ZYX order quaternion multiplication
    // w = cr * cp * cy + sr * sp * sy;
    // x = sr * cp * cy - cr * sp * sy;
    // y = cr * sp * cy + sr * cp * sy;
    // z = cr * cp * sy - sr * sp * cy;

    // // Normalize to ensure unit quaternion
    // normalize();
  }

  float &operator[](int index) {
    switch (index) {
    case 0:
      return w; // scalar/real part
    case 1:
      return x; // i component
    case 2:
      return y; // j component
    case 3:
      return z; // k component
    default:
      throw std::out_of_range("Quaternion index out of range [0-3]");
    }
  }

  // Const subscript operator - read-only access
  const float &operator[](int index) const {
    switch (index) {
    case 0:
      return w; // scalar/real part
    case 1:
      return x; // i component
    case 2:
      return y; // j component
    case 3:
      return z; // k component
    default:
      throw std::out_of_range("Quaternion index out of range [0-3]");
    }
  }

  // Quaternion multiplication (formula is correct)
  quat operator*(const quat &other) const {
    quat result(w * other.w - x * other.x - y * other.y - z * other.z,
                w * other.x + x * other.w + y * other.z - z * other.y,
                w * other.y - x * other.z + y * other.w + z * other.x,
                w * other.z + x * other.y - y * other.x + z * other.w);

    // Normalize the result to prevent accumulation of floating-point errors
    result.normalize();
    return result;
  }

  quat conjugate() const { return quat(w, -x, -y, -z); }

  // Add length calculation
  float length() const { return std::sqrt(w * w + x * x + y * y + z * z); }

  // Add length squared (more efficient when you don't need the actual length)
  float lengthSquared() const { return w * w + x * x + y * y + z * z; }

  // Add normalization method
  void normalize() {
    float len = length();
    if (len > 1e-10f) {
      float inv_len = 1.0f / len;
      w *= inv_len;
      x *= inv_len;
      y *= inv_len;
      z *= inv_len;
    } else {
      // Handle degenerate case
      w = 1.0f;
      x = y = z = 0.0f;
    }
  }

  quat normalized() const {
    quat result = *this;
    result.normalize();
    return result;
  }

  // Check if quaternion is approximately unit length
  bool isNormalized(float tolerance = 1e-6f) const {
    float lenSq = lengthSquared();
    return std::abs(lenSq - 1.0f) < tolerance;
  }

  float squaredNorm() const { return w * w + x * x + y * y + z * z; }
};

inline quat operator-(const quat &a, const quat &b) {
  return quat(a.w - b.w, a.x - b.x, a.y - b.y, a.z - b.z);
}

inline quat operator+(const quat &a, const quat &b) {
  return quat(a.w + b.w, a.x + b.x, a.y + b.y, a.z + b.z);
}

inline quat operator-(const quat &q) { return quat(-q.w, -q.x, -q.y, -q.z); }

// operator* for scalar multiplication
inline quat operator*(const quat &q, float scalar) {
  return quat(q.w * scalar, q.x * scalar, q.y * scalar, q.z * scalar); 
}

} // namespace math
