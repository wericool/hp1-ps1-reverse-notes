#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Optional ordinary-input caller for the original M132 healing cauldron.
class NativeMainDadaHealing {
    NativeMainLibraryCheck navigation_;std::ofstream trace_;
    std::optional<std::uint64_t> last_,start_,healthy_;std::optional<std::size_t> potion_;unsigned mask_=0,step_=0;bool enabled_=false,release_=false;
public:
    NativeMainDadaHealing(const std::filesystem::path& out,bool enabled):enabled_(enabled){
        if(!enabled_){return;}
        trace_.open(out/"dada-healing.csv");if(!trace_)throw std::runtime_error("Healing trace unavailable");
        trace_<<"update,x,y,z,locked,input,step,health,cauldron_cursor";for(unsigned i=0;i<31;++i)trace_<<",local"<<i;trace_<<",potion_record,potion_cursor,potion_x,potion_y,potion_z\n";
    }
    bool enabled()const noexcept{return enabled_;}
    bool active()const noexcept{return bool(start_);}
    bool done()const noexcept{return last_&&healthy_&&*last_>=*healthy_+90;}
    unsigned input(const NativePcSession& s,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,bool locked){
        const auto u=s.completed_frames();if(last_==u){return mask_;}last_=u;mask_=0;
        if(!start_)start_=u;
        const auto* w=s.world();const auto* pad=w->primary_input();const auto* save=w->progress();const auto* progress=w->gameplay_progress();std::string error;
        if(!pad||!pad->pad_known||!save||!progress||!progress->ready||std::uint8_t(progress->scalars[45])!=2)throw std::runtime_error("Healing requires preserved first curse mask2");
        std::uint32_t health=0;for(unsigned i=0;i<4;++i){if(!save->primary_known[0x560+i])throw std::runtime_error("Healing health unknown");health|=std::uint32_t(save->primary[0x560+i])<<(8*i);}
        if(!health)throw std::runtime_error("Healing route died; input failed");
        if(health==32768&&!locked&&!healthy_){healthy_=u;std::cout<<"PC_MAIN_CURSES_HEALTH_RESTORED update="<<u<<" source_fields_forced=0\n";}
        NativeActorVmSnapshot cauldron;if(!w->snapshot_actor_vm(gam,60,cauldron,error)||cauldron.entry.script_index!=17||cauldron.script_words.size()!=1663)throw std::runtime_error("Original M132 cauldron60 unavailable: "+error);
        const auto& p=player.state.position_q12;
        const std::array<std::array<std::int32_t,2>,3> path={{{14500,24500},{14500,17500},{15993,16950}}};
        if(!locked&&!healthy_){
            while(step_<path.size()&&std::hypot(double(p[0])-path[step_][0],double(p[2])-path[step_][1])<250)++step_;
            if(step_==2&&std::hypot(double(p[0])-cauldron.state.position_q12[0],double(p[2])-cauldron.state.position_q12[2])<1400){if(u%45==0)mask_=1u<<4;}
            else if(step_<path.size()){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,path[step_],pad->pad.camera_yaw,u);}
            else if(u%45==0)mask_=1u<<4;
        }
        // Original script17 words1155..1169 compare the pressed source mask
        // with table(local6)[displayed(local4)[local5]]. Read the same owned buffers.
        const auto& v=cauldron.state;const auto index=v.locals[5]>>12;
        if(release_){mask_=0;release_=false;}
        else if(v.cursor==1013&&v.locals[7]>0&&v.locals[3]<10*4096&&index>=0&&index<3){
            const auto* arena=w->actor_arena();const auto* refs=w->word_arena_references();
            const auto read=[&](unsigned local,unsigned word){
                using hp1_native::gameplay::ValueKind;
                const auto token=v.locals[local];if(!arena||!refs||!arena->known||refs->world_generation!=arena->generation||v.local_kind[local]!=ValueKind::WordArenaBufferReference||v.local_script[local]!=word_arena_reference_origin||token<=0||std::size_t(token)>refs->handles.size())throw std::runtime_error("Healing symbol buffer owner unavailable");
                const auto& h=refs->handles[std::size_t(token)-1];if(h.released||!h.allocation.present||h.allocation.generation!=arena->generation||(h.encoded_offset&4095u)||std::uint64_t(h.encoded_offset>>12)+word>=h.buffer.words())throw std::runtime_error("Healing symbol buffer lifetime differs");
                const auto address=std::uint64_t(h.buffer.raw_coordinate())+(h.encoded_offset>>10)+4*word;if(address<arena->base||address+4>std::uint64_t(arena->base)+arena->bytes.size())throw std::runtime_error("Healing symbol backing unavailable");
                const auto at=std::size_t(address-arena->base);std::uint32_t result=0;for(unsigned j=0;j<4;++j){if(arena->byte_known[at+j]!=1)throw std::runtime_error("Healing symbol unknown");result|=std::uint32_t(arena->bytes[at+j])<<(8*j);}return result;
            };
            const auto symbol=read(4,unsigned(index));if(symbol%4096||symbol/4096>=4)throw std::runtime_error("Healing symbol outside source table");
            const auto expected=read(6,symbol/4096);
            if(expected==0x8000)mask_=1u<<4;else if(expected==0x4000)mask_=1u<<5;else if(expected==0x2000)mask_=1u<<6;else if(expected==0x1000)mask_=1u<<7;else throw std::runtime_error("Healing source button not mapped");
            release_=true;
        }
        NativeActorVmSnapshot bottle;bool bottle_live=false;
        if(v.cursor==1455&&v.locals[3]==8192&&!healthy_){
            NativeActorUpdateOrder order;if(!w->snapshot_actor_update_order(order,error))throw std::runtime_error("Healing potion actor order unavailable");
            if(!potion_){for(const auto& a:order.normal){NativeActorVmSnapshot candidate;if(w->snapshot_actor_vm(gam,a.record_index,candidate,error)&&candidate.entry.script_index==56&&candidate.script_words.size()==284){if(potion_)throw std::runtime_error("Healing potion owner ambiguous");potion_=a.record_index;}}}
            if(potion_&&std::any_of(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.record_index==*potion_;})){
                if(!w->snapshot_actor_vm(gam,*potion_,bottle,error)||bottle.entry.script_index!=56){throw std::runtime_error("Healing potion owner changed");}
                bottle_live=true;
                if(!locked){const auto& b=bottle.state.position_q12;const auto d=std::hypot(double(p[0])-b[0],double(p[2])-b[2]);mask_=0;if(d>700){navigation_.reset_route_steering();mask_=navigation_.steer_route_input(p,{b[0],b[2]},pad->pad.camera_yaw,u);}if(d<1000&&u%45==0)mask_|=1u<<4;}
            }
        }
        trace_<<u<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<locked<<','<<mask_<<','<<step_<<','<<health<<','<<cauldron.state.cursor;for(unsigned i=0;i<31;++i)trace_<<','<<(i<cauldron.state.local_count?cauldron.state.locals[i]:0);trace_<<','<<(potion_?*potion_:0)<<','<<(bottle_live?bottle.state.cursor:0);for(unsigned i=0;i<3;++i)trace_<<','<<(bottle_live?bottle.state.position_q12[i]:0);trace_<<'\n';trace_.flush();
        if(u>*start_+1200)throw std::runtime_error("Healing input observation budget reached; no acceptance");
        return mask_;
    }
};
}
