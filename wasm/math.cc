// The slice of libm that src/meadow.cc needs, good to about four digits. wasm has floor and sqrt itself.
#include <stdint.h>

extern "C" {

float sinf(float x) noexcept {
  x *= 0.159154943f;  // turns
  x -= __builtin_floorf(x + 0.5f);
  const float a = x < 0 ? -x : x, q = a > 0.25f ? 0.5f - a : a;  // the first quarter
  const float r = q * 6.28318531f, s = r * r;
  const float y = r * (1 + s * (-1.0f / 6 + s * (1.0f / 120 + s * (-1.0f / 5040 + s / 362880))));
  return x < 0 ? -y : y;
}
float cosf(float x) noexcept { return sinf(x + 1.57079633f); }
float hypotf(float x, float y) noexcept { return __builtin_sqrtf(x * x + y * y); }

// shortcut: only for x >= 0 and results in the normal range, which is all a petal needs.
float powf(float x, float y) noexcept {
  if (x <= 0) return y == 0 ? 1 : 0;
  uint32_t bits;
  __builtin_memcpy(&bits, &x, 4);
  const int e = int(bits >> 23) - 127;
  bits = (bits & 0x7fffff) | 0x3f800000;
  float m;
  __builtin_memcpy(&m, &bits, 4);
  const float z = (m - 1.41421356f) / (m + 1.41421356f), w = z * z;  // log2(m) around the root of two
  const float p = y * (float(e) + 0.5f + 2.88539008f * z * (1 + w * (1.0f / 3 + w * (0.2f + w / 7))));
  if (p < -126) return 0;
  const float whole = __builtin_floorf(p), f = (p - whole) * 0.693147181f;
  const float g = 1 + f * (1 + f * (0.5f + f * (1.0f / 6 + f * (1.0f / 24 + f * (1.0f / 120 + f / 720)))));
  bits = uint32_t(int(whole) + 127) << 23;
  __builtin_memcpy(&m, &bits, 4);
  return m * g;
}
}
