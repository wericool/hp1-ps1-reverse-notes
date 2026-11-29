#pragma once
#include "player_pose.h"
#include "recovered_gameplay.h"
#include "camera_pose.h"
#include <array>
#include <cstdint>
#include <string>
namespace hp1native {
// Original 0x5DBA4 (PSY-Q ApplyMatrixLV) executed on the GTE, written as the integer arithmetic it performs:
//  every vector word v is split v = hi*0x8000 + lo (lo = low 15 bits, same sign as v);
//  MVMVA(sf=0): MAC = R*hi (IR input is the low 16 bits of hi, sum kept in 44 bits, read back as the low 32 bits);
//  MVMVA(sf=1): MAC = (R*lo) >> 12 (arithmetic shift of the 44-bit sum);
//  result = (R*hi << 3) + ((R*lo) >> 12).   Row-major rotation, no translation (cv = none), lm = 0.
// GTE semantics (44-bit accumulation, 16-bit IR) follow the public psx-spx description; they are NOT verified on hardware.
inline std::array<std::int32_t,3> native_apply_matrix_lv(const std::array<std::int16_t,9>& matrix,const std::array<std::int32_t,3>& vector){
    std::array<std::int32_t,3> high{},low{};
    for(unsigned axis=0;axis<3;++axis){
        const std::int64_t v=vector[axis];
        if(v>=0){high[axis]=std::int32_t(v>>15);low[axis]=std::int32_t(v&0x7fff);}
        else{const std::int64_t magnitude=-v;high[axis]=-std::int32_t(magnitude>>15);low[axis]=-std::int32_t(magnitude&0x7fff);}
    }
    std::array<std::int32_t,3> out{};
    for(unsigned row=0;row<3;++row){
        std::int64_t sumHigh=0,sumLow=0;
        for(unsigned column=0;column<3;++column){
            const std::int64_t m=matrix[row*3+column];
            sumHigh+=m*std::int64_t(std::int16_t(std::uint16_t(std::uint32_t(high[column])))); // mtc2 IR: low 16 bits
            sumLow+=m*std::int64_t(low[column]);
        }
        const std::uint32_t macHigh=std::uint32_t(sumHigh);               // low 32 bits of the 44-bit MAC
        const std::uint32_t macLow=std::uint32_t(sumLow>>12);             // sf=1
        out[row]=std::int32_t((macHigh<<3)+macLow);
    }
    return out;
}
// Original 0x3BFF0: build the object matrix from the actor angles (+0x24/+0x28/+0x2C via 0x13E0C), rotate the vector with
// ApplyMatrixLV and add the result to the actor position (+0x34/+0x38/+0x3C).
inline bool native_actor_move_by_vector(const SourceCameraTables& tables,hp1_native::gameplay::ActorState& actor,
    const std::array<std::int32_t,3>& vector,std::string& error){
    for(unsigned b=0;b<12;++b){
        if(actor.rotation_known[b]!=1){error="Actor rotation words unknown for the 3D move";return false;}
    }
    PlayerPoseTables pose;pose.sine=tables.eye_sine;
    LevelSourcePose angles;
    for(unsigned axis=0;axis<3;++axis){angles.rotation[axis]=std::uint16_t(std::int32_t(actor.rotation_words[axis])>>12);}
    SourceActorMatrix matrix;
    if(!prepare_player_world_matrix(angles,pose,matrix,error)){return false;}
    const auto delta=native_apply_matrix_lv(matrix.rotation,vector);
    for(unsigned axis=0;axis<3;++axis){
        actor.position_q12[axis]=std::int32_t(std::uint32_t(actor.position_q12[axis])+std::uint32_t(delta[axis]));
    }
    error.clear();return true;
}
}
