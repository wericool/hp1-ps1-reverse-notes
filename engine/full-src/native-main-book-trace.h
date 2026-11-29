#pragma once
#include "native-pc-session.h"
#include <fstream>
#include <set>
#include <sstream>
namespace hp1native {
// Diagnostic only: observes actual allocations, input and script states. No input or state writes.
class NativeMainBookTrace {
    std::filesystem::path directory_;
    std::ofstream rows_,births_;
    std::set<std::uint32_t> previous_;
    std::size_t update_=~std::size_t(0),captures_=0;
    std::uint64_t quantum_=0;
    std::int32_t charge_=0;
    bool opened_=false;
    template<class Bytes>static void binary(const std::filesystem::path& path,const Bytes& bytes){
        std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
        if(!f)throw std::runtime_error("Book trace binary write failed");
    }
    void row(const NativePcSession& session,const NativeActorVmSnapshot& a,const char* event){
        const auto* world=session.world();const auto* input=world->primary_input();const auto* globals=world->actor_globals();
        const auto& s=a.state;rows_<<session.completed_frames()<<','<<event<<','<<a.record_index<<','<<a.slot<<','<<a.generation<<','<<a.entry.script_index<<','<<s.cursor<<','<<s.position_q12[0]<<','<<s.position_q12[1]<<','<<s.position_q12[2]<<','<<s.rotation_words[1]<<','<<s.flags<<','<<s.flags_a0<<','<<s.local_count<<','<<(input?input->held:0)<<','<<(input?input->pressed:0)<<','<<(globals?globals->values[59]:0)<<','<<(globals?unsigned(globals->value_kind[59]):0)<<','<<(globals?globals->value_origin[59]:0);
        for(unsigned k:{0u,4u,18u,38u,39u,45u,59u,63u}){if(k<s.local_count)rows_<<','<<s.locals[k];else rows_<<",unknown";}
        if(std::string(event)=="player"&&globals&&globals->value_kind[59]==hp1_native::gameplay::ValueKind::ActorReference){
            std::uint32_t target=0;std::string why;
            if(world->snapshot_actor_reference(globals->values[59],globals->value_origin[59],target,why))rows_<<','<<target;
            else rows_<<",unknown";
        }else rows_<<",none";
        rows_<<'\n';
    }
    void capture(const NativePcSession& session,const std::filesystem::path& gam,const NativeActorUpdateOrder& order,const char* reason){
        const auto* world=session.world();const auto* pools=world->actor_pools();
        const auto dir=directory_/(std::to_string(session.completed_frames())+"-"+reason);std::filesystem::create_directory(dir);
        if(const auto* progress=world->progress()){binary(dir/"progress.bin",progress->primary);std::vector<std::uint8_t> mask(progress->primary.size());for(std::size_t i=0;i<mask.size();++i)mask[i]=progress->primary_known[i]?1:0;binary(dir/"progress.known",mask);}
        binary(dir/"normal.bin",pools->normal.bytes);binary(dir/"normal.known",pools->normal.byte_known);
        binary(dir/"special.bin",pools->special.bytes);binary(dir/"special.known",pools->special.byte_known);
        const auto* arena=world->actor_arena();if(arena){binary(dir/"arena.bin",arena->bytes);binary(dir/"arena.known",arena->byte_known);}
        std::ofstream meta(dir/"pools.txt");meta<<"normal "<<pools->normal.base<<' '<<pools->normal.stride<<' '<<pools->normal.count<<"\nspecial "<<pools->special.base<<' '<<pools->special.stride<<' '<<pools->special.count<<"\ngeneration "<<pools->generation<<"\n";
        if(arena)meta<<"arena "<<arena->base<<' '<<arena->words<<'\n';
        for(const auto& word:pools->shared_words)meta<<"shared "<<word[0]<<' '<<word[1]<<'\n';
        std::ofstream actors(dir/"actors.jsonl");std::set<std::uint32_t> ids;
        for(const auto* list:{&order.normal,&order.special,&order.hosted})for(const auto& member:*list)ids.insert(member.record_index);
        for(const auto id:ids){NativeActorVmSnapshot a;std::string error;
            if(!world->snapshot_actor_vm(gam,id,a,error))throw std::runtime_error("Book trace snapshot failed: "+error);
            actors<<"{\"record\":"<<id<<",\"slot\":"<<a.slot<<",\"script\":"<<a.entry.script_index<<",\"cursor\":"<<a.state.cursor<<",\"flags\":"<<a.state.flags<<",\"flags_a0\":"<<a.state.flags_a0<<",\"locals\":[";
            for(std::size_t i=0;i<a.state.local_count;++i){if(i)actors<<',';actors<<'['<<a.state.locals[i]<<','<<unsigned(a.state.local_kind[i])<<','<<a.state.local_script[i]<<']';}
            actors<<"],\"stack\":[";for(std::size_t i=0;i<a.state.stack_size;++i){if(i)actors<<',';actors<<'['<<a.state.stack[i]<<','<<unsigned(a.state.stack_kind[i])<<','<<a.state.stack_script[i]<<']';}actors<<"]}\n";
            const auto script=dir/("script-"+std::to_string(a.entry.script_index)+".words");
            if(!std::filesystem::exists(script)){std::ofstream f(script,std::ios::binary);for(auto w:a.script_words.words())f.write(reinterpret_cast<const char*>(&w),4);}
        }
        std::ofstream globals(dir/"globals.txt");const auto* g=world->actor_globals();for(unsigned i=0;i<g->values.size();++i)globals<<i<<' '<<g->values[i]<<' '<<unsigned(g->value_kind[i])<<' '<<g->value_origin[i]<<'\n';
        if(!meta||!actors||!globals)throw std::runtime_error("Book trace snapshot output failed");
        ++captures_;std::cout<<"BOOK_TRACE_CAPTURE update="<<session.completed_frames()<<" reason="<<reason<<" actors="<<ids.size()<<'\n';
    }
public:
    void open(const std::filesystem::path& dir){
        if(opened_)return;
        if(std::filesystem::exists(dir))throw std::runtime_error("Book trace requires a fresh directory");
        std::filesystem::create_directory(dir);directory_=dir;
        rows_.open(dir/"actors.csv");births_.open(dir/"births.csv");if(!rows_||!births_)throw std::runtime_error("Book trace open failed");
        rows_<<"update,event,record,slot,generation,script,cursor,x,y,z,yaw_word,flags,flags_a0,local_count,held,pressed,global59,global59_kind,global59_origin,l0,l4,l18,l38,l39,l45,l59,l63,resolved_global59_slot\n";
        births_<<"update,sequence,owner,instruction,count,last_record\n";opened_=true;
    }
    void observe(const NativePcSession& session,const std::filesystem::path& gam){
        if(!opened_||update_==session.completed_frames())return;
        update_=session.completed_frames();const auto* world=session.world();NativeActorUpdateOrder order;std::string error;
        if(!world||!world->actor_pools()||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Book trace live order unavailable");
        const auto* pools=world->actor_pools();const auto found=std::find_if(pools->shared_words.begin(),pools->shared_words.end(),[](const auto& w){return w[0]==0x78a30;});
        if(found==pools->shared_words.end())throw std::runtime_error("Book trace actual primary coordinate unavailable");
        const auto player=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==(*found)[1];});
        if(player==order.normal.end())throw std::runtime_error("Book trace actual primary member unavailable");
        NativeActorVmSnapshot p;if(!world->snapshot_actor_vm(gam,player->record_index,p,error)||p.state.local_count<=39)throw std::runtime_error("Book trace player unavailable");
        std::set<std::uint32_t> live;
        for(const auto* list:{&order.normal,&order.special,&order.hosted})for(const auto& member:*list)live.insert(member.record_index);
        row(session,p,"player");
        for(const auto id:live){if(id==p.record_index)continue;NativeActorVmSnapshot a;
            // Observe all dynamic actors as well as actual book records; do not guess a projectile's script/model.
            if(id!=19&&id!=21&&id!=22&&id<world->static_actor_receipts()->size())continue;
            if(world->snapshot_actor_vm(gam,id,a,error))row(session,a,previous_.count(id)?"live":"appeared");
        }
        for(const auto id:previous_)if(!live.count(id))rows_<<update_<<",left,"<<id<<'\n';
        const auto* history=world->actor_quanta();
        for(const auto& q:*history){if(q.sequence<=quantum_)continue;
            if(q.result.actor_spawn_owned&&q.result.actor_spawn_count)births_<<update_<<','<<q.sequence<<','<<q.record_index<<','<<q.result.spawn_instruction_word<<','<<q.result.actor_spawn_count<<','<<q.result.spawned_actor_id<<'\n';
        }
        for(const auto& q:*history)quantum_=std::max(quantum_,q.sequence);
        const auto current=p.state.locals[39];
        if(!captures_)capture(session,gam,order,"arrival");
        if(current>0&&charge_==0)capture(session,gam,order,"charge");
        if(current<charge_)capture(session,gam,order,"charge-fell");
        charge_=current;previous_=std::move(live);rows_.flush();births_.flush();
    }
};
}
