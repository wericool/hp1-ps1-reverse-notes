#pragma once
#include "native-actor-reference.h"
#include "process_frame_budget.h"
#include "native-actor-camera-bind.h"
namespace hp1native {
struct QuantumActorContextStack {
    const ProcessFrameBudgetProfile* profile=nullptr;OwnedProcessFrameBudget* process=nullptr;
    OwnedActorPoolBootstrap* pools=nullptr;std::uint64_t generation=0;
    const NativeLocalReferenceWorld* world=nullptr;
    NativeActorCameraBindReceipt* camera_binding=nullptr;NativeActorCameraBindReceipt* player_binding=nullptr;
    std::uint64_t sequence=0;
    const hp1_native::gameplay::ActorState* pending=nullptr;std::uint32_t pending_slot=0;
    void reconcile(NativeActorCameraBindReceipt* output,std::uint32_t target,std::uint32_t previous)const{
        if(!output)return;
        NativeActorCameraBindReceipt next;NativeActorReferenceLease lease;
        // This witnesses the restored allocation; it never replays C6/C7 flag writes.
        if(world&&target&&lease_native_actor_reference(*world,target,lease)&&lease.generation==generation){
            const auto& normal=pools->snapshot().normal;const auto at=std::size_t(target-normal.base)+0x9c;
            if((pending&&target==pending_slot)||callback_bytes_known(normal.bytes,normal.byte_known,at,4)){
                next.known=true;next.generation=generation;next.sequence=sequence;next.runtime_id=lease.owner;
                next.slot=target;next.previous_slot=previous;next.flags_after=(pending&&target==pending_slot)?pending->flags:callback_read(normal.bytes,at,4);
            }
        }
        *output=next; // NULL/foreign/unknown target must not leave a stale current binding.
    }
    static bool change(void* user,bool restore){
        if(!user)return false;
        auto& self=*static_cast<QuantumActorContextStack*>(user);
        if(!self.profile||!self.process||!self.pools)return false;
        auto& pool=NativeActorFramePrefixAccess::pools(*self.pools);
        if(!pool.known||!self.generation||pool.generation!=self.generation)return false;
        const auto locate=[&](std::uint32_t address)->std::uint32_t*{
            std::uint32_t* found=nullptr;
            for(auto& word:pool.shared_words)if(word[0]==address){if(found)return nullptr;found=&word[1];}
            return found;
        };
        auto* depth=locate(0x78a18);if(!depth)return false;
        // CA with an empty stack reads no camera/player words and writes nothing.
        if(restore&&!*depth)return true;
        auto* camera=locate(0x78a28);auto* player=locate(0x78a30);
        if(!camera||!player)return false;
        const auto& process=self.process->snapshot();if(process.last_sequence==UINT64_MAX)return false;
        auto d=*depth,c=*camera,p=*player;std::string error;
        if(!change_process_actor_context(*self.profile,{true,restore?0x37b34u:0x37c2cu,process.process_id,process.last_sequence+1},restore,d,c,p,*self.process,error))return false;
        const auto oldCamera=*camera,oldPlayer=*player;
        *depth=d;*camera=c;*player=p;
        if(restore){self.reconcile(self.camera_binding,c,oldCamera);self.reconcile(self.player_binding,p,oldPlayer);}
        return true;
    }
};
}
