#include "actor_audio_tail.h"
#include <algorithm>
#include <cstring>
#include <limits>
#include <set>
namespace hp1native {namespace {
bool bad(std::string& e,const char* s){e=s;return false;}
bool same(SourceAudioGroupId a,SourceAudioGroupId b){return a.owner==b.owner&&a.value==b.value&&a.generation==b.generation;}
std::int32_t sb(std::uint32_t v){std::int32_t x;std::memcpy(&x,&v,4);return x;}
std::int32_t shr(std::int32_t v,unsigned n){auto u=std::uint32_t(v);return sb((u>>n)|((u&0x80000000u)?(~0u<<(32-n)):0u));}
bool token(AudioTailToken a,AudioTailToken b){return a.owner==b.owner&&a.generation==b.generation&&a.quantum==b.quantum;}
struct PanStore{unsigned pc,offset;std::uint32_t value;};
std::vector<PanStore> attenuation(std::uint32_t near,std::uint32_t far,std::uint32_t distance,std::uint32_t pan,std::uint32_t& left,std::uint32_t& right){
 std::vector<PanStore> stores;std::uint32_t v=127;
 if(!(distance<near)&&far!=near){v=(127u*(far-distance))/(far-near);stores.push_back({0x4d14c,24,v});}
 else stores.push_back({0x4d150,24,v});
 left=v;right=v;stores.push_back({0x4d154,20,v});if(!pan)return stores;
 const unsigned quadrant=pan>>10;
 if(quadrant==0){right=std::uint32_t(shr(sb(v*(1024u-pan)),10));stores.push_back({0x4d1ac,24,right});}
 else if(quadrant==1){left=0u-v;stores.push_back({0x4d1cc,20,left});right=std::uint32_t(shr(sb(v*(pan-1024u)),10));stores.push_back({0x4d1ac,24,right});}
 else if(quadrant==2){right=0u-v;stores.push_back({0x4d1ec,24,right});left=std::uint32_t(shr(sb(v*(3072u-pan)),10));stores.push_back({0x4d204,20,left});}
 else {left=std::uint32_t(shr(sb(v*(pan-3072u)),10));stores.push_back({0x4d204,20,left});}
 return stores;
}
int clamp(std::uint32_t v){return std::max(-128,std::min(127,sb(v)));}
}
bool prepare_actor_audio_tail_service(const std::filesystem::path& gam,AudioTailProfile& out,std::string& e){
 AudioTailProfile p;if(!prepare_source_audio_spatial(gam,p.spatial_,e)||!load_source_angle_table(gam,p.angles_,e)||!prepare_source_audio_queue(gam,p.queue_,e))return false;p.ready_=true;out=p;e.clear();return true;
}
bool plan_actor_audio_tail(const AudioTailProfile& profile,const AudioTailObservation& o,const std::vector<AudioTailActor>& input,const AudioTailManager& manager,const AudioTailRequest& request,const AudioTailScratch& scratch,AudioTailPlan& out,std::string& e){
 if(!profile.ready_||!o.current.owner||!o.current.generation||!o.frame_tail_admitted||!o.snapshot_current||!o.normal_complete||!o.special_complete)return bad(e,"Tail needs genuine current full frame-list receipt");
 std::set<int> ids;std::vector<int> order=o.normal_order;order.insert(order.end(),o.special_order.begin(),o.special_order.end());if(order.size()!=input.size())return bad(e,"Tail current pool has missing members");
 for(int id:order)if(id<0||!ids.insert(id).second)return bad(e,"Tail current pool duplicate identity");
 for(unsigned pool=0;pool<2;++pool){const auto& list=pool?o.special_order:o.normal_order;for(unsigned j=0;j<list.size();++j){auto it=std::find_if(input.begin(),input.end(),[&](const auto& a){return a.actor.actor_id==list[j];});if(it==input.end()||!it->fields_owned||!token(it->current,o.current)||it->audio.actor_id!=it->actor.actor_id||!it->audio.bc_known||!it->audio.b8_known||it->audio.owner!=o.current.owner||!it->audio.generation||it->audio.generation>o.current.generation)return bad(e,"Tail current actor/context lifetime unowned");
 if(it->actor.previous_actor_id!=(j?list[j-1]:-1)||it->actor.next_actor_id!=(j+1<list.size()?list[j+1]:-1))return bad(e,"Tail current reciprocal actor list differs");
 if((pool!=0)!=(it->actor.construction_pool==ActorInstance::ConstructionPool::Special))return bad(e,"Tail current actor construction pool differs");
 if(it->audio.group.value&&(!it->audio.manager_known||it->audio.manager_af!=2||it->audio.group.owner!=it->audio.owner||it->audio.group.generation!=it->audio.generation))return bad(e,"Tail nonnull group lifetime/AF2 unowned");}}
 if(!token(manager.current,o.current)||!manager.engine_known||!manager.manager_known||manager.owner!=o.current.owner||!manager.generation||manager.generation>o.current.generation||manager.af!=2)return bad(e,"Tail engine/manager observation unowned");
 if(manager.engine_present&&manager.manager_present){if(!manager.complete_voice_pool||manager.voices.size()!=16||manager.busy.size()+manager.free.size()!=manager.voices.size())return bad(e,"Tail voice pool incomplete");std::set<std::uint64_t> voices;
 for(auto id:manager.busy)if(!id||!voices.insert(id).second)return bad(e,"Tail duplicate busy voice");
 for(auto id:manager.free)if(!id||!voices.insert(id).second)return bad(e,"Tail duplicate free voice");
 for(const auto& v:manager.voices)if((std::find(manager.busy.begin(),manager.busy.end(),v.query.identity)!=manager.busy.end()&&(!v.fields_owned||v.kind_40!=1))||!v.query.identity||!voices.count(v.query.identity)||!v.query.generation||v.query.generation>o.current.generation )return bad(e,"Tail streamkind1 current voice record missing");
 for(const auto& v:manager.voices)if(std::find(manager.busy.begin(),manager.busy.end(),v.query.identity)!=manager.busy.end()&&v.query.group.value){if(v.query.group.owner!=manager.owner||v.query.group.generation>o.current.generation||v.query.generation>v.query.group.generation)return bad(e,"Tail current busy group lifetime differs");auto g=std::find_if(manager.groups.begin(),manager.groups.end(),[&](const auto& x){return same(x.group,v.query.group);});if(g==manager.groups.end())return bad(e,"Tail busy member points to foreign group");}
 std::set<std::uint64_t> record_ids;for(const auto& v:manager.voices)if(!record_ids.insert(v.query.identity).second)return bad(e,"Tail duplicate voice record");
 std::set<std::uint64_t> groups;for(const auto& g:manager.groups){if(!g.head_alias_owned||!g.group.value||g.group.owner!=manager.owner||!g.group.generation||g.group.generation>o.current.generation||!groups.insert(g.group.value).second||std::find(manager.busy.begin(),manager.busy.end(),g.head_voice)==manager.busy.end())return bad(e,"Tail real grouphead alias unowned");auto v=std::find_if(manager.voices.begin(),manager.voices.end(),[&](const auto& x){return x.query.identity==g.head_voice;});if(v==manager.voices.end()||!same(v->query.group,g.group)||!v->query.group_search_bound_3d)return bad(e,"Tail head member/count differs");const auto bound=v->query.group_search_bound_3d;std::size_t member_count=0;for(auto id:manager.busy){auto member=std::find_if(manager.voices.begin(),manager.voices.end(),[&](const auto& x){return x.query.identity==id;});if(member==manager.voices.end())return bad(e,"Tail busy group member record missing");if(same(member->query.group,g.group)){if(member->query.group_search_bound_3d!=bound)return bad(e,"Tail busy group member 3D differs from source head");++member_count;}}if(member_count!=bound)return bad(e,"Tail busy group count differs from source head 3D");}}
 AudioTailPlan p;p.actors=input;p.manager=manager;p.request=request;p.scratch=scratch;
 auto voice=[&](std::uint64_t id)->AudioTailVoice*{auto it=std::find_if(p.manager.voices.begin(),p.manager.voices.end(),[&](const auto& v){return v.query.identity==id;});return it==p.manager.voices.end()?nullptr:&*it;};
 auto write=[&](int actor,unsigned pc,unsigned offset,unsigned width,std::uint32_t value){p.writes.push_back({actor,pc,offset,width,value,{}});};
 auto field=[&](int actor,unsigned pc,unsigned offset,unsigned width,std::uint32_t value){auto i=offset/4;if(width==4)p.request.words[i]=value;else p.request.words[i]=(p.request.words[i]&0xffffu)|(value<<16);p.request.known_bytes|=((1ull<<width)-1)<<offset;write(actor,pc,offset,width,value);};
 auto attempt=[&](int actor,unsigned opcode,std::uint64_t identity,std::uint32_t left,std::uint32_t right,bool pan)->bool{auto* v=voice(identity);if(!v)return bad(e,"Tail command voice missing");if((p.scratch.known_words&7)!=7)return bad(e,"Tail command scratch upper/preserved words unknown");p.scratch.command.words[0]=(p.scratch.command.words[0]&0xffff0000u)|opcode;if(pan){p.scratch.command.words[1]=left;p.scratch.command.words[2]=right;}p.scratch.command.target={manager.owner,identity,v->query.generation};p.scratch.target_known=true;SourceAudioQueueEnqueueResult r;if(!p.manager.queue.enqueue(profile.queue_,p.scratch.command,0,r,e))return false;p.attempts.push_back({actor,p.scratch.command,r});return true;};
 auto members=[&](SourceAudioGroupId group,std::vector<std::uint64_t>& result)->bool{auto g=std::find_if(p.manager.groups.begin(),p.manager.groups.end(),[&](const auto& x){return same(x.group,group);});if(g==p.manager.groups.end())return bad(e,"Tail nonnull BC lacks genuine current headalias");auto head=std::find(p.manager.busy.begin(),p.manager.busy.end(),g->head_voice);if(head==p.manager.busy.end())return bad(e,"Tail head absent from busy list");const auto bound=voice(g->head_voice)->query.group_search_bound_3d;for(auto it=head;;){auto* v=voice(*it);if(same(v->query.group,group)){result.push_back(*it);if(result.size()==bound)break;}if(it==p.manager.busy.begin())break;--it;}return true;};
 auto release=[&](int actor,SourceAudioGroupId group)->bool{if(!p.manager.engine_present||!p.manager.manager_present)return true;p.scratch.command.words[0]=(p.scratch.command.words[0]&0xffff0000u)|3u;std::vector<std::uint64_t> m;if(!members(group,m))return false;for(auto id:m){auto* v=voice(id);if(v->state_3a&&!attempt(actor,3,id,0,0,false))return false;v->query.group={manager.owner,0,v->query.generation};auto at=std::find(p.manager.busy.begin(),p.manager.busy.end(),id);p.manager.busy.erase(at);p.manager.free.insert(p.manager.free.begin(),id);}p.manager.groups.erase(std::remove_if(p.manager.groups.begin(),p.manager.groups.end(),[&](const auto& g){return same(g.group,group);}),p.manager.groups.end());return true;};
 for(auto id:order){auto it=std::find_if(p.actors.begin(),p.actors.end(),[&](const auto& a){return a.actor.actor_id==id;});auto& a=*it;auto& ctx=a.audio;p.visited_actors.push_back(id);if(!ctx.group.value)continue;
 if(a.actor.flags_a0&0x800000u){if(!o.mode_mask_owned||!o.mode_index_owned)return bad(e,"Tail mode binding unknown");if(o.mode_mask!=(1u<<(o.mode_index&31))){if(!release(id,ctx.group))return false;ctx.group={ctx.owner,0,ctx.generation};ctx.mask_b8=0;write(id,0x368b0,0xbc,4,0);write(id,0x368b4,0xb8,4,0);}}
 if(!ctx.mask_b8)continue;
 field(id,0x368cc,0,4,2);field(id,0x368dc,14,2,0xffff);p.request.group=ctx.group;p.request.group_known=true;p.writes.push_back({id,0x368e4,8,4,0,ctx.group});field(id,0x368f0,32,4,std::uint32_t(a.actor.raw_b0));field(id,0x36900,36,4,std::uint32_t(a.actor.raw_b4));std::uint32_t left=0,right=0,type=0x80000002u;
 const bool nonspatial=(a.actor.flags_a0&0x18000u)==0x18000u;
 if(!nonspatial){if(!o.listener_cache_owned||!o.listener_before_current_240d4||!o.listener.known||o.listener.owner!=o.current.owner||o.listener.generation!=o.listener_receipt_generation||o.listener.quantum!=o.listener_receipt_quantum||o.listener.generation>o.current.generation||o.listener.quantum>o.current.quantum)return bad(e,"Tail previous listener cache receipt unowned");std::uint32_t distance;if(!source_audio_distance(profile.spatial_,o.listener,a.actor.pose.position,distance,e))return false;
 auto dx=shr(sb(std::uint32_t(a.actor.pose.position[0])-std::uint32_t(o.listener.position[0])),6),dz=shr(sb(std::uint32_t(a.actor.pose.position[2])-std::uint32_t(o.listener.position[2])),6);std::int32_t angle;if(!source_atan2(profile.angles_,dx,dz,angle))return bad(e,"Tail actual sourcebearing out of bounded domain");const auto pan=(std::uint32_t(angle)-std::uint32_t(std::int32_t(o.listener.angles[1])))&4095u;
 if(distance<std::uint32_t(a.actor.raw_b4)){type=2;const auto stores=attenuation(std::uint32_t(a.actor.raw_b0),std::uint32_t(a.actor.raw_b4),distance,pan,left,right);for(const auto& store:stores)field(id,store.pc,store.offset,4,store.value);}else {field(id,0x36980,24,4,0);field(id,0x36988,20,4,0);field(id,0x36994,0,4,type);}}
 else {field(id,0x36920,24,4,0);field(id,0x36928,20,4,0);field(id,0x36994,0,4,type);}
 std::uint32_t mask=0;if(p.manager.engine_present&&p.manager.manager_present){std::vector<std::uint64_t> m;if(!members(ctx.group,m))return false;for(auto identity:m){auto* v=voice(identity);if(!v->query.descriptor_known)continue;const auto flags=v->query.flags_1c;if(!(flags&8)&&(type&0x80000000u)&&v->kind_40==1)continue;if(flags&8)mask|=1u<<(std::uint16_t(v->query.index_38)&31);if((type&flags&0x80000000u)!=0)continue;if(!attempt(id,10,identity,std::uint32_t(clamp(left)),std::uint32_t(clamp(right)),true))return false;v->query.flags_1c=(flags&0x7fffffffu)|(type&0x80000000u);}}
 ctx.mask_b8=mask;write(id,0x369b0,0xb8,4,mask);if(!mask&&nonspatial){if(!release(id,ctx.group))return false;ctx.group={ctx.owner,0,ctx.generation};write(id,0x369dc,0xbc,4,0);}}
 out=std::move(p);e.clear();return true;
}
}
