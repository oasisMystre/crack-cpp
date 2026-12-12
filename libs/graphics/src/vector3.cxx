#include <cmath>
#include <iostream>

#include "graphics/vector3.hxx"

template <typename T> Vector3<T>::Vector3(T x, T y, T z) : x(x), y(y), z(z) {}

template <typename T>
Vector3<T> Vector3<T>::operator+(const Vector3 &other) const {
  return Vector3{x + other.x, y + other.y, z + other.z};
}

template <typename T>
Vector3<T> Vector3<T>::operator-(const Vector3 &other) const {
  return Vector3{
      x - other.x,
      y - other.y,
      z - other.z,
  };
}

template <typename T> Vector3<T> Vector3<T>::operator*(T scaler) const {
  return Vector3{x * scaler, y * scaler, z * scaler};
}

template <typename T> Vector3<T> Vector3<T>::operator/(T scaler) const {
  return Vector3{x / scaler, y / scaler, z / scaler};
}

template <typename T> Vector3<T> &Vector3<T>::operator+=(const Vector3 &other) {
  x += other.x;
  y += other.y;
  z += other.z;

  return *this;
}

template <typename T> Vector3<T> &Vector3<T>::operator-=(const Vector3 &other) {
  x -= other.x;
  y -= other.y;
  z -= other.z;

  return *this;
}

template <typename T> Vector3<T> Vector3<T>::cross(const Vector3 &other) const {
  return Vector3{
      y * other.z - z * other.y,
      z * other.x - x * other.z,
      x * other.y - y * other.x,
  };
}

template <typename T> T Vector3<T>::dot(const Vector3 &other) const {
  return (x * other.x) + (y * other.y) + (z * other.z);
}

template <typename T> T Vector3<T>::length() const {
  return std::sqrt(x * x + y * y + z * z);
}

template <typename T> T Vector3<T>::distance(const Vector3 &other) const {
  return (*this - other).length();
}

template <typename T> Vector3<T> Vector3<T>::normalize() const {
  T magnitude = length();

  if (magnitude == 0) {
    return Vector3{0, 0, 0};
  }

  return Vector3{x / magnitude, y / magnitude, z / magnitude};
}

template <typename T>
Vector3<T> Vector3<T>::lerp(const Vector3 &other, T t) const {
  return *this + (other - *this) * t;
}

template <typename T> const T &Vector3<T>::getX() const { return x; }
template <typename T> const T &Vector3<T>::getY() const { return y; }
template <typename T> const T &Vector3<T>::getZ() const { return z; }

template <typename T> void Vector3<T>::debug() const {
  std::cout << "x=" << x << " y=" << y << " z=" << z << std::endl;
}

template class Vector3<float>;
template class Vector3<double>;
