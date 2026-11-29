#include "stream_child_resume.h"
#include "camera_program_site.h"
#include <cstring>
#include <exception>
#include <utility>
namespace hp1native {namespace {
bool fail(std::string& e,const char* m){e=m;return false;}
bool token(CutsceneParentOwnerToken t){return t.owner&&t.generation;}
bool same(CutsceneParentOwnerToken a,CutsceneParentOwnerToken b){return a.owner==b.owner&&a.generation==b.generation;}
std::int32_t bits(std::uint32_t b){std::int32_t v;std::memcpy(&v,&b,4);return v;}
}
bool prepare_stream_child_resume(const std::filesystem::path& path,const CastleHubLevelRecords& l,StreamChildResumeProfile& out,std::string& error){
 try{StreamChildStartupProfile startup;StreamChildResumeProfile p;
 if(!prepare_stream_child_startup(path,l,startup,error)||!prepare_source_audio_query(path,p.query_,error))return false;
 CameraProgramSite camera;
 if(discover_stream_program_site(l,p.site_,error)!=StreamProgramStatus::Present||discover_camera_program_site(l,camera,error)!=CameraProgramPresence::Present)return false;
 if(camera.identity!=CameraProgramIdentity::Camera)return fail(error,"Stream resume ordinary Camera consumer required");
 p.camera_entry_=camera.entry;
 p.ready_=true;out=p;error.clear();return true;
 }catch(const std::exception& e){error=e.what();return false;}
}
bool plan_stream_child_resume(const StreamChildResumeProfile& p,const ActorInstance& a,const ActorInstance& camera,const CutsceneParentCompletionReturnStack& stack,const SourceAudioActorContext& context,const SourceAudioQueryObservation& audio,const StreamChildResumeObservations& o,StreamChildResumePlan& out,std::string& error){
 if(!p.ready_)return fail(error,"Qualified original stream resume profile required");
 if(!o.update_admitted||!token(o.owner)||!same(o.owner,o.current_snapshot)||o.quantum<=o.prior_yield_quantum||o.snapshot_quantum!=o.quantum)return fail(error,"Current owner/snapshot and later admitted actor update required");
 if(a.actor_id<0||a.actor_id==15||a.actor_id==camera.actor_id||a.parent_actor_id!=15||!a.normal_defaults_initialized||a.construction_pool!=ActorInstance::ConstructionPool::Normal||!p.site_.owns_source(a.entry,0x414)||a.locals.size()!=16||a.triggers.size()!=3||a.trigger_count_raw!=3||a.wait||!a.stream_selector_fields_known)return fail(error,"Actual normal child45/16locals/threeinboxes/selector knownness required");
 const unsigned keys[3]={0xa29000,0x44e000,0x75000},callbacks[3]={0x410,0x408,0x38c};
 for(unsigned i=0;i<3;++i)if(a.triggers[i]!=std::array<std::uint32_t,4>{{8,keys[i],p.site_.payload+callbacks[i],0}})return fail(error,"Actual registrations with consumed/concurrent-free inboxes required");
 if(!o.camera_binding_owned||!o.camera_pose_owned||!same(o.camera_pose_snapshot,o.current_snapshot)||o.camera_pose_quantum!=o.quantum||camera.actor_id!=120||camera.parent_actor_id!=13||camera.entry.script_index!=p.camera_entry_.script_index||camera.entry.word_offset!=p.camera_entry_.word_offset||camera.entry.dpsx_offset!=p.camera_entry_.dpsx_offset||camera.actor_id==a.actor_id||!camera.normal_defaults_initialized||camera.construction_pool!=ActorInstance::ConstructionPool::Normal)return fail(error,"Actual owned current camera120 binding/fullpose required");
 if(!stack.source_observed||a.locals[0]!=32||a.locals[1]!=4000||a.locals[2]!=4096||a.locals[3]!=0||a.locals[4]!=4096||a.locals[6]<0||a.locals[6]>=16||a.locals[8]!=128||a.locals[12]!=0||a.locals[13]!=0||a.locals[14]!=0||a.locals[15]!=4096)return fail(error,"Supported exact natural stream locals/typed stack required");
 const bool first=o.before_source_byte==0x298;
 if(first){if(a.flags_9c!=0x100||stack.depth!=1||!p.site_.owns_source(stack.frames[0],0x49c)||a.locals[5]!=(o.callback_returned_owned?12288:0)||a.locals[7]!=0||a.locals[9]!=0||a.locals[10]!=0||a.selector_field_160)return fail(error,"Genuine first298 normal0 or actual408 returned12288/flags100/saved49C required");}
 else if(o.before_source_byte!=0x49c||a.flags_9c!=0x102||stack.depth||a.locals[7]!=4096||a.locals[10]!=508000||(a.locals[5]!=8192&&a.locals[5]!=16384)||(a.selector_field_160!=0&&a.selector_field_160!=4096))return fail(error,"Only genuine49C phase8192/16384 later yields qualified");
 const bool helper=first||a.locals[5]==8192;
 if(helper){if(a.selector_field_160)return fail(error,"Active8192 selector must retain actual zero producer");
 if(!o.global55_owned||!o.global55_provenance_owned)return fail(error,"Current G55 and executed writer provenance required");
 if(!o.audio_lifetime_owned||!token(o.actor_audio_lifetime)||context.actor_id!=a.actor_id||context.owner!=o.owner.owner||context.owner!=o.actor_audio_lifetime.owner||context.generation!=o.actor_audio_lifetime.generation||o.current_snapshot.generation<context.generation||!context.bc_known||!context.b8_known||!context.manager_known||context.manager_af!=2||!context.group.value||context.group.owner!=context.owner||!context.group.generation||context.group.generation>context.generation||context.group.owner!=o.actor_audio_group_binding.owner||context.group.value!=o.actor_audio_group_binding.value||context.group.generation!=o.actor_audio_group_binding.generation||audio.owner!=o.owner.owner||audio.generation!=context.generation||!o.audio_query_current_owned||o.audio_query_quantum!=o.quantum)return fail(error,"Current stable child audio group/manager/rawindex ownership required");
 }
 try{StreamChildResumePlan next;next.child=a;next.stack=stack;next.quantum=o.quantum;next.callback_return_owned=first&&o.callback_returned_owned;
 if(first){next.child.locals[7]=4096;
 // Source2F8 inline7F000 times currentlocal1, signed64 Q12 then low32.
 next.child.locals[10]=bits(std::uint32_t((std::int64_t(520192)*a.locals[1])>>12));
 next.e1=StreamChildResumeVolumeRequest{o.owner,context.group,o.actor_audio_lifetime,a.locals[6],next.child.locals[10],context.manager_af};
 next.child.locals[5]=8192;--next.stack.depth; // B2 retains inactive frame bytes.
 }
 next.child.pose=camera.pose;next.camera_copied=true;
 if(helper){
 if(!query_source_audio_raw32(p.query_,context,32,audio,next.query,error))return false;
 
 next.query_performed=next.global55_read=true;next.query_calls=o.current_global55?2u:1u;next.child.locals[9]=next.query.raw_index>=0?0:4096;
 if(next.query.raw_index<0){if(!o.frame.initialized||!o.frame.visited||o.frame.owner!=o.owner.owner||o.frame.last_quantum!=o.quantum)return fail(error,"Absent118 requires actual current source actor frame clock");
 next.child.locals[11]=bits((o.frame.value<<12)-std::uint32_t(a.locals[11]));next.child.selector_field_160=4096;next.frame_read=next.selector_update=true;
 }
 // No external command/lifecycle publication is allowed between source reads.
 // The current owned query snapshot remains the same through this pure plan.
 
 if(o.current_global55&&next.query.raw_index>=0)next.stop98=StreamChildResumeStopRequest{o.owner,context.group,o.actor_audio_lifetime,a.locals[6],context.manager_af};
 if(o.current_global55||next.query.raw_index<0)next.child.locals[5]=16384;
 }
 next.stack_written_mask=helper?7u:1u;
 // Final original mixed ASL evaluation/return cells. No guest address is emitted.
 if(!helper)next.written_stack_cells[0].value=16384;
 else if(next.query.raw_index>=0){
 next.written_stack_cells[0].value=0;
 if(o.current_global55){next.written_stack_cells[1].kind=StreamChildResumeStackCell::Kind::SourceReturn;next.written_stack_cells[1].source_return=p.site_.source(0x1bc);next.written_stack_cells[2].value=16384;}
 }else{
 next.written_stack_cells[0].kind=StreamChildResumeStackCell::Kind::SourceReturn;
 next.written_stack_cells[0].source_return=p.site_.source(0x52c);
 next.written_stack_cells[1].value=16384;
 next.written_stack_cells[2].value=o.current_global55?16384:a.locals[11];
 }
 next.child.flags_9c=0x102;next.source_byte=0x49c;next.original_yield_byte=0x59c;next.yielded=true;
 out=std::move(next);error.clear();return true;
 }catch(const std::exception& e){error=e.what();return false;}
}
}

