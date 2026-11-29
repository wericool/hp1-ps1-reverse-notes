#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace hp1native {
struct Vec3 { float x=0, y=0, z=0; };
inline Vec3 operator+(Vec3 a,Vec3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline Vec3 operator-(Vec3 a,Vec3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline Vec3 operator*(Vec3 a,float b) { return {a.x*b,a.y*b,a.z*b}; }
inline float dot(Vec3 a,Vec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline Vec3 cross(Vec3 a,Vec3 b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline Vec3 normalized(Vec3 a) { const float n=std::sqrt(dot(a,a)); return n>0.00001f ? a*(1.0f/n):Vec3{}; }
using Mat4=std::array<float,16>; // column-major, HLSL mul(MVP, position)
inline Mat4 multiply(const Mat4& a,const Mat4& b) {
    Mat4 out{};
    for(int col=0;col<4;++col) for(int row=0;row<4;++row)
        for(int k=0;k<4;++k) out[col*4+row]+=a[k*4+row]*b[col*4+k];
    return out;
}
inline Mat4 look_at_lh(Vec3 eye,Vec3 target) {
    const Vec3 z=normalized(target-eye), x=normalized(cross({0,1,0},z)), y=cross(z,x);
    return {x.x,y.x,z.x,0, x.y,y.y,z.y,0, x.z,y.z,z.z,0, -dot(x,eye),-dot(y,eye),-dot(z,eye),1};
}
inline Mat4 perspective_lh(float aspect,float near_z,float far_z) {
    const float y=1.0f/std::tan(0.5f*1.0471975512f), x=y/aspect, z=far_z/(far_z-near_z);
    return {x,0,0,0, 0,y,0,0, 0,0,z,1, 0,0,-near_z*z,0};
}
}
