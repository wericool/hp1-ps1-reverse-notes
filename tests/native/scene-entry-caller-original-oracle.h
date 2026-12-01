#include <functional>
#include "actor_instances.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <tuple>
using namespace hp1native;
static std::uint64_t arenaOracleChecks=0,original_instructions=0;
static void require(bool ok,const char* message){++arenaOracleChecks;if(!ok)throw std::runtime_error(message);}
static std::int32_t signed_word(std::uint32_t bits){std::int32_t out;std::memcpy(&out,&bits,4);return out;}
static std::int16_t signed_half(std::uint32_t bits){const auto low=std::uint16_t(bits);std::int16_t out;std::memcpy(&out,&low,2);return out;}
static std::uint32_t shift_right(std::uint32_t value,unsigned count){if(!count)return value;return(value>>count)|((value&0x80000000u)?(~std::uint32_t(0)<<(32-count)):0u);}
// Test-only finite original scheduler and callback scalar leaves. No runtime emulator.
struct RefillSdkObservation {std::uint32_t target=0,source=0,length=0,address_return=0,size_return=0;};
struct SceneEntryCallerOriginal {
    bool admit_shutdown_sdk=false;
    std::vector<std::array<std::uint32_t,4>> shutdown_sdk_calls;
    std::vector<std::pair<std::uint32_t,std::uint16_t>> actual_native_envelopes;std::size_t actual_native_envelope_reads=0;bool require_actual_native_envelopes=false;
    unsigned native_status_queries=0,native_pause_commands=0;bool admit_native_disc=false;const std::vector<std::uint8_t>* native_image=nullptr;std::uint32_t native_sector=0;unsigned sector_data_calls=0,disc_sdk_calls=0;
    bool admit_disc=false;std::vector<std::array<std::uint32_t,4>> disc_calls;
    bool admit_fade_draw=false;unsigned fade_draw_calls=0;std::uint32_t fade_draw_phase=0;
    std::vector<std::uint8_t> initial,ram;
    std::array<std::uint32_t,32> r{};
    std::array<std::uint32_t,32> cop2{},cop2control{};
    std::uint32_t lo=0,hi=0,pc=0;
    std::uint32_t fixture_base=0,fixture_bytes=0;
    std::vector<std::pair<std::uint32_t,unsigned>> write_ranges;
    std::vector<std::tuple<std::uint32_t,unsigned,std::uint32_t>> write_events;
    std::vector<std::uint32_t> write_pcs;
    unsigned allocation_calls=0;bool stop_null_context_write=true; bool admit_c0_seam=false;unsigned c0_calls=0;std::int32_t post_c0_x=0;
    bool admit_book_files=false;unsigned book_file_calls=0;
    explicit SceneEntryCallerOriginal(const std::filesystem::path& path):initial(2*1024*1024) {
        std::ifstream file(path,std::ios::binary|std::ios::ate);
        require(bool(file),"Original executable open");const auto count=file.tellg();
        require(count>=0x800&&count<=0x180000,"Original executable extent");
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(count));file.seekg(0);
        file.read(reinterpret_cast<char*>(bytes.data()),count);
        require(bool(file)&&std::memcmp(bytes.data(),"PS-X EXE",8)==0,"Original executable read");
        std::copy(bytes.begin()+0x800,bytes.end(),initial.begin()+0x10000);
    }
    std::uint32_t address(std::uint32_t virtual_address,unsigned bytes) const {
        const auto physical=virtual_address&0x1FFFFFFFu;
        if(physical>ram.size()||bytes>ram.size()-physical)
            throw std::runtime_error("Original continuation fixture RAM extent");
        return physical;
    }
    std::uint32_t read(std::uint32_t at,unsigned bytes=4) const {
        at=address(at,bytes);std::uint32_t value=0;
        for(unsigned i=0;i<bytes;++i)value|=std::uint32_t(ram[at+i])<<(i*8);
        return value;
    }
    void write(std::uint32_t at,std::uint32_t value,unsigned bytes=4) {
        at=address(at,bytes);write_ranges.push_back({at,bytes});write_events.emplace_back(at,bytes,value);write_pcs.push_back(pc);for(unsigned i=0;i<bytes;++i)ram[at+i]=std::uint8_t(value>>(i*8));
    }
    void reset(const ActorInstancePose& pose) {
        ram=initial;r.fill(0);lo=hi=0;
        write(0x78A28,0x1C0000);
        for(unsigned i=0;i<3;++i) {
            write(0x1C0024+i*4,std::uint32_t(pose.angles_q12[i]));
            write(0x1C0034+i*4,std::uint32_t(pose.position[i]));
        }
        r[29]=0x1FF000;
    }
    bool admit_sound_distance=false;std::uint32_t sound_distance=0;
    bool execute_refill_sdk_controls=false;std::uint32_t sdk_address_return_pc=0,sdk_size_return_pc=0,sdk_address_expected=0,sdk_size_expected=0;
    bool admit_refill=false;std::vector<std::array<std::uint32_t,5>> refill_calls;
    std::vector<std::uint32_t> refill_returns;std::vector<RefillSdkObservation> refill_sdk;unsigned refill_sdk_at=0;
    std::vector<std::pair<std::uint32_t,std::uint32_t>> extra_spans; // r604: spans of the newly ported handlers
    std::vector<std::uint32_t> leaf_stubs;unsigned leaf_stub_calls=0;std::vector<std::array<std::uint32_t,8>> leaf_stub_args; std::vector<std::uint32_t> leaf_stub_sp24; /* r607 item 88: [sp+24] per stub call */ // r607: named presentation leaves returned immediately (counted); {pc,a0,a1,a2,a3,[sp+16],[sp+20],ra}
    std::vector<std::pair<std::uint32_t,std::uint32_t>> leaf_stub_returns; // r607: optional v0 per stubbed leaf pc
    std::uint32_t leaf_stub_sequence_pc=0;std::vector<std::uint32_t> leaf_stub_sequence;std::size_t leaf_stub_sequence_at=0; // r607 item 84: successive v0 of one stubbed leaf (rand)
    std::vector<unsigned> child_targets;std::function<void(SceneEntryCallerOriginal&)> child_observer;
    bool source_pc(std::uint32_t at) const {
        for(const auto& span:extra_spans)if(at>=span.first&&at<span.second)return true;
        return (at>=0x2879c&&at<0x28804)||(at>=0x28760&&at<0x28778)||(at>=0x2a2c8&&at<0x2a34c)||(at>=0x2a518&&at<0x2a538)||(at>=0x4c744&&at<0x4c770)||(at>=0x4c2cc&&at<0x4c2fc)||(at>=0x5fbb8&&at<0x5fbc4)||(at>=0x377c8&&at<0x377f4)||(at>=0x339f8&&at<0x33ae0)||(at>=0x376bc&&at<0x377c8)||(at>=0x4bba0&&at<0x4bcd4)||(at>=0x4bcd4&&at<0x4bd44)||(at>=0x4bc5c&&at<0x4bc64)||(at>=0x4becc&&at<0x4beec)||(at>=0x4724c&&at<0x4727c)||(at>=0x4bf7c&&at<0x4c044)||(at>=0x4d7cc&&at<0x4d970)||(at>=0x4bd44&&at<0x4be68)||(at>=0x47860&&at<0x479c4)||(at>=0x477b4&&at<0x477dc)||(at>=0x4b56c&&at<0x4b784)||(at>=0x47134&&at<0x47148)||(at>=0x47148&&at<0x4724c)||(at>=0x4bc00&&at<0x4bc54)||(at>=0x4b448&&at<0x4b4d8)||(at>=0x4b2bc&&at<0x4b448)||(at>=0x4b1a8&&at<0x4b2bc)||(at>=0x4774c&&at<0x477b4)||(at>=0x4cdd0&&at<0x4ce6c)||(at>=0x3879c&&at<0x38924)||(at>=0x40260&&at<0x402b4)||(at>=0x3a774&&at<0x3a81c)||(at>=0x3dde4&&at<0x3de10)||(at>=0x3d884&&at<0x3d960)||(at>=0x3de10&&at<0x3de54)||(at>=0x3dda0&&at<0x3dde4)||(at>=0x3cb28&&at<0x3cb38)||(at>=0x55ea4&&at<0x55ed4)||(at>=0x40e0c&&at<0x40e44)||(at>=0x397bc&&at<0x39834)||(at>=0x3e1c8&&at<0x3e230)||(at>=0x3d98c&&at<0x3d9a0)||(at>=0x41c90&&at<0x41e6c)||(at>=0x3dff8&&at<0x3e024)||(at>=0x3d600&&at<0x3d614)||(at>=0x3d524&&at<0x3d534)||(at>=0x3c718&&at<0x3c720)||(at>=0x3a5dc&&at<0x3a608)||(at>=0x3cb98&&at<0x3cc8c)||(at>=0x39a78&&at<0x39a90)||(at>=0x41ac8&&at<0x41c90)||(at>=0x3d704&&at<0x3d718)||(at>=0x3cb48&&at<0x3cb58)||(at>=0x394a0&&at<0x394b4)||(at>=0x14ca8&&at<0x15114)||(at>=0x3d404&&at<0x3d424)||(at>=0x3dbfc&&at<0x3dc0c)||(at>=0x3eb74&&at<0x3eba0)||(at>=0x41a24&&at<0x41ac8)||(at>=0x3debc&&at<0x3df00)||(at>=0x3c620&&at<0x3c628)||(at>=0x3c760&&at<0x3c768)||(at>=0x3f058&&at<0x3f0c8)||(at>=0x3d5e0&&at<0x3d5f0)||(at>=0x40da0&&at<0x40dcc)||(at>=0x3de94&&at<0x3debc)||(at>=0x3cb38&&at<0x3cb48)||(at>=0x3dc44&&at<0x3dc60)||(at>=0x4009c&&at<0x401e4)||(at>=0x142c4&&at<0x1437c)||(at>=0x144a0&&at<0x145f4)||(at>=0x14c10&&at<0x14ca8)||(at>=0x5e2e4&&at<0x5e368)||(at>=0x10780&&at<0x10794)||(at>=0x107d4&&at<0x10804)||(at>=0x3bf24&&at<0x3bf34)||(at>=0x240d4&&at<0x241c4)||(at>=0x276f0&&at<0x2774c)||(at>=0x4d210&&at<0x4d69c)||(at>=0x4c2fc&&at<0x4c458)||(at>=0x13a64&&at<0x13ab8)||(at>=0x4f8fc&&at<0x4fd2c)||(at>=0x276ac&&at<0x276e0)||(at>=0x38df4&&at<0x38ed8)||(at>=0x34eb0&&at<0x3515c)||(at>=0x3515c&&at<0x3534c)||(at>=0x34de0&&at<0x34e64)||(at>=0x4dae4&&at<0x4db38)||(at>=0x4275c&&at<0x42858)||(at>=0x3be5c&&at<0x3bee8)||(at>=0x3c618&&at<0x3c628)||(at>=0x41014&&at<0x4107c)||(at>=0x3ffb0&&at<0x3ffd8)||(at>=0x3b8b4&&at<0x3b9a0)||(at>=0x3b9e8&&at<0x3ba2c)||(at>=0x3e0ac&&at<0x3e0d8)||(at>=0x3cd48&&at<0x3cd78)||(at>=0x44108&&at<0x443a8)||(at>=0x440e0&&at<0x44108)||(at>=0x44ab8&&at<0x44bb4)||(at>=0x451cc&&at<0x45208)||(at>=0x42cfc&&at<0x42d30)||(at>=0x42e44&&at<0x434d0)||(at>=0x3ba40&&at<0x3ba60)||(at>=0x3ba78&&at<0x3baa0)||(at>=0x3a470&&at<0x3a50c)||(at>=0x52f44&&at<0x52fa8)||(at>=0x3db90&&at<0x3dbcc)||(at>=0x3f994&&at<0x3fa18)||(at>=0x37b04&&at<0x37b34)||(at>=0x3f938&&at<0x3f994)||(at>=0x3d828&&at<0x3d884)||(at>=0x37fac&&at<0x37ff4)||(at>=0x3b0c8&&at<0x3b128)||(at>=0x5d734&&at<0x5d8a8)||(at>=0x3b1bc&&at<0x3b22c)||(at>=0x453c4&&at<0x45424)||(at>=0x5fd58&&at<0x5fd80)||(at>=0x5da54&&at<0x5dae8)||(at>=0x3ed54&&at<0x3ed88)||(at>=0x3cd18&&at<0x3cd2c)||(at>=0x3fa18&&at<0x3fa7c)||(at>=0x3ca54&&at<0x3ca64)||(at>=0x3c9c0&&at<0x3c9f0)||(at>=0x3d484&&at<0x3d498)||(at>=0x3c604&&at<0x3c618)||(at>=0x3c670&&at<0x3c688)||(at>=0x3c794&&at<0x3c7a8)||(at>=0x3bb84&&at<0x3bbbc)||(at>=0x398d8&&at<0x39924)||(at>=0x38554&&at<0x38598)||(at>=0x3b658&&at<0x3b68c)||(at>=0x3e8d4&&at<0x3e8f4)||(at>=0x40e44&&at<0x40ec8)||(at>=0x43220&&at<0x434d0)||(at>=0x3cd2c&&at<0x3cd48)||(at>=0x3dbfc&&at<0x3dc10)||(at>=0x3d884&&at<0x3d960)||(at>=0x3dc60&&at<0x3dc84)||(at>=0x3ec38&&at<0x3ec80)||(at>=0x3c560&&at<0x3c5cc)||(at>=0x3c8e0&&at<0x3c8f0)||(at>=0x3df44&&at<0x3df70)||(at>=0x3c8f0&&at<0x3c9c0)||(at>=0x3db04&&at<0x3db10)||(at>=0x3dc3c&&at<0x3dc60)||(at>=0x4ed5c&&at<0x4eee4)||(at>=0x4ef3c&&at<0x4ef94)||(at>=0x4e77c&&at<0x4e868)||(at>=0x4eee4&&at<0x4ef3c)||(at>=0x4e748&&at<0x4e77c)||(at>=0x4f174&&at<0x4f1a8)||(at>=0x4ea5c&&at<0x4ea68)||(at>=0x4f140&&at<0x4f174)||(at>=0x4ea28&&at<0x4ea5c)||(at>=0x4f10c&&at<0x4f140)||(at>=0x4ea18&&at<0x4ea28)||(at>=0x4efec&&at<0x4f04c)||(at>=0x4e8bc&&at<0x4e8f0)||(at>=0x4ebac&&at<0x4ebe0)||(at>=0x4e63c&&at<0x4e684)||(at>=0x3e788&&at<0x3e79c)||(at>=0x3bef0&&at<0x3bf00)||(at>=0x3bf60&&at<0x3bf78)||(at>=0x3e4cc&&at<0x3e558)||(at>=0x3e5d0&&at<0x3e5f8)||(at>=0x3bf08&&at<0x3bf24)||(at>=0x3e458&&at<0x3e4cc)||(at>=0x3e5a8&&at<0x3e5d0)||(at>=0x3b624&&at<0x3b658)||(at>=0x13e0c&&at<0x140f0)||(at>=0x34528&&at<0x3466c)||(at>=0x346b0&&at<0x34d24)||(at>=0x3e230&&at<0x3e2ac)||(at>=0x3e314&&at<0x3e380)||(at>=0x35e34&&at<0x36a60)||(at>=0x45b64&&at<0x45bd0)||(at>=0x5faa8&&at<0x5fab4)||(at>=0x5b2d0&&at<0x5b2f4)||(at>=0x36ec4&&at<0x36fa4)||(at>=0x35e2c&&at<0x35e34)||(at>=0x3534c&&at<0x358bc)||(at>=0x358bc&&at<0x35cd0)||(at>=0x35cd0&&at<0x35d4c)||(at>=0x34e64&&at<0x34eb0)||(at>=0x4255c&&at<0x4257c)||(at>=0x3e7b0&&at<0x3e7ec)||(at>=0x309bc&&at<0x30a98)||(at>=0x3af9c&&at<0x3b00c)||(at>=0x3efa8&&at<0x3efc8)||
          (at>=0x3adb4&&at<0x3add8)||(at>=0x3e85c&&at<0x3e880)||(at>=0x40fa4&&at<0x40fdc)||(at>=0x40418&&at<0x40470)||(at>=0x5fd48&&at<0x5fd54)||(at>=0x55d44&&at<0x55d6c)||(at>=0x40368&&at<=0x40394)||(at>=0x402B4&&at<=0x40300)||(at>=0x42858&&at<0x42A48)||(at>=0x4D970&&at<0x4D9D0)||(at>=0x4DA58&&at<0x4DAB4)||
          (at>=0x4DB38&&at<0x4DBC8)||(at>=0x4E5DC&&at<0x4EB6C)||(at>=0x4D0EC&&at<0x4D210)||
          (at>=0x4EBE0&&at<0x4ECDC)||(at>=0x4ED5C&&at<0x4EEE4)||(at>=0x618E8&&at<0x61924)||
          (at>=0x5FBC8&&at<0x5FBD4);
    }
    void call(std::uint32_t entry,std::uint32_t stop=0,bool preserve_return=false) {
        constexpr std::uint32_t returned=0xF0000000u;
        pc=entry;if(!preserve_return)r[31]=returned;std::uint32_t delayed=0;bool has_delay=false;
        for(unsigned steps=0;steps<100000;++steps) {
            if(child_observer&&std::find(child_targets.begin(),child_targets.end(),pc)!=child_targets.end())child_observer(*this);
            if(admit_shutdown_sdk&&(pc==0x60388||pc==0x604c8||pc==0x60a88||pc==0x608a8||pc==0x5b5f8||pc==0x60508||pc==0x5fe58||pc==0x60358||pc==0x60b48||pc==0x60b78||pc==0x60ca8)){
                shutdown_sdk_calls.push_back({r[31]-8,pc,r[4],r[5]});r[2]=0;pc=r[31];continue;
            }
            if(sdk_address_return_pc&&pc==sdk_address_return_pc){require(r[2]==sdk_address_expected,"original SDK address return equals actual typed receipt");sdk_address_return_pc=0;}
            if(sdk_size_return_pc&&pc==sdk_size_return_pc){require(r[2]==sdk_size_expected,"original SDK length return equals actual typed receipt");sdk_size_return_pc=0;}

            if(admit_native_disc&&(pc==0x5b518||pc==0x60a68||pc==0x5ce94||pc==0x60338||pc==0x5b2b0||pc==0x5cd58||pc==0x5fd88)){
                ++disc_sdk_calls;
                if(pc==0x5fd88)++native_status_queries;
                if(pc==0x5cd58){require((r[4]==1||r[4]==9)&&r[5]==0&&r[6]==0,"source46FE8 native-file poll/stop args");if(r[4]==9)++native_pause_commands;}
                if(pc==0x60338)require(r[4]==1&&r[5]==0,"native file branch source60338 args");
                if(pc==0x5ce94)require(r[4]==2||r[4]==6||r[4]==9,"source native-file CD command boundary");
                r[2]=0;pc=r[31];continue; // Unused SDK returns;60338=0 is EXPLICIT native-file policy.
            }
            if(admit_native_disc&&pc==0x5c0e8){
                ++disc_sdk_calls;require(native_image&&std::uint64_t(native_sector)*2048+2048<=native_image->size(),"real retained WAD sector data");
                if(r[5]==3){const auto a=native_sector+150;const auto bcd=[](std::uint32_t n){return ((n/10)<<4)+(n%10);};write(r[4],bcd(a/4500),1);write(r[4]+1,bcd((a/75)%60),1);write(r[4]+2,bcd(a%75),1);}
                else{require(r[5]==512,"actual source2048-byte sector copy");for(unsigned n=0;n<2048;++n)write(r[4]+n,native_image->at(std::size_t(native_sector)*2048+n),1);++sector_data_calls;}
                r[2]=0;pc=r[31];continue;
            }
            if(admit_disc&&pc==0x47694)disc_calls.push_back({r[4],r[5],r[6],r[7]});
            if(admit_refill&&pc==0x46e14)refill_calls.push_back({r[4],r[5],r[6],r[7],read(r[29]+16)});
            if(admit_refill&&pc==0x46ef0)refill_returns.push_back(r[2]);
            if(admit_refill&&(pc==0x5fda8||pc==0x60ab8)){
                require(!has_delay&&refill_sdk_at<refill_sdk.size(),"Explicit refill SDK observation unavailable");const auto& sdk=refill_sdk[refill_sdk_at];
                if(pc==0x5fda8){require(r[4]==sdk.target,"Original SDK address matches actual native target");if(execute_refill_sdk_controls){sdk_address_return_pc=r[31];sdk_address_expected=sdk.address_return;}else r[2]=sdk.address_return;}
                else{require(r[4]==sdk.source&&r[5]==sdk.length,"Original SDK source/rounded size matches actual native transfer");if(execute_refill_sdk_controls){sdk_size_return_pc=r[31];sdk_size_expected=sdk.size_return;}else r[2]=sdk.size_return;++refill_sdk_at;}
                if(!execute_refill_sdk_controls){pc=r[31];continue;}
            }

            if(pc==0x5b808){
                std::string format,value;for(unsigned i=0;i<64;++i){const auto c=read(r[5]+i,1);if(!c)break;format.push_back(char(c));}
                const auto pointer=format=="%s"?r[6]:r[5];for(unsigned i=0;i<64;++i){const auto c=read(pointer+i,1);if(!c)break;value.push_back(char(c));}require(value.size()<64,"bounded original sprintf adapter");
                ++leaf_stub_calls;leaf_stub_args.push_back({pc,r[4],r[5],r[6],r[7],read(r[29]+16),read(r[29]+20),r[31]});
                for(unsigned i=0;i<value.size();++i)write(r[4]+i,std::uint8_t(value[i]),1);write(r[4]+unsigned(value.size()),0,1);r[2]=unsigned(value.size());pc=r[31];continue;
            }
            if(!leaf_stubs.empty()&&std::find(leaf_stubs.begin(),leaf_stubs.end(),pc)!=leaf_stubs.end()){++leaf_stub_calls;leaf_stub_args.push_back({pc,r[4],r[5],r[6],r[7],read(r[29]+16),read(r[29]+20),r[31]});leaf_stub_sp24.push_back(read(r[29]+24));
                for(const auto& v:leaf_stub_returns){if(v.first==pc)r[2]=v.second;}if(pc==leaf_stub_sequence_pc&&leaf_stub_sequence_at<leaf_stub_sequence.size())r[2]=leaf_stub_sequence[leaf_stub_sequence_at++];
                pc=r[31];continue;}
            if(pc==0x284f4&&admit_fade_draw){++fade_draw_calls;fade_draw_phase=read(r[28]+0xbdc);pc=r[31];continue;}
            if(pc==0x14208&&admit_book_files){
                require(!has_delay&&r[4]==1&&read(0x78ea8)==0,"Book native file adapter exactchapter0/mode1");
                ++book_file_calls;pc=r[31];continue;
            }
            if(pc==0x4cf7c&&admit_sound_distance){
                require(!has_delay&&r[6]==0,"Explicit source3879C distance output seam");
                write(r[5],sound_distance);pc=r[31];continue;
            }
            if(stop&&pc==stop) {require(!has_delay,"Original prefix stop after completed delay");return;}
            if(pc==returned) {require(!has_delay,"Original return delay completed");return;}
            if(pc==0x42858){++allocation_calls;} if(pc==0x344D8&&r[2]==0&&stop_null_context_write)throw std::runtime_error("ORIGINAL allocationNULL followed by invalidcontext SW0"); if(pc==0x39934){
                if(!admit_c0_seam)throw std::runtime_error("MANDATORY originalC0 seam at source260");
                require(read(0x1C0034)==100477&&read(0x1C0038)==512&&read(0x1C003C)==8887,"original F6 C0 probe");
                require(read(0x1C0028)==13*4096&&read(0x1C0040)==0x6000,"F6 original yaw/position padding");
                ++c0_calls;write(0x1C0034,std::uint32_t(post_c0_x));pc=r[31];continue;
            }
            if(pc==0x107D4&&!admit_book_files){require(r[4]==read(0x1E0000)*4,"Explicit constructor allocation byte request");r[2]=read(0x1E0004);pc=r[31];continue;}
            if(pc==0xA0&&r[9]==0x2a){
                const auto dst=r[4]&0x1fffffffu,src=r[5]&0x1fffffffu,count=r[6];
                require(fixture_base&&src>=fixture_base&&dst>=fixture_base&&std::uint64_t(src)+count<=std::uint64_t(fixture_base)+fixture_bytes&&std::uint64_t(dst)+count<=std::uint64_t(fixture_base)+fixture_bytes,"Explicit owned BIOS copy seam bounds");
                require(src==dst||std::uint64_t(src)+count<=dst||std::uint64_t(dst)+count<=src,"Copy seam overlap not admitted");
                for(unsigned i=0;i<count;++i)write(dst+i,read(src+i,1),1);
                r[2]=r[4];pc=r[31];continue;
            }
            if(pc==0xA0) {
                require(r[9]==0x2B&&fixture_base&&(r[4]&0x1FFFFFFFu)>=fixture_base&&r[5]==0&&std::uint64_t(r[4]&0x1FFFFFFFu)+r[6]<=std::uint64_t(fixture_base)+fixture_bytes,"Explicit allocation and variable payload BIOS memset seam");
                for(unsigned i=0;i<r[6];++i)write(r[4]+i,0,1);
                r[2]=r[4];pc=r[31];continue;
            }
            if(!source_pc(pc))throw std::runtime_error("Original continuation unknown call "+std::to_string(pc)+" source="+std::to_string(read(0x1C0000)-0x180000)+" local4="+std::to_string(read(0x190010))+" local5="+std::to_string(read(0x190014))+" local6="+std::to_string(read(0x190018)));
            const auto instruction=read(pc),op=instruction>>26;
            const auto rs=(instruction>>21)&31,rt=(instruction>>16)&31,rd=(instruction>>11)&31;
            const auto sh=(instruction>>6)&31,funct=instruction&63;
            const auto immediate=std::uint32_t(std::int32_t(signed_half(instruction)));
            const auto old_delayed=delayed;const bool was_delay=has_delay;
            std::uint32_t next=pc+4;has_delay=false;
            const auto branch=[&](std::uint32_t target){
                if(was_delay)throw std::runtime_error("Branch in source delay slot");
                has_delay=true;delayed=target;
            };
            switch(op) {
            case 0:
                switch(funct) {
                case 0:r[rd]=r[rt]<<sh;break;
                case 2:r[rd]=r[rt]>>sh;break;
                case 3:r[rd]=shift_right(r[rt],sh);break;
                case 4:r[rd]=r[rt]<<(r[rs]&31);break;
                case 6:r[rd]=r[rt]>>(r[rs]&31);break;
                case 7:r[rd]=shift_right(r[rt],r[rs]&31);break;
                case 8:branch(r[rs]);break;case 9:{const auto target=r[rs];r[rd]=pc+8;branch(target);break;}
                case 0x10:r[rd]=hi;break;
                case 0x12:r[rd]=lo;break;
                case 0x18:{const auto product=std::int64_t(signed_word(r[rs]))*signed_word(r[rt]);
                    lo=std::uint32_t(product);hi=std::uint32_t(std::uint64_t(product)>>32);break;}
                case 0x1A:{auto a=std::int64_t(signed_word(r[rs])),b=std::int64_t(signed_word(r[rt]));if(!b)throw std::runtime_error("DIVzero outside fixture");lo=std::uint32_t(a/b);hi=std::uint32_t(a%b);break;}
                case 0x1B:{if(!r[rt])throw std::runtime_error("DIVU zero outside fixture");lo=r[rs]/r[rt];hi=r[rs]%r[rt];break;}
                case 0x19:{const auto product=std::uint64_t(r[rs])*r[rt];lo=std::uint32_t(product);hi=std::uint32_t(product>>32);break;}
                case 0x20:case 0x21:r[rd]=r[rs]+r[rt];break;
                case 0x22:case 0x23:r[rd]=r[rs]-r[rt];break;
                case 0x24:r[rd]=r[rs]&r[rt];break;
                case 0x25:r[rd]=r[rs]|r[rt];break;
                case 0x26:r[rd]=r[rs]^r[rt];break;
                case 0x27:r[rd]=~(r[rs]|r[rt]);break;
                case 0x2A:r[rd]=signed_word(r[rs])<signed_word(r[rt]);break;
                case 0x2B:r[rd]=r[rs]<r[rt];break;
                default:throw std::runtime_error("Original continuation SPECIAL "+std::to_string(funct));
                } break;
            case 1:
                if(rt>1)throw std::runtime_error("Original REGIMM selector");
                branch(((signed_word(r[rs])>=0)==bool(rt))?pc+4+(immediate<<2):pc+8);break;
            case 2:branch(((pc+4)&0xF0000000u)|((instruction&0x03FFFFFFu)<<2));break;
            case 3:r[31]=pc+8;branch(((pc+4)&0xF0000000u)|((instruction&0x03FFFFFFu)<<2));break;
            case 4:branch(r[rs]==r[rt]?pc+4+(immediate<<2):pc+8);break;
            case 5:branch(r[rs]!=r[rt]?pc+4+(immediate<<2):pc+8);break;
            case 6:branch(signed_word(r[rs])<=0?pc+4+(immediate<<2):pc+8);break;
            case 7:branch(signed_word(r[rs])>0?pc+4+immediate*4:pc+8);break;
            case 8:case 9:r[rt]=r[rs]+immediate;break;
            case 10:r[rt]=signed_word(r[rs])<signed_word(immediate);break; case 11:r[rt]=r[rs]<immediate;break;
            case 12:r[rt]=r[rs]&(instruction&65535);break;
            case 13:r[rt]=r[rs]|(instruction&65535);break;
            case 14:r[rt]=r[rs]^(instruction&65535);break;
            case 15:r[rt]=(instruction&65535)<<16;break;
            case 0x32:cop2[rt]=std::uint32_t(std::int32_t(signed_half(read(r[rs]+immediate))));break;
            case 0x3A:write(r[rs]+immediate,cop2[rt]);break;
            case 0x12:if(rs==2){r[rt]=cop2control[rd];break;} if(rs==0){r[rt]=cop2[rd];break;} if(rs==4){cop2[rd]=r[rt];
                if(rd==30){auto bits=(r[rt]&0x80000000u)?~r[rt]:r[rt];unsigned leading=0;if(!bits)leading=32;else for(;!(bits&0x80000000u);bits<<=1)++leading;cop2[31]=leading;}break;} if(rs==6){cop2control[rd]=r[rt];break;} if(instruction==0x4A498012){ /* r607 item 86: MVMVA sf=1 mx=R v=IR cv=TR (16588) */std::array<std::int32_t,3> input{};for(unsigned j=0;j<3;++j)input[j]=signed_half(cop2[9+j]);for(unsigned row=0;row<3;++row){std::int64_t sum=std::int64_t(std::int32_t(cop2control[5+row]))*4096;for(unsigned col=0;col<3;++col){const auto n=3*row+col;sum+=std::int64_t(signed_half(cop2control[n/2]>>(16*(n%2))))*input[col];}const auto value=sum>>12;cop2[25+row]=std::uint32_t(value);cop2[9+row]=std::uint32_t(std::max<std::int64_t>(-32768,std::min<std::int64_t>(32767,value)));}break;} if(instruction==0x4A49E012||instruction==0x4A41E012){std::array<std::int32_t,3> input{};for(unsigned j=0;j<3;++j)input[j]=signed_half(cop2[9+j]);for(unsigned row=0;row<3;++row){std::int64_t sum=0;for(unsigned col=0;col<3;++col){const auto n=3*row+col;sum+=std::int64_t(signed_half(cop2control[n/2]>>(16*(n%2))))*input[col];}const auto value=instruction==0x4A41E012?sum:(sum>=0?sum/4096:-((-sum+4095)/4096)); /* r607: MVMVA sf=0 as in motion3d-matrix-source-oracle */cop2[25+row]=std::uint32_t(value);cop2[9+row]=std::uint32_t(std::max<std::int64_t>(-32768,std::min<std::int64_t>(32767,value)));}break;} if(instruction!=0x4AA00428&&instruction!=0x4AA80428)throw std::runtime_error("UnknownGTE outside boundedSQR");
                for(unsigned i=0;i<3;++i){auto v=std::int64_t(signed_word(cop2[9+i]));const auto product=v*v;cop2[25+i]=std::uint32_t(instruction==0x4AA80428?(product>>12):product);}break; // sf=1: MAC=(IR*IR)>>12 (psx-spx SQR)
            case 0x20:{const auto b=read(r[rs]+immediate,1);r[rt]=(b&128)?(b|0xffffff00u):b;break;} case 0x24:r[rt]=read(r[rs]+immediate,1);break;
            case 0x21:r[rt]=std::uint32_t(std::int32_t(signed_half(read(r[rs]+immediate,2))));break;
            case 0x23:r[rt]=read(r[rs]+immediate);break;
            case 0x25:{const auto at=r[rs]+immediate;
                if(pc==0x60898&&(require_actual_native_envelopes||!actual_native_envelopes.empty())){
                    require(actual_native_envelope_reads<actual_native_envelopes.size(),"original extra native envelope read");
                    const auto observation=actual_native_envelopes[actual_native_envelope_reads++];
                    require((at&0x1FFFFFFF)==0x1C0000+observation.first,"original envelope address and actual native observation order");r[rt]=observation.second;
                }else r[rt]=read(at,2);break;}

            case 0x28:write(r[rs]+immediate,r[rt],1);break;
            case 0x29:write(r[rs]+immediate,r[rt],2);break;
            case 0x2B:write(r[rs]+immediate,r[rt]);break;
            // r607: unaligned LWL/LWR/SWL/SWR (little-endian R3000), used e.g. by 0x39688 (ASL 0x136) entry moves.
            case 0x22:case 0x26:case 0x2A:case 0x2E:{
                const auto at=r[rs]+immediate,aligned=at&~3u,shift=at&3u;const auto w=read(aligned);
                if(op==0x22){const std::uint32_t keep[4]{0x00ffffffu,0x0000ffffu,0x000000ffu,0};r[rt]=(r[rt]&keep[shift])|(w<<(24-8*shift));}
                else if(op==0x26){const std::uint32_t keep[4]{0,0xff000000u,0xffff0000u,0xffffff00u};r[rt]=(r[rt]&keep[shift])|(w>>(8*shift));}
                else if(op==0x2A){const std::uint32_t keep[4]{0xffffff00u,0xffff0000u,0xff000000u,0};write(aligned,(w&keep[shift])|(r[rt]>>(24-8*shift)));}
                else{const std::uint32_t keep[4]{0,0x000000ffu,0x0000ffffu,0x00ffffffu};write(aligned,(w&keep[shift])|(r[rt]<<(8*shift)));}
                break;}
            default:throw std::runtime_error("Original continuation opcode "+std::to_string(op));
            }
            r[0]=0;pc=was_delay?old_delayed:next;++original_instructions;
        }
        throw std::runtime_error("Original continuation watchdog");
    }
};


