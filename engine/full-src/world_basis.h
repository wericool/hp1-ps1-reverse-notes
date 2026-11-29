#pragma once
#include "native_math.h"
#include <cstdint>
namespace hp1native {
// Source actor MATRIX: row-major signed Q12 rotation and raw i32 translation.
// Original34528/366B0 copy actor position unchanged into this translation.
struct SourceActorMatrix {
    std::array<std::int16_t,9> rotation{};
    std::array<std::int32_t,3> translation{};
};
// HP1 world/assembled character use source positiveY up. The former reflected
// scene import rendered Harry upside down and beneath the floor. Preserve the
// source axes and scale1/1024; only change matrix storage to column-major.
inline Vec3 source_world_point(const std::array<std::int32_t,3>& p) {
    return {float(p[0])/1024.0f,float(p[1])/1024.0f,float(p[2])/1024.0f};
}
inline Mat4 source_actor_matrix(const SourceActorMatrix& source) {
    Mat4 matrix{};
    for(std::size_t row=0;row<3;++row)for(std::size_t col=0;col<3;++col)
        matrix[col*4+row]=float(source.rotation[row*3+col])/4096.0f;
    const auto position=source_world_point(source.translation);
    matrix[12]=position.x;matrix[13]=position.y;matrix[14]=position.z;matrix[15]=1;
    return matrix;
}
}
