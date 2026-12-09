// Float math that works without libc on WebAssembly (sin/cos come from the browser).
#pragma once

#if defined(RELAX_WEB)
extern "C" {
__attribute__((import_module("env"), import_name("js_sin"))) double relax_js_sin(double);
__attribute__((import_module("env"), import_name("js_cos"))) double relax_js_cos(double);
}
namespace relax {
inline float fsin(float x) { return (float)relax_js_sin(x); }
inline float fcos(float x) { return (float)relax_js_cos(x); }
}  // namespace relax
#else
#include <math.h>
namespace relax {
inline float fsin(float x) { return sinf(x); }
inline float fcos(float x) { return cosf(x); }
}  // namespace relax
#endif

namespace relax {
constexpr float kPi = 3.14159265f;
inline float fsqrt(float x) { return __builtin_sqrtf(x); }
inline float ffloor(float x) { return __builtin_floorf(x); }
inline float fceil(float x) { return __builtin_ceilf(x); }
inline float fabsf_(float x) { return x < 0 ? -x : x; }
inline float deg(float d) { return d * kPi / 180.0f; }
}  // namespace relax
