#include "stream_child_order.h"
#include "camera_program_site.h"
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <unordered_map>
namespace hp1native {namespace {
using S=StreamChildOrderStatus;
struct Link{std::int32_t id,previous,next;};
using Index=std::unordered_map<std::int32_t,std::size_t>;
std::uint64_t fnv(const std::uint8_t* p,std::size_t n){std::uint64_t h=14695981039346656037ull;while(n--)h=(h^*p++)*1099511628211ull;return h;}
bool entry(const ActorScriptEntry& a,const ActorScriptEntry& b){return a.script_index==b.script_index&&a.word_offset==b.word_offset&&a.dpsx_offset==b.dpsx_offset;}
bool token(CutsceneParentOwnerToken a){return a.owner&&a.generation;}
bool same(CutsceneParentOwnerToken a,CutsceneParentOwnerToken b){return a.owner==b.owner&&a.generation==b.generation;}
S fail(S s,std::string& e,const char* text){e=text;return s;}
std::uint64_t digest(const std::vector<Link>& links,int head){std::uint64_t h=14695981039346656037ull;const auto word=[&](int value){const auto bits=std::uint32_t(value);for(unsigned j=0;j<4;++j)h=(h^std::uint8_t(bits>>(j*8)))*1099511628211ull;};word(head);for(const auto& v:links){word(v.id);word(v.previous);word(v.next);}return h;}
bool valid(const std::vector<Link>& links,const Index& index,int head,int& tail){
 if(links.empty()||!index.count(head))return false;
 int previous=-1,id=head;std::size_t count=0;
 while(id!=-1){const auto found=index.find(id);if(found==index.end()||++count>links.size())return false;const auto& n=links[found->second];if(n.previous!=previous||n.previous < -1||n.next < -1)return false;previous=id;id=n.next;}
 tail=previous;return count==links.size();
}
} // namespace
bool prepare_stream_child_order(const std::filesystem::path& path,const CastleHubLevelRecords& l,StreamChildOrderProfile& output,std::string& error){
 error.clear();try{
 StreamChildStartupProfile startup;if(!prepare_stream_child_startup(path,l,startup,error))return false;
 StreamChildOrderProfile p;StreamProgramSite stream;CameraProgramSite camera;
 if(discover_stream_program_site(l,stream,error)!=StreamProgramStatus::Present)return false;
 if(discover_camera_program_site(l,camera,error)!=CameraProgramPresence::Present)return false;
 if(camera.identity!=CameraProgramIdentity::Camera)throw std::runtime_error(camera.identity==CameraProgramIdentity::CameraBroomBehind?"Stream order CameraBroomBehind consumer not recovered":"Stream order TitleScreenCamera consumer not recovered");
 if(!l.max_actors||l.max_actors>4096)throw std::runtime_error("Stream order normal pool capacity differs");
 p.child_entry_=stream.entry;p.camera_entry_=camera.entry;p.camera_c6_site_=camera.c6_sites.at(0);p.child_metadata_=stream.metadata_dpsx;p.child_inbox_=stream.inbox;
 std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f||f.tellg()!=432128)throw std::runtime_error("Order original executable size/open");std::vector<std::uint8_t> b(432128);f.seekg(0);if(!f.read(reinterpret_cast<char*>(b.data()),std::streamsize(b.size()))||std::memcmp(b.data(),"PS-X EXE",8))throw std::runtime_error("Order original executable read/header");
 struct Body{unsigned pc,size;std::uint64_t hash;};for(auto body:{Body{0x3ffb0,0x28,0xc0f9bc2be6a50aeeull},Body{0x3e458,0x74,0x9ec8ddc54b3a7ca9ull},Body{0x3ff14,0x74,0x3e52bb37d9189a80ull}})if(fnv(b.data()+0x800+body.pc-0x10000,body.size)!=body.hash)throw std::runtime_error("Original171/1E7 order leaf changed");
 for(auto d:{std::array<unsigned,2>{{0x171,0x3ffb0}},std::array<unsigned,2>{{0x1e7,0x3ff14}}}){const auto at=0x800+0x6b0ec+(d[0]-0x45)*4-0x10000;const auto w=unsigned(b[at])|(unsigned(b[at+1])<<8)|(unsigned(b[at+2])<<16)|(unsigned(b[at+3])<<24);if(w!=d[1])throw std::runtime_error("Original171/1E7 dispatch changed");}
 p.max_actors_=l.max_actors;p.ready_=true;output=p;return true;
 }catch(const std::exception& ex){error=ex.what();return false;}
}
S advance_stream_child_order(const StreamChildOrderProfile& p,const StreamChildStartupState& startup,const CutsceneParentDispatchObservation& dispatch,const StreamChildOrderObservation& observation,NativeActorRegistry& registry,StreamChildOrderState& state,StreamChildOrderResult& output,std::string& error){
 error.clear();try{
 if(!p.ready_)return fail(S::InvalidProfile,error,"Qualified stream-child order profile required");
 if(!startup.registered||startup.actor_id<0||startup.actor_id==startup.parent_id||startup.source_word!=0x444/4||startup.metadata_dpsx!=p.child_metadata_)return fail(S::InvalidStartup,error,"Actual child CF/three0C registration at444 required");
 if(state.completed)return fail(S::AlreadyCompleted,error,"Actual171/1E7 order already complete at44C");
 if(state.initialized&&(state.child_id!=startup.actor_id||state.owner!=startup.owner||(state.source_word!=0x444/4&&state.source_word!=0x448/4)))return fail(S::InvalidState,error,"Order state child/owner/source differs");
 if(dispatch.quantum<startup.registration_quantum||(state.initialized&&dispatch.quantum<state.last_quantum))return fail(S::InvalidQuantum,error,"Order dispatch quantum regressed");
 if(state.initialized&&state.yielded&&dispatch.quantum==state.last_quantum)return fail(S::AwaitingNextQuantum,error,"Genuine171 retry bars same-quantum revisit");
 const bool tail=state.initialized&&state.source_word==0x448/4;
 if(tail&&dispatch.quantum!=state.last_quantum)return fail(S::InvalidQuantum,error,"No original yield between successful171 and1E7");
 if(!token(dispatch.current_owner)||!same(dispatch.current_owner,dispatch.selector_snapshot_owner)||!same(dispatch.current_owner,observation.written_owner)||dispatch.current_owner.owner!=startup.owner||dispatch.current_owner.generation<startup.registration_generation||(state.initialized&&dispatch.current_owner.generation<state.last_generation))return fail(S::StaleObservation,error,"Current written registry and snapshot owner/generation required");
 if(!observation.normal_pool_complete)return fail(S::IncompletePool,error,"Actual complete current normal pool required");
 if(registry.actors.empty()||registry.actors.size()>p.max_actors_)return fail(S::InvalidOrder,error,"Current normal actor count/capacity invalid");
 Index index;std::vector<Link> links;links.reserve(registry.actors.size());
 for(std::size_t i=0;i<registry.actors.size();++i){const auto& a=registry.actors[i];if(a.actor_id<0||a.construction_pool!=ActorInstance::ConstructionPool::Normal||!index.emplace(a.actor_id,i).second)return fail(S::InvalidOrder,error,"Normal pool IDs/construction domain invalid");links.push_back({a.actor_id,a.previous_actor_id,a.next_actor_id});}
 for(const auto& a:registry.special_actors)if(index.count(a.actor_id))return fail(S::InvalidOrder,error,"Actor identity occurs in both owned pools");
 int old_tail=-1;if(!valid(links,index,registry.head_actor_id,old_tail))return fail(S::InvalidOrder,error,"Normal pool cyclic, disconnected, missing or nonreciprocal links");
 const auto found=index.find(startup.actor_id);if(found==index.end())return fail(S::MissingChild,error,"Actual registered child absent from normal pool");const auto caller=found->second;const auto& a=registry.actors[caller];
 if(!a.normal_defaults_initialized||a.parent_actor_id!=startup.parent_id||a.parent_actor_id<0||!entry(a.entry,p.child_entry_)||a.locals.size()!=16||a.trigger_count_raw!=3||a.triggers.size()!=3||!(a.flags_9c&0x100))return fail(S::InvalidStartup,error,"Actual registered child source/layout differs");
 for(unsigned i=0;i<3;++i){if(a.triggers[i][0]!=p.child_inbox_[i][0]||a.triggers[i][1]!=p.child_inbox_[i][1]||a.triggers[i][2]!=p.child_inbox_[i][2])return fail(S::InvalidStartup,error,"Actual child registrations changed");if(a.triggers[i][3])return fail(S::PendingCallbackRequired,error,"Actual child pending callback must precede main");}
 if(!observation.update_admitted||a.wait||(a.flags_9c&0x54))return fail(S::DispatchBlocked,error,"Current child update/wait/hold/deletion blocks source ordering");
 auto next=state;next.initialized=true;next.child_id=a.actor_id;next.owner=startup.owner;next.last_generation=dispatch.current_owner.generation;next.last_quantum=dispatch.quantum;
 StreamChildOrderResult result;result.normal_count=std::uint32_t(links.size());result.camera_actor_id=observation.bindings.camera_actor_id;
 auto head=registry.head_actor_id;
 if(!tail){
 if(!observation.camera_binding_observed||observation.bindings.camera_actor_id < -1)return fail(S::UnknownCamera,error,"Actual current camera78A28 binding observation required");
 const auto camera_id=observation.bindings.camera_actor_id;
 if(camera_id==-1){if(observation.bindings.camera_write.producer!=CameraServiceBindings::CameraWrite::Producer::SceneReset||!observation.bindings.camera_write.sequence||observation.bindings.camera_write.actor_id!=-1)return fail(S::UnknownCamera,error,"Actual current source reset receipt required for null camera retry");next.source_word=0x444/4;next.yielded=true;result.source_byte=0x444;result.head_actor_id=head;result.tail_actor_id=old_tail;result.leaf_executed=result.yielded=true;registry.actors[caller].flags_9c|=2;state=next;output=result;return S::CameraMissingYield;}
 if(camera_id==a.actor_id)return fail(S::UnsupportedSelfTarget,error,"Original171 self-target domain unsupported");
 const auto camera=index.find(camera_id);if(camera==index.end())return fail(S::MissingCamera,error,"Nonnull camera binding is absent/stale in current normal pool");
 const auto target=camera->second;const auto& actual_camera=registry.actors[target];if(!entry(actual_camera.entry,p.camera_entry_)||!(actual_camera.flags_9c&0x08000000))return fail(S::UnknownCamera,error,"Actual qualified bound camera source/flag required");
 const auto& write=observation.bindings.camera_write;
 if(write.producer!=CameraServiceBindings::CameraWrite::Producer::C6||!write.sequence||write.actor_id!=camera_id||!entry(write.source,p.camera_c6_site_))return fail(S::UnknownCamera,error,"Actual current own C6 camera binding receipt required");
 const auto previous=links[caller].previous,following=links[caller].next;
 if(previous!=-1)links[index.at(previous)].next=following;else head=following;
 if(following!=-1)links[index.at(following)].previous=previous;
 const auto successor=links[target].next;
 if(successor==-1)return fail(S::UnsupportedNullSuccessor,error,"Original171 unconditionally stores to detached camera successor+10; null unsupported");
 links[caller].next=successor;links[index.at(successor)].previous=a.actor_id;links[caller].previous=camera_id;links[target].next=a.actor_id;
 next.source_word=0x448/4;next.yielded=false;result.source_byte=0x448;
 }else{
 if(digest(links,head)!=state.camera_order_link_digest)return fail(S::StaleObservation,error,"List changed between adjacent original171/1E7 source commands");
 const auto following=links[caller].next;
 if(following!=-1){const auto previous=links[caller].previous;links[index.at(following)].previous=previous;if(previous!=-1)links[index.at(previous)].next=following;else head=following;links[index.at(old_tail)].next=a.actor_id;links[caller].previous=old_tail;links[caller].next=-1;}
 next.source_word=0x44c/4;next.completed=true;next.yielded=false;result.source_byte=0x44c;
 }
 int new_tail=-1;if(!valid(links,index,head,new_tail))return fail(S::InvalidOrder,error,"Original ordering effect leaves invalid current normal pool");
 result.links_changed=head!=registry.head_actor_id;for(std::size_t i=0;i<links.size();++i)result.links_changed=result.links_changed||links[i].previous!=registry.actors[i].previous_actor_id||links[i].next!=registry.actors[i].next_actor_id;
 next.camera_order_link_digest=digest(links,head);result.head_actor_id=head;result.tail_actor_id=new_tail;result.leaf_executed=true;
 for(std::size_t i=0;i<links.size();++i){registry.actors[i].previous_actor_id=links[i].previous;registry.actors[i].next_actor_id=links[i].next;}registry.head_actor_id=head;state=next;output=result;return tail?S::TailOrdered:S::CameraOrdered;
 }catch(const std::bad_alloc&){return fail(S::AllocationFailure,error,"Stream-child order observation allocation");}
}
} // namespace hp1native
