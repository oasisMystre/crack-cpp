#pragma once

template <typename T> class Vector2 {
private:
  T x, y;

public:
  explicit Vector2(T x, T y);

  const T &getX() const;
  const T &getY() const;

  Vector2 operator+(const Vector2 &other) const;
  Vector2 operator-(const Vector2 &other) const;

  Vector2 operator*(T scaler) const;
  Vector2 operator/(T scaler) const;

  Vector2 &operator+=(const Vector2 &other);
  Vector2 &operator-=(const Vector2 &other);

  T cross(const Vector2 &other) const;

  T length() const;
  T dot(const Vector2 &other) const;
  T distance(const Vector2 &other) const;

  Vector2 normalize() const;
  Vector2 lerp(const Vector2 &other, T t) const;

  void debug() const;
};
