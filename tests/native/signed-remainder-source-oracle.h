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
struct RemainderOriginal {
    std::vector<std::uint8_t> initial,ram;
    std::array<std::uint32_t,32> r{};
    std::array<std::uint32_t,32> cop2{},cop2control{};
    std::uint32_t lo=0,hi=0,pc=0;
    std::uint32_t fixture_base=0,fixture_bytes=0;
    std::vector<std::pair<std::uint32_t,unsigned>> write_ranges;
    std::vector<std::tuple<std::uint32_t,unsigned,std::uint32_t>> write_events;
    unsigned allocation_calls=0;bool stop_null_context_write=true; bool admit_c0_seam=false;unsigned c0_calls=0;std::int32_t post_c0_x=0;
    bool admit_book_files=false;unsigned book_file_calls=0;
    explicit RemainderOriginal(const std::filesystem::path& path):initial(2*1024*1024) {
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
        at=address(at,bytes);write_ranges.push_back({at,bytes});write_events.emplace_back(at,bytes,value);for(unsigned i=0;i<bytes;++i)ram[at+i]=std::uint8_t(value>>(i*8));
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
    std::array<std::uint32_t,2> native_random_values{};unsigned random_calls=0;
    bool source_pc(std::uint32_t at) const {return at>=0x41f20&&at<0x41f80;}
    void call(std::uint32_t entry,std::uint32_t stop=0) {
        constexpr std::uint32_t returned=0xF0000000u;
        pc=entry;r[31]=returned;std::uint32_t delayed=0;bool has_delay=false;
        for(unsigned steps=0;steps<100000;++steps) {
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
            if(pc==0x5d1d8){require(!has_delay&&random_calls<2,"Explicit native15-bit draw observation seam");r[2]=native_random_values[random_calls++];pc=r[31];continue;}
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
            case 0x12:if(rs==0){r[rt]=cop2[rd];break;} if(rs==4){cop2[rd]=r[rt];
                if(rd==30){auto bits=(r[rt]&0x80000000u)?~r[rt]:r[rt];unsigned leading=0;if(!bits)leading=32;else for(;!(bits&0x80000000u);bits<<=1)++leading;cop2[31]=leading;}break;} if(rs==6){cop2control[rd]=r[rt];break;} if(instruction==0x4A49E012){std::array<std::int32_t,3> input{};for(unsigned j=0;j<3;++j)input[j]=signed_half(cop2[9+j]);for(unsigned row=0;row<3;++row){std::int64_t sum=0;for(unsigned col=0;col<3;++col){const auto n=3*row+col;sum+=std::int64_t(signed_half(cop2control[n/2]>>(16*(n%2))))*input[col];}const auto value=sum>=0?sum/4096:-((-sum+4095)/4096);cop2[25+row]=std::uint32_t(value);cop2[9+row]=std::uint32_t(std::max<std::int64_t>(-32768,std::min<std::int64_t>(32767,value)));}break;} if(instruction!=0x4AA00428)throw std::runtime_error("UnknownGTE outside boundedSQR");
                for(unsigned i=0;i<3;++i){auto v=std::int64_t(signed_word(cop2[9+i]));cop2[25+i]=std::uint32_t(v*v);}break;
            case 0x20:{const auto b=read(r[rs]+immediate,1);r[rt]=(b&128)?(b|0xffffff00u):b;break;} case 0x24:r[rt]=read(r[rs]+immediate,1);break;
            case 0x21:r[rt]=std::uint32_t(std::int32_t(signed_half(read(r[rs]+immediate,2))));break;
            case 0x23:r[rt]=read(r[rs]+immediate);break;
            case 0x25:r[rt]=read(r[rs]+immediate,2);break;
            case 0x28:write(r[rs]+immediate,r[rt],1);break;
            case 0x29:write(r[rs]+immediate,r[rt],2);break;
            case 0x2B:write(r[rs]+immediate,r[rt]);break;
            default:throw std::runtime_error("Original continuation opcode "+std::to_string(op));
            }
            r[0]=0;pc=was_delay?old_delayed:next;++original_instructions;
        }
        throw std::runtime_error("Original continuation watchdog");
    }
};


