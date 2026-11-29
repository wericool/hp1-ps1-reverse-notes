#include "selector_target_near157.h"
#include <algorithm>
#include <new>
namespace hp1native {namespace {
using S=SelectorTargetNear157Status;
S fail(S s,std::string& e,const char* text){e=text;return s;}
std::int32_t signed32(std::uint32_t v){return std::int32_t(v<=0x7fffffffu?std::int64_t(v):std::int64_t(v)-0x100000000ll);}
std::int32_t selection_metric(TerrainPosition a,TerrainPosition b){
 const auto x=signed32(std::uint32_t(a[0])-std::uint32_t(b[0]));
 const auto z=signed32(std::uint32_t(a[2])-std::uint32_t(b[2]));
 return signed32(std::uint32_t((std::uint64_t(std::int64_t(x)*x)>>12)+
                             (std::uint64_t(std::int64_t(z)*z)>>12)));
}
}
S plan_selector_target_near157(const SelectorTargetEmptyFollowProfile& profile,
 const ActorEventServiceProfile& events,const CastleHubLevelRecords& level,
 const SourceAngleTable& angles,bool admitted,std::uint64_t quantum,
 const ActorInstance& actor,const SelectorTargetStartupState& prefix,
 const SelectorTargetMessageState& message,const SelectorTargetMessageReturnStack& stack,
 const ActorInstance& root,const SelectorTargetNear157Observations& observed,
 const SelectorTargetPost324Domain& domain,const std::vector<ActorInstance>& actors,
 const hp1_native::gameplay::Globals& globals,SelectorTargetNear157Plan& output,std::string& error){
 error.clear();
 try {
  if(!domain.complete||domain.actors.size()!=actors.size()||actors.empty()||
     domain.snapshot_token.owner!=observed.owner_token.owner||
     domain.snapshot_token.generation!=observed.owner_token.generation||
     domain.current_owner_token.owner!=domain.snapshot_token.owner||
     domain.current_owner_token.generation!=domain.snapshot_token.generation)
   return fail(S::InvalidDomain,error,"Complete current owned near157 domain required");
  NpcFloorDomainPoolObservation pool;pool.complete=true;pool.snapshot_token=domain.snapshot_token;
  pool.current_owner_token=domain.current_owner_token;pool.normal_head_actor_id=domain.normal_head;
  for(const auto& node:domain.actors){
   const auto it=std::find_if(actors.begin(),actors.end(),[&](const auto& a){return a.actor_id==node.id;});
   if(it==actors.end()||it->construction_pool!=ActorInstance::ConstructionPool::Normal||
      !node.normal_member_observed||!node.category_observed||!node.flags_observed||!node.pose_observed||
      node.previous!=it->previous_actor_id||node.next!=it->next_actor_id||
      node.flags_9c!=it->flags_9c||node.position!=it->pose.position)
    return fail(S::InvalidDomain,error,"Owned current normal actor fields differ");
   NpcFloorDomainActorObservation member;member.actor_id=node.id;member.previous_actor_id=node.previous;
   member.next_actor_id=node.next;member.normal_member_observed=member.flags_observed=true;
   member.position_observed=member.model_observed=member.scales_observed=true;
   member.position=it->pose.position;member.flags_9c=it->flags_9c;member.flags_a0=it->flags_a0;
   member.model_index=it->model_index;member.scale=it->scale;pool.normal_actors.push_back(member);
  }
  SelectorTargetEmptyFollowPlan far;
  const auto admission=plan_selector_target_empty_follow(profile,level,angles,admitted,quantum,
      actor,prefix,message,stack,root,observed,pool,globals,far,error);
  if(admission==SelectorTargetEmptyFollowStatus::Yielded){error.clear();return S::NotNear;}
  if(admission!=SelectorTargetEmptyFollowStatus::UnsupportedNearWaypoint)
   return S::InvalidAdmission;
  if(level.waypoints[158].pose.position!=TerrainPosition{{100349,512,12950}}||
     level.waypoints[158].value!=0||level.waypoints[158].next_index!=-1)
   return fail(S::InvalidAdmission,error,"Qualified original waypoint158 required");
  std::int32_t angle=0;
  const auto& waypoint=level.waypoints[157].pose.position;
  if(!source_atan2(angles,signed32(std::uint32_t(waypoint[0])-std::uint32_t(root.pose.position[0])),
                   signed32(std::uint32_t(waypoint[2])-std::uint32_t(root.pose.position[2])),angle))
   return fail(S::InvalidAdmission,error,"Qualified near157 bearing/metric refused");
  const auto metric=hp1_native::gameplay::squared_distance_q12(
      {{root.pose.position[0],0,root.pose.position[2]}},{{waypoint[0],0,waypoint[2]}});
  SelectorTargetNear157Plan plan;auto& after=plan.continuation;
  after.actor_after=actor;after.prefix_after=prefix;after.message_after=message;
  after.return_stack_after=stack;after.globals_after=globals;
  after.actor_after.pose=root.pose;after.actor_after.flags_9c&=~2u;
  after.actor_after.waypoints.current=158;after.actor_after.locals[5]=2048;after.actor_after.locals[6]=0;
  after.globals_after.values[5]=signed32((std::uint32_t(angle)&0xfffu)<<12);
  after.globals_after.values[6]=6144;after.globals_after.values[148]=0;
  const SelectorTargetPost324Node* selected=nullptr;auto current=domain.normal_head;
  while(current!=-1){
   const auto it=std::find_if(domain.actors.begin(),domain.actors.end(),[&](const auto& n){return n.id==current;});
   // The prelude validated full unique linked normal traversal.
   if(it==domain.actors.end())return fail(S::InvalidDomain,error,"Near157 traversal lost current owner");
   if(it->id!=63&&(it->category_a4&16)&&!(it->flags_9c&4)&&
      selection_metric(level.waypoints[158].pose.position,it->position)<40){selected=&*it;break;}
   current=it->next;
  }
  plan.source_yield=0x374;
  after.prefix_after.source_byte=0x268;
  if(selected){
   if(!observed.global29_observed||observed.global29!=globals.values[29])
    return fail(S::InvalidAdmission,error,"Current owned G29 required for selected source wait");
   auto selected_actor=*std::find_if(actors.begin(),actors.end(),[&](const auto& a){return a.actor_id==selected->id;});
   if((selected_actor.flags_9c&0x100)&&(selected_actor.trigger_count_raw&255u)){
    if(!selected->inbox_observed||selected->trigger_count_raw!=selected_actor.trigger_count_raw||
       selected->triggers!=selected_actor.triggers||selected_actor.triggers.size()<(selected_actor.trigger_count_raw&255u))
     return fail(S::InvalidInbox,error,"Selected actual AE/inbox storage required");
   }
   ActorEventEnvironment environment;environment.recipients.push_back({&selected_actor,selected->category_a4,true});
   plan.event={0x1e5,selected->id,0,0x4b0000};
   if(enqueue_actor_event(events,plan.event,environment,plan.event_result,error)!=ActorEventStatus::Ok||
      !plan.event_result.applied||plan.event_result.callbacks_executed)
    return S::InvalidEvent;
   plan.selected_actor=selected->id;plan.event_applied=true;
   plan.selected_triggers_after=std::move(selected_actor.triggers);
   after.globals_after.values[12]=signed32(std::uint32_t(globals.values[12])-4096u);
   after.return_stack_after.depth=2;after.return_stack_after.frames[1]={26,0x374/4,0x861e0};
   plan.source_yield=globals.values[29]?0x140:0x134;
   after.prefix_after.source_byte=globals.values[29]?0x138:0x12c;
  }
  after.actor_after.flags_9c|=2u;after.message_after.last_quantum=quantum;after.message_after.yielded=true;
  auto& receipt=after.receipt;receipt.owner_token=observed.owner_token;receipt.quantum=quantum;
  receipt.request_identity=observed.request_identity;receipt.actor_id=63;receipt.root_actor_id=13;
  receipt.current_waypoint=158;receipt.source_begin=0x268;receipt.source_yield=plan.source_yield;
  receipt.source_resume=after.prefix_after.source_byte;receipt.horizontal_metric=metric;
  receipt.bearing_q12=after.globals_after.values[5];receipt.copied_root_pose=receipt.yielded=true;
  receipt.waypoint_advanced=true;receipt.event_enqueued=plan.event_result.enqueued_records!=0;
  receipt.begin_entry={26,0x268/4,0x860d4};
  receipt.yield_entry={26,plan.source_yield/4,0x85e6c+plan.source_yield};
  receipt.resume_entry={26,receipt.source_resume/4,0x85e6c+receipt.source_resume};
  output=std::move(plan);error.clear();return S::Yielded;
 }catch(const std::bad_alloc&){return fail(S::AllocationFailure,error,"Near157 transaction allocation failed");}
}
}
