#pragma once

#include "Matrix.hh"
#include "Vector.hh"
#include "math/Quaternion.hh"

#include <glad/glad.h>

#include <cmath>
#include <ostream>

namespace math {

template <int N, typename T> T dot(const vec<N, T> &a, const vec<N, T> &b) {
  T result(0);
  for (int i = 0; i < N; ++i) {
    result += a[i] * b[i];
  }
  return result;
}

template <typename T> vec<3, T> cross(const vec<3, T> &a, const vec<3, T> &b) {
  return vec<3, T>(a.y() * b.z() - a.z() * b.y(), a.z() * b.x() - a.x() * b.z(),
                   a.x() * b.y() - a.y() * b.x());
}

template <int N, typename T> T length(const vec<N, T> &v) {
  return std::sqrt(dot(v, v));
}

template <int N, typename T> T length2(const vec<N, T> &v) { return dot(v, v); }

template <int N, typename T> vec<N, T> normalize(const vec<N, T> &v) {
  T len = length(v);
  return (len > T(0)) ? v / len : v;
}

template <int N, typename T>
T distance(const vec<N, T> &a, const vec<N, T> &b) {
  return length(b - a);
}

template <int N, typename T>
vec<N, T> mix(const vec<N, T> &a, const vec<N, T> &b, T t) {
  return a * (T(1) - t) + b * t;
}

template <int N, typename T>
vec<N, T> min(const vec<N, T> &a, const vec<N, T> &b) {
  vec<N, T> result;
  for (int i = 0; i < N; ++i) {
    result[i] = (a[i] < b[i]) ? a[i] : b[i];
  }
  return result;
}

template <int N, typename T>
vec<N, T> max(const vec<N, T> &a, const vec<N, T> &b) {
  vec<N, T> result;
  for (int i = 0; i < N; ++i) {
    result[i] = (a[i] > b[i]) ? a[i] : b[i];
  }
  return result;
}
template <int R, int C, typename T>
mat<C, R, T> transpose(const mat<R, C, T> &m) {
  mat<C, R, T> result;
  for (int r = 0; r < R; ++r) {
    for (int c = 0; c < C; ++c) {
      result[r][c] = m[c][r];
    }
  }
  return result;
}

template <typename T> T determinant(const mat<2, 2, T> &m) {
  return m[0][0] * m[1][1] - m[1][0] * m[0][1];
}

template <typename T> T determinant(const mat<3, 3, T> &m) {
  return m[0][0] * (m[1][1] * m[2][2] - m[2][1] * m[1][2]) -
         m[1][0] * (m[0][1] * m[2][2] - m[2][1] * m[0][2]) +
         m[2][0] * (m[0][1] * m[1][2] - m[1][1] * m[0][2]);
}

template <typename T> T determinant(const mat<4, 4, T> &m) {
  T det = m[0][0] * (m[1][1] * (m[2][2] * m[3][3] - m[3][2] * m[2][3]) -
                     m[2][1] * (m[1][2] * m[3][3] - m[3][2] * m[1][3]) +
                     m[3][1] * (m[1][2] * m[2][3] - m[2][2] * m[1][3])) -
          m[1][0] * (m[0][1] * (m[2][2] * m[3][3] - m[3][2] * m[2][3]) -
                     m[2][1] * (m[0][2] * m[3][3] - m[3][2] * m[0][3]) +
                     m[3][1] * (m[0][2] * m[2][3] - m[2][2] * m[0][3])) +
          m[2][0] * (m[0][1] * (m[1][2] * m[3][3] - m[3][2] * m[1][3]) -
                     m[1][1] * (m[0][2] * m[3][3] - m[3][2] * m[0][3]) +
                     m[3][1] * (m[0][2] * m[1][3] - m[1][2] * m[0][3])) -
          m[3][0] * (m[0][1] * (m[1][2] * m[2][3] - m[2][2] * m[1][3]) -
                     m[1][1] * (m[0][2] * m[2][3] - m[2][2] * m[0][3]) +
                     m[2][1] * (m[0][2] * m[1][3] - m[1][2] * m[0][3]));
  return det;
}

template <typename T> mat<2, 2, T> inverse(const mat<2, 2, T> &m) {
  T det = determinant(m);
  assert(std::abs(det) > T(1e-10));
  T inv_det = T(1) / det;

  mat<2, 2, T> result;
  result[0][0] = m[1][1] * inv_det;
  result[0][1] = -m[0][1] * inv_det;
  result[1][0] = -m[1][0] * inv_det;
  result[1][1] = m[0][0] * inv_det;
  return result;
}

template <typename T> mat<3, 3, T> inverse(const mat<3, 3, T> &m) {
  T det = determinant(m);
  assert(std::abs(det) > T(1e-10));
  T inv_det = T(1) / det;

  mat<3, 3, T> result;
  result[0][0] = (m[1][1] * m[2][2] - m[2][1] * m[1][2]) * inv_det;
  result[0][1] = (m[2][1] * m[0][2] - m[0][1] * m[2][2]) * inv_det;
  result[0][2] = (m[0][1] * m[1][2] - m[1][1] * m[0][2]) * inv_det;
  result[1][0] = (m[2][0] * m[1][2] - m[1][0] * m[2][2]) * inv_det;
  result[1][1] = (m[0][0] * m[2][2] - m[2][0] * m[0][2]) * inv_det;
  result[1][2] = (m[1][0] * m[0][2] - m[0][0] * m[1][2]) * inv_det;
  result[2][0] = (m[1][0] * m[2][1] - m[2][0] * m[1][1]) * inv_det;
  result[2][1] = (m[2][0] * m[0][1] - m[0][0] * m[2][1]) * inv_det;
  result[2][2] = (m[0][0] * m[1][1] - m[1][0] * m[0][1]) * inv_det;
  return result;
}

template <typename T> mat<4, 4, T> inverse(const mat<4, 4, T> &m) {
  mat<4, 4, T> inv;

  inv[0][0] = m[1][1] * (m[2][2] * m[3][3] - m[3][2] * m[2][3]) -
              m[2][1] * (m[1][2] * m[3][3] - m[3][2] * m[1][3]) +
              m[3][1] * (m[1][2] * m[2][3] - m[2][2] * m[1][3]);

  inv[1][0] = -(m[1][0] * (m[2][2] * m[3][3] - m[3][2] * m[2][3]) -
                m[2][0] * (m[1][2] * m[3][3] - m[3][2] * m[1][3]) +
                m[3][0] * (m[1][2] * m[2][3] - m[2][2] * m[1][3]));

  inv[2][0] = m[1][0] * (m[2][1] * m[3][3] - m[3][1] * m[2][3]) -
              m[2][0] * (m[1][1] * m[3][3] - m[3][1] * m[1][3]) +
              m[3][0] * (m[1][1] * m[2][3] - m[2][1] * m[1][3]);

  inv[3][0] = -(m[1][0] * (m[2][1] * m[3][2] - m[3][1] * m[2][2]) -
                m[2][0] * (m[1][1] * m[3][2] - m[3][1] * m[1][2]) +
                m[3][0] * (m[1][1] * m[2][2] - m[2][1] * m[1][2]));

  inv[0][1] = -(m[0][1] * (m[2][2] * m[3][3] - m[3][2] * m[2][3]) -
                m[2][1] * (m[0][2] * m[3][3] - m[3][2] * m[0][3]) +
                m[3][1] * (m[0][2] * m[2][3] - m[2][2] * m[0][3]));

  inv[1][1] = m[0][0] * (m[2][2] * m[3][3] - m[3][2] * m[2][3]) -
              m[2][0] * (m[0][2] * m[3][3] - m[3][2] * m[0][3]) +
              m[3][0] * (m[0][2] * m[2][3] - m[2][2] * m[0][3]);

  inv[2][1] = -(m[0][0] * (m[2][1] * m[3][3] - m[3][1] * m[2][3]) -
                m[2][0] * (m[0][1] * m[3][3] - m[3][1] * m[0][3]) +
                m[3][0] * (m[0][1] * m[2][3] - m[2][1] * m[0][3]));

  inv[3][1] = m[0][0] * (m[2][1] * m[3][2] - m[3][1] * m[2][2]) -
              m[2][0] * (m[0][1] * m[3][2] - m[3][1] * m[0][2]) +
              m[3][0] * (m[0][1] * m[2][2] - m[2][1] * m[0][2]);

  inv[0][2] = m[0][1] * (m[1][2] * m[3][3] - m[3][2] * m[1][3]) -
              m[1][1] * (m[0][2] * m[3][3] - m[3][2] * m[0][3]) +
              m[3][1] * (m[0][2] * m[1][3] - m[1][2] * m[0][3]);

  inv[1][2] = -(m[0][0] * (m[1][2] * m[3][3] - m[3][2] * m[1][3]) -
                m[1][0] * (m[0][2] * m[3][3] - m[3][2] * m[0][3]) +
                m[3][0] * (m[0][2] * m[1][3] - m[1][2] * m[0][3]));

  inv[2][2] = m[0][0] * (m[1][1] * m[3][3] - m[3][1] * m[1][3]) -
              m[1][0] * (m[0][1] * m[3][3] - m[3][1] * m[0][3]) +
              m[3][0] * (m[0][1] * m[1][3] - m[1][1] * m[0][3]);

  inv[3][2] = -(m[0][0] * (m[1][1] * m[3][2] - m[3][1] * m[1][2]) -
                m[1][0] * (m[0][1] * m[3][2] - m[3][1] * m[0][2]) +
                m[3][0] * (m[0][1] * m[1][2] - m[1][1] * m[0][2]));

  inv[0][3] = -(m[0][1] * (m[1][2] * m[2][3] - m[2][2] * m[1][3]) -
                m[1][1] * (m[0][2] * m[2][3] - m[2][2] * m[0][3]) +
                m[2][1] * (m[0][2] * m[1][3] - m[1][2] * m[0][3]));

  inv[1][3] = m[0][0] * (m[1][2] * m[2][3] - m[2][2] * m[1][3]) -
              m[1][0] * (m[0][2] * m[2][3] - m[2][2] * m[0][3]) +
              m[2][0] * (m[0][2] * m[1][3] - m[1][2] * m[0][3]);

  inv[2][3] = -(m[0][0] * (m[1][1] * m[2][3] - m[2][1] * m[1][3]) -
                m[1][0] * (m[0][1] * m[2][3] - m[2][1] * m[0][3]) +
                m[2][0] * (m[0][1] * m[1][3] - m[1][1] * m[0][3]));

  inv[3][3] = m[0][0] * (m[1][1] * m[2][2] - m[2][1] * m[1][2]) -
              m[1][0] * (m[0][1] * m[2][2] - m[2][1] * m[0][2]) +
              m[2][0] * (m[0][1] * m[1][2] - m[1][1] * m[0][2]);

  T det = m[0][0] * inv[0][0] + m[1][0] * inv[0][1] + m[2][0] * inv[0][2] +
          m[3][0] * inv[0][3];

  assert(std::abs(det) > T(1e-10));

  T inv_det = T(1) / det;

  for (int c = 0; c < 4; ++c) {
    for (int r = 0; r < 4; ++r) {
      inv[c][r] *= inv_det;
    }
  }

  return inv;
}

template <typename T>
mat<4, 4, T> translate(const mat<4, 4, T> &m, const vec<3, T> &v) {
  mat<4, 4, T> result = m;
  result[3] = m[0] * v[0] + m[1] * v[1] + m[2] * v[2] + m[3];
  return result;
}

template <typename T>
mat<4, 4, T> rotate(const mat<4, 4, T> &m, T angle, const vec<3, T> &axis) {
  T c = std::cos(angle);
  T s = std::sin(angle);
  T omc = T(1) - c;

  vec<3, T> a = normalize(axis);

  mat<4, 4, T> rot(T(1));
  rot[0][0] = c + a.x() * a.x() * omc;
  rot[0][1] = a.x() * a.y() * omc + a.z() * s;
  rot[0][2] = a.x() * a.z() * omc - a.y() * s;

  rot[1][0] = a.y() * a.x() * omc - a.z() * s;
  rot[1][1] = c + a.y() * a.y() * omc;
  rot[1][2] = a.y() * a.z() * omc + a.x() * s;

  rot[2][0] = a.z() * a.x() * omc + a.y() * s;
  rot[2][1] = a.z() * a.y() * omc - a.x() * s;
  rot[2][2] = c + a.z() * a.z() * omc;

  return m * rot;
}

template <typename T>
mat<4, 4, T> scale(const mat<4, 4, T> &m, const vec<3, T> &v) {
  mat<4, 4, T> result;
  result[0] = m[0] * v[0];
  result[1] = m[1] * v[1];
  result[2] = m[2] * v[2];
  result[3] = m[3];
  return result;
}

template <typename T>
mat<4, 4, T> perspective(T fovy, T aspect, T zNear, T zFar) {
  T f = T(1) / std::tan(fovy / T(2));

  mat<4, 4, T> result(T(0));
  result[0][0] = f / aspect;
  result[1][1] = f;
  result[2][2] = -(zFar + zNear) / (zFar - zNear);
  result[2][3] = -T(1);
  result[3][2] = -(T(2) * zFar * zNear) / (zFar - zNear);

  return result;
}

template <typename T>
mat<4, 4, T> ortho(T left, T right, T bottom, T top, T zNear, T zFar) {
  mat<4, 4, T> result(T(1));
  result[0][0] = T(2) / (right - left);
  result[1][1] = T(2) / (top - bottom);
  result[2][2] = -T(2) / (zFar - zNear);
  result[3][0] = -(right + left) / (right - left);
  result[3][1] = -(top + bottom) / (top - bottom);
  result[3][2] = -(zFar + zNear) / (zFar - zNear);

  return result;
}

template <typename T>
mat<4, 4, T> lookAt(const vec<3, T> &eye, const vec<3, T> &center,
                    const vec<3, T> &up) {
  vec<3, T> f = normalize(center - eye);
  vec<3, T> s = normalize(cross(f, up));
  vec<3, T> u = cross(s, f);

  mat<4, 4, T> result(T(1));
  result[0][0] = s.x();
  result[1][0] = s.y();
  result[2][0] = s.z();
  result[0][1] = u.x();
  result[1][1] = u.y();
  result[2][1] = u.z();
  result[0][2] = -f.x();
  result[1][2] = -f.y();
  result[2][2] = -f.z();
  result[3][0] = -dot(s, eye);
  result[3][1] = -dot(u, eye);
  result[3][2] = dot(f, eye);

  return result;
}

template <typename T> constexpr T pi() { return T(3.14159265358979323846); }

template <typename T> T radians(T degrees) {
  return degrees * 0.01745329251994329576923690768489;
}

template <typename T> T degrees(T radians) {
  return radians * 57.295779513082320876798154814105;
}

template <int N, typename T>
std::ostream &operator<<(std::ostream &os, const vec<N, T> &v) {
  os << "(";
  for (int i = 0; i < N; ++i) {
    os << v[i];
    if (i < N - 1)
      os << ", ";
  }
  os << ")";
  return os;
}

template <int R, int C, typename T>
std::ostream &operator<<(std::ostream &os, const mat<R, C, T> &m) {
  os << "[\n";
  for (int r = 0; r < R; ++r) {
    os << "  ";
    for (int c = 0; c < C; ++c) {
      os << m[c][r];
      if (c < C - 1)
        os << ", ";
    }
    os << "\n";
  }
  os << "]";
  return os;
}

inline std::ostream &operator<<(std::ostream &os, const quat &q) {
  os << "quat(" << q.w << ", " << q.x << ", " << q.y << ", " << q.z << ")";
  return os;
}

inline mat4 toMat4(const quat &q) {
  quat nq = q.normalized();
  float xx = nq.x * nq.x;
  float yy = nq.y * nq.y;
  float zz = nq.z * nq.z;
  float xz = nq.x * nq.z;
  float xy = nq.x * nq.y;
  float yz = nq.y * nq.z;
  float wx = nq.w * nq.x;
  float wy = nq.w * nq.y;
  float wz = nq.w * nq.z;

  mat4 result(float(1));
  result[0][0] = float(1) - float(2) * (yy + zz);
  result[0][1] = float(2) * (xy + wz);
  result[0][2] = float(2) * (xz - wy);

  result[1][0] = float(2) * (xy - wz);
  result[1][1] = float(1) - float(2) * (xx + zz);
  result[1][2] = float(2) * (yz + wx);

  result[2][0] = float(2) * (xz + wy);
  result[2][1] = float(2) * (yz - wx);
  result[2][2] = float(1) - float(2) * (xx + yy);

  return result;
}

inline vec3 rotate(const quat &q, const vec3 &v) {
  quat p(0, v.x(), v.y(), v.z());

  quat q_conj = q.conjugate();
  quat result = q * p * q_conj;

  return vec3(result.x, result.y, result.z);
}

template <int n, typename T> T *ptr(vec<n, T> &v) { return v.data(); }

template <int n, typename T> const T *ptr(const vec<n, T> &v) {
  return v.data();
}

template <int r, int c, typename T> T *ptr(mat<r, c, T> &m) {
  return m[0].data();
}

template <int r, int c, typename T> const T *ptr(const mat<r, c, T> &m) {
  return m[0].data();
}

inline float *ptr(quat &q) { return &q.w; }

inline const float *ptr(const quat &q) { return &q.w; }

inline mat4 quat_to_matrix(const quat &q) {
  float xx = q.x * q.x;
  float yy = q.y * q.y;
  float zz = q.z * q.z;
  float xy = q.x * q.y;
  float xz = q.x * q.z;
  float yz = q.y * q.z;
  float wx = q.w * q.x;
  float wy = q.w * q.y;
  float wz = q.w * q.z;

  mat4 m;
  m[0][0] = 1.0f - 2.0f * (yy + zz);
  m[0][1] = 2.0f * (xy + wz);
  m[0][2] = 2.0f * (xz - wy);
  m[0][3] = 0.0f;

  m[1][0] = 2.0f * (xy - wz);
  m[1][1] = 1.0f - 2.0f * (xx + zz);
  m[1][2] = 2.0f * (yz + wx);
  m[1][3] = 0.0f;

  m[2][0] = 2.0f * (xz + wy);
  m[2][1] = 2.0f * (yz - wx);
  m[2][2] = 1.0f - 2.0f * (xx + yy);
  m[2][3] = 0.0f;

  m[3][0] = 0.0f;
  m[3][1] = 0.0f;
  m[3][2] = 0.0f;
  m[3][3] = 1.0f;

  return m;
}

inline quat matrix_to_quat(const float m[16]) {
  float trace = m[0] + m[5] + m[10];
  quat q;

  if (trace > 0.0f) {
    float s = 0.5f / std::sqrt(trace + 1.0f);
    q.w = 0.25f / s;
    q.x = (m[9] - m[6]) * s;
    q.y = (m[2] - m[8]) * s;
    q.z = (m[4] - m[1]) * s;
  } else {
    if (m[0] > m[5] && m[0] > m[10]) {
      float s = 2.0f * std::sqrt(1.0f + m[0] - m[5] - m[10]);
      q.w = (m[9] - m[6]) / s;
      q.x = 0.25f * s;
      q.y = (m[1] + m[4]) / s;
      q.z = (m[2] + m[8]) / s;
    } else if (m[5] > m[10]) {
      float s = 2.0f * std::sqrt(1.0f + m[5] - m[0] - m[10]);
      q.w = (m[2] - m[8]) / s;
      q.x = (m[1] + m[4]) / s;
      q.y = 0.25f * s;
      q.z = (m[6] + m[9]) / s;
    } else {
      float s = 2.0f * std::sqrt(1.0f + m[10] - m[0] - m[5]);
      q.w = (m[4] - m[1]) / s;
      q.x = (m[2] + m[8]) / s;
      q.y = (m[6] + m[9]) / s;
      q.z = 0.25f * s;
    }
  }

  q.normalize();
  return q;
}

inline math::quat matrixToQuaternion(const math::mat4 &m,
                                     const math::vec3 &scale) {
  // Normalize the rotation part by scale
  float m00 = m[0][0] / scale.x();
  float m01 = m[0][1] / scale.y();
  float m02 = m[0][2] / scale.z();
  float m10 = m[1][0] / scale.x();
  float m11 = m[1][1] / scale.y();
  float m12 = m[1][2] / scale.z();
  float m20 = m[2][0] / scale.x();
  float m21 = m[2][1] / scale.y();
  float m22 = m[2][2] / scale.z();

  float trace = m00 + m11 + m22;

  if (trace > 0.0f) {
    float s = sqrt(trace + 1.0f);
    float w = s * 0.5f;
    s = 0.5f / s;
    return math::quat(w, (m21 - m12) * s, (m02 - m20) * s, (m10 - m01) * s);
  } else {
    if (m00 > m11 && m00 > m22) {
      float s = sqrt(1.0f + m00 - m11 - m22) * 2.0f;
      return math::quat((m21 - m12) / s, 0.25f * s, (m01 + m10) / s,
                        (m02 + m20) / s);
    } else if (m11 > m22) {
      float s = sqrt(1.0f + m11 - m00 - m22) * 2.0f;
      return math::quat((m02 - m20) / s, (m01 + m10) / s, 0.25f * s,
                        (m12 + m21) / s);
    } else {
      float s = sqrt(1.0f + m22 - m00 - m11) * 2.0f;
      return math::quat((m10 - m01) / s, (m02 + m20) / s, (m12 + m21) / s,
                        0.25f * s);
    }
  }
}

// inline bool decomposeTransform(const math::mat4 &transform,
//                                math::vec3 &translation, math::quat &rotation,
//                                math::vec3 &scale) {
//   // Extract translation
//   translation = math::vec3(transform[3]);
//
//   // Extract scale
//   scale.x() = math::length(math::vec3(transform[0]));
//   scale.y() = math::length(math::vec3(transform[1]));
//   scale.z() = math::length(math::vec3(transform[2]));
//
//   // Extract rotation matrix (normalized by scale)
//   math::mat3 rotMatrix;
//   rotMatrix[0] = math::vec3(transform[0]);
//   rotMatrix[1] = math::vec3(transform[1]);
//   rotMatrix[2] = math::vec3(transform[2]);
//
//   // Convert rotation matrix directly to quaternion
//   rotation = matrixToQuaternion(rotMatrix);
//
//   return true;
// }

inline math::quat matrixToQuaternion(const math::mat3 &m) {
  float trace = m[0][0] + m[1][1] + m[2][2];
  math::quat q;

  if (trace > 0.0f) {
    float s = std::sqrt(trace + 1.0f) * 2.0f;
    q.w = 0.25f * s;
    q.x = (m[2][1] - m[1][2]) / s;
    q.y = (m[0][2] - m[2][0]) / s;
    q.z = (m[1][0] - m[0][1]) / s;
  } else {
    if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) {
      float s = std::sqrt(1.0f + m[0][0] - m[1][1] - m[2][2]) * 2.0f;
      q.w = (m[2][1] - m[1][2]) / s;
      q.x = 0.25f * s;
      q.y = (m[0][1] + m[1][0]) / s;
      q.z = (m[0][2] + m[2][0]) / s;
    } else if (m[1][1] > m[2][2]) {
      float s = std::sqrt(1.0f + m[1][1] - m[0][0] - m[2][2]) * 2.0f;
      q.w = (m[0][2] - m[2][0]) / s;
      q.x = (m[0][1] + m[1][0]) / s;
      q.y = 0.25f * s;
      q.z = (m[1][2] + m[2][1]) / s;
    } else {
      float s = std::sqrt(1.0f + m[2][2] - m[0][0] - m[1][1]) * 2.0f;
      q.w = (m[1][0] - m[0][1]) / s;
      q.x = (m[0][2] + m[2][0]) / s;
      q.y = (m[1][2] + m[2][1]) / s;
      q.z = 0.25f * s;
    }
  }

  q.normalize();
  return q;
}

inline bool decomposeTransform(const math::mat4 &transform,
                               math::vec3 &translation, math::quat &rotation,
                               math::vec3 &scale) {
  // Extract translation
  translation = math::vec3(transform[3]);

  // Extract scale
  scale.x() = math::length(math::vec3(transform[0]));
  scale.y() = math::length(math::vec3(transform[1]));
  scale.z() = math::length(math::vec3(transform[2]));

  if (scale.x() < 1e-6f || scale.y() < 1e-6f || scale.z() < 1e-6f)
    return false; // Prevent division by zero

  // Normalize axes to extract pure rotation
  math::mat3 rotMatrix;
  rotMatrix[0] = math::vec3(transform[0]) / scale.x();
  rotMatrix[1] = math::vec3(transform[1]) / scale.y();
  rotMatrix[2] = math::vec3(transform[2]) / scale.z();

  // Optional: Fix handedness
  if (math::determinant(rotMatrix) < 0.0f) {
    scale = -scale;
    rotMatrix[0] = -rotMatrix[0];
    rotMatrix[1] = -rotMatrix[1];
    rotMatrix[2] = -rotMatrix[2];
  }

  // Convert to quaternion
  rotation = matrixToQuaternion(rotMatrix);
  return true;
}

inline float dot(const quat &a, const quat &b) {
  return a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z;
}

inline math::vec3 quatToEuler(const quat &q) {
  float sinr_cosp = 2.0f * (q.w * q.x + q.y * q.z);
  float cosr_cosp = 1.0f - 2.0f * (q.x * q.x + q.y * q.y);
  float roll = std::atan2(sinr_cosp, cosr_cosp); // X (roll)

  float sinp = 2.0f * (q.w * q.y - q.z * q.x);
  float pitch;
  if (std::abs(sinp) >= 1.0f)
    pitch = std::copysign(math::pi<float>() / 2.0f,
                          sinp); // Gimbal lock: use 90° or -90°
  else
    pitch = std::asin(sinp); // Y (pitch)

  float siny_cosp = 2.0f * (q.w * q.z + q.x * q.y);
  float cosy_cosp = 1.0f - 2.0f * (q.y * q.y + q.z * q.z);
  float yaw = std::atan2(siny_cosp, cosy_cosp); // Z (yaw)

  return math::vec3(roll, pitch, yaw);
}

} // namespace math
