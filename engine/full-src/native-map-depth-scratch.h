#pragma once
#include "native-map-depth-publication.h"
namespace hp1native {
struct NativeMapDepthScratchSnapshot {
    std::uint64_t process=0,revision=0,view_sequence=0;
    std::array<NativeCellBuffer,3> buffers;
    NativeMapDepthScratchBinding binding;
    NativeMode5NearPadding padding;
};
// One native process owner, retained across scene replacement. Compatibility
// scratch bytes are not a guest machine. Unobserved preimages remain unknown.
class OwnedNativeMapDepthScratch {
    NativeMapDepthScratchSnapshot state_;
public:
    const NativeMapDepthScratchSnapshot& snapshot()const noexcept{return state_;}
    bool bind(const NativeSourceViewState& view,std::uint32_t scene_owner,const NativeCellBuffer& descriptors,
        NativeMapDepthBinding& out,std::string& error)const{
        if(!view.known||!view.process_id||!scene_owner||(state_.process&&state_.process!=view.process_id)){
            error="Map scratch requires the same initialized native process";return false;
        }
        try{
            NativeMapDepthBinding next;next.process=view.process_id;next.scene_owner=scene_owner;next.descriptors=descriptors;
            next.scratch=state_.buffers;next.scratch_binding=state_.binding;next.near_padding=state_.padding;
            constexpr std::uint32_t addresses[]{0x1f800000,0x7acdc,0x79498};
            for(unsigned j=0;j<3;++j){auto& b=next.scratch[j];
                if(!state_.process){b.coordinate=addresses[j];b.bytes.resize(1024);b.known.resize(1024);}
                // Other scalar producers do not publish their temporary PS1
                // scratch into this compatibility image. Invalidate knowledge
                // rather than reusing stale known values or claiming zeros.
                std::fill(b.known.begin(),b.known.end(),0);
            }
            next.scratch_binding.known=false;next.near_padding.known.reset();
            out=std::move(next);error.clear();return true;
        }catch(const std::exception& e){error=e.what();return false;}
    }
    bool prepare_commit(const NativeMapDepthPublication& publication,const NativeMapDepthBinding& input,
        OwnedNativeMapDepthScratch& out,std::string& error)const{
        if(!publication.process||publication.process!=input.process||(state_.process&&state_.process!=publication.process)||
           !publication.view_sequence||publication.view_sequence<=state_.view_sequence||state_.revision==UINT64_MAX){
            error="Map scratch commit has stale process/phase/revision";return false;
        }
        try{OwnedNativeMapDepthScratch next;next.state_.process=publication.process;next.state_.revision=state_.revision+1;
            next.state_.view_sequence=publication.view_sequence;next.state_.buffers=publication.map.scratch;
            next.state_.binding=publication.map.binding;next.state_.padding=input.near_padding;
            out=std::move(next);error.clear();return true;
        }catch(const std::exception& e){error=e.what();return false;}
    }
};
}
