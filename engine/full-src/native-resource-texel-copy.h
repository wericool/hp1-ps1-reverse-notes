#pragma once
#include "tpsx_image.h"
#include "scene_resource_program.h"
namespace hp1native {
struct NativeResourceTexelCopy {
    std::uint16_t source_x=0,source_y=0,destination_x=0,destination_y=0,word=0;
    std::uint32_t source_offset=0,destination_offset=0;unsigned ordinal=0;
};
// Closed469C0 CopyImage(1x1) adapter over the current decoded native TPSX
// word image. Source texture VRAM right-half is packed into256word rows:
// physical512..767 ->rows0..511,768..1023 ->rows512..1023.
// This is a typed asset copy,not arbitrary VRAM/guest-memory access.
inline bool copy_native_resource_texel(const TpsxImage& before,const SceneResourceDriverRequest& request,TpsxImage& out,NativeResourceTexelCopy& receipt,std::string& error){
    if(!valid_tpsx_image_extent(before)||!request.pending||request.phase!=1||request.callee_address!=0x590e8||request.caller_address!=0x469c0||!request.rectangle_argument||request.width!=1||request.height!=1||request.source_x<512||request.source_x>1023||request.source_y>511||request.destination_x!=1016+request.column||request.destination_y!=504+request.row||request.row>=8||request.column>=8){error="Resource texel copy requires actual469C0 bounded1x1 right-half source/fixed8x8 destination";return false;}
    const auto offset=[](unsigned x,unsigned y){const auto local=x-512;return (y+512*(local/256))*512+2*(local%256);};
    const auto source=offset(request.source_x,request.source_y),destination=offset(request.destination_x,request.destination_y);
    if(!known_tpsx_image_bytes(before,source,2)){error="Resource texel source word unknown/outside actual decoded TPSX";return false;}
    try{auto next=before;if(next.rows<4){if(next.page_known.empty())next.page_known.assign(next.page.size(),1);next.page.resize(4*0x20000);next.page_known.resize(next.page.size(),0);next.rows=4;}
        const auto lo=before.page[source],hi=before.page[source+1];next.page[destination]=lo;next.page[destination+1]=hi;if(!next.page_known.empty()){next.page_known[destination]=1;next.page_known[destination+1]=1;}
        NativeResourceTexelCopy copy;copy.source_x=request.source_x;copy.source_y=request.source_y;copy.destination_x=request.destination_x;copy.destination_y=request.destination_y;copy.word=std::uint16_t(lo|unsigned(hi)<<8);copy.source_offset=source;copy.destination_offset=destination;copy.ordinal=request.ordinal;
        out=std::move(next);receipt=copy;error.clear();return true;
    }catch(const std::bad_alloc&){error="Resource texel staging allocation refused";return false;}
}
}
