#include "progress_backup.h"
namespace hp1native {
struct ProgressBackupAccess {static bool ready(const ProgressBackupProfile& p){return p.ready_;}};
bool prepare_progress_backup(const std::filesystem::path& gam,ProgressBackupProfile& out,std::string& error){
    FrontEndHeapProfile source;if(!prepare_front_end_heap(gam,source,error))return false;
    ProgressBackupProfile next;next.ready_=true;out=next;return true;
}
bool execute_progress_backup(const ProgressBackupProfile& profile,const ProgressBackupCall& call,
    const SelectedProgressImage& source,SelectedProgressImage& out,ProgressBackupResult& receipt,std::string& error){
    error.clear();
    if(!ProgressBackupAccess::ready(profile)||!call.observed||call.source_address!=0x42030||
       !source.generation||call.generation!=source.generation||!call.sequence||call.sequence<=source.last_sequence){
        error="Progress backup requires actual source/current generation/order";return false;
    }
    auto next=source;next.backup=source.primary;next.backup_known=source.primary_known;
    //42 words? No:88 loop blocks x4word stores, followed by the JR delay store.
    constexpr std::uint32_t flag=0x4000;
    for(unsigned i=0;i<4;++i){next.backup[0x560+i]=std::uint8_t(flag>>(8*i));next.backup_known.set(0x560+i);}
    next.last_sequence=call.sequence;
    ProgressBackupResult result;result.returned=true;result.bytes_copied=0x580;
    result.source_return=0x42078;result.return_value=flag;result.stores=353;result.sequence=call.sequence;
    // Primary and every typed-observation/key/global field remain unchanged.
    out=next;receipt=result;return true;
}
}
