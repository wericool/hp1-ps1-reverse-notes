#include "selector_target_message_continuation.h"
#include <fstream>
namespace hp1native { namespace {
using Status=SelectorTargetMessageContinuationStatus;
struct Span {std::uint32_t at,bytes;std::uint64_t hash;};
constexpr Span spans[]={
 {0x36EC4,0xE0,0x773E3904C3B67BD6ULL},
 {0x3CBB8,0x3C,0x358CD16213C97CFBULL},
 {0x39A90,0xC,0x20B905B1E2F0AC18ULL},
 {0x3ED88,0x30,0x7146CBAA2F674A69ULL},
 {0x55DB4,0x28,0x2F20E6E3761DBA24ULL},
 {0x55E40,0x1C,0x11897913B3E7A40AULL},
 {0x55EA4,0x30,0x3474B2B22F3D7047ULL},
 {0x3EF94,0x14,0x28590F6296BFCB09ULL},
 {0x3E85C,0x24,0x9C4604643145541CULL},
 {0x40FA4,0x3C,0x89B72A8127E61BCEULL},
 {0x3B7F8,0x2C,0xB5C6D7A2036055E7ULL},
 {0x3DC04,0xC,0xF19965096D9ED929ULL},
 {0x358BC,0x414,0x9685BEA211818D2BULL},
 {0x39480,0x34,0xA63B8113AD9D4FECULL},
 {0x3B658,0x34,0xC09E0E830C16C858ULL},
 {0x3E7D4,0x18,0x480618BF1BBD310FULL},
 {0x3EC80,0x24,0x1301D2320D9BA377ULL},
 {0x3E8F4,0x28,0x318DA0DC504E4C37ULL},
 {0x3F014,0x7C,0xA7F31557203DC0D9ULL},
 {0x37DDC,0x54,0xFC345E03F20A6601ULL},
 {0x3DC60,0x24,0x77647F8B62095213ULL},
 {0x3C8F0,0x40,0xCBDD0981A2D3DB96ULL},
 {0x3D704,0x14,0x2A0004929BB645ECULL},
 {0x3DC44,0x1C,0xB1502B94FC0A5089ULL},
 {0x3AF9C,0x70,0x4C45AD769856B2F6ULL},
 {0x3EFA8,0x20,0x551A3587D79CC11CULL},
 {0x1706C,0x7C,0x2C3774C9D0B34260ULL},
 {0x3EA20,0x1C,0x12973F84397AD48BULL},
};
constexpr std::uint64_t script_hash=0x689A41F103DA655EULL;
// The scene bank and its entering actor come from the SHARED accessor. Two more
// things are now READ from THIS map instead of being demanded:
//   * the "all four parameters are zero" assertion is GONE (scene data; satisfied
//     by only 3 of the 14 scene-carrying maps, exactly as r62 removed in startup);
//   * the literal three 36-byte waypoint156..158 records and the fixed 156..158
//     indices are GONE, replaced by THIS actor's own first..last chain validated
//     only for the measured chain form (selector_target_route.h).
// The whole-scene-bank fnv fingerprint below is NOT part of that decision and
// stays EXACT, so it remains a NAMED residual in the stage receipt.
bool source(const CastleHubLevelRecords& l,const SelectorTargetSceneSite& scene,std::int32_t& first,std::int32_t& last) {
 if(!scene.program_ready||scene.entry_actors!=1)return false;
 const auto& a=l.actors[scene.actor_index];const auto& s=l.scripts[scene.script_index];
 if(a.script_index!=scene.script_index||a.entry_byte_offset!=scene.entry_byte||a.entry_offset!=scene.entry_dpsx_offset()||
    a.parameters.size()!=4||a.locals!=7||a.triggers!=1||a.flags||
    s.payload.offset!=scene.payload_offset||s.payload.size!=scene.payload_size||s.words.size()!=scene.payload_size/4)return false;
 first=a.first_waypoint_index;last=a.last_waypoint_index;
 std::string route_reason;
 if(!discover_selector_target_route(l,first,last,route_reason))return false;
 std::uint64_t hash=14695981039346656037ULL;
 for(auto w:s.words)for(unsigned i=0;i<4;++i)hash=(hash^((w>>(i*8))&255))*1099511628211ULL;
 if(hash!=script_hash)return false;
 return true;
}
Status fail(Status s,const char* detail,SelectorTargetMessageContinuationResult& r,std::string& error){
 r.status=s;error=detail;return s;
}
}
bool prepare_selector_target_message_continuation(const std::filesystem::path& path,
 const CastleHubLevelRecords& l,SelectorTargetMessageContinuationProfile& out,std::string& error){
 error.clear();
 SelectorTargetSceneSite scene;
 {const auto status=discover_selector_target_scene(l,scene,error);
  if(status!=SelectorTargetSceneStatus::ProgramPresent)return false;
  if(scene.entry_actors!=1){error="Original selector target scene entry actor is ambiguous in this map";return false;}}
 std::int32_t first=0,last=0;
 if(!source(l,scene,first,last)){error="Active actor63 source/waypoints differ";return false;}
 std::ifstream f(path,std::ios::binary);char magic[8]{};
 if(!f.read(magic,8)||std::string(magic,8)!="PS-X EXE"){error="Original active callback executable absent";return false;}
 for(const auto& s:spans){f.seekg(0x800+s.at-0x10000);std::uint64_t hash=14695981039346656037ULL;
  for(unsigned i=0;i<s.bytes;++i){char b=0;if(!f.get(b)){error="Truncated active callback leaf";return false;}
   hash=(hash^static_cast<unsigned char>(b))*1099511628211ULL;}
  if(hash!=s.hash){error="Active callback original leaf differs";return false;}}
 const std::uint32_t dispatch[][2]={{0x6B854,0x3EF94},{0x6B818,0x3DC60},{0x76974,0x3D704},
  {0x6B84C,0x3F058},{0x6B1A0,0x39A90},{0x767D8,0x3CBE0},{0x767D4,0x3CBB8},
  {0x6B114,0x3ED88},{0x6B110,0x55DB4},{0x6B290,0x55E40},{0x6B2AC,0x55EA4},
  {0x6B824,0x3E85C},{0x6B80C,0x3E8F4},{0x6B744,0x40FA4},{0x6B90C,0x3E7D4},
  {0x6B200,0x3B7F8},{0x6B8B8,0x3AF9C},{0x6B550,0x3AFCC},{0x6B1FC,0x39480},
  {0x6B2A0,0x3EA20},{0x6B8A8,0x3EFA8}};
 for(const auto& t:dispatch){f.seekg(0x800+t[0]-0x10000);unsigned char b[4]{};
  if(!f.read(reinterpret_cast<char*>(b),4)||
   (std::uint32_t(b[0])|(std::uint32_t(b[1])<<8)|(std::uint32_t(b[2])<<16)|(std::uint32_t(b[3])<<24))!=t[1]){
   error="Active callback dispatch differs";return false;}}
 out.scene=scene;out.route_first=first;out.route_last=last;out.ready=true;return true;
}
Status advance_selector_target_message_continuation(const SelectorTargetMessageContinuationProfile& p,
 const CastleHubLevelRecords& l,bool admitted,std::uint64_t quantum,ActorInstance& a,
 SelectorTargetStartupState& prefix,const SelectorTargetMessageObservations& o,
 SelectorTargetMessageReturnStack& stack,SelectorTargetMessageState& state,
 SelectorTargetMessageContinuationResult& r,std::string& error){
 error.clear();r={};r.source_byte=prefix.source_byte;
 if(!p.ready)return fail(Status::InvalidProfile,"Active callback source profile absent",r,error);
 std::int32_t first=0,last=0;
 if(!source(l,p.scene,first,last)||first!=p.route_first||last!=p.route_last)
  return fail(Status::InvalidSource,"Active callback source/waypoints differ",r,error);
 if(!admitted){r.status=Status::NotAdmitted;return r.status;}
 if(!prefix.prefix_applied||!prefix.metadata_known||prefix.metadata_dpsx_offset!=p.scene.metadata_dpsx_offset()||
    !state.yielded||!state.consumed_enqueue_sequence)
  return fail(Status::InvalidState,"Source-qualified first message state required",r,error);
 if(quantum<state.last_quantum||quantum<prefix.dispatch_quantum)
  return fail(Status::InvalidQuantum,"Active callback quantum moved backwards",r,error);
 if(quantum==state.last_quantum)return fail(Status::AwaitingNextQuantum,"Active callback already yielded this quantum",r,error);
 if(!state.callback_active||prefix.source_byte==0x450)
  return fail(Status::ContinuationUnsupported,"Completed callback idle/later new message outside scope",r,error);
 if(prefix.source_byte!=0x3E0)return fail(Status::InvalidState,"Actual active3E0 cursor required",r,error);
 if(a.actor_id!=std::int32_t(p.scene.actor_index)||a.entry.script_index!=p.scene.script_index||a.entry.word_offset!=p.scene.entry_byte/4||a.entry.dpsx_offset!=p.scene.entry_dpsx_offset()||
    a.construction_pool!=ActorInstance::ConstructionPool::Normal||!a.normal_defaults_initialized||a.locals.size()!=7)
  return fail(Status::InvalidActor,"Actual normal actor63/current locals required",r,error);
 if(a.triggers.size()!=1||a.trigger_count_raw!=1||a.triggers[0][0]!=8||a.triggers[0][1]!=0x44D000||
    a.triggers[0][2]!=p.scene.dpsx_offset(0x1B0)||a.triggers[0][3]||!(a.flags_9c&0x100))
  return fail(Status::InvalidInbox,"Exact registration/current pending0 required",r,error);
 if(a.wait||(a.flags_9c&0x10)||(a.flags_9c&0x42)!=0x42)
  return fail(Status::DispatchBlocked,"Current active callback hold/yield/wait differs",r,error);
 if(!o.backup_known||!o.waypoint_links_known||!o.shared137_known||!o.global148_known)
  return fail(Status::UnknownObservations,"Current callback pose/waypoint/shared-global observations required",r,error);
 if(a.locals[1]||a.locals[2]||a.locals[6])return fail(Status::UnsupportedLocals,"Changed collision/progress/local6 route unqualified",r,error);
 if(o.shared137!=4096&&o.shared137!=0)return fail(Status::UnsupportedShared137,"Only observed4096 repeat or0 completion qualified",r,error);
 if(a.waypoints.first!=first||a.waypoints.last!=last||a.waypoints.current!=first)
  return fail(Status::InvalidWaypoint,"Exact current own first-waypoint chain required",r,error);
 const auto& saved=stack.frames[0];
 if(!stack.source_observed||stack.depth!=1||saved.script_index!=p.scene.script_index||saved.word_offset!=0x450/4||saved.dpsx_offset!=p.scene.dpsx_offset(0x450))
  return fail(Status::InvalidReturnStack,"Exact current typed saved450 frame required",r,error);
 // Original358BC hold40 gate clears04000000 without rescheduling.36EC4
 //clears yield, then3E0 jumps20C. No35A2C rescheduling while
 //hold40 is set. The finite4096 route returns to8A3DC; zero executesB2 and
 //continues ORIGINAL idle2B450 in the same interpreter quantum.
 if(o.shared137==4096){a.flags_9c=(a.flags_9c&~0x04000002u)|2u;a.wait=0;
  r.status=Status::Yielded;r.source_byte=0x3E0;
 }else{a.flags_a0|=0x10080;a.flags_9c=(a.flags_9c&~0x04000042u)|2u;
  --stack.depth;state.callback_active=false;prefix.source_byte=0x450;
  r.status=Status::CompletedYielded;r.source_byte=0x450;r.callback_completed=true;r.return_popped=true;
 }
 state.yielded=true;state.last_quantum=quantum;r.yielded=true;return r.status;
}
}
