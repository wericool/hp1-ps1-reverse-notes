#pragma once
#include "levelsetup_prefix.h"
#include "front_end_heap.h"
namespace hp1native {
class SaveControlStoreProfile {
    bool ready_=false;
    friend struct SaveControlStoreAccess;
    friend bool prepare_save_control_store(const std::filesystem::path&,SaveControlStoreProfile&,std::string&);
};
struct SaveControlStoreCall {std::uint64_t generation=0,sequence=0;std::uint32_t value=0;};
struct SaveControlStoreResult {bool returned=false;std::uint32_t stores=0,dirty_store_pc=0,value_store_pc=0;std::uint64_t sequence=0;};
bool prepare_save_control_store(const std::filesystem::path&,SaveControlStoreProfile&,std::string&);
// Original40 selector157:3C7F0 dirty7BA68=1, then3EC6C raw789B8=value.
// Complete writes establish only those fields; opaque save bytes stay unchanged.
bool execute_save_control_store(const SaveControlStoreProfile&,const SaveControlStoreCall&,
    const SelectedProgressImage&,SelectedProgressImage&,SaveControlStoreResult&,std::string&);
}
