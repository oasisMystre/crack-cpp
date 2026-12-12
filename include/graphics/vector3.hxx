#pragma once

template <typename T> class Vector3 {
private:
  T x, y, z;

public:
  explicit Vector3(T x, T y, T z);

  const T &getX() const;
  const T &getY() const;
  const T &getZ() const;

  Vector3 operator+(const Vector3 &other) const;
  Vector3 operator-(const Vector3 &other) const;

  Vector3 operator*(T scaler) const;
  Vector3 operator/(T scaler) const;

  Vector3 &operator+=(const Vector3 &other);
  Vector3 &operator-=(const Vector3 &other);

  Vector3 cross(const Vector3 &other) const;

  T length() const;
  T dot(const Vector3 &other) const;
  T distance(const Vector3 &other) const;

  Vector3 normalize() const;
  Vector3 lerp(const Vector3 &other, T t) const;

  void debug() const;
};
