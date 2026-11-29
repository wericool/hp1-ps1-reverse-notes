#include "npc_first_wait.h"
#include <limits>
#include <set>

namespace hp1native { namespace {
bool fail(std::string& error,const char* message){error=message;return false;}
bool topology(const NativeActorRegistry& registry){
    std::set<std::int32_t> visited;auto id=registry.head_actor_id,previous=-1;
    while(id!=-1){const auto* actor=find_native_actor(registry,id);
        if(!actor||actor->previous_actor_id!=previous||!visited.insert(id).second)return false;
        previous=id;id=actor->next_actor_id;
    }
    return visited.size()==registry.actors.size();
}
}
bool plan_npc_first_wait(const NpcFirstQueryProfile& profile,const CastleHubLevelRecords& level,
    const NativeActorContactsProfile& contacts,const NpcFloorDomainProfile& domain_profile,const TerrainCollision& terrain,
    const NativeActorRegistry& registry,const hp1_native::gameplay::ActorState& state,
    const hp1_native::gameplay::ProgressState& progress,const hp1_native::gameplay::ProgressAllocation& allocation,
    const NpcFirstQueryObservation& observed,const NativeActorCollisionSnapshot& raw,std::int32_t root_id,
    NpcFirstWaitPlan& out,std::string& error){
    namespace g=hp1_native::gameplay;
    //1A04..1A54's finite normalization is qualified for the original8192
    //map parameter. A changed map must not receive the constant4096 result.
    if(level.actors.size()<=6||level.actors[6].parameters.size()<=19||level.actors[6].parameters[19]!=8192)
        return fail(error,"NPC first wait requires original map normalization input19");
    const auto* before=find_native_actor(registry,6);
    const auto* root=find_native_actor(registry,root_id);
    if(!before||!root||root_id!=13||registry.normal_contexts.size()<=6||!topology(registry)||
        root->next_actor_id<0||root->next_actor_id==6||root_id==6||observed.owner.generation==std::numeric_limits<std::uint64_t>::max())
        return fail(error,"NPC first wait requires complete current normal topology and non-tail owned root13");
    if(before->collision.radius!=1024||before->collision.vertical_offset!=0)
        return fail(error,"NPC first wait requires original constructor query dimensions");
    NpcFirstWaitPlan result;
    result.allocation_cursors={{allocation.current_scalar,allocation.current_bit}};
    if(!plan_npc_first_query(profile,level,*before,registry.normal_contexts[6],state,progress,allocation,observed,raw,result.prefix,error))return false;
    result.registry=registry;auto* current=find_native_actor(result.registry,6);*current=result.prefix.actor;
    NpcFloorDomainPoolObservation pool;pool.complete=true;pool.snapshot_token=pool.current_owner_token=observed.owner;
    pool.normal_head_actor_id=result.registry.head_actor_id;
    for(const auto& actor:result.registry.actors){
        NpcFloorDomainActorObservation row;row.actor_id=actor.actor_id;row.previous_actor_id=actor.previous_actor_id;row.next_actor_id=actor.next_actor_id;
        row.normal_member_observed=row.flags_observed=row.scales_observed=row.position_observed=row.model_observed=true;
        row.flags_9c=actor.flags_9c;row.flags_a0=actor.flags_a0;row.scale=actor.scale;row.position=actor.pose.position;row.model_index=actor.model_index;
        pool.normal_actors.push_back(row);
    }
    if(query_native_actor_floor_contacts(contacts,domain_profile,terrain,*current,current->pose.position,pool,result.prefix.collision,result.contact,error)
        !=NativeActorContactsStatus::Ok)return false;
    if(result.contact.source_class!=NativeActorFloorSourceClass::NpcFirstZero||result.contact.floor_height!=5641||result.contact.floor_surface!=0||
        !result.contact.dynamic_domain.complete_empty||result.contact.floor_piece!=86||result.contact.floor_face!=14)
        return fail(error,"NPC first wait current mandatory floor result selects an unqualified continuation");
    result.script=result.prefix.script;result.progress=progress;result.collision=result.contact.collision_after;
    result.after_owner={observed.owner.owner,observed.owner.generation+1};result.collision.owner_token=result.after_owner;
    //18FC/1900 writes query floor Y;70 restores map six fields. The subsequent
    //source floor/Y branch retains the actual selected height at the map XYZ.
    current->pose.angles_q12=current->backup_pose.angles_q12;
    current->pose.position=current->backup_pose.position;current->pose.position[1]=result.contact.floor_height;
    current->collision.flags=result.contact.collision_flags;current->collision.floor_height_known=true;
    current->collision.floor_height=result.contact.floor_height;current->collision.floor_piece=result.contact.floor_piece;
    current->flags_9c=result.script.flags=0x22;current->flags_a0=result.script.flags_a0=4;
    current->wait=result.script.wait=0;result.script.position_q12=current->pose.position;
    auto store=[&](unsigned local,std::int32_t value){current->locals[local]=result.script.locals[local]=value;
        result.script.local_kind[local]=g::ValueKind::Integer;result.script.local_script[local]=0;};
    store(3,4096);store(30,4096);store(19,4096);
    for(unsigned i=0;i<3;++i)store(38+i,current->pose.position[i]);
    store(41,current->pose.angles_q12[1]);
    result.progress.scalars[65]=1; //19E4 actual source37D04/16F34, already-owned slot.
    result.category_a4=0x10000400;result.gravity_14c=4096;result.physical_150=0x81d;
    result.registry.normal_global_7ba68=1;
    result.previous_actor_before=before->previous_actor_id;result.next_actor_before=before->next_actor_id;
    result.root_actor=root_id;result.root_next_before=root->next_actor_id;
    // Source3E458 EC unlinks the current node and inserts after actual root.
    if(current->previous_actor_id>=0)find_native_actor(result.registry,current->previous_actor_id)->next_actor_id=current->next_actor_id;
    else result.registry.head_actor_id=current->next_actor_id;
    if(current->next_actor_id>=0)find_native_actor(result.registry,current->next_actor_id)->previous_actor_id=current->previous_actor_id;
    auto* owned_root=find_native_actor(result.registry,root_id);
    const auto following=owned_root->next_actor_id;
    if(following<0||following==6)return fail(error,"NPC EC actual root next is unavailable after unlink");
    find_native_actor(result.registry,following)->previous_actor_id=6;current->previous_actor_id=root_id;
    current->next_actor_id=following;owned_root->next_actor_id=6;
    if(!topology(result.registry))return fail(error,"NPC EC candidate topology differs");
    result.script.cursor=0x1a68/4;result.quantum=observed.quantum;result.ready=true;
    out=std::move(result);error.clear();return true;
}
}
