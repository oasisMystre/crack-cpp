#include <cmath>
#include <iostream>

#include "graphics/vector2.hxx"

template <typename T> Vector2<T>::Vector2(T x, T y) : x(x), y(y) {}

template <typename T>
Vector2<T> Vector2<T>::operator+(const Vector2 &other) const {
  return Vector2{x + other.x, y + other.y};
}

template <typename T>
Vector2<T> Vector2<T>::operator-(const Vector2 &other) const {
  return Vector2{
      x - other.x,
      y - other.y,

  };
}

template <typename T> Vector2<T> Vector2<T>::operator*(T scaler) const {
  return Vector2{x * scaler, y * scaler};
}

template <typename T> Vector2<T> Vector2<T>::operator/(T scaler) const {
  return Vector2{x / scaler, y / scaler};
}

template <typename T> Vector2<T> &Vector2<T>::operator+=(const Vector2 &other) {
  x += other.x;
  y += other.y;

  return *this;
}

template <typename T> Vector2<T> &Vector2<T>::operator-=(const Vector2 &other) {
  x -= other.x;
  y -= other.y;

  return *this;
}

template <typename T> T Vector2<T>::cross(const Vector2 &other) const {
  return x * other.y - y * other.x;
}

template <typename T> T Vector2<T>::dot(const Vector2 &other) const {
  return (x * other.x) + (y * other.y);
}

template <typename T> T Vector2<T>::length() const {
  return std::sqrt(x * x + y * y);
}

template <typename T> T Vector2<T>::distance(const Vector2 &other) const {
  return (*this - other).length();
}

template <typename T> Vector2<T> Vector2<T>::normalize() const {
  T magnitude = length();

  if (magnitude == 0) {
    return Vector2{0, 0};
  }

  return Vector2{x / magnitude, y / magnitude};
}

template <typename T>
Vector2<T> Vector2<T>::lerp(const Vector2 &other, T t) const {
  return *this + (other - *this) * t;
}

template <typename T> const T &Vector2<T>::getX() const { return x; }
template <typename T> const T &Vector2<T>::getY() const { return y; }

template <typename T> void Vector2<T>::debug() const {
  std::cout << "x=" << x << " y=" << y << std::endl;
}

template class Vector2<float>;
template class Vector2<double>;
