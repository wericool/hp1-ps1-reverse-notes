#pragma once
#include "native-save-decrement.h"
namespace hp1native {
struct CanonicalSaveWords {
    SelectedProgressImage* raw=nullptr;
    const NativeActorCameraBindProfile* source=nullptr;
    static bool read(void* user,std::uint32_t offset,std::uint32_t& out){
        if(!user)return false;
        const auto& self=*static_cast<CanonicalSaveWords*>(user);
        // 103/3AF30 also reads primary+568 as a full raw word.
        // r607 item 112: read selectors 113 / 114 = save image words +0x3DC / +0x3D8 (0x827FC / 0x827F8), raw, only when known.
        if(offset==0x568||offset==0x3dc||offset==0x3d8||(offset>=0x3e8&&offset<=0x3f4&&!(offset&3))){ // r607 item 119: + 0x3E8..0x3F4 (selectors 163..166)
            if(!self.raw||!self.source||!self.source->ready()||!self.raw->observed||!self.raw->generation)return false;
            std::uint32_t value=0;for(unsigned b=0;b<4;++b){if(!self.raw->primary_known[offset+b])return false;value|=std::uint32_t(self.raw->primary[offset+b])<<(8*b);}
            out=value;return true;
        }
        return self.raw&&self.source&&native_read_save6f(*self.source,*self.raw,offset,out);
    }
    // r607 item 112: 0x07/87 (0x3D1C0) lbu 0x82421 = byte 1 of the primary save image; only that byte, only when known.
    static bool read_byte(void* user,std::uint32_t offset,std::uint32_t& out){
        if(!user||(offset!=1&&offset!=0x570&&offset!=0x571))return false; // r607 item 117: + bytes 0x570 / 0x571 (selectors 176 / 177)
        const auto* raw=static_cast<CanonicalSaveWords*>(user)->raw;
        if(!raw||!raw->observed||!raw->generation||raw->primary_known.size()<=offset||!raw->primary_known[offset])return false;
        out=raw->primary[offset];return true;
    }
    static bool subtract_q12(void* user,std::uint32_t offset){
        if(!user)return false;
        auto& self=*static_cast<CanonicalSaveWords*>(user);
        return self.raw&&self.source&&native_decrement_save_q12(*self.source,*self.raw,offset);
    }
    static bool store(void* user,std::uint32_t offset,std::uint32_t value){
        // Canonical bounded words, including103 raw+568; preserve read-before-write knowledge checks.
        if(!user||(offset!=0x560&&offset!=0x568&&offset!=0x3d8&&offset!=0x3dc&&!(offset>=0x3e8&&offset<=0x3f4&&!(offset&3))))return false; // + 163..166; item 167: + 0x3DC (selector 113)
        auto* raw=static_cast<CanonicalSaveWords*>(user)->raw;
        if(!raw||!raw->generation)return false;
        for(unsigned j=0;j<4;++j)if(!raw->primary_known[offset+j])return false;
        for(unsigned j=0;j<4;++j)raw->primary[offset+j]=std::uint8_t(value>>(8*j));
        return true;
    }
    static bool add_q12(void* user,std::uint32_t offset){
        if(!user||(offset!=0x3e4&&offset!=0x3d8&&!(offset>=0x3e8&&offset<=0x3f4&&!(offset&3))))return false; // r607 item 119: + 163..166; item 101: 0x3D8 = selector 114 (HousePointAwarder)
        auto* raw=static_cast<CanonicalSaveWords*>(user)->raw;
        if(!raw||!raw->generation)return false;
        std::uint32_t value=0;
        for(unsigned j=0;j<4;++j){if(!raw->primary_known[offset+j])return false;value|=std::uint32_t(raw->primary[offset+j])<<(8*j);}
        value+=0x1000u;
        for(unsigned j=0;j<4;++j)raw->primary[offset+j]=std::uint8_t(value>>(8*j));
        return true;
    }
};
}
