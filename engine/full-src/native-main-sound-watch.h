#pragma once
#include "native-pc-session.h"
#include "native-actor-sound-manager.h"
#include <fstream>
namespace hp1native {
// Optional read-only trace of a stopped actor's actual logical/native owners.
class NativeMainSoundWatch {
    std::ofstream out_;std::optional<std::uint64_t> last_;
    std::filesystem::path path_;
    unsigned settle_=90;
public:
    NativeMainSoundWatch(const std::filesystem::path& path,bool enabled){
        if(!enabled){return;}
        path_=path;
        settle_=600;
        out_.open(path/"dada-skull-audio.csv");if(!out_)throw std::runtime_error("Skull audio trace unavailable");
        out_<<"update,actor_present,actor_slot,actor_flags,b8_mask,group,manager,member,channel,member_flags,kind,descriptor,physical,native_voice,native_state,looping,samples,pcm_frames,envelope_phase,envelope_level,envelope_frames,start_byte,loop_byte,logical_physical,logical_state\n";
    }
    unsigned settle_updates()const noexcept{return settle_;}
    void capture(const NativeColdSceneContext& w,std::uint64_t update,bool present,std::uint32_t slot){
        if(!out_.is_open()||(last_&&update<*last_+30)){return;}last_=update;
        if(!present){out_<<update<<",0\n";out_.flush();return;}
        const auto* pools=w.actor_pools();const auto* audio=w.audio();std::string error;
        if(!pools||!audio||!audio->known||slot<pools->normal.base)throw std::runtime_error("Skull audio owners unavailable");
        const auto read=[&](const auto& region,std::size_t at,unsigned n){
            if(region.bytes.size()!=region.byte_known.size()||at+n>region.bytes.size())throw std::runtime_error("Skull audio extent unavailable");
            std::uint32_t v=0;for(unsigned i=0;i<n;++i){if(region.byte_known[at+i]!=1)throw std::runtime_error("Skull audio byte unknown");v|=std::uint32_t(region.bytes[at+i])<<(8*i);}return v;
        };
        const auto at=std::size_t(slot-pools->normal.base);const auto flags=read(pools->normal,at+0x9c,4),b8=read(pools->normal,at+0xb8,4),group=read(pools->normal,at+0xbc,4);
        if(!group){out_<<update<<",1,"<<slot<<','<<flags<<','<<b8<<",0\n";out_.flush();return;}
        const auto manager=read(pools->normal,at+0xaf,1);
        NativeSourceAudioOutputSnapshot output;if(!w.source_audio_output_snapshot(output,error))throw std::runtime_error("Skull native audio snapshot unavailable: "+error);
        const AudioEngineRegion* records=nullptr;if(!native_actor_sound_manager_view(*audio,manager,records,error))throw std::runtime_error("Skull logical manager unavailable: "+error);
        const auto save=[&](const char* name,const AudioEngineRegion& region){
            std::ofstream bytes(path_/(std::string("dada-skull-audio-")+name+".bin"),std::ios::binary),known(path_/(std::string("dada-skull-audio-")+name+".known"),std::ios::binary);
            bytes.write(reinterpret_cast<const char*>(region.bytes.data()),std::streamsize(region.bytes.size()));known.write(reinterpret_cast<const char*>(region.known.data()),std::streamsize(region.known.size()));
            if(!bytes||!known)throw std::runtime_error("Skull audio owner snapshot write failed");
        };
        save("logical",*records);save("physical",audio->kind1_voice.physical_records);save("engine",audio->tail.engine);
        {std::ofstream meta(path_/"dada-skull-audio-owners.txt");meta<<"update="<<update<<" logical_base="<<records->coordinate<<" physical_base="<<audio->kind1_voice.physical_records.coordinate<<" engine_base="<<audio->tail.engine.coordinate<<" native_voices="<<output.voices.size()<<" release_tails="<<output.release_tails.size()<<" replacements="<<output.keyon_replacements.size()<<'\n';if(!meta)throw std::runtime_error("Skull audio metadata write failed");}
        const auto word=[&](std::uint32_t address,unsigned field,unsigned n){
            if(address<records->coordinate||std::uint64_t(address-records->coordinate)+field+n>records->bytes.size()||records->known.size()!=records->bytes.size())throw std::runtime_error("Skull logical audio extent unavailable");
            const auto off=std::size_t(address-records->coordinate)+field;std::uint32_t v=0;for(unsigned i=0;i<n;++i){if(records->known[off+i]!=1)throw std::runtime_error("Skull logical audio byte unknown");v|=std::uint32_t(records->bytes[off+i])<<(8*i);}return v;
        };
        const auto count=word(group,0x3d,1);unsigned visited=0,index=0;
        for(auto member=group;member&&index<count;){
            if(++visited>256)throw std::runtime_error("Skull audio group cycle");
            const auto next=word(member,4,4);if(word(member,0xc,4)!=group){member=next;continue;}++index;
            const auto descriptor=word(member,0x44,4);if(!descriptor){member=next;continue;}
            const auto member_flags=word(member,0x1c,4),channel=word(member,0x38,2),kind=word(member,0x40,2);
            out_<<update<<",1,"<<slot<<','<<flags<<','<<b8<<','<<group<<','<<manager<<','<<member<<','<<channel<<','<<member_flags<<','<<kind<<','<<descriptor;
            const auto voice=std::find_if(output.voices.begin(),output.voices.end(),[&](const auto& v){return v.logical_member==member;});
            if(voice!=output.voices.end()){const auto& v=voice->prepared;out_<<','<<v.physical_index<<','<<v.native_voice.value<<','<<unsigned(v.native.state)<<','<<v.native.looping<<','<<v.native.samples_played<<','<<v.pcm_frames<<','<<unsigned(v.processing.envelope_phase)<<','<<v.processing.envelope_level<<','<<v.processing.envelope_frames<<','<<v.start_byte_address<<','<<v.loop_byte_address;}
            else out_<<",,,,,,,,,,,";
            out_<<','<<word(member,0x10,4)<<','<<word(member,0x3a,1)<<'\n';member=next;
        }
        out_.flush();
    }
};
}
