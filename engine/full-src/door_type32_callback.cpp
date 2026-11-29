#include "door_type32_callback.h"
#include <utility>
namespace hp1native {
struct DoorType32CallbackAccess {
 static bool ready(const DoorType32CallbackProfile& p){return p.ready_;}
 static const DoorControllerLoopProfile& loop(const DoorType32CallbackProfile& p){return p.loop_;}
};
namespace {
namespace g=hp1_native::gameplay;
using S=DoorType32CallbackStatus;
S fail(S s,std::string& error,const char* text){error=text;return s;}
}
bool prepare_door_type32_callback(const std::filesystem::path& e,const CastleHubLevelRecords& l,DoorType32CallbackProfile& out,std::string& error){
 DoorType32CallbackProfile p;if(!prepare_door_controller_loop(e,l,p.loop_,error))return false;p.ready_=true;out=std::move(p);return true;
}
S plan_door_type32_callback(const DoorType32CallbackProfile& p,const CastleHubLevelRecords& l,const ActorInstance& a,const g::ActorState& s,const DoorControllerLoopState& c,const DoorControllerLoopObservation& o,const NpcFloorDomainPoolObservation& pool,const g::Globals& globals,const g::ProgressState& progress,DoorType32CallbackPlan& out,std::string& error){
 error.clear();if(!DoorType32CallbackAccess::ready(p))return fail(S::InvalidProfile,error,"Door type32 profile absent");
 if(s.cursor!=0x16F0/4||a.flags_9c!=0x102||a.flags_a0!=0x400000||a.triggers.size()!=14||a.triggers[0][0]!=32||a.triggers[0][3]!=4096)return fail(S::InvalidActor,error,"Door type32 genuine before-expiry state differs");
 // No synthetic counter/flags shadow. r2 validates every current observation,
 // resource, complete pool, local/inbox snapshot and returns the real due gate.
 DoorControllerLoopPlan unused;const auto admission=plan_door_controller_loop(DoorType32CallbackAccess::loop(p),l,a,s,c,o,pool,globals,progress,unused,error);
 if(admission!=DoorControllerLoopStatus::CallbackDue)return fail(S::InvalidLoopAdmission,error,"Door type32 actual source callback admission missing");
 if(!c.last_update_identity||!c.last_dispatch_quantum)return fail(S::InvalidObservation,error,"Door type32 previous owned loop admission absent");
 for(std::size_t i=2;i<10;++i)if(a.triggers[i][3])return fail(S::OtherCallbackDue,error,"Door type32 concurrent actual message callback unsupported");
 bool bit=false;if(!g::progress_bit(progress,1,bit))return fail(S::InvalidLoopAdmission,error,"Door type32 current progression absent");
 if(bit||a.selector_field_160)return fail(S::NeedChildSpawn,error,"Door type32 return requires qualified child50 branch");
 if(progress.scalars[0]!=0)return fail(S::UnsupportedBranch,error,"Door type32 current scalar0 scope differs");
 const NpcFloorDomainActorObservation* root=nullptr;for(const auto& x:pool.normal_actors)if(x.actor_id==13)root=&x;
 if(!root)return fail(S::InvalidLoopAdmission,error,"Door type32 current bound root missing");
 const auto& rp=root->position;const bool inside=rp[0]>=21709-819&&rp[0]<=23756+819&&rp[2]>=41780-819&&rp[2]<=44236+819;
 if(inside)return fail(S::UnsupportedNearRoot,error,"Door type32 return enters unqualified near-root path");
 try{DoorType32CallbackPlan next;next.actor_after=a;next.asl_after=s;next.companion_after=c;auto& r=next.receipt;auto& loop=r.loop;
  loop.owner_token=o.owner_token;loop.child_actor_id=a.actor_id;loop.root_actor_id=13;loop.update_identity=o.update_identity;loop.dispatch_quantum=o.dispatch_quantum;loop.source_begin_byte=0x16F0;loop.source_yield_byte=0x16F8;loop.next_cursor_byte=0x16F0;loop.preupdate_executed=true;loop.eligible_trigger_phase=true;loop.trigger32_before=4096;loop.trigger32_after=0;
  loop.globals_skip_rectangle=globals.values[4]!=0||(std::uint32_t(globals.values[2])&0x100u)!=0;loop.rectangle_tested=!loop.globals_skip_rectangle;loop.root_outside_rectangle=true;loop.clear_e0_requested=loop.clear_130_requested=loop.yielded=true;loop.callback_executed=true;
  r.trigger_before=a.triggers[0];next.actor_after.triggers[0][0]=0;next.actor_after.triggers[0][3]=0;r.trigger_after=next.actor_after.triggers[0];r.type32_disabled=true;
  //358BC pushes the current native typed source return, selects1564, then
  //36EC4 clears old yield2. Callback2F1 and15E inline1 are pure A0 writes.
  auto& state=next.asl_after;state.stack[0]=0x16F0/4;state.stack_kind[0]=g::ValueKind::ScriptReturn;state.stack_script[0]=49;state.stack_size=1;state.cursor=0x1564/4;state.flags&=~2u;r.callback_selected=true;
  r.flags_a0_before=a.flags_a0;next.actor_after.flags_a0|=0x10000u;state.flags_a0=next.actor_after.flags_a0;state.cursor=0x1568/4;
  next.actor_after.flags_a0|=0x80u;state.flags_a0=next.actor_after.flags_a0;state.cursor=0x1570/4;r.flags_a0_after=next.actor_after.flags_a0;r.callback_executed=true;
  //1570B2 consumes return16F0. Source125C/1290 temporarily pushes16F4/
  //16F8 and returns; inactive stack0 contains the last typedreturn16F8.
  state.cursor=std::size_t(state.stack[0]);state.stack_size=0;r.typed_return_consumed=true;state.stack[0]=0x16F8/4;
  next.actor_after.locals[21]=0;state.locals[21]=0;next.actor_after.flags_9c=state.flags=0x102;state.cursor=0x16F0/4;
  next.companion_after.owner_token=o.owner_token;next.companion_after.animation_events_known=true;next.companion_after.animation_events=0;next.companion_after.last_update_identity=o.update_identity;next.companion_after.last_dispatch_quantum=o.dispatch_quantum;
  out=std::move(next);return S::Yielded;
 }catch(const std::exception&){return fail(S::AllocationFailure,error,"Door type32 atomic plan allocation failed");}
}
}
