#pragma once
#include "native_cold_scene.h"
namespace hp1native {
struct NativeWorldFrameReport {
    bool completed=false;std::uint32_t source_pc=0,actors=0,deletions=0,operations=0,special_actors=0;
    std::uint32_t asl_resumes=0;
    std::string phase;
};
// Production orchestration of an already caller-admitted native world step.
// No original CPU oracle, fixtures, separate actor state or viewer simulation.
// Each API owns its transaction. A barrier preserves prior committed phases;
// retry resumes from authoritative source markers, never repeats those effects.
inline bool drain_native_world_frame(const std::filesystem::path& gam,NativeColdSceneContext& scene,
    const ProcessFrameBudgetProfile& profile,OwnedProcessFrameBudget& process,SourceAudioListener& listener,
    bool controlKnown,std::uint32_t control,std::size_t actorBudget,std::uint64_t& sequence,
    NativeWorldFrameReport& report,std::string& error,NativeSourceViewState* sourceView=nullptr){
    report={};
    const auto* frame=scene.actor_frame_prefix();
    if(!frame||!frame->known||!scene.actor_pools()||frame->process_id!=process.snapshot().process_id||!process.snapshot().initialized||
       !actorBudget||actorBudget>65536||!sequence||frame->next_source_pc==0x27748){error="Native frame driver requires admitted current world/process";return false;}
    const auto fail=[&](const char* phase){report.phase=phase;report.source_pc=scene.actor_frame_prefix()->next_source_pc;error=report.phase+": "+error;return false;};
    const auto accepted=[&](){if(sequence==UINT64_MAX){error="Native driver sequence exhausted";return false;}++sequence;return true;};
    const auto limit=(std::uint64_t(scene.actor_pools()->normal.count)+scene.actor_pools()->special.count)*4+64;
    for(std::uint64_t step=0;step<limit;++step){
        if(sequence==UINT64_MAX){error="Native driver sequence exhausted";return fail("sequence");}
        const auto pc=scene.actor_frame_prefix()->next_source_pc;report.source_pc=pc;
        bool ok=false;const char* phase="unknown";
        switch(pc){
        case 0x35d4c:case 0x35d5c:{
            phase="normal actor";NativeActorQuantum quantum;
            ok=scene.run_first_normal_frame_actor(gam,actorBudget,sequence,profile,process,quantum,error,sourceView);
            if(ok){++report.actors;report.operations+=unsigned(quantum.result.executed);report.deletions+=quantum.actor_deleted?1u:0u;}
            break;
        }
        case 0x36f78:{
            phase="ASL continuation";NativeActorQuantum quantum;
            ok=scene.continue_owned_frame_asl(gam,actorBudget,sequence,profile,process,quantum,error,sourceView);
            if(ok){report.operations+=unsigned(quantum.result.executed);++report.asl_resumes;}
            break;
        }
        case 0x35e34:case 0x35e38:phase="normal cursor";ok=scene.resume_normal_frame_cursor(sequence,error);break;
        case 0x35e48:case 0x35e68:{
            phase="special actors";
            if(pc==0x35e48&&!scene.actor_pools()->shared_words[12][1])ok=scene.advance_empty_special_actor_pass(sequence,error);
            else{
                NativeActorQuantum quantum;ok=scene.run_special_frame_actor(gam,actorBudget,sequence,profile,process,quantum,error,sourceView);
                if(ok){++report.actors;++report.special_actors;report.operations+=unsigned(quantum.result.executed);report.deletions+=quantum.actor_deleted?1u:0u;}
            }
            break;
        }
        case 0x35edc:phase="actor return";ok=scene.finish_actor_frame_tail(sequence,profile,process,error);break;
        case 0x27694:{
            const auto* post=scene.post_actor_pass();
            if(!post||!post->active){phase="post begin";ok=scene.begin_post_actor_pass(sequence,process,error);}
            else switch(post->next_source_pc){
            case 0x35ff8:phase="post first";ok=scene.advance_post_actor_normal(sequence,process,true,error);break;
            case 0x3615c:phase="pairs";ok=scene.advance_post_actor_pairs(sequence,process,error);break;
            case 0x36164:phase="post second";ok=scene.advance_post_actor_normal(sequence,process,false,error);break;
            case 0x364b0:phase="post return";ok=scene.finish_post_actor_pass(sequence,process,error);break;
            default:error="Unsupported post phase "+std::to_string(post->next_source_pc);return fail("post phase");
            }
            break;
        }
        case 0x2769c:phase="matrices";ok=scene.finish_actor_world_matrices(sequence,process,error);break;
        case 0x276a4:phase="particles";ok=scene.finish_particle_step(sequence,process,error);break;
        case 0x276ac:phase="batch budget";ok=scene.finish_world_batch(sequence,profile,process,error);break;
        case 0x27684:phase="batch loop";error="Process budget keeps the world loop open: the caller supplies the next iteration (continue 0x276d8, primary input 13A64, frame prefix 35CD0)";return fail(phase);
        case 0x276e0:phase="actor audio";ok=scene.finish_actor_audio_tail(sequence,process,error);break;
        case 0x276e8:phase="runtime audio";ok=scene.finish_runtime_audio(sequence,process,error);break;
        case 0x276f0:phase="listener";ok=scene.finish_frame_listener(sequence,process,controlKnown,control,listener,error);break;
        case 0x27748:report.completed=true;report.phase="complete";error.clear();return true;
        default:error="Unsupported native driver source phase "+std::to_string(pc);return fail("source phase");
        }
        if(!ok){return fail(phase);}if(!accepted()){return fail("sequence");}
    }
    error="Native driver transition limit reached";return fail("transition limit");
}
}
