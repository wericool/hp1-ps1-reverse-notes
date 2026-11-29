#pragma once
#include "dpsx_load_prefix.h"
#include "trop_load.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>
namespace hp1native {
struct NativePortalWrite {std::uint32_t address=0,value=0;unsigned width=4;};
struct NativePortalQuery {
    std::uint32_t camera_x=0,camera_z=0;
    std::array<std::uint32_t,4> directions{}; // original a2,a3,stack16,stack20
    std::int16_t camera_r00=0,camera_r02=0;
    std::uint8_t tag=0;
    // Explicit private preimage, not fabricated zero/known queue memory.
    std::vector<std::uint8_t> queue_bytes,queue_known;
    std::uint32_t max_portal_visits=0;
};
struct NativePortalPlan {
    std::vector<std::uint8_t> trop_bytes,trop_known,queue_bytes,queue_known;
    std::vector<NativePortalWrite> writes;
    std::uint32_t root_descriptor=0,processed=0,queued=0,portal_visits=0;
    std::uint8_t next_tag=0;
};
namespace native_portal_detail {
inline std::int32_t s32(std::uint32_t v){std::int32_t s;std::memcpy(&s,&v,4);return s;}
inline std::uint32_t sar(std::uint32_t v,unsigned n){return(v>>n)|((v&0x80000000u)?(~0u<<(32-n)):0u);}
inline std::uint32_t read(const std::vector<std::uint8_t>& bytes,const std::vector<std::uint8_t>& known,
    std::uint32_t base,std::uint32_t at,unsigned size){
    if(at<base||bytes.size()!=known.size()||std::uint64_t(at-base)+size>bytes.size())throw std::runtime_error("Portal current source extent unavailable");
    std::uint32_t v=0;for(unsigned i=0;i<size;++i){const auto off=std::size_t(at-base)+i;
        if(known[off]!=1)throw std::runtime_error("Portal consumed current source byte unknown");
        v|=std::uint32_t(bytes[off])<<(8*i);}return v;
}
using Plane=std::array<std::uint32_t,3>;
inline std::uint32_t dot(const Plane& p,std::uint32_t x,std::uint32_t z){return p[0]*x+p[1]*z+p[2];}
inline Plane through(std::uint32_t a,std::uint32_t b,std::uint32_t x,std::uint32_t z){return{a,b,0u-a*x-b*z};}
}
// Original5508C/555C8/55100. This is a resource-qualified scalar portal-query
// plan, NOT the full1A7A4 map producer or an applied runtime visibility receipt.
// Directions are admitted original inputs; producing them remains separate.
inline bool plan_native_portal_visibility(const DpsxLoadPrefixSnapshot& scene,const TropLoadSnapshot& trop,
    const NativePortalQuery& in,NativePortalPlan& out,std::string& error){
    using namespace native_portal_detail;error.clear();
    try{
        constexpr std::uint32_t queue_base=0x83854,heap_lower=0x88744;
        if(!scene.known||!scene.map.present||!trop.known||!trop.handler_returned||!trop.descriptor_count||
           in.queue_bytes.size()!=in.queue_known.size()||in.queue_bytes.size()<28||in.queue_bytes.size()%28||
           std::uint64_t(queue_base)+in.queue_bytes.size()>heap_lower||!in.max_portal_visits)
            throw std::runtime_error("Portal current resource/queue/work admission unavailable");
        const auto physical=trop.base&0x1fffffffu;
        if(physical<heap_lower||std::uint64_t(physical)+trop.bytes.size()>0x200000u||
           std::uint64_t(trop.base)+trop.bytes.size()>0x100000000ull||
           trop.records!=trop.base+8||std::uint64_t(trop.records)+std::uint64_t(trop.record_count)*32!=trop.descriptors||
           std::uint64_t(trop.descriptors)+std::uint64_t(trop.descriptor_count)*12!=trop.tail||
           std::uint64_t(trop.tail)-trop.base>trop.bytes.size())
            throw std::runtime_error("Portal current TROP layout/alias domain unavailable");
        const auto tr=[&](std::uint32_t at,unsigned n=4){return read(trop.bytes,trop.known_bytes,trop.base,at,n);};
        if(tr(trop.base)!=trop.descriptor_count||tr(trop.base+4)!=trop.record_count)
            throw std::runtime_error("Portal TROP count preimage differs");
        const auto sr=[&](std::uint32_t at,unsigned n=4){return read(scene.bytes,scene.known_bytes,scene.base,at,n);};
        const auto header=scene.base+scene.map.header;
        const auto index=sr(header+16)*sar(in.camera_z,12)+sar(in.camera_x,12);
        const auto root_index_word=sr(sr(header+72)+(index<<2));
        const auto root_index=root_index_word<trop.descriptor_count&&s32(root_index_word)>=0?root_index_word:0u;
        NativePortalPlan next;next.trop_bytes=trop.bytes;next.trop_known=trop.known_bytes;
        next.queue_bytes=in.queue_bytes;next.queue_known=in.queue_known;next.root_descriptor=trop.descriptors+12*root_index;
        const auto descriptor=[&](std::uint32_t ptr){
            if(ptr<trop.descriptors||(ptr-trop.descriptors)%12||(ptr-trop.descriptors)/12>=trop.descriptor_count)
                throw std::runtime_error("Portal target is not a current unique descriptor");
        };
        const auto r=[&](std::uint32_t at,unsigned n=4){return read(next.trop_bytes,next.trop_known,trop.base,at,n);};
        const auto q=[&](std::uint32_t at){return read(next.queue_bytes,next.queue_known,queue_base,at,4);};
        const auto emit=[&](std::uint32_t at,std::uint32_t value,unsigned n=4){
            const auto store=[&](auto& bytes,auto& known,std::uint32_t base){
                if(at<base||std::uint64_t(at-base)+n>bytes.size())throw std::runtime_error("Portal private queue/source write budget unavailable");
                for(unsigned b=0;b<n;++b){bytes[at-base+b]=std::uint8_t(value>>(8*b));known[at-base+b]=1;}
            };
            if(at>=trop.base&&std::uint64_t(at)-trop.base<trop.bytes.size())store(next.trop_bytes,next.trop_known,trop.base);
            else if(at>=queue_base&&at<heap_lower)store(next.queue_bytes,next.queue_known,queue_base);
            else if(at!=0x78a10&&at!=0x78a14&&at!=0x7b598&&at!=0x7b59c&&at!=0x7b5a0&&at!=0x7c7c8&&at!=0x7c6ec&&at!=0x78a84)
                throw std::runtime_error("Portal write outside qualified scalar effects");
            next.writes.push_back({at,value,n});
        };
        const auto x=sar(in.camera_x,7),z=sar(in.camera_z,7);
        const auto lx=sar(in.directions[1],7),lz=0u-sar(in.directions[0],7);
        const auto rx=0u-sar(in.directions[3],7),rz=sar(in.directions[2],7);
        const auto left=through(lx,lz,x,z),right=through(rx,rz,x,z);
        const auto m00=std::uint32_t(std::int32_t(in.camera_r00))<<4,m02=std::uint32_t(std::int32_t(in.camera_r02))<<4;
        const auto near_plane=through(sar(m02,7),0u-sar(m00,7),x,z);
        emit(next.root_descriptor,in.tag,1);
        emit(queue_base+4,left[0]);emit(queue_base+8,left[1]);emit(queue_base+20,right[1]);emit(0x78a10,m00);
        emit(queue_base+16,right[0]);emit(queue_base,next.root_descriptor);emit(0x78a14,m02);emit(0x78a14,near_plane[0]);
        emit(0x7b598,near_plane[0]);std::uint32_t end=queue_base+28;emit(0x7c7c8,end);emit(0x7b59c,near_plane[1]);
        emit(queue_base+12,left[2]);emit(0x78a10,sar(m00,7));emit(queue_base+24,right[2]);emit(0x7b5a0,near_plane[2]);
        std::uint32_t current=queue_base;
        for(unsigned processed=0;processed<50;++processed){
            const auto from=q(current);descriptor(from);
            const Plane l{q(current+4),q(current+8),q(current+12)},rplane{q(current+16),q(current+20),q(current+24)};
            const auto portals=r(from+3,1);
            for(unsigned i=0;i<portals;++i){
                if(++next.portal_visits>in.max_portal_visits)throw std::runtime_error("Portal scalar traversal work budget unavailable");
                const auto id=r(from+6+i,1);if(id>=trop.record_count)throw std::runtime_error("Portal link outside current record table");
                const auto record=trop.records+32*id,a=r(record),target=from==a?r(record+4):a;descriptor(target);
                emit(end,target); // original writes this placeholder even when the target is rejected
                if(r(target,1)==in.tag)continue;
                const auto ax=r(record+8),az=r(record+12),bx=r(record+16),bz=r(record+20);
                const auto la=dot(l,ax,az),ra=dot(rplane,ax,az),lb=dot(l,bx,bz),rb=dot(rplane,bx,bz);
                // Source55368 sets t2=1 for a qualifying pair of negative
                // half-plane results;5536C skips the portal when t2 stayed0.
                if(!((s32(la)<0&&s32(ra)<0)||(s32(lb)<0&&s32(rb)<0)||
                     (s32(la)<0&&s32(rb)<0)||(s32(lb)<0&&s32(ra)<0)))continue;
                const auto na=dot(near_plane,ax,az),nb=dot(near_plane,bx,bz);
                if(s32(na)<=0&&s32(nb)<=0&&(na||nb))continue;
                auto dax=(ax<<7)-in.camera_x,daz=(az<<7)-in.camera_z,dbx=(bx<<7)-in.camera_x,dbz=(bz<<7)-in.camera_z;
                if(s32(dax*dbz-daz*dbx)<0){std::swap(dax,dbx);std::swap(daz,dbz);}
                const auto nl=through(sar(daz,7),0u-sar(dax,7),x,z),nr=through(0u-sar(dbz,7),sar(dbx,7),x,z);
                emit(end+4,nl[0]);emit(end+16,nr[0]);emit(end+8,nl[1]);emit(end+20,nr[1]);emit(end+12,nl[2]);emit(end+24,nr[2]);
                if(s32(nl[0]*l[1]-l[0]*nl[1])>0){emit(end+4,l[0]);emit(end+8,l[1]);emit(end+12,l[2]);}
                if(s32(nr[0]*rplane[1]-rplane[0]*nr[1])<0){emit(end+16,rplane[0]);emit(end+20,rplane[1]);emit(end+24,rplane[2]);}
                emit(target,in.tag,1);end+=28;emit(0x7c7c8,end);
            }
            ++next.processed;current+=28;if(current==end)break;
        }
        next.queued=(end-queue_base)/28;next.next_tag=std::uint8_t(in.tag+1);
        emit(0x7c6ec,r(next.root_descriptor+1,1));emit(0x78a84,std::uint32_t(in.tag)+1u,1);
        out=std::move(next);return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
