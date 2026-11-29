#pragma once
#include "native-pc-session.h"

#include <fstream>
#include <optional>

namespace hp1native {

class NativeMainLessonTrace {
    std::ofstream stream_;
    std::optional<std::uint32_t> manager_;

    static bool lesson_actor(const NativeActorVmSnapshot& snapshot){
        return snapshot.entry.script_index==11&&snapshot.state.local_count==47&&
               snapshot.script_words.size()==4201&&snapshot.script_words[2975]==0xe5&&
               snapshot.script_words[4200]==0xb3;
    }

public:
    explicit NativeMainLessonTrace(const std::filesystem::path& path):stream_(path){
        if(!stream_)throw std::runtime_error("Could not open the Main lesson trace");
        stream_<<"sample,scene_update,held,record,cursor,symbol,window,l7,l8,l15,l24,l26,l29,l30,l31\n";
    }

    bool read(const NativePcSession& session,const std::filesystem::path& gam,NativeActorVmSnapshot& actor){
        const auto* world=session.world();
        if(!world||!world->entry()||world->entry()->filename!="T1L8M001.WAD")return false;
        std::string error;
        if(manager_&&(!world->snapshot_actor_vm(gam,*manager_,actor,error)||!lesson_actor(actor)))manager_.reset();
        if(!manager_){
            NativeActorUpdateOrder order;
            if(world->snapshot_actor_update_order(order,error)){
                for(const auto& member:order.normal){
                    if(world->snapshot_actor_vm(gam,member.record_index,actor,error)&&lesson_actor(actor)){
                        manager_=member.record_index;
                        break;
                    }
                }
            }
        }
        return manager_.has_value();
    }

    static bool window_open(const NativeActorVmSnapshot& actor){
        const auto& locals=actor.state.locals;
        return std::int64_t(locals[8])>std::int64_t(locals[7])-locals[15]-0x4000;
    }

    void observe(const NativePcSession& session,const std::filesystem::path& gam,
                 std::size_t sample,const NativeRawPad& pad){
        const auto* world=session.world();
        if(!world||!world->entry()||world->entry()->filename!="T1L8M001.WAD")return;
        NativeActorVmSnapshot actor;
        const bool found=read(session,gam,actor);
        stream_<<sample<<','<<session.scene_completed_frames()<<','<<std::uint16_t(~pad.buttons);
        if(found){
            const auto& locals=actor.state.locals;
            stream_<<','<<*manager_<<','<<actor.state.cursor<<','<<(locals[13]>>12)<<','<<window_open(actor)
                   <<','<<locals[7]<<','<<locals[8]<<','<<locals[15]<<','<<locals[24]<<','<<locals[26]
                   <<','<<locals[29]<<','<<locals[30]<<','<<locals[31];
        }else stream_<<",,,,,,,,,,,,";
        stream_<<'\n';
        if(!stream_)throw std::runtime_error("Could not write the Main lesson trace");
    }
};

} // namespace hp1native
