#pragma once
#include "native-pc-session.h"
#include "native-save-storage.h"
#include <fstream>
#include <iostream>
namespace hp1native {
// Diagnostic artifact from a real current progress image. The original33D88 /
// 17470 preparation runs on a private copy; no actor/global/source-audio state
// is changed. This is a normal save file, not a world or emulator RAM snapshot.
inline bool export_native_route_save(const NativePcSession& session,const std::filesystem::path& directory,std::string& error,unsigned minimum_scene_frames=30){
    const auto* world=session.world();
    if(!world||!world->entry()||!world->progress()||(!minimum_scene_frames||session.scene_completed_frames()<minimum_scene_frames)){error="Route save requires a real stable scene and current progress image";return false;}
    const auto& scene=world->entry()->filename;
    if(scene.empty()||scene.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.")!=std::string::npos){error="Route save scene filename is not a retained WAD name";return false;}
    const auto path=directory/("scene-"+std::to_string(session.scene_activations())+"-"+scene+".sav");
    if(std::filesystem::exists(path)){error="Route save artifact already exists";return false;}
    auto image=*world->progress();SelectedSaveSlots slots;
    if(read_native_save_file(path,slots,error)!=NativeSaveFileStatus::Missing||
       !native_save_prepare_slot(image,0,slots,error)||!write_native_save_slot(path,slots,0,error))return false;
    SelectedSaveSlots restored;
    if(read_native_save_file(path,restored,error)!=NativeSaveFileStatus::Ok||restored.bytes!=slots.bytes||!native_save_slot_valid(restored.bytes[0])){
        error="Route save file readback differs from original prepared slot";return false;
    }
    std::ofstream metadata(path.string()+".json");
    metadata<<"{\"scene\":\""<<scene<<"\",\"main_updates\":"<<session.completed_frames()
        <<",\"scene_updates\":"<<session.scene_completed_frames()<<",\"source_fields_forced\":0,\"preparation\":\"33D88/17470\",\"load_verified\":false}\n";
    if(!metadata){error="Route save metadata write failed";return false;}
    std::cout<<"PC_MAIN_ROUTE_SAVE scene="<<scene<<" activation="<<session.scene_activations()<<" update="<<session.completed_frames()
        <<" preparation=33D88/17470 checksum_readback=1 world_fields_forced=0 load_verified=0\n";
    error.clear();return true;
}
}
