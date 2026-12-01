#pragma once
#include "native-frame-actor-audio.h"
#include "native-actor-sound-manager.h"
#include "source_audio_spatial.h"
#include "native-front-end-sound.h"
#include "source_angles.h"
#include <vector>
namespace hp1native {
// Source3684C for an active group. A0&800000 first needs the live mode-kept
// comparison above; the remaining positional/group logic is shared unchanged.
// Exactly recovered here: listener distance (0x4CF7C), near/far high-bit selection,
// the 0x4B784 whole-group walk and its returned active-channel mask (members with a
// descriptor and member+0x1C&8), and the B8 lifecycle: 369AC..369DC store the returned mask
// to B8 and, for a zero mask with A0 & 0x18000 == 0x18000, release the group (4CEAC) and clear
// BC (r607 item 79). verify stays read-only: it records the change in b8_updates and the caller
// applies them in actor order after the pass (no later actor of the pass reads another's B8/BC).
// NATIVE POLICY (documented difference): while a member keeps its far/near state the
// original pushes volume/pan queue commands (0x478E4, opcode 9/10) every frame; the
// native backend owns attenuation/pan, so those commands are not queued. Nothing here
// mutates original volume/pan state. Distance transitions are applied through the
// original4BE68 tail and command12 after this read-only pass. The0x18000
// forced-far branch bypasses listener/distance exactly as source36910..36930;
// it is accepted only when every affected member is already far/unchanged.
// Voice completion (clearing member+0x1C&8): scene-manager streams since item 79
// (NativeAudioStartupContext::complete_native_stream_member); other voices stay active.
struct QuantumActorSoundFrame {
    NativeAudioStartupContext* mode_owner=nullptr; // borrowed current owner, not another mode/global copy
    unsigned mode_kept_groups=0;
    static bool mode_kept(void* p,const ActorPoolRegion&,std::size_t,std::uint32_t,std::string& error){
        auto& self=*static_cast<QuantumActorSoundFrame*>(p);std::uint32_t mask=0,index=0;
        if(!self.mode_owner||!self.mode_owner->read_sound_mode_mask(mask,error)){
            if(error.empty())error="Actor mode comparison lacks actual4CA0C owner";
            return false;
        }
        if(!mask||!self.mode_owner->remap_index(index)||mask!=(1u<<(index&31u))){
            error="Actor mode group was not kept by actual36898 mask/index comparison";return false;
        }
        ++self.mode_kept_groups;error.clear();return true;
    }
    bool cold_start_listener=false;unsigned cold_start_distances=0; // r607 item 136
    const SourceAudioSpatialProfile* spatial=nullptr;
    const SourceAudioListener* listener=nullptr;
    const NativeAudioStartupSnapshot* audio=nullptr; // same live managers, selected by original actor AF
    std::uint64_t process_id=0,primary_lifetime=0,actor_pass_ordinal=0;
    bool listener_limit_known=false;
    std::uint64_t listener_limit=0;
    std::uint64_t listener_observation_limit()const noexcept{return listener_limit_known?listener_limit:actor_pass_ordinal-1;}
    const std::vector<NativeFrontEndSoundRequest>* front_end=nullptr; // committed ASL 0xD0 requests
    const SourceAngleTable* angles=nullptr;   // 5D734 table for the 4CF7C angle
    mutable std::vector<NativeStreamGain> stream_gains; // manager-2 groups' 3684C / 4D0EC volume pairs this pass
    struct B8Update{std::uint32_t slot=0;bool special=false;std::uint32_t mask=0;bool release=false;std::uint32_t group=0;std::uint8_t manager=0;bool policy=false;};
    mutable std::vector<B8Update> b8_updates;
    struct DistanceUpdate {std::uint32_t group=0;std::uint16_t channel=0;std::uint8_t manager=0;bool far=false;};
    mutable std::vector<DistanceUpdate> distance_updates;
    mutable std::vector<std::pair<std::uint32_t,NativeStreamGain>> effect_gains; // item 81: policy (0xD0 family) actors' 3684C pairs by slot          // 369B0 B8 = mask (+ 369CC release) for actors whose mask changed
    // 4D0EC(request, distance, angle): +18 (and +14) = 127 inside B0, linear to 0 at B4, 0 beyond; then the angle quadrant
    // scales one side by its distance from the axis in 1/1024 steps and negates the rear side (q1: +14, q2: +18).
    static NativeStreamGain stream_gain(std::uint32_t group,std::uint32_t distance,std::uint32_t nearDistance,std::uint32_t farDistance,std::int32_t angle){
        NativeStreamGain g;g.group=group;std::int32_t left=0,right=0;
        if(!(farDistance<distance)){
            std::uint32_t v=0x7f;
            if(distance>=nearDistance&&farDistance-nearDistance!=0){v=((farDistance-distance)*0x7fu)/(farDistance-nearDistance);right=std::int32_t(v);}
            else right=0x7f;
            left=std::int32_t(v);
        }
        if(angle!=0)switch(angle>>10){
            case 0:right=(right*(0x400-angle))>>10;break;
            case 1:left=-left;right=(right*(angle-0x400))>>10;break;
            case 2:right=-right;left=(left*(0xc00-angle))>>10;break;
            default:left=(left*(angle-0xc00))>>10;break;
        }
        g.left=left;g.right=right;return g;
    }
    mutable std::array<unsigned,3> verified_by_manager{};
    mutable unsigned policy_completions=0;
    mutable unsigned verified=0,policy_pan_updates=0,far_steady=0,front_end_actors=0,forced_far=0,skipped_transitions=0;
    // NATIVE POLICY: an actor whose BC is unknown because ASL 0xD0 started a manager-0 sound keeps AF=0, B8 bit 0 and
    // unknown BC; the backend owns that playback and, as for scene sounds, completion is not modeled yet (stays active).
    static bool front_end_active(void* p,const ActorPoolRegion& region,std::size_t at,std::uint32_t slot){
        auto& self=*static_cast<QuantumActorSoundFrame*>(p);
        if(!self.front_end||region.bytes.size()!=region.byte_known.size()||at+0xc0>region.bytes.size()){return false;}
        bool listed=false,completed=false;std::uint32_t manager=0;
        for(const auto& request:*self.front_end){
            if(request.slot==slot){listed=true;manager=request.manager;completed=request.completed;}
        }
        if(!listed||region.byte_known[at+0xaf]!=1||region.bytes[at+0xaf]!=manager){return false;}
        // r607 item 101: only a policy group (BC unknown) is owned here; a live group (BC known) with a recorded restart request
        // stays under the live manager verification.
        {bool bcKnown=true;for(unsigned b=0;b<4;++b)bcKnown=bcKnown&&region.byte_known[at+0xbc+b]==1;if(bcKnown){return false;}}
        std::uint32_t b8=0;
        for(unsigned b=0;b<4;++b){
            if(region.byte_known[at+0xb8+b]!=1){return false;}
            b8|=std::uint32_t(region.bytes[at+0xb8+b])<<(8*b);
        }
        // Item 82: a completed policy group: 3684C skips it once B8 is 0; while B8 still holds the channel, the 4CEE0 mask is 0, so
        // 369B0 stores B8 = 0 and a forced-far actor (A0 & 0x18000) releases the group (369CC: BC = 0, the policy entry ends).
        if(completed){
            if(!b8){++self.front_end_actors;return true;}
            if(!(b8&1u)){return false;}
            std::uint32_t a0=0;bool a0Known=true;
            for(unsigned b=0;b<4;++b){if(region.byte_known[at+0xa0+b]!=1)a0Known=false;else a0|=std::uint32_t(region.bytes[at+0xa0+b])<<(8*b);}
            if(!a0Known){return false;}
            B8Update u;u.slot=slot;u.special=region.stride==200;u.mask=b8&~1u;u.release=(a0&0x18000u)==0x18000u&&!u.mask;u.manager=std::uint8_t(manager);u.policy=true;
            self.b8_updates.push_back(u);++self.front_end_actors;++self.policy_completions;return true;
        }
        if(!(b8&1u)){return false;}
        ++self.front_end_actors;
        // Item 81 (NATIVE BACKEND): the original 3684C runs for this actor's group too (BC != 0 there); its 4CF7C / 4D0EC pair
        // drives the native effect voice of this actor. Unknown inputs leave the voice at full centred level (no pair).
        std::uint32_t a0=0,nearDistance=0,farDistance=0,pos[3]={0,0,0};
        const auto rd=[&](unsigned off,std::uint32_t& out){out=0;for(unsigned b=0;b<4;++b){if(region.byte_known[at+off+b]!=1)return false;out|=std::uint32_t(region.bytes[at+off+b])<<(8*b);}return true;};
        if(rd(0xa0,a0)&&rd(0xb0,nearDistance)&&rd(0xb4,farDistance)){
            if((a0&0x18000u)==0x18000u){self.effect_gains.push_back({slot,{slot,0,0}});}
            else if(self.spatial&&self.listener&&self.angles&&rd(0x34,pos[0])&&rd(0x38,pos[1])&&rd(0x3c,pos[2])){
                const auto* listener=self.listener;std::uint32_t distance=0;std::string why;std::int32_t angle=0;
                const auto shift6=[](std::uint32_t a,std::int32_t b){const auto d=std::int32_t(a-std::uint32_t(b));return d>=0?d/64:-((-d+63)/64);};
                if(source_audio_listener_owned_at(*listener,self.process_id,self.primary_lifetime,self.listener_observation_limit())&&
                   source_audio_distance(*self.spatial,*listener,{std::int32_t(pos[0]),std::int32_t(pos[1]),std::int32_t(pos[2])},distance,why)&&
                   source_atan2(*self.angles,shift6(pos[0],listener->position[0]),shift6(pos[2],listener->position[2]),angle))
                    self.effect_gains.push_back({slot,stream_gain(slot,distance,nearDistance,farDistance,(angle-listener->angles[1])&0xfff)});
            }
        }
        return true;
    }
    static bool verify(void* p,const ActorPoolRegion& region,std::size_t at,std::uint32_t slot,std::string& error){
        auto& self=*static_cast<QuantumActorSoundFrame*>(p);
        const auto refuse=[&](const char* why){error=why;return false;};
        if(!self.audio)return refuse("audio frame manager unavailable");
        const auto word=[&](const std::vector<std::uint8_t>& b,const std::vector<std::uint8_t>& k,std::size_t off,unsigned n,std::uint32_t& out){
            if(off>b.size()||n>b.size()-off||k.size()!=b.size()){return false;}
            out=0;
            for(unsigned i=0;i<n;++i){
                if(k[off+i]!=1){return false;}
                out|=std::uint32_t(b[off+i])<<(8*i);
            }
            return true;
        };
        std::uint32_t managerIndex=0,group=0,a0=0,b8=0,limit=0,pos[3]={0,0,0};
        if(!word(region.bytes,region.byte_known,at+0xbc,4,group)||!word(region.bytes,region.byte_known,at+0xa0,4,a0)||
           !word(region.bytes,region.byte_known,at+0xb8,4,b8)||!word(region.bytes,region.byte_known,at+0xb4,4,limit))return refuse("actor BC/A0/B8/B4 unknown");
        const bool forcedHigh=(a0&0x18000u)==0x18000u;
        std::uint32_t distance=0;std::string why;
        if(!forcedHigh){
            if(!self.spatial||!self.listener)return refuse("audio frame listener unavailable");
            const auto* listener=self.listener;
            // r607 item 136 NATIVE POLICY: a cold start (no pass has produced the 0x240D4 cache yet) treats every live sound as at the
            // listener (distance 0) for that one pass; every later pass uses the real cache.
            const bool liveListener=source_audio_listener_owned_at(*listener,self.process_id,self.primary_lifetime,self.listener_observation_limit());
            if(!liveListener&&self.cold_start_listener){++self.cold_start_distances;}else{
            if(!liveListener)return refuse("retained listener (0x240D4 cache) unavailable or foreign for this pass");
            for(unsigned axis=0;axis<3;++axis)if(!word(region.bytes,region.byte_known,at+0x34+4*axis,4,pos[axis]))return refuse("actor position unknown");
            if(!source_audio_distance(*self.spatial,*listener,{std::int32_t(pos[0]),std::int32_t(pos[1]),std::int32_t(pos[2])},distance,why))return refuse("source listener distance unavailable");
            }
        }else ++self.forced_far;
        const bool requestHigh=forcedHigh||!(distance<limit); //source36910 selects forced branch before4CF7C
        if(!word(region.bytes,region.byte_known,at+0xaf,1,managerIndex))return refuse("actor AF manager index unknown");
        const AudioEngineRegion* selected=nullptr;
        if(!native_actor_sound_manager_view(*self.audio,managerIndex,selected,error))return false;
        const auto& rec=*selected;
        const auto first=std::size_t(group-rec.coordinate);
        if(group<rec.coordinate||rec.bytes.size()!=rec.known.size()||first>rec.bytes.size()){error="group outside live scene logical records slot="+std::to_string(slot)+" group="+std::to_string(group)+" records="+std::to_string(rec.coordinate)+" bytes="+std::to_string(rec.bytes.size())+" a0="+std::to_string(a0)+" b8="+std::to_string(b8)+" af="+std::to_string(region.bytes[at+0xaf]);return false;}
        const auto field=[&](std::uint32_t coord,unsigned off,unsigned width,std::uint32_t& out){
            if(coord<rec.coordinate){return false;}
            return word(rec.bytes,rec.known,std::size_t(coord-rec.coordinate)+off,width,out);
        };
        const auto u32=[&](std::uint32_t coord,unsigned off,std::uint32_t& out){return field(coord,off,4,out);};
        const auto u16=[&](std::uint32_t coord,unsigned off,std::uint32_t& out){return field(coord,off,2,out);};
        std::uint32_t count=0;
        if(group<rec.coordinate||std::size_t(group-rec.coordinate)+0x3E>rec.bytes.size()||!word(rec.bytes,rec.known,std::size_t(group-rec.coordinate)+0x3D,1,count))return refuse("group channel count unknown");
        std::uint32_t mask=0,index=0,node=group,guard=0;
        while(node){
            if(++guard>256)return refuse("scene member list cycle/overlong");
            if(index==count)break;
            std::uint32_t owner=0,next=0;
            if(!u32(node,0xC,owner)||!u32(node,4,next))return refuse("scene member header unknown");
            if(owner!=group){node=next;continue;}
            std::uint32_t descriptor=0,flags=0,channel=0,half40=0;
            if(!u32(node,0x44,descriptor))return refuse("scene member descriptor unknown");
            if(!descriptor){++index;node=next;continue;}
            if(!u32(node,0x1C,flags)||!u16(node,0x40,half40))return refuse("scene member flags unknown");
            if(flags&8u){
                if(!u16(node,0x38,channel)||channel>31)return refuse("scene member channel unknown");
                mask|=1u<<channel;
            }else if(requestHigh&&half40==1){
                ++index;node=next;continue;
            }
            ++index;
            if(requestHigh&&(flags&0x80000000u)){++self.far_steady;node=next;continue;}
            // 4BE68..4BEC0 is source physical lifetime, independently of the
            // backend's spatial gain. Keep its detach/restart command12.
            if((flags&0x80000000u?1u:0u)!=(requestHigh?1u:0u)){
                if(!u16(node,0x38,channel)||channel>31)return refuse("scene distance transition channel unknown");
                self.distance_updates.push_back({group,std::uint16_t(channel),std::uint8_t(managerIndex),requestHigh});
            }
            ++self.policy_pan_updates;node=next;
        }
        if(mask!=b8)self.b8_updates.push_back({slot,region.stride==200,mask,mask==0&&forcedHigh,group,std::uint8_t(managerIndex)});
        // NATIVE BACKEND: the volume pair 3684C would queue for this group (forced-far 0x18000 and beyond-B4 are silent).
        if(managerIndex==1||managerIndex==2){
            std::uint32_t nearDistance=0;
            if(forcedHigh)self.stream_gains.push_back({group,0,0});
            else if(word(region.bytes,region.byte_known,at+0xb0,4,nearDistance)&&self.angles&&self.listener&&self.listener->known){ // item 136: cold start has none
                // 4CF7C: ratan2((x - listener x) >> 6, (z - listener z) >> 6) - listener yaw (7898E), & 0xFFF.
                const auto shift6=[](std::uint32_t a,std::int32_t b){const auto d=std::int32_t(a-std::uint32_t(b));return d>=0?d/64:-((-d+63)/64);};
                std::int32_t angle=0;
                if(source_atan2(*self.angles,shift6(pos[0],self.listener->position[0]),shift6(pos[2],self.listener->position[2]),angle))
                    self.stream_gains.push_back(stream_gain(group,distance,nearDistance,limit,(angle-self.listener->angles[1])&0xfff));
            }
        }
        ++self.verified;++self.verified_by_manager[managerIndex];error.clear();return true;
    }
};
}
