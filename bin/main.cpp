#include <iostream>

#include "graphics/vector3.hxx"

int main() {

  Vector3<float> a(3, 4, 0);
  Vector3<float> b(1, 2, 3);

  Vector3<float> c = a + b;

  c.debug();

  float d = a.length();
  std::cout << "length=" << d << "\n";

  Vector3<float> normal = a.normalize();
  normal.debug();

  return 0;
}
