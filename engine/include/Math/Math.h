#pragma once

#include <cmath>

namespace Math {

// Row-major 4x4 matrix for row vectors (v * M), left-handed like Direct3D.
struct Mat4 {
  float m[4][4]{};

  static Mat4 Identity() {
    Mat4 r;
    for (int i = 0; i < 4; ++i) r.m[i][i] = 1.0f;
    return r;
  }
  static Mat4 Translation(float x, float y, float z) {
    Mat4 r = Identity();
    r.m[3][0] = x;
    r.m[3][1] = y;
    r.m[3][2] = z;
    return r;
  }
  static Mat4 RotationX(float a) {
    Mat4 r = Identity();
    r.m[1][1] = std::cos(a);
    r.m[1][2] = std::sin(a);
    r.m[2][1] = -std::sin(a);
    r.m[2][2] = std::cos(a);
    return r;
  }
  static Mat4 RotationY(float a) {
    Mat4 r = Identity();
    r.m[0][0] = std::cos(a);
    r.m[0][2] = -std::sin(a);
    r.m[2][0] = std::sin(a);
    r.m[2][2] = std::cos(a);
    return r;
  }
  static Mat4 Perspective(float fovY, float aspect, float nearZ, float farZ) {
    Mat4 r;
    const float scale = 1.0f / std::tan(fovY * 0.5f);
    r.m[0][0] = scale / aspect;
    r.m[1][1] = scale;
    r.m[2][2] = farZ / (farZ - nearZ);
    r.m[2][3] = 1.0f;
    r.m[3][2] = -nearZ * farZ / (farZ - nearZ);
    return r;
  }
};

inline Mat4 operator*(const Mat4& a, const Mat4& b) {
  Mat4 r;
  for (int i = 0; i < 4; ++i)
    for (int j = 0; j < 4; ++j)
      for (int k = 0; k < 4; ++k) r.m[i][j] += a.m[i][k] * b.m[k][j];
  return r;
}

}  // namespace Math
