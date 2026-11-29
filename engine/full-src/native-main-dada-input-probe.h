#pragma once
#include "native-main-library-check.h"
#include <fstream>
namespace hp1native {
// Explicit input observation from a previously learned save. Never lesson proof.
class NativeMainDadaInputProbe {
    std::ofstream trace_;std::optional<std::uint64_t> last_;unsigned mask_=0;bool enabled_=false;
public:
    NativeMainDadaInputProbe(const std::filesystem::path& out,bool enabled):enabled_(enabled){if(enabled_){trace_.open(out/"dada-input-probe.csv");if(!trace_)throw std::runtime_error("DADA input observation trace unavailable");trace_<<"update,input,x,y,z,held,pressed,g4,g12,g59,g61,g89,g98,g99,g100,g101,cursor,charge,flare,normal,special\n";}}
    bool enabled()const noexcept{return enabled_;}
    bool done()const noexcept{return enabled_&&last_&&*last_>=600;}
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam){
        const auto u=session.completed_frames();if(last_==u)return mask_;last_=u;mask_=0;if(!u||done())return 0;
        const auto* w=session.world();NativeActorUpdateOrder order;std::string error;bool learned=false;
        if(!w||!w->gameplay_progress()||!hp1_native::gameplay::progress_bit(*w->gameplay_progress(),102,learned)||!learned||!w->snapshot_actor_update_order(order,error))throw std::runtime_error("DADA input probe requires real saved102 and actor order: "+error);
        NativeActorVmSnapshot player;const auto slot=w->actor_pools()->shared_words[9][1];const auto m=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& a){return a.slot==slot;});
        if(m==order.normal.end()||!w->snapshot_actor_vm(gam,m->record_index,player,error))throw std::runtime_error("DADA input probe primary unavailable: "+error);
        const auto* g=w->actor_globals();const auto* pad=w->primary_input();if(!g||!pad||!pad->known)throw std::runtime_error("DADA input probe globals/input unavailable");
        // Observe an ordinary Triangle edge, then Cross charge/release. A later
        // Circle edge and second charge expose the source action distinction.
        if(u>=120&&u<124)mask_=1u<<7;
        else if(u>=180&&u<225)mask_=1u<<5;
        else if(u>=350&&u<354)mask_=1u<<6;
        else if(u>=410&&u<455)mask_=1u<<5;
        unsigned flare=0;for(const auto& member:order.normal){NativeActorVmSnapshot a;if(w->snapshot_actor_vm(gam,member.record_index,a,error)&&a.entry.script_index==61)++flare;}
        const auto& p=player.state.position_q12;trace_<<u<<','<<mask_<<','<<p[0]<<','<<p[1]<<','<<p[2]<<','<<pad->held<<','<<pad->pressed;
        for(unsigned i:{4u,12u,59u,61u,89u,98u,99u,100u,101u})trace_<<','<<g->values[i];
        trace_<<','<<player.state.cursor<<','<<player.state.locals[39]<<','<<flare<<','<<order.normal.size()<<','<<order.special.size()<<'\n';trace_.flush();return mask_;
    }
};
}
