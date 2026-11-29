#include "audio_bank_data.h"
#include <cstring>
#include <limits>
#include <new>
namespace hp1native {
namespace {
bool fail(std::string& e,const char* s){e=s;return false;}
std::uint32_t u32(const std::uint8_t* b){return std::uint32_t(b[0])|(std::uint32_t(b[1])<<8)|(std::uint32_t(b[2])<<16)|(std::uint32_t(b[3])<<24);}
struct Cursor {
    const std::vector<std::uint8_t>& bytes;std::size_t pos=0;
    bool span(std::uint64_t size){return pos<=bytes.size()&&size<=bytes.size()-pos;}
    bool word(std::uint32_t& v,std::string& e){if(!span(4))return fail(e,"XSPS required source word truncated");v=u32(bytes.data()+pos);return true;}
    bool skip(std::uint64_t size,std::string& e){if(!span(size))return fail(e,"XSPS source extent exceeds declared read");pos+=std::size_t(size);return true;}
};
bool table(Cursor& c,std::uint32_t count,AudioSampleBankLayout& bank,std::string& e){
    const auto size=std::uint64_t(count)*20;
    if(!c.span(size))return fail(e,"XSPS sample20 count exceeds declared table read");
    bank.table={std::uint32_t(c.pos),std::uint32_t(size)};bank.count=count;
    bank.descriptors.resize(count);for(std::uint32_t i=0;i<count;++i)std::memcpy(bank.descriptors[i].data(),c.bytes.data()+c.pos+20u*i,20);
    return true;
}
bool samples(Cursor& c,std::uint32_t index,bool requested,AudioSampleBankLayout& bank,std::string& e){
    std::uint32_t size=0;if(!c.word(size,e)||!c.skip(4,e))return false;
    if(!c.span(size))return fail(e,"XSPS declared sample bytes exceed chunk");
    bank.index=index;bank.source_upload_called=requested;bank.declared_bytes=size;
    bank.samples={std::uint32_t(c.pos),size};bank.rounded_bytes=(size+63u)&0xFFFFFFC0u;
    bank.rounded_read_extent_available=c.span(bank.rounded_bytes);
    // Cursor remains at sample start: sourceS5 rewind is this pointer for
    // first bank, and secondbank advancement is conditional flags&1.
    return true;
}
}
bool parse_audio_bank_layout(const std::uint8_t* bytes,std::size_t size,AudioBankLayout& out,std::string& e){
    e.clear();if(!bytes||size<4||size>std::numeric_limits<std::uint32_t>::max())return fail(e,"Audio bank WAD input extent unavailable");
    try{AudioBankLayout n;std::size_t pos=4;
        constexpr std::array<const char*,7> tags{{"XSPT","XSPS","FINU","XSPL","XSPD","TROP"," DNE"}};
        for(unsigned section=0;section<tags.size();++section){
            if(pos>size||size-pos<8||std::memcmp(bytes+pos,tags[section],4))return fail(e,"Audio bank selected WAD section chain invalid");
            const auto length=u32(bytes+pos+4);pos+=8;
            if(length>size-pos)return fail(e,"Audio bank WAD declared section truncated");
            if(section==1){n.wad_payload_offset=std::uint32_t(pos);n.declared_chunk_bytes=length;n.declared_chunk.assign(bytes+pos,bytes+pos+length);}
            pos+=length;
        }
        if(pos!=size)return fail(e,"Audio bank WAD trailing data");
        Cursor c{n.declared_chunk};std::uint32_t count=0;
        if(!c.word(n.flags,e)||!c.skip(4,e)||!c.word(count,e)||!c.skip(4,e))return false;
        if(!table(c,count,n.banks[0],e)||!c.skip(std::uint64_t(count)*20,e))return false;
        if(n.flags&1u){std::uint32_t raw_extent=0;
            if(!c.word(raw_extent,e)||!c.skip(4,e))return false;
            const auto saved=c.pos;
            // Exact MULTU CCCCCCCD/MFHI/SRL4 branch at17F98..17FA8.
            const auto second_count=(n.flags&0x10u)?std::uint32_t((std::uint64_t(raw_extent)*0xCCCCCCCDu)>>36):raw_extent;
            if(!table(c,second_count,n.banks[1],e)||!c.skip(raw_extent,e))return false;
            n.banks[1].table.offset=std::uint32_t(saved);
            if((n.flags&2u)&&!c.skip(4,e))return false;
        }
        if(n.flags&8u){
            if(!c.word(n.auxiliary_count,e)||!c.skip(4,e))return false;
            if(n.auxiliary_count){std::uint32_t extent=0;if(!c.word(extent,e))return false;
                n.auxiliary={std::uint32_t(c.pos),extent+4u};
                if(std::uint64_t(extent)+4u>std::numeric_limits<std::uint32_t>::max()||!c.skip(std::uint64_t(extent)+4u,e))return fail(e,"XSPS auxiliary extent overflow/truncation");
            }
        }
        if(n.flags&4u){
            if(!c.word(n.directory_count,e))return false;
            if(n.directory_count){const auto length=8u+std::uint64_t(n.directory_count)*16u;
                if(length>std::numeric_limits<std::uint32_t>::max())return fail(e,"XSPS directory extent overflow");
                n.directory={std::uint32_t(c.pos),std::uint32_t(length)};if(!c.skip(length,e))return false;
            } // Source zero-directory branch does NOT advance this word.
        }
        if(!samples(c,1,count!=0,n.banks[0],e))return false;
        n.rewind_relative_offset=std::uint32_t(c.pos); // Actual18078 S5=S1.
        if(n.flags&1u){if(!c.skip(n.banks[0].declared_bytes,e)||!samples(c,2,true,n.banks[1],e))return false;}
        out=std::move(n);return true;
    }catch(const std::bad_alloc&){return fail(e,"Audio bank layout allocation refused");}
}
}
