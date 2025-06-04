#pragma once
#include <array>
#include <cassert>

#include "Vector.hh"

namespace math {

template <int r, int c, typename T = float> class mat;

using mat2 = mat<2, 2>;
using mat3 = mat<3, 3>;
using mat4 = mat<4, 4>;

template <int R, int C, typename T> class mat {
public:
  std::array<vec<R, T>, C> cols;

  mat() {
    for (int c = 0; c < C; ++c) {
      cols[c] = vec<R, T>(T(0));
    }
  }

  explicit mat(T diagonal) : mat() {
    int minDim = (R < C) ? R : C;
    for (int i = 0; i < minDim; ++i) {
      cols[i][i] = diagonal;
    }
  }

  mat(const mat &other) = default;

  mat &operator=(const mat &other) = default;

  vec<R, T> &operator[](int col) {
    assert(col >= 0 && col < C);
    return cols[col];
  }
  const vec<R, T> &operator[](int col) const {
    assert(col >= 0 && col < C);
    return cols[col];
  }

  mat operator+(const mat &other) const {
    mat result;
    for (int c = 0; c < C; ++c) {
      result[c] = cols[c] + other[c];
    }
    return result;
  }

  mat operator-(const mat &other) const {
    mat result;
    for (int c = 0; c < C; ++c) {
      result[c] = cols[c] - other[c];
    }
    return result;
  }

  mat operator*(T scalar) const {
    mat result;
    for (int c = 0; c < C; ++c) {
      result[c] = cols[c] * scalar;
    }
    return result;
  }

  template <int C2> mat<R, C2, T> operator*(const mat<C, C2, T> &other) const {
    mat<R, C2, T> result;
    for (int c = 0; c < C2; ++c) {
      for (int r = 0; r < R; ++r) {
        result[c][r] = T(0);
        for (int k = 0; k < C; ++k) {
          result[c][r] += cols[k][r] * other[c][k];
        }
      }
    }
    return result;
  }

  vec<R, T> operator*(const vec<C, T> &v) const {
    vec<R, T> result;
    for (int r = 0; r < R; ++r) {
      result[r] = T(0);
      for (int c = 0; c < C; ++c) {
        result[r] += cols[c][r] * v[c];
      }
    }
    return result;
  }
};

} // namespace math
