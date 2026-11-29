#include "native_texture_words.h"
#include <fstream>
#include <iterator>
#include <new>
namespace hp1native {
struct NativeTextureWordAccess {
    static bool ready(const NativeTextureUploadProfile& p){return p.ready_;}
    static const auto& rectangles(const NativeTextureUploadProfile& p){return p.rectangles_;}
    static auto& state(OwnedNativeTextureWords& p){return p.state_;}
};
namespace {
constexpr std::size_t count=1024*512;
bool fail(std::string& e,const char* message){e=message;return false;}
bool valid(const NativeTextureWordSnapshot& s){return s.allocated&&s.words.size()==count&&s.known.size()==count;}
bool order(const NativeTextureWordSnapshot& s,std::uint64_t generation,std::uint64_t sequence){
    return valid(s)&&generation==s.generation&&sequence&&sequence>s.last_sequence;
}
std::uint16_t half(const std::uint8_t* p){return std::uint16_t(p[0])|std::uint16_t(std::uint16_t(p[1])<<8);}
bool store(NativeTextureWordSnapshot& s,std::size_t at,std::uint16_t value,bool value_known,const NativeTextureWritePolicy& p,std::string& e){
    if(p.protect_high_bit){
        if(!s.known[at]){return fail(e,"Native texture protected destination unknown");}
        if(s.words[at]&0x8000){return true;}
    }
    s.words[at]=std::uint16_t(value|(p.force_high_bit?0x8000:0));s.known[at]=value_known?1:0;return true;
}
}
bool allocate_native_texture_words(std::uint64_t generation,std::uint64_t sequence,
    OwnedNativeTextureWords& out,std::string& error){
    error.clear();const auto& old=out.snapshot();
    if(!generation||generation<=old.generation||!sequence||sequence<=old.last_sequence){return fail(error,"Native texture allocation generation/order unavailable");}
    try{NativeTextureWordSnapshot next;next.allocated=true;next.generation=generation;next.last_sequence=sequence;
        next.words.resize(count);next.known.resize(count);NativeTextureWordAccess::state(out)=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(error,"Native texture allocation refused");}
}
bool prepare_native_texture_upload(const std::filesystem::path& gam,NativeTextureUploadProfile& out,std::string& error){
    error.clear();try{
        std::ifstream f(gam,std::ios::binary);if(!f){return fail(error,"Native texture original Europe source unavailable");}
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
        std::uint64_t hash=14695981039346656037ULL;for(auto b:bytes){hash=(hash^b)*1099511628211ULL;}
        if(bytes.size()!=0x69800||hash!=0x01AC5FBD8197D1C9ULL){return fail(error,"Native texture original Europe source differs");}
        NativeTextureUploadProfile next;
        for(unsigned i=0;i<4;++i){for(unsigned j=0;j<4;++j){next.rectangles_[i][j]=half(bytes.data()+(0x7797C-0xF800)+8*i+2*j);}}
        const std::array<std::array<std::uint16_t,4>,4> expected={{{512,0,256,256},{512,256,256,256},{768,0,256,256},{768,256,256,256}}};
        if(next.rectangles_!=expected){return fail(error,"Native texture shipped rectangle table differs");}
        next.ready_=true;out=next;return true;
    }catch(const std::bad_alloc&){return fail(error,"Native texture source allocation refused");}
}
bool upload_native_texture_words(const NativeTextureUploadProfile& p,const NativeTextureUploadCall& c,
    const TpsxImage& image,OwnedNativeTextureWords& out,std::string& error){
    error.clear();const auto& old=out.snapshot();
    if(!NativeTextureWordAccess::ready(p)||!c.decoded_source_observed||!c.captured_rect_table_matches_shipped||
        !c.policy.known||!order(old,c.generation,c.sequence)||!valid_tpsx_image_extent(image)){
        return fail(error,"Native texture captured upload/source/policy/order unavailable");}
    try{
        auto next=old;const auto& rectangles=NativeTextureWordAccess::rectangles(p);
        for(unsigned chunk=0;chunk<image.rows;++chunk){const auto& rect=rectangles[chunk];
            for(unsigned y=0;y<256;++y){for(unsigned x=0;x<256;++x){
                const auto source=std::size_t(chunk)*0x20000+2*(y*256+x);
                const auto value=half(image.page.data()+source);
                const auto at=std::size_t(rect[1]+y)*1024+rect[0]+x;
                if(!store(next,at,value,known_tpsx_image_bytes(image,source,2),c.policy,error)){return false;}
            }}
        }
        next.last_sequence=c.sequence;NativeTextureWordAccess::state(out)=std::move(next);return true;
    }catch(const std::bad_alloc&){return fail(error,"Native texture upload allocation refused");}
}
bool copy_native_texture_word(const NativeTextureWordCopy& c,OwnedNativeTextureWords& out,std::string& error){
    error.clear();const auto& old=out.snapshot();
    if(!c.policy.known||!order(old,c.generation,c.sequence)||c.source_x>=1024||c.destination_x>=1024||c.source_y>=512||c.destination_y>=512){
        return fail(error,"Native texture word copy coordinate/policy/order unavailable");}
    const auto source=std::size_t(c.source_y)*1024+c.source_x,destination=std::size_t(c.destination_y)*1024+c.destination_x;
    if(!old.known[source]){return fail(error,"Native texture source word unknown");}
    const auto value=old.words[source];auto& next=NativeTextureWordAccess::state(out);
    if(!store(next,destination,value,true,c.policy,error)){return false;}
    next.last_sequence=c.sequence;return true;
}
bool read_native_texture_word(const OwnedNativeTextureWords& out,unsigned x,unsigned y,std::uint16_t& value,std::string& error){
    error.clear();const auto& s=out.snapshot();if(!valid(s)||x>=1024||y>=512){return fail(error,"Native texture read coordinate unavailable");}
    const auto at=std::size_t(y)*1024+x;if(!s.known[at]){return fail(error,"Native texture read unknown");}
    value=s.words[at];return true;
}
}
