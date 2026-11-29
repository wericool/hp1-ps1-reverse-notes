#pragma once
#include "native-actor-camera-bind.h"
#include "actor-frame-callback-leaves.h"
#include "native_audio_startup.h"
#include "native-front-end-sound.h"
namespace hp1native {
// Caller authenticates live membership. Full38DF4 early exits read BC first,
// B8 only for nonnull BC, and do not read AF or global audio staging.
inline bool native_query121_early(const NativeActorCameraBindProfile& source,
 const ActorPoolBootstrapSnapshot& pools,std::uint32_t slot,std::int32_t key,std::int32_t& out,bool special=false){
 // A special200 actor keeps B8/BC in its own 200-byte record (written by the same constructor stores).
 const auto& region=special?pools.special:pools.normal;const unsigned stride=special?200u:364u;
 if(!source.ready()||!pools.known||region.stride!=stride||slot<region.base||
    (slot-region.base)%stride||std::uint64_t(slot-region.base)+stride>region.bytes.size())return false;
 const auto at=std::size_t(slot-region.base);const auto& bytes=region.bytes;const auto& known=region.byte_known;
 if(!callback_bytes_known(bytes,known,at+0xbc,4))return false;
 if(callback_read(bytes,at+0xbc,4)==0){out=-1;return true;}
 if(!callback_bytes_known(bytes,known,at+0xb8,4))return false;
 if(callback_read(bytes,at+0xb8,4)==0||key==-1){out=-1;return true;}
 // Nonempty bank/manager query belongs to the canonical audio owner, not a
 // guessed raw pointer or an independent SourceAudioQueryObservation.
 return false;
}
struct QuantumAudio121 {
 const NativeActorCameraBindProfile* source;const NativeLocalReferenceWorld* world;
 std::uint32_t runtime,slot;
 // Nonempty group (BC!=0,B8!=0,key!=-1): source 0x38E3C..0x38EAC via the live scene manager.
 const NativeAudioStartupContext* audio=nullptr;
 // NATIVE POLICY queue of ASL 0xD0/0xA7/0x9D requests (see native-actor-sound-start99.h). Such an actor keeps AF=manager, B8 bit0 and an
 // UNKNOWN BC; its group is the fresh single-channel group of the request, so a query of the recorded raw id answers channel 0 and any
 // other key answers -1 (the group has no other member). The sound never completes under this policy.
 const std::vector<NativeFrontEndSoundRequest>* front_end=nullptr;
 // r607 item 106: the quantum's staged 0xDE start (if pending) precedes this query in source order; its manager state is read.
 const NativeSceneSoundGroupPlan* staged_plan=nullptr;const bool* staged_pending=nullptr;
 static bool query(void* p,std::int32_t key,std::int32_t& out){
  if(!p)return false;
  const auto& self=*static_cast<QuantumAudio121*>(p);std::string error;
  if(!self.source||!self.world)return false;
  const auto& w=*self.world;
  if(!w.order||!w.profile||!w.pools||!w.arena||!w.statics||!w.births||!w.states||self.runtime>=w.states->size()||!w.states->at(self.runtime).known)return false;
  NativeActorUpdateOrder order;
  if(!observe_native_mixed_actor_order(*w.order,*w.profile,*w.pools,*w.arena,*w.statics,*w.births,w.pools->snapshot().last_sequence,order,error))return false;
  const bool isNormal=std::any_of(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.record_index==self.runtime&&m.slot==self.slot;});
  const bool isSpecial=!isNormal&&std::any_of(order.special.begin(),order.special.end(),[&](const auto& m){return m.record_index==self.runtime&&m.slot==self.slot;});
  if(!isNormal&&!isSpecial)return false;
  {
   const auto& pools=w.pools->snapshot();const auto& region=isSpecial?pools.special:pools.normal;const unsigned stride=isSpecial?200u:364u;
   if(self.front_end&&region.stride==stride&&self.slot>=region.base&&(self.slot-region.base)%stride==0&&std::uint64_t(self.slot-region.base)+stride<=region.bytes.size()&&region.byte_known.size()==region.bytes.size()){
    const auto base=std::size_t(self.slot-region.base);
    bool bcUnknown=true;for(unsigned b=0;b<4;++b)if(region.byte_known[base+0xbc+b])bcUnknown=false;
    // Item 82: a listed policy group whose one-shot completed keeps its (nonzero) group with B8 0: 38DF4 reads BC, then B8 == 0 -> -1.
    if(bcUnknown&&callback_bytes_known(region.bytes,region.byte_known,base+0xaf,1)&&callback_bytes_known(region.bytes,region.byte_known,base+0xb8,4)&&!callback_read(region.bytes,base+0xb8,4)){
     const auto manager=std::uint32_t(region.bytes[base+0xaf]);
     for(const auto& request:*self.front_end)if(request.slot==self.slot&&request.manager==manager){out=-1;return true;}
    }
    if(bcUnknown&&callback_bytes_known(region.bytes,region.byte_known,base+0xaf,1)&&callback_bytes_known(region.bytes,region.byte_known,base+0xb8,4)&&callback_read(region.bytes,base+0xb8,4)){
     const auto manager=std::uint32_t(region.bytes[base+0xaf]);bool listed=false,match=false;
     for(const auto& request:*self.front_end)if(request.slot==self.slot&&request.manager==manager){listed=true;if(request.raw_id==key&&!request.completed)match=true;}
     if(listed){out=(key!=-1&&match)?0:-1;return true;}
    }
    // r607 item 222: NATIVE POLICY (cosmetic playback). A LIVE manager group (BC known, nonzero) restarted through the 0x3889C
    // existing-group policy (start99 item 101) keeps its sample only in this request list: the manager never gets the channel, so
    // the 369B0 pass leaves B8 0 and the source query 38DF4 would answer -1 every frame (T1L3M001 s24 LessonTimer word 12 then
    // restarted its tick every frame and filled the queue). While the recorded request for this key is not completed, answer as
    // the policy groups do: channel 0. A completed request (or none) falls through to the unchanged source reads below.
    if(!bcUnknown&&key!=-1&&callback_bytes_known(region.bytes,region.byte_known,base+0xbc,4)&&callback_bytes_known(region.bytes,region.byte_known,base+0xaf,1)&&callback_bytes_known(region.bytes,region.byte_known,base+0xb8,4)&&
       callback_read(region.bytes,base+0xbc,4)!=0&&callback_read(region.bytes,base+0xb8,4)==0){
     const auto manager=std::uint32_t(region.bytes[base+0xaf]);
     for(const auto& request:*self.front_end)if(request.slot==self.slot&&request.manager==manager&&request.raw_id==key&&!request.completed){out=0;return true;}
    }
   }
  }
  if(native_query121_early(*self.source,w.pools->snapshot(),self.slot,key,out,isSpecial))return true;
  if(!self.audio)return false;
  const auto& pools=w.pools->snapshot();const auto& region=isSpecial?pools.special:pools.normal;const auto at=std::size_t(self.slot-region.base);
  const auto& bytes=region.bytes;const auto& known=region.byte_known;
  if(!callback_bytes_known(bytes,known,at+0xaf,1)||!callback_bytes_known(bytes,known,at+0xbc,4)||!callback_bytes_known(bytes,known,at+0xb8,4))return false;
  const auto group=std::uint32_t(callback_read(bytes,at+0xbc,4));
  if(!group||!callback_read(bytes,at+0xb8,4)||key==-1)return false;
  // r607 item 216: 0x38E44 high16 key -> 4CDD0(3, key) (select_actor_sound: bank 3 through the remap table [GP+12A8] / 7C6EC);
  // 4CDD0 == 0 (no remap pointer, mask -1 / 0, index bit clear, NULL header) -> 0x38E74 pushes -1.
  if(std::uint32_t(key)>>16){NativeSoundBankSelection selected;if(!self.audio->select_actor_sound(key,selected,error))return false;
   if(!selected.raw_return){out=-1;return true;}
   const auto af=bytes[at+0xaf];if(af>2)return false;
   const auto* staged=(self.staged_pending&&*self.staged_pending)?self.staged_plan:nullptr;
   // Existing4CF48/4C14C/4C0D8 already handles every owned header. Pass
   // the actual LBU remap result, not the original high16 request key.
   if(!self.audio->query_actor_sound(af,3,selected.sample_bits,group,staged,out,error))return false;
   if(const auto* directory=std::getenv("HP1_SOURCE_AUDIO_QUERY121_FIXTURES")){
    static unsigned captures=0;
    if(captures<32){
     const auto folder=std::filesystem::path(directory)/("query-"+std::to_string(++captures));std::filesystem::create_directories(folder);
     const auto& audio=self.audio->snapshot();
     const auto& manager=staged&&staged->owned()&&staged->manager_index()==af?staged->manager():af==0?audio.first_manager:af==1?audio.second_manager:audio.third_manager;
     std::uint32_t index=0;if(!self.audio->remap_index(index))return false;
     std::ofstream metadata(folder/"query.txt");
     metadata<<unsigned(af)<<' '<<key<<' '<<group<<' '<<out<<' '<<self.slot<<' '<<index<<' '<<audio.bank_prefix.auxiliary_coordinate<<'\n';
     std::ofstream regions(folder/"regions.txt");
     const auto save=[&](const char* name,const AudioEngineRegion& r){regions<<name<<' '<<r.coordinate<<' '<<r.bytes.size()<<'\n';std::ofstream b(folder/(std::string(name)+".bin"),std::ios::binary),k(folder/(std::string(name)+".known"),std::ios::binary);b.write(reinterpret_cast<const char*>(r.bytes.data()),r.bytes.size());k.write(reinterpret_cast<const char*>(r.known.data()),r.known.size());if(!b||!k)throw std::runtime_error("Query121 fixture region write failed");};
     save("manager",manager.manager);save("logical",manager.logical_records);save("engine",audio.tail.engine);save("headers",audio.headers.table);save("header3",audio.headers.headers[3]);save("chunk",audio.bank_prefix.chunk);
     AudioEngineRegion actor;actor.coordinate=self.slot;actor.bytes.assign(bytes.begin()+at,bytes.begin()+at+(isSpecial?200:364));actor.known.assign(known.begin()+at,known.begin()+at+(isSpecial?200:364));save("actor",actor);
     if(!metadata||!regions)throw std::runtime_error("Query121 fixture metadata write failed");
    }
   }
   return true;}
  const auto af=bytes[at+0xaf];
  if(af>2)return false; // managers 0 (bank 1) and 2 (bank 4) are composed; 38E44: bank = AF ? 4 : 1
  const auto* staged=(self.staged_pending&&*self.staged_pending)?self.staged_plan:nullptr;
  return self.audio->query_actor_sound(af,af?4u:1u,key,group,staged,out,error);
 }
};
}
