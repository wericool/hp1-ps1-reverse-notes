#pragma once
#include "native-actor-camera-bind.h"
#include "terrain_collision.h"
namespace hp1native {
//434D0 guards43510..43540 return43A4C without contact writes outside the
//grid. This translates ONLY that proven static-query return into absent
//static contacts; the caller must still handle the real dynamic provider.
//The general terrain API's diagnostic OutOfBounds contract stays unchanged.
inline bool query_native_c0_static_terrain(const NativeActorCameraBindProfile& source,
    const TerrainCollision& terrain,const TerrainVerticalQuery& query,TerrainVerticalContacts& out,
    bool& no_cell,std::string& error){
    error.clear();if(!source.ready()){error="C0 terrain original source unqualified";return false;}
    TerrainVerticalContacts next;TerrainError failure;
    const auto status=query_terrain_vertical(terrain,query,next,&failure);
    bool outside=false;
    if(status==TerrainStatus::OutOfBounds&&std::string(failure.stage)=="grid_cell"){
        const auto cell=[](std::int32_t v){const auto wide=std::int64_t(v);return wide>=0?wide/4096:-((-wide+4095)/4096);};
        const auto x=cell(query.position[0]),z=cell(query.position[2]);
        if(x<0||z<0||std::uint64_t(x)>=terrain.columns||std::uint64_t(z)>=terrain.rows){
            next=TerrainVerticalContacts{};next.grid_cell=UINT32_MAX;outside=true;
        }else{error="C0 terrain grid refusal differs from original guard";return false;}
    }else if(status!=TerrainStatus::Ok){error="C0 real terrain query: "+std::string(failure.stage);return false;}
    out=next;no_cell=outside;return true;
}
}
