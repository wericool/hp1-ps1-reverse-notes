#pragma once
#include "audio_engine_bootstrap.h"
namespace hp1native {
class AudioAttributeLoweringProfile {
    bool ready_=false;
    friend struct AudioAttributeLoweringAccess;
    friend bool prepare_audio_attribute_lowering(const std::filesystem::path&,AudioAttributeLoweringProfile&,std::string&);
};
struct AudioAttributeAddressControls {
    bool alignment_known=false,unit_known=false,mask_known=false,shift_known=false;
    std::uint32_t alignment=0,unit=0,mask=0,shift=0;
};
enum class AudioAttributeKind { Pitch, LeftVolume, RightVolume, StartAddress, LoopAddress, Adsr1, Adsr2 };
struct AudioAttributeRequest {
    AudioAttributeKind kind=AudioAttributeKind::Pitch;
    std::uint32_t source_store_pc=0,voice_index=0,register_offset=0;
    std::uint16_t value=0;
    std::uint32_t adjusted_byte_address=0; // meaningful only for address requests
};
struct AudioAttributeLoweringResult {
    bool lowering_returned=false,address_division_break=false;
    std::uint32_t physical_coordinate=0,dirty_flags=0,voice_mask=0,stop_source_address=0;
    std::vector<AudioAttributeRequest> requests;
};
bool prepare_audio_attribute_lowering(const std::filesystem::path&,AudioAttributeLoweringProfile&,std::string&);
// Pure selected612E8 lowering: actual physical+14 selector/dirty+18, ordered
// raw pitch, left/right direct or sweep encodings,6987C addresses, packedADSR.
// Notes20/40 and ADSR subfield RMW refuse, never silently skip. Caller-supplied
// captured bytes/controls do not establish live source ownership or SDK execution.
// Atomic unknown/unsupported refusal; genuine address DIVU0 exposes the prior
// planned effects and BREAK location, never normal return. Does not mutate dirty,
// source/sample/register memory or play voices; requests need a real consumer.
bool lower_audio_physical_attributes(const AudioAttributeLoweringProfile&,
    const AudioEngineRegion&,const AudioAttributeAddressControls&,AudioAttributeLoweringResult&,std::string&);
}
