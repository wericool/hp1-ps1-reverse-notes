#pragma once
#include "native-title-entry-caller.h"
#include "native-scene-reuse.h"
#include "native-title-pictures.h"
#include "native-paletted-image.h"
namespace hp1native {
// Read-only evidence for actual2516C Quit2. Preparing common resources and
//26458's prefix does not acknowledge Main2 or a title/background frame.
// Same native Windows output-blank adapter already used by1150C. The source
// return is dead at264D0; this receipt does NOT mint PS1SDK timer/counter data.
struct NativeTitleVblankReceipt {
    bool returned=false,host_output_observed=false,source_return_value_known=false,whole_source_SDK_proven=false;
    std::uint64_t process=0,scene=0,invocation=0,sequence=0,device=0,host_wait_ns=0,host_events_before=0,host_events_after=0,fence=0;
    std::uint32_t source_call=0,caller_return=0,engine_counter_before=0,engine_counter_after=0;
};
struct NativeMode2ReturnEntryReceipt {
    bool attempted=false,failed=false,audio_retired=false,common_prepared=false;
    bool new_game_returned=false,keys_returned=false,background_prefix_returned=false;
    bool loading_attempted=false,prelude_returned=false,caller_prepared=false;
    bool resources_attempted=false,resources_returned=false,heap_getter_returned=false;
    bool activated=false;std::uint64_t activation_sequence=0,root_pool_generation=0;
    std::uint32_t root_slot=0;bool root_yaw_known=false;std::uint16_t camera_yaw=0;
    bool main_post_attempted=false,main_post_returned=false;
    std::uint64_t main_pad_sequence=0,main_text_sequence=0,main_effect_sequence=0,main_budget_sequence=0;
    std::uint32_t main_heap=0;std::size_t particle_logo_overlap=0;
    bool tail_attempted=false,parent_returned=false,resume_returned=false;
    NativeTitleVblankReceipt vblank;std::uint64_t resume_sequence=0,parent_return_sequence=0;
    std::uint32_t pause_wrapper_before=0,pause_wrapper_after=0,resume_fresh=0;bool resume_audio=false;
    std::vector<ScenePostloopWrite> resume_stores;std::vector<NativeTitleEntryStore> parent_tail_stores;
    bool images_attempted=false,images_returned=false,pictures_child_returned=false;
    std::uint64_t images_sequence=0,parent_stores_sequence=0;std::uint32_t images_heap=0;
    std::vector<NativePalettedImageSnapshot> image_returns;std::vector<NativeTitleEntryStore> parent_image_stores;
    bool parent_attempted=false,background_child_returned=false,parent_hud_returned=false,pictures_prefix_returned=false;
    std::uint64_t parent_hud_sequence=0,pictures_sequence=0,pictures_random_before=0,pictures_random_after=0;
    std::uint32_t picture_heap=0,parent_hud_selected=0;std::vector<NativeTitlePictureCall> picture_calls;
    bool entry_attempted=false,entry_returned=false;std::uint64_t entry_sequence=0;
    bool actors_attempted=false,heap_returned=false,texture_flag_adopted=false;
    bool actor_storage_prepared=false,static_prepared=false,bootstrap_returned=false,visibility_returned=false;
    std::uint32_t static_records=0,constructed=0,skipped=0,pool_exhausted=0,actor_heap=0;
    std::uint64_t texture_flag_sequence=0,actor_sequence=0,visibility_sequence=0;
    std::uint32_t new_scene=0,map=0,resource_heap=0;
    std::uint64_t resource_sequence=0,heap_getter_sequence=0;
    std::string filename;
    std::uint64_t prelude_sequence=0,loading_serial=0;
    bool picture_policy_known=false;std::uint32_t picture_policy_7944c=0;
    std::uint16_t raw_77848=0,raw_7784a=0;
    std::uint64_t process=0,ordinal=0,return_sequence=0,common_sequence=0,new_game_sequence=0,background_sequence=0;
    std::uint32_t old_scene=0,donor_scene=0,heap_before=0,heap_reclaimed=0,common_heap=0;
    std::array<std::uint32_t,4> target{};
    std::array<std::uint32_t,4> loaded_keys{};
    std::array<std::uint8_t,4> loaded_keys_known{};
    NativeTitleEntryCursor title;
    std::optional<NativeTitleEntryCall> pending;
    std::uint32_t stamp_77608=0;
    bool busy_known=false;std::uint8_t busy_7d40c=0;
    std::string phase,error;
};
}
