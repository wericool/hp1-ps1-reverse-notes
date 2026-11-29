#pragma once
// r607: PC save storage replacing the PS1 memory card. The game keeps exactly its own save data: three 0x580-byte slots (RAM 0x813A0
// + 0x580 * slot), each a copy of the primary progress image 0x82420 with the 30B44 byte sum of bytes 0..0x57B stored at +0x57C.
// On the card these lived in file "BESLES-03662" at a header offset; on PC they live in one ordinary file (a small PC header + the
// three slots), written atomically (temp file + replace). Storage is a seam: the save/load UI (0x318B8) and future PC features
// (more slots, cloud folders) talk to this, never to card concepts.
#include "selected_save_startup.h"
#include "levelsetup_prefix.h"
#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>
#ifdef _WIN32
#include <shlobj.h>
// windows.h legacy pointer macros would break ordinary identifiers in the gameplay sources including this header.
#undef far
#undef near
#endif
namespace hp1native {
inline constexpr std::size_t native_save_slot_bytes=0x580,native_save_slot_count=3,native_save_sum_bytes=0x57C;
inline constexpr char native_save_magic[8]={'H','P','1','S','A','V','E','\0'};
inline constexpr std::uint32_t native_save_version=1;
inline constexpr std::size_t native_save_header_bytes=16;
enum class NativeSaveFileStatus{Ok,Missing,Damaged,IoFailure};
// 30B44(slot): unsigned byte sum of the slot's first 0x57C bytes (u32 wrap).
inline std::uint32_t native_save_slot_sum(const std::array<std::uint8_t,0x580>& slot)noexcept{
    std::uint32_t sum=0;for(std::size_t i=0;i<native_save_sum_bytes;++i)sum+=slot[i];return sum;
}
inline std::uint32_t native_save_slot_stored_sum(const std::array<std::uint8_t,0x580>& slot)noexcept{
    std::uint32_t v=0;for(unsigned b=0;b<4;++b)v|=std::uint32_t(slot[native_save_sum_bytes+b])<<(8*b);return v;
}
// State 23's acceptance test (sum == stored word); a never-written (all-zero) slot is "valid" in the original too (0 == 0).
inline bool native_save_slot_valid(const std::array<std::uint8_t,0x580>& slot)noexcept{return native_save_slot_sum(slot)==native_save_slot_stored_sum(slot);}
// 30B8C: sum of the three slot sums (stored at 0x82F20 by the write path).
inline std::uint32_t native_save_total_sum(const SelectedSaveSlots& slots)noexcept{
    std::uint32_t s=0;for(const auto& slot:slots.bytes)s+=native_save_slot_sum(slot);return s;
}
// 25FB4 (start of 33D88): remember the location: unless episode [1] == 1 with level [2] 0 or 9, [A]:=[1] [B]:=[2] [C]:=[4] [D]:=[3].
inline void native_save_remember_location(std::array<std::uint8_t,0x580>& p)noexcept{
    if(p[1]==1&&(p[2]==0||p[2]==9))return;
    p[0xa]=p[1];p[0xb]=p[2];p[0xc]=p[4];p[0xd]=p[3];
}
// 26008 (inside 33C34, after both copies, primary only): [1]:=[A] [2]:=[B] half[4]:=[C] [3]:=[D] [6]:=[A] [7]:=[B] [8]:=[C] [9]:=[D].
inline void native_save_restore_location(std::array<std::uint8_t,0x580>& p)noexcept{
    const auto a=p[0xa],b=p[0xb],c=p[0xc],d=p[0xd];
    p[1]=a;p[2]=b;p[4]=c;p[5]=0;p[3]=d;p[6]=a;p[7]=b;p[8]=c;p[9]=d;
}
// 33D88 + 17470 save preparation: 25FB4 on the primary, slot := primary (0x580 bytes), slot[0] := 1 (slot used), then
// slot+0x57C := 30B44(slot). Needs a fully known primary; returns the updated primary too (25FB4 writes it).
inline bool native_save_prepare_slot(SelectedProgressImage& progress,std::size_t index,SelectedSaveSlots& slots,std::string& error){
    if(index>=native_save_slot_count){error="Save slot outside the three game slots";return false;}
    if(!progress.primary_known.all()){error="Save needs the whole current progress image";return false;}
    auto primary=progress.primary;native_save_remember_location(primary);
    auto next=slots;next.bytes[index]=primary;next.bytes[index][0]=1;const auto sum=native_save_slot_sum(next.bytes[index]);
    for(unsigned b=0;b<4;++b)next.bytes[index][native_save_sum_bytes+b]=std::uint8_t(sum>>(8*b));
    next.known[index].set();slots=std::move(next);progress.primary=primary;error.clear();return true;
}
// 33C34 first part: primary := slot, backup (checkpoint 0x829A0) := primary, then 26008 on the primary only.
// Volumes (4C770/4C810 from primary [0x52..0x54]), 77848/7784A, 33AE0 and 339F8 are the caller's.
inline bool native_save_apply_slot(const SelectedSaveSlots& slots,std::size_t index,SelectedProgressImage& progress,std::string& error){
    if(index>=native_save_slot_count){error="Load slot outside the three game slots";return false;}
    if(!slots.known[index].all()){error="Load slot bytes unknown";return false;}
    auto next=progress;next.primary=slots.bytes[index];next.primary_known.set();next.backup=next.primary;next.backup_known.set();
    native_save_restore_location(next.primary);
    progress=std::move(next);error.clear();return true;
}
inline std::filesystem::path default_native_save_path(){
#ifdef _WIN32
    PWSTR folder=nullptr;
    if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_SavedGames,0,nullptr,&folder))&&folder){
        std::filesystem::path base(folder);CoTaskMemFree(folder);return base/L"Harry Potter and the Philosopher's Stone"/L"HP1.sav";
    }
    if(folder)CoTaskMemFree(folder);
#endif
    return std::filesystem::path("saves")/"HP1.sav";
}
// Missing file = no saves yet (all slots zero and known, the original's fresh state). Wrong size/header = Damaged (nothing changed).
inline NativeSaveFileStatus read_native_save_file(const std::filesystem::path& path,SelectedSaveSlots& out,std::string& error){
    std::error_code ec;
    if(!std::filesystem::exists(path,ec)){
        if(ec){error="Save folder unavailable";return NativeSaveFileStatus::IoFailure;}
        auto next=out;for(std::size_t i=0;i<native_save_slot_count;++i){next.bytes[i].fill(0);next.known[i].set();}
        out=std::move(next);error.clear();return NativeSaveFileStatus::Missing;
    }
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if(!file){error="Save file could not be opened";return NativeSaveFileStatus::IoFailure;}
    const auto size=file.tellg();
    if(size!=std::streamoff(native_save_header_bytes+native_save_slot_bytes*native_save_slot_count)){error="Save file size differs";return NativeSaveFileStatus::Damaged;}
    std::vector<char> bytes(static_cast<std::size_t>(size));file.seekg(0);
    if(!file.read(bytes.data(),size)){error="Save file read failed";return NativeSaveFileStatus::IoFailure;}
    std::uint32_t version=0,slotBytes=0;std::memcpy(&version,bytes.data()+8,4);std::memcpy(&slotBytes,bytes.data()+12,4);
    if(std::memcmp(bytes.data(),native_save_magic,8)!=0||version!=native_save_version||slotBytes!=native_save_slot_bytes){
        error="Save file header differs";return NativeSaveFileStatus::Damaged;
    }
    auto next=out;
    for(std::size_t i=0;i<native_save_slot_count;++i){
        std::memcpy(next.bytes[i].data(),bytes.data()+native_save_header_bytes+i*native_save_slot_bytes,native_save_slot_bytes);next.known[i].set();
    }
    out=std::move(next);error.clear();return NativeSaveFileStatus::Ok;
}
// Writes ONE slot (as 17470 writes only that slot's 1408 bytes); the other two slots are kept as they are on disk.
inline bool write_native_save_slot(const std::filesystem::path& path,const SelectedSaveSlots& slots,std::size_t index,std::string& error){
    if(index>=native_save_slot_count||!slots.known[index].all()){error="Save slot outside range or unknown";return false;}
    SelectedSaveSlots disk;const auto status=read_native_save_file(path,disk,error);
    if(status==NativeSaveFileStatus::IoFailure||status==NativeSaveFileStatus::Damaged)return false;
    disk.bytes[index]=slots.bytes[index];
    std::error_code ec;if(path.has_parent_path())std::filesystem::create_directories(path.parent_path(),ec);
    if(ec){error="Save folder could not be created";return false;}
    auto temp=path;temp+=".tmp";
    {
        std::ofstream file(temp,std::ios::binary|std::ios::trunc);
        if(!file){error="Save file could not be created";return false;}
        char header[native_save_header_bytes]{};std::memcpy(header,native_save_magic,8);
        const auto version=native_save_version;const auto slotBytes=std::uint32_t(native_save_slot_bytes);
        std::memcpy(header+8,&version,4);std::memcpy(header+12,&slotBytes,4);file.write(header,sizeof header);
        for(const auto& slot:disk.bytes)file.write(reinterpret_cast<const char*>(slot.data()),std::streamsize(slot.size()));
        file.flush();if(!file){error="Save file write failed (disk full?)";file.close();std::filesystem::remove(temp,ec);return false;}
    }
    std::filesystem::rename(temp,path,ec);
    if(ec){error="Save file could not be replaced";std::filesystem::remove(temp,ec);return false;}
    error.clear();return true;
}
}
