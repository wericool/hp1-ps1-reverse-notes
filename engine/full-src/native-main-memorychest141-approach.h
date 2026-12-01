#pragma once
#include "native-main-library-check.h"
#include "native-save-storage.h"
#include "source_angles.h"

namespace hp1native {
class NativeMainMemoryChest141Approach {
    NativeMainLibraryCheck navigation_;
    SourceAngleTable angles_;
    std::ofstream trace_;
    bool boarded_=false, top_=false, landed_=false;
public:
    using Slot=std::array<std::uint8_t,native_save_slot_bytes>;
    static bool checkpoint(const Slot& slot,unsigned entrance) {
        const auto bit=[&](unsigned n){return (slot[0x275+n/8]&(1u<<(n%8)))!=0;};
        return native_save_slot_valid(slot)&&slot[1]==1&&slot[2]==4&&slot[4]==1&&slot[5]==0&&
               slot[0x59]==entrance&&bit(9)&&bit(97)&&!bit(160);
    }
    explicit NativeMainMemoryChest141Approach(const std::filesystem::path& out):trace_(out/"memorychest151.csv") {
        if(!trace_)throw std::runtime_error("MemoryChest151 input trace unavailable");
        trace_<<"update,x,y,z,floor,type,support,table_y,boarded,top,landed,distance,turn,interact,input\n";
    }
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam,bool& interact) {
        const auto& world=*session.world();
        const auto* pools=world.actor_pools();
        const auto* globals=world.actor_globals();
        const auto* pad=world.primary_input();
        const auto* dialogue=world.dialogue_window();
        const auto* progress=world.gameplay_progress();
        std::string error;
        NativeActorUpdateOrder order;
        if(!pools||!globals||!pad||!pad->pad_known||!dialogue||!progress||!world.snapshot_actor_update_order(order,error))
            throw std::runtime_error("MemoryChest151 current owners unavailable: "+error);
        if(!angles_.ready&&!load_source_angle_table(gam,angles_,error))throw std::runtime_error(error);
        const auto primary=pools->shared_words[9][1];
        const auto bound=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==primary;});
        NativeActorVmSnapshot player,book,table;
        if(!primary||pools->shared_words[4][1]!=primary||bound==order.normal.end()||
           !world.snapshot_actor_vm(gam,bound->record_index,player,error)||player.state.local_count<=63||
           !world.snapshot_actor_vm(gam,151,book,error)||book.entry.script_index!=32||book.state.local_count<2||
           book.state.locals[1]!=26*4096||!world.snapshot_actor_vm(gam,133,table,error)||table.entry.script_index!=26)
            throw std::runtime_error("M141 bound Harry, MemoryChest151 or table133 differs: "+error);
        for(unsigned n:{9u,97u,1729u,1730u}){
            bool set=false;
            if(!hp1_native::gameplay::progress_bit(*progress,n,set)||!set)
                throw std::runtime_error("M141 post-cloak/lift progress missing bit "+std::to_string(n));
        }
        const auto& pool=pools->normal;
        const auto at=std::size_t(primary-pool.base);
        if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xe8,4)||!callback_bytes_known(pool.bytes,pool.byte_known,at+0xee,2))
            throw std::runtime_error("M141 floor ownership unavailable");
        const auto floor=std::int32_t(callback_read(pool.bytes,at+0xe8,4));
        const auto type=callback_read(pool.bytes,at+0xee,2)&3u;
        unsigned support=65535;
        if(type==2){
            if(!callback_bytes_known(pool.bytes,pool.byte_known,at+0xf0,2))throw std::runtime_error("M141 lift support unavailable");
            support=callback_read(pool.bytes,at+0xf0,2);
        }
        const auto& p=player.state.position_q12;
        const auto& q=table.state.position_q12;
        const auto& b=book.state.position_q12;
        const bool grounded=std::abs(p[1]-floor)<200&&globals->values[16]<=0;
        const bool contact=grounded&&type==2&&pool.base+support*pool.stride==table.slot;
        if(contact)boarded_=true;
        if(boarded_&&contact&&std::hypot(double(q[0])-14848,double(q[2])-28800)<350&&std::abs(q[1]-15360)<250)top_=true;
        if(top_&&type==1&&grounded&&std::abs(floor-13321)<300&&p[2]<24576)landed_=true;
        const bool locked=globals->values[4]||globals->values[12]||globals->script_frame_counter||dialogue->active||player.state.locals[63];
        const auto distance=hp1_native::gameplay::squared_distance_q12(p,b);
        std::int32_t yaw=0,bearing=0;
        if(!hp1_native::gameplay::read_rotation_field(player.state,5,yaw)||!source_atan2(angles_,p[0]-b[0],p[2]-b[2],bearing))
            throw std::runtime_error("MemoryChest151 root yaw or original bearing unavailable");
        const auto turn=std::abs(hp1_native::gameplay::angle_difference_q12(yaw,(bearing&4095)*4096));
        const auto update=session.completed_frames();
        interact=!locked&&landed_&&book.state.cursor==140&&distance<501&&(player.state.flags_a0&2)&&!(globals->values[2]&256)&&turn>0x400000;
        unsigned mask=0;
        if(!locked&&!interact){
            const std::array<std::int32_t,2> goal=!top_?std::array<std::int32_t,2>{{q[0],q[2]}}:
                !landed_?std::array<std::int32_t,2>{{14336,23552}}:std::array<std::int32_t,2>{{b[0],b[2]}};
            navigation_.reset_route_steering();
            mask=navigation_.steer_route_input(p,goal,pad->pad.camera_yaw,update);
        }
        trace_<<update<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<floor<<','<<type<<','<<support<<','<<q[1]<<','
              <<boarded_<<','<<top_<<','<<landed_<<','<<distance<<','<<turn<<','<<interact<<','<<mask<<'\n';
        if(update%30==0||interact)trace_.flush();
        if(update>1600)throw std::runtime_error("M141 ordinary movement did not reach book151; see memorychest151.csv");
        return mask;
    }
};
}
