#pragma once
#include <cmath>
using simd_float2=float __attribute__((ext_vector_type(2)));
using simd_float3=float __attribute__((ext_vector_type(3)));
using simd_float4=float __attribute__((ext_vector_type(4)));
inline float simd_dot(simd_float3 a,simd_float3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline simd_float3 simd_cross(simd_float3 a,simd_float3 b){return a.yzx*b.zxy-a.zxy*b.yzx;}
inline float simd_length_squared(simd_float3 a){return simd_dot(a,a);}
inline float simd_length(simd_float3 a){return std::sqrt(simd_length_squared(a));}
inline simd_float3 simd_normalize(simd_float3 a){return a/simd_length(a);}
