#include "selector_target_terminal158.h"
#include <algorithm>
#include <new>
namespace hp1native {namespace {
std::int32_t signed32(std::uint32_t v){return std::int32_t(v<=0x7fffffffu?std::int64_t(v):std::int64_t(v)-0x100000000ll);}
std::int32_t turn(std::int32_t yaw){
 auto delta=signed32(0u-std::uint32_t(yaw));
 if(delta>0x7ff000)delta=signed32(std::uint32_t(delta)-0x1000000u);
 if(delta<-0x7ff000)delta=signed32(std::uint32_t(delta)+0x1000000u);
 const auto magnitude=delta<0?0u-std::uint32_t(delta):std::uint32_t(delta);
 const auto step=std::min(magnitude,0x80000u);
 return std::int32_t((delta>0?std::uint32_t(yaw)+step:std::uint32_t(yaw)-step)&0xffffffu);
}
}
bool plan_selector_target_terminal158_scene0_exit(const SelectorTargetEmptyFollowProfile& profile,
 const CastleHubLevelRecords& level,bool admitted,std::uint64_t quantum,const ActorInstance& actor,
 const SelectorTargetStartupState& prefix,const SelectorTargetMessageState& message,
 const SelectorTargetMessageReturnStack& stack,const ActorInstance& root,
 const SelectorTargetEmptyFollowObservations& observed,const NpcFloorDomainPoolObservation& domain,
 const hp1_native::gameplay::Globals& globals,SelectorTargetTerminal158Plan& output,std::string& error){
 try{
  if(!validate_selector_target_terminal158_scene0_exit(profile,level,admitted,quantum,actor,prefix,message,stack,root,observed,domain,error))return false;
  SelectorTargetTerminal158Plan next;auto& result=next.continuation;
  result.actor_after=actor;result.prefix_after=prefix;result.message_after=message;
  result.return_stack_after=stack;result.globals_after=globals;next.root_after=root;
  next.root_yaw_before=next.root_yaw_after=root.pose.angles_q12[1];
  result.globals_after.values[12]=signed32(std::uint32_t(globals.values[12])-4096u);
  result.actor_after.flags_a0|=0x10080u;
  result.actor_after.flags_9c=(actor.flags_9c&~0x04000042u)|2u;
  // The typed active frame is popped; inactive native frame storage is
  // retained. Scratch interpreter bytes are not native return frames.
  result.return_stack_after.depth=0;result.prefix_after.source_byte=0x450;
  result.message_after.callback_active=false;result.message_after.yielded=true;result.message_after.last_quantum=quantum;
  auto& r=result.receipt;r.owner_token=observed.owner_token;r.quantum=quantum;r.request_identity=observed.request_identity;
  r.actor_id=63;r.root_actor_id=13;r.current_waypoint=158;r.source_begin=0x384;r.source_yield=r.source_resume=0x450;
  r.begin_entry={26,0x384/4,0x861f0};r.yield_entry=r.resume_entry={26,0x450/4,0x862bc};r.yielded=true;
  output=std::move(next);error.clear();return true;
 }catch(const std::bad_alloc&){error="Terminal scene0 exit transaction storage allocation failed";return false;}
}
bool plan_selector_target_terminal158_resume(const SelectorTargetEmptyFollowProfile& profile,
 const CastleHubLevelRecords& level,bool admitted,std::uint64_t quantum,const ActorInstance& actor,
 const SelectorTargetStartupState& prefix,const SelectorTargetMessageState& message,
 const SelectorTargetMessageReturnStack& stack,const ActorInstance& root,
 const SelectorTargetEmptyFollowObservations& observed,const NpcFloorDomainPoolObservation& domain,
 const hp1_native::gameplay::Globals& globals,SelectorTargetTerminal158Plan& output,std::string& error){
 try{
  if(!validate_selector_target_terminal158_resume(profile,level,admitted,quantum,actor,prefix,message,stack,root,observed,domain,error))return false;
  SelectorTargetTerminal158Plan next;auto& result=next.continuation;
  result.actor_after=actor;result.prefix_after=prefix;result.message_after=message;
  result.return_stack_after=stack;result.globals_after=globals;next.root_after=root;
  next.root_yaw_before=root.pose.angles_q12[1];next.root_yaw_after=turn(std::int32_t(std::uint32_t(next.root_yaw_before)&0xffffffu));
  result.actor_after.pose.angles_q12[1]=next.root_after.pose.angles_q12[1]=next.root_yaw_after;
  result.globals_after.values[148]=actor.locals[6];result.actor_after.flags_9c|=2u;
  result.prefix_after.source_byte=0x384;result.message_after.last_quantum=quantum;result.message_after.yielded=true;
  auto& r=result.receipt;r.owner_token=observed.owner_token;r.quantum=quantum;r.request_identity=observed.request_identity;
  r.actor_id=63;r.root_actor_id=13;r.current_waypoint=158;r.source_begin=r.source_resume=0x384;r.source_yield=0x3bc;
  r.begin_entry=r.resume_entry={26,0x384/4,0x861f0};r.yield_entry={26,0x3bc/4,0x86228};r.yielded=true;
  output=std::move(next);error.clear();return true;
 }catch(const std::bad_alloc&){error="Terminal384 transaction storage allocation failed";return false;}
}
bool plan_selector_target_terminal158(const SelectorTargetEmptyFollowProfile& profile,
 const CastleHubLevelRecords& level,const SourceAngleTable& angles,bool admitted,std::uint64_t quantum,
 const ActorInstance& actor,const SelectorTargetStartupState& prefix,
 const SelectorTargetMessageState& message,const SelectorTargetMessageReturnStack& stack,
 const ActorInstance& root,const SelectorTargetEmptyFollowObservations& observed,
 const NpcFloorDomainPoolObservation& domain,const hp1_native::gameplay::Globals& globals,
 SelectorTargetTerminal158Plan& output,std::string& error){
 try {
  SelectorTargetEmptyFollowPlan far;
  if(plan_selector_target_empty_follow(profile,level,angles,admitted,quantum,actor,prefix,message,
      stack,root,observed,domain,globals,far,error)!=SelectorTargetEmptyFollowStatus::UnsupportedNearWaypoint)
   return false;
  if(actor.waypoints.current!=158||level.waypoints[158].next_index!=-1||
     level.waypoints[158].pose.position!=TerrainPosition{{100349,512,12950}}||
     level.waypoints[158].pose.rotation[1]!=0){error="Actual original last158 near route required";return false;}
  std::int32_t angle=0;const auto& point=level.waypoints[158].pose.position;
  if(!source_atan2(angles,signed32(std::uint32_t(point[0])-std::uint32_t(root.pose.position[0])),
      signed32(std::uint32_t(point[2])-std::uint32_t(root.pose.position[2])),angle)){
   error="Actual terminal158 bearing refused";return false;}
  SelectorTargetTerminal158Plan next;auto& result=next.continuation;
  result.actor_after=actor;result.prefix_after=prefix;result.message_after=message;
  result.return_stack_after=stack;result.globals_after=globals;next.root_after=root;
  result.actor_after.pose=root.pose;
  next.root_yaw_before=root.pose.angles_q12[1];next.root_yaw_after=turn(std::int32_t(std::uint32_t(next.root_yaw_before)&0xffffffu));
  result.actor_after.pose.angles_q12[1]=next.root_after.pose.angles_q12[1]=next.root_yaw_after;
  result.globals_after.values[5]=signed32((std::uint32_t(angle)&0xfffu)<<12);
  result.globals_after.values[6]=0;result.globals_after.values[148]=0;
  //368 transiently wraps first156;380 selects last158 again. Net typed links
  //remain158 and source15D writes field5/root yaw without changing position.
  result.actor_after.flags_9c|=2u;result.prefix_after.source_byte=0x384;
  result.message_after.last_quantum=quantum;result.message_after.yielded=true;
  auto& receipt=result.receipt;receipt.owner_token=observed.owner_token;receipt.quantum=quantum;
  receipt.request_identity=observed.request_identity;receipt.actor_id=63;receipt.root_actor_id=13;
  receipt.current_waypoint=158;receipt.source_begin=0x268;receipt.source_yield=0x3bc;receipt.source_resume=0x384;
  receipt.begin_entry={26,0x268/4,0x860d4};receipt.yield_entry={26,0x3bc/4,0x86228};
  receipt.resume_entry={26,0x384/4,0x861f0};
  receipt.horizontal_metric=hp1_native::gameplay::squared_distance_q12(
    {{root.pose.position[0],0,root.pose.position[2]}},{{point[0],0,point[2]}});
  receipt.bearing_q12=result.globals_after.values[5];receipt.copied_root_pose=receipt.yielded=true;
  output=std::move(next);error.clear();return true;
 }catch(const std::bad_alloc&){error="Terminal158 transaction storage allocation failed";return false;}
}
}
