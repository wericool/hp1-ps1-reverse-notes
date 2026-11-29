#include "tpsx_image.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace hp1native { namespace {
constexpr std::size_t row_bytes=0x20000;
struct Reader {
    const std::vector<std::uint8_t>& bytes;
    std::size_t pos=0;
    void need(std::size_t n)const {
        if(pos>bytes.size()||n>bytes.size()-pos)throw std::runtime_error("Truncated TPSX image data");
    }
    void skip(std::size_t n){need(n);pos+=n;}
    std::uint16_t u16(){need(2);const auto n=std::uint16_t(bytes[pos]|unsigned(bytes[pos+1])<<8);pos+=2;return n;}
    std::uint32_t u32(){const auto low=u16();return low|std::uint32_t(u16())<<16;}
};
std::uint16_t word(const std::array<std::uint8_t,12>& d,unsigned at){return std::uint16_t(d[at]|unsigned(d[at+1])<<8);}
}
bool valid_tpsx_image_extent(const TpsxImage& image) noexcept {
    return image.rows>=1&&image.rows<=4&&image.page.size()==std::size_t(image.rows)*row_bytes&&
        (image.page_known.empty()||image.page_known.size()==image.page.size());
}
bool known_tpsx_image_bytes(const TpsxImage& image,std::size_t offset,std::size_t count) noexcept {
    if(offset>image.page.size()||count>image.page.size()-offset||
        (!image.page_known.empty()&&image.page_known.size()!=image.page.size()))return false;
    if(image.page_known.empty())return true;
    for(std::size_t i=0;i<count;++i)if(!image.page_known[offset+i])return false;
    return true;
}
bool decode_tpsx_image(const std::vector<std::uint8_t>& payload,TpsxImage& out,std::string& error){
    try {
        Reader input{payload};TpsxImage result;
        result.flags=input.u32();
        if(result.flags&4){
            if(result.flags&16){const auto count=input.u32();if(count>32)throw std::runtime_error("TPSX title count unsupported");input.skip(std::size_t(count)*48);}
            else input.skip(32);
            input.skip(2052);
        }
        const auto count=input.u32();result.rows=input.u32();
        if(count<16||count>16384||result.rows<1||result.rows>4)throw std::runtime_error("TPSX image metadata out of range");
        input.need(std::size_t(count)*12);result.descriptors.resize(count);result.stored_descriptor_count=count-16;
        for(auto& d:result.descriptors){std::copy_n(payload.begin()+static_cast<std::ptrdiff_t>(input.pos),12,d.begin());input.skip(12);}
        const auto unknown=input.u32();input.u32(); // Effect count retained in source; no guessed payload.
        input.skip(std::size_t(unknown)*4);
        if(result.flags&8)input.skip(0x3c00);
        // This API only admits HP1's confirmed compressed-image branch.
        if(!(result.flags&2))throw std::runtime_error("TPSX uncompressed branch not qualified");
        const auto page_bytes=std::size_t(result.rows)*row_bytes;
        result.page.reserve(page_bytes);
        // Original1764C checks output WORD count >= (rows<<16)-1 only after
        // an entire run. Seven shipped streams legitimately leave one word
        // unwritten. Section-adjacent bytes are a different allocation/domain.
        while(result.page.size()<page_bytes-2){
            const auto raw=input.u16();
            const auto run=raw<0x8000?int(raw):int(raw)-65536;
            // Original zero literal run consumes its control word, no output.
            const auto amount=std::size_t(run<0?-run:run)*2;
            if(amount>page_bytes-result.page.size())throw std::runtime_error("TPSX RLE exceeds image bound");
            if(run<0){const auto repeated=input.u16();for(std::size_t i=0;i<amount;i+=2){result.page.push_back(std::uint8_t(repeated));result.page.push_back(std::uint8_t(repeated>>8));}}
            else {input.need(amount);result.page.insert(result.page.end(),payload.begin()+static_cast<std::ptrdiff_t>(input.pos),payload.begin()+static_cast<std::ptrdiff_t>(input.pos+amount));input.skip(amount);}
        }
        result.decoded_word_count=static_cast<std::uint32_t>(result.page.size()/2);
        if(result.page.size()==page_bytes-2){
            result.page_known.assign(page_bytes,1);
            result.page_known[page_bytes-2]=result.page_known[page_bytes-1]=0;
            result.page.resize(page_bytes); //Unknown host placeholders only.
        }
        out=std::move(result);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
bool sample_tpsx_pixel(const TpsxImage& image,const std::array<std::uint8_t,12>& descriptor,unsigned x,unsigned y,TpsxPixel& out,std::string& error){
    const auto fail=[&](const char* why){error=why;return false;};
    if(!valid_tpsx_image_extent(image)||x>255||y>255)return fail("TPSX pixel/image bounds invalid");
    const auto flags=word(descriptor,6);
    if(flags&0xfe00)return fail("TPSX page flags unsupported");
    const unsigned ratio=flags&0x100?4:flags&0x80?2:1;
    const unsigned px=x+(256/ratio)*(flags&3);
    const unsigned py=y+256*(((flags&4)>>1)+((flags&16)>>4));
    if(px>=1024/ratio||py>=1024)return fail("TPSX page coordinate out of range");
    auto offset=std::size_t(py)*512;
    if(ratio==4)offset+=px*2;
    else {
        const auto pixel_at=offset+(ratio==2?px:px/2);
        if(pixel_at>=image.page.size())return fail("TPSX indexed pixel exceeds stored rows");
        if(!known_tpsx_image_bytes(image,pixel_at,1))return fail("TPSX indexed pixel source byte unknown");
        const auto index=ratio==2?image.page[pixel_at]:std::uint8_t((image.page[pixel_at]>>(px%2*4))&15);
        const auto clut=word(descriptor,2);
        offset=((clut&0xffc0u)<<3)+((clut&15u)<<5)+std::size_t(index)*2;
    }
    if(offset>=image.page.size()-1)return fail("TPSX palette coordinate out of range");
    if(!known_tpsx_image_bytes(image,offset,2))return fail("TPSX texture/palette source word unknown");
    TpsxPixel result;result.source_word=std::uint16_t(image.page[offset]|unsigned(image.page[offset+1])<<8);
    result.stp=(result.source_word&0x8000)!=0;
    for(unsigned c=0;c<3;++c)result.rgba[c]=std::uint8_t((((result.source_word>>(c*5))&31)*527+23)>>6);
    result.rgba[3]=result.source_word?255:0;
    out=result;error.clear();return true;
}
}
