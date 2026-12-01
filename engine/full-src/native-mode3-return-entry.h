#pragma once
#include <array>
#include <cstdint>
#include <string>
namespace hp1native {
// Read-only private Main return evidence. No actor/world-entry admission.
struct NativeMode3ReturnEntryReceipt {
    bool attempted=false,failed=false,audio_retired=false,common_prepared=false;
    bool load_heap_returned=false,return_picture_published=false;std::uint64_t load_slot_sequence=0;
    bool prelude_returned=false,picture_returned=false;
    bool resources_attempted=false,resources_returned=false,heap_returned=false,texture_flag_adopted=false;
    bool actors_attempted=false,actor_storage_prepared=false,static_prepared=false,bootstrap_returned=false,visibility_returned=false;
    bool entry_attempted=false,entry_returned=false,activated=false;
    std::uint64_t entry_sequence=0,budget_sequence=0;
    std::uint32_t static_records=0,constructed=0,skipped=0,pool_exhausted=0,actor_heap=0;
    std::uint64_t actor_sequence=0,visibility_sequence=0;
    std::uint64_t process=0,ordinal=0,return_sequence=0,common_sequence=0,prelude_sequence=0,loading_serial=0;
    std::uint32_t old_scene=0,donor_scene=0,heap_before=0,heap_reclaimed=0,common_heap=0,picture_heap=0;
    std::array<std::uint32_t,4> target{};
    std::uint32_t new_scene=0,map=0,resource_heap=0;
    std::uint64_t resource_sequence=0,heap_sequence=0,texture_flag_sequence=0;
    std::string filename;
    std::string phase,error;
};
}
