#pragma once
#include "scene_loader_entry.h"
#include "recovered_gameplay.h"
namespace hp1native {
//266C0..266D8, AFTER17754 loader returns: the source stores zero to
//77610,789B0,789AC. Activation already owns control/letterbox; this is the
//missing789AC effect on the SAME canonical ASL Globals. Not a fresh world.
inline bool plan_native_scene_modal_reset(const std::filesystem::path& gam,
    const hp1_native::gameplay::Globals& before,hp1_native::gameplay::Globals& after,std::string& error){
    SceneLoaderEntryProfile source;if(!prepare_scene_loader_entry(gam,source,error))return false;
    auto next=before;next.script_frame_counter=0;after=next;error.clear();return true;
}
}
