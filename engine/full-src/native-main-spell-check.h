#pragma once
#include "native-pc-session.h"
#include <map>
#include <set>
#include <fstream>
#include <iostream>
namespace hp1native {
// Read-only observations plus ordinary key input; no VM/global/pose writes.
class NativeMainSpellCheck {
    struct Child {std::uint32_t script=0;bool anchored=false;std::array<std::int32_t,3> anchor{};};
    std::map<std::uint32_t,Child> children_;
    std::ofstream trace_;
    std::filesystem::path directory_;
    std::size_t last_=~std::size_t(0),started_=0,charge_at_=0,release_at_=0,quantum_=0;
    unsigned phase_=0,mask_=0;std::int32_t peak_=0;bool drop_=false,moved_=false;
public:
    void open(const std::filesystem::path& directory){directory_=directory;trace_.open(directory/"spell.csv");if(!trace_)throw std::runtime_error("Spell trace open failed");trace_<<"update,event,record,script,x,y,z,charge,locked,held,pressed,cursor,local0,local4,local18,local38,local59,global59\n";}
    void observe(const NativePcSession& session,const std::filesystem::path& gam){
        const auto u=session.completed_frames();if(last_==u)return;last_=u;
        const auto* world=session.world();NativeActorUpdateOrder order;std::string error;
        if(!world||!world->actor_pools()||!world->snapshot_actor_update_order(order,error))throw std::runtime_error("Spell check live actor order unavailable: "+error);
        const auto slot=world->actor_pools()->shared_words[9][1];
        const auto root=std::find_if(order.normal.begin(),order.normal.end(),[slot](const auto& m){return m.slot==slot;});
        NativeActorVmSnapshot player;
        if(root==order.normal.end()||!world->snapshot_actor_vm(gam,root->record_index,player,error)||player.state.locals.size()<=63)throw std::runtime_error("Spell check actual primary actor unavailable: "+error);
        const auto* globals=world->actor_globals();const bool locked=globals->values[4]||globals->values[12]||globals->script_frame_counter||player.state.locals[63]||world->dialogue_window()->active;
        const auto charge=player.state.locals[39];
        const auto* input=world->primary_input();
        const auto line=[&](const char* event,const NativeActorVmSnapshot& actor){const auto& p=actor.state.position_q12;trace_<<u<<','<<event<<','<<actor.record_index<<','<<actor.entry.script_index<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<charge<<','<<locked<<','<<(input?input->held:0)<<','<<(input?input->pressed:0)<<','<<player.state.cursor;
            for(unsigned k:{0u,4u,18u,38u,59u})trace_<<','<<player.state.locals[k];
            trace_<<','<<globals->values[59]<<'\n';};
        line("player",player);
        const auto* history=world->actor_quanta();
        if(!started_){started_=u;quantum_=history->size();std::ofstream words(directory_/"player.words",std::ios::binary);for(auto word:player.script_words.words())words.write(reinterpret_cast<const char*>(&word),4);
            std::cout<<"PC_SPELL_BIND player="<<player.record_index<<" script="<<player.entry.script_index<<" words="<<player.script_words.size()<<'\n';}
        for(;quantum_<history->size();++quantum_){const auto& q=(*history)[quantum_];
            if(!phase_||q.record_index!=player.record_index||!q.result.actor_spawn_owned||!q.result.actor_spawn_count||q.result.spawned_actor_id<0)continue;
            const auto last=std::uint32_t(q.result.spawned_actor_id),count=q.result.actor_spawn_count;
            if(count>last+1)throw std::runtime_error("Spell check committed birth range invalid");
            for(auto id=last+1-count;id<=last;++id){children_.emplace(id,Child{});std::cout<<"PC_SPELL_PLAYER_BIRTH update="<<u<<" record="<<id<<" instruction="<<q.result.spawn_instruction_word<<'\n';}
        }
        std::set<std::uint32_t> live;for(const auto& m:order.normal)live.insert(m.record_index);for(const auto& m:order.special)live.insert(m.record_index);
        for(auto& item:children_){if(!live.count(item.first))continue;NativeActorVmSnapshot child;
            if(!world->snapshot_actor_vm(gam,item.first,child,error))throw std::runtime_error("Spell child live snapshot unavailable: "+error);
            item.second.script=child.entry.script_index;line("child",child);
            if(release_at_&&u>release_at_){auto& c=item.second;if(!c.anchored){c.anchor=child.state.position_q12;c.anchored=true;}
                std::int64_t distance=0;for(unsigned k=0;k<3;++k){const auto d=std::int64_t(child.state.position_q12[k])-c.anchor[k];distance+=d*d;}
                if(distance>=4096ll*4096&&!moved_){moved_=true;std::cout<<"PC_SPELL_CHILD_MOVED update="<<u<<" record="<<item.first<<" script="<<c.script<<" distance2="<<distance<<'\n';}}
        }
        if(!phase_&&!locked&&u-started_>=30){phase_=1;charge_at_=u;mask_=32;std::cout<<"PC_SPELL_CHARGE_POST update="<<u<<" player="<<player.record_index<<'\n';}
        if(phase_==1){peak_=std::max(peak_,charge);if(u-charge_at_>=45&&peak_>4096){phase_=2;release_at_=u;mask_=0;std::cout<<"PC_SPELL_RELEASE_POST update="<<u<<" peak="<<peak_<<'\n';}
            else if(u-charge_at_>=180)throw std::runtime_error("Space did not produce an observed spell charge");}
        if(phase_==2&&u>release_at_){if(charge<peak_)drop_=true;
            if(drop_&&moved_&&u-release_at_>=30){phase_=3;std::cout<<"PC_SPELL_DONE update="<<u<<" peak="<<peak_<<" child_moved=1 charge_fell=1\n";}
            else if(u-release_at_>=180)throw std::runtime_error("Spell release did not produce a tracked moving player child");}
        trace_.flush();
    }
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){observe(session,gam);return mask_;}
    bool done()const noexcept{return phase_==3;}
    bool released()const noexcept{return release_at_!=0;}
};
}
