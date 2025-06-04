#pragma once

#include <array>
#include <cassert>
#include <stdexcept>

namespace math {

template <int n, typename T = float> class vec;

using vec2 = vec<2>;
using vec3 = vec<3>;
using vec4 = vec<4>;

template <typename T> struct is_vec : std::false_type {};

template <int N, typename T> struct is_vec<vec<N, T>> : std::true_type {};

template <typename T> inline constexpr bool is_vec_v = is_vec<T>::value;

template <int n, typename T> class vec {
public:
  vec() { data_.fill(T(0)); }
  vec(T x) { data_.fill(static_cast<T>(x)); }

  T *data() { return data_.data(); }
  const T *data() const { return data_.data(); }

  vec(const vec &other) = default;
  vec &operator=(const vec &other) = default;
  vec(vec &&other) noexcept = default;
  vec &operator=(vec &&other) noexcept = default;
  ~vec() = default;

  template <int m> vec(const vec<m, T> &v) {
    static_assert(n <= m, "Target vector dimension too large for source");
    for (int i = 0; i < n && i < m; ++i) {
      data_[i] = v[i];
    }
    for (int i = m; i < n; ++i) {
      data_[i] = T(0);
    }
  }

  vec(T x, T y) {
    static_assert(n >= 2, "Vector must have at least 2 components");
    data_[0] = x;
    data_[1] = y;
    for (int i = 2; i < n; ++i) {
      data_[i] = T(0);
    }
  }

  vec(T x, T y, T z) {
    static_assert(n >= 3, "Vector must have at least 3 components");
    data_[0] = x;
    data_[1] = y;
    data_[2] = z;
    for (int i = 3; i < n; ++i) {
      data_[i] = T(0);
    }
  }

  vec(T x, T y, T z, T w) {
    static_assert(n >= 4, "Vector must have at least 4 components");
    data_[0] = x;
    data_[1] = y;
    data_[2] = z;
    data_[3] = w;
    for (int i = 4; i < n; ++i) {
      data_[i] = T(0);
    }
  }

  vec(vec3 v, T w) {
    static_assert(n >= 4, "Vector must have at least 4 components");
    data_[0] = v.x();
    data_[1] = v.y();
    data_[2] = v.z();
    data_[3] = w;
    for (int i = 4; i < n; ++i) {
      data_[i] = T(0);
    }
  }

  static constexpr std::size_t size() noexcept { return n; }

  template <typename... Args>
    requires((std::is_same_v<Args, T> || math::is_vec_v<Args>) && ...)
  explicit vec(Args &&...args) {
    static_assert(sizeof...(args) > 0, "At least one argument required");

    std::array<T, n> temp{};
    std::size_t i = 0;

    auto append = [&](auto &&arg) {
      using ArgType = std::decay_t<decltype(arg)>;
      if constexpr (math::is_vec_v<ArgType>) {
        for (std::size_t j = 0; j < ArgType::size() && i < n; ++j) {
          temp[i++] = static_cast<T>(arg[j]);
        }
      } else {
        if (i < n) {
          temp[i++] = static_cast<T>(arg);
        }
      }
    };

    (append(std::forward<Args>(args)), ...);

    if (i != n) {
      throw std::runtime_error(
          "Incorrect number of total components: expected " +
          std::to_string(n) + ", got " + std::to_string(i));
    }

    data_ = temp;
  }

  T &operator[](int i) {
    assert(i >= 0 && i < n);
    return data_[i];
  }
  const T &operator[](int i) const {
    assert(i >= 0 && i < n);
    return data_[i];
  }

  T &x() {
    static_assert(n >= 1);
    return data_[0];
  }
  T &y() {
    static_assert(n >= 2);
    return data_[1];
  }
  T &z() {
    static_assert(n >= 3);
    return data_[2];
  }
  T &w() {
    static_assert(n >= 4);
    return data_[3];
  }

  const T &x() const {
    static_assert(n >= 1);
    return data_[0];
  }
  const T &y() const {
    static_assert(n >= 2);
    return data_[1];
  }
  const T &z() const {
    static_assert(n >= 3);
    return data_[2];
  }
  const T &w() const {
    static_assert(n >= 4);
    return data_[3];
  }

  vec operator+(const vec &other) const {
    vec result;
    for (int i = 0; i < n; ++i)
      result[i] = data_[i] + other[i];
    return result;
  }

  vec operator-(const vec &other) const {
    vec result;
    for (int i = 0; i < n; ++i)
      result[i] = data_[i] - other[i];
    return result;
  }

  vec operator*(T scalar) const {
    vec result;
    for (int i = 0; i < n; ++i)
      result[i] = data_[i] * scalar;
    return result;
  }

  vec operator/(T scalar) const {
    vec result;
    for (int i = 0; i < n; ++i)
      result[i] = data_[i] / scalar;
    return result;
  }

  vec operator-() const {
    vec result;
    for (int i = 0; i < n; ++i)
      result[i] = -data_[i];
    return result;
  }

  vec &operator+=(const vec &other) {
    for (int i = 0; i < n; ++i)
      data_[i] += other[i];
    return *this;
  }

  vec &operator-=(const vec &other) {
    for (int i = 0; i < n; ++i)
      data_[i] -= other[i];
    return *this;
  }

  vec &operator*=(T scalar) {
    for (int i = 0; i < n; ++i)
      data_[i] *= scalar;
    return *this;
  }

  vec &operator/=(T scalar) {
    for (int i = 0; i < n; ++i)
      data_[i] /= scalar;
    return *this;
  }

  bool operator==(const vec &other) const {
    for (int i = 0; i < n; ++i) {
      if (data_[i] != other[i])
        return false;
    }
    return true;
  }

  bool operator!=(const vec &other) const { return !(*this == other); }

  vec operator*(const vec &other) const {
    vec result;
    for (int i = 0; i < n; ++i)
      result[i] = data_[i] * other[i];
    return result;
  }

  vec operator/(const vec &other) const {
    vec result;
    for (int i = 0; i < n; ++i)
      result[i] = data_[i] / other[i];
    return result;
  }

private:
  std::array<T, n> data_;
};

} // namespace math
