#pragma once
#include "finu_load_prefix.h"
#include "native-ordering-frame.h"
#include <fstream>
#include <stdexcept>
#include <limits>
namespace hp1native {
// Whole scalar19780/559E0/557D4 and the ordered55B84 CPU/cache contract.
// Actual GPU effects are performed separately by the native owner before publication.
class NativeFinuGlyphProfile {
 bool ready_=false;std::array<std::uint16_t,16> expand_{},palette_{};std::array<std::uint8_t,15> icons_{};
 friend bool prepare_native_finu_glyph(const std::filesystem::path&,NativeFinuGlyphProfile&,std::string&);
public:bool ready()const noexcept{return ready_;}const auto& expand()const noexcept{return expand_;}const auto& palette()const noexcept{return palette_;}const auto& icons()const noexcept{return icons_;}
};
inline bool prepare_native_finu_glyph(const std::filesystem::path& gam,NativeFinuGlyphProfile& out,std::string& error){
 std::ifstream f(gam,std::ios::binary);if(!f){error="FINU glyph original source unavailable";return false;}const std::array<std::array<std::uint64_t,3>,14> spans{{{{0x196e4u,32u,9907903041213969200ull}},{{0x19704u,124u,12150882974834867062ull}},{{0x19780u,660u,157067132395219420ull}},{{0x1a070u,164u,8224560942204358552ull}},{{0x557d4u,196u,8092513061307411422ull}},{{0x559e0u,420u,10180426695836528663ull}},{{0x55b84u,448u,2627412077519217862ull}},{{0x5d138u,164u,17423710204039016962ull}},{{0x5d218u,24u,7134440655206303940ull}},{{0x5fa18u,60u,9498752885338111844ull}},{{0x78a90u,1u,12638153115695167455ull}},{{0x78a94u,32u,8844771028772482749ull}},{{0x78ab4u,32u,1090013463558054171ull}},{{0x6ea50u,15u,3008053971999265384ull}}}};
 for(const auto& s:spans){f.seekg(std::streamoff(s[0]-0xf800));std::uint64_t hash=14695981039346656037ull;for(unsigned n=0;n<s[1];++n){const auto c=f.get();if(c<0){error="FINU glyph source truncated";return false;}hash=(hash^std::uint8_t(c))*1099511628211ull;}if(hash!=s[2]){error="FINU glyph source differs";return false;}}
 NativeFinuGlyphProfile next;const auto read=[&](unsigned at){f.seekg(at-0xf800);const auto lo=f.get(),hi=f.get();if(lo<0||hi<0)throw std::runtime_error("FINU glyph static table truncated");return std::uint16_t(unsigned(lo)|(unsigned(hi)<<8));};for(unsigned n=0;n<16;++n){next.expand_[n]=read(0x78a94+2*n);next.palette_[n]=read(0x78ab4+2*n);}f.seekg(0x6ea50-0xf800);for(auto& c:next.icons_){const auto v=f.get();if(v<0){error="FINU icon map truncated";return false;}c=std::uint8_t(v);}next.ready_=true;out=next;error.clear();return true;
}
struct NativeFinuGlyphInput {
 const FinuLoadPrefixSnapshot* font=nullptr;std::uint32_t glyph=0,x=0,y=0,colour=0x808080,font_x=0,font_y=0;
 std::uint32_t cursor=0,buffer_base=0,buffer_bytes=0,table_coordinate=0,head=0;unsigned index=0;
 bool coordinates_known=false,frame_known=false;
};
struct NativeFinuGlyphPlan {
 FinuLoadPrefixSnapshot font;std::vector<FinuWrite> writes;
 std::uint32_t advance=0,cursor=0,head=0;unsigned slot=96,decoded_bytes=0;
 bool known=false,emitted=false,cache_hit=false,cache_miss=false,cache_full=false;
};
namespace native_finu_detail {
inline std::uint32_t read(const FinuRegion& r,std::uint64_t at,unsigned width){if(at>r.bytes.size()||width>r.bytes.size()-at||r.known.size()!=r.bytes.size())throw std::runtime_error("FINU consumed region extent unavailable");std::uint32_t v=0;for(unsigned j=0;j<width;++j){if(r.known[at+j]!=1)throw std::runtime_error("FINU consumed byte unknown");v|=std::uint32_t(r.bytes[at+j])<<(8*j);}return v;}
inline void put(FinuRegion& r,std::uint64_t at,std::uint32_t value,unsigned width,unsigned pc,std::vector<FinuWrite>& trace){if(at>r.bytes.size()||width>r.bytes.size()-at||r.known.size()!=r.bytes.size())throw std::runtime_error("FINU bounded native store outside owner");trace.push_back({pc,r.coordinate+std::uint32_t(at),value,width});for(unsigned j=0;j<width;++j){r.bytes[at+j]=std::uint8_t(value>>(8*j));r.known[at+j]=1;}}
inline std::uint32_t sar(std::uint32_t v,unsigned bits){return (v>>bits)|((v&0x80000000u)?(~std::uint32_t(0)<<(32-bits)):0u);}
}
inline bool plan_native_finu_glyph(const NativeFinuGlyphProfile& profile,const NativeFinuGlyphInput& in,NativeFinuGlyphPlan& out,std::string& error){
 if(!profile.ready()||!in.font||!in.font->known){error="FINU glyph requires qualified actual font owner";return false;}
 try{using namespace native_finu_detail;NativeFinuGlyphPlan next;next.font=*in.font;auto& f=next.font;const auto glyph=in.glyph&65535u,count=read(f.payload,4,2);next.cursor=in.cursor;next.head=in.head;
  if(glyph>=count){next.known=true;out=std::move(next);error.clear();return true;}const auto at=16ull+8ull*glyph;const auto width=read(f.payload,at,1);next.advance=width;
  if(glyph==32){next.known=true;out=std::move(next);error.clear();return true;}
  if(count!=f.glyph_count||f.glyph_table!=f.payload.coordinate+16||!f.glyph_metadata_initialized||!in.coordinates_known||!in.frame_known||in.index>1||in.table_coordinate!=0x7f1a0+4096*in.index||in.cursor<in.buffer_base||(in.cursor&3u)||std::uint64_t(in.cursor-in.buffer_base)+32>in.buffer_bytes){error="FINU glyph current metadata/coordinates/selected32byte packet extent unavailable";return false;}
  const auto flag=read(f.payload,at+7,1);std::uint32_t baseline=in.y;
  if(flag==0x41){
   if(read(f.payload,at+2,1)!=255){const auto slot=read(f.payload,at+1,1);if(slot>=96)throw std::runtime_error("FINU glyph current cache slot outside96");next.slot=slot;next.cache_hit=true;put(f.cache,slot*8+2,1,1,0x55a30,next.writes);}
   else{next.cache_miss=true;unsigned slot=0;for(;slot<96;++slot)if(read(f.cache,slot*8+2,1)==0)break;next.slot=slot;
    if(slot==96)next.cache_full=true;
    else{const auto entry=slot*8,old=read(f.cache,entry,2);if(old){if(old>=count)throw std::runtime_error("FINU cache eviction glyph outside owned table");put(f.payload,16ull+8ull*old+2,255,1,0x55aac,next.writes);}put(f.cache,entry+2,1,1,0x55ac8,next.writes);
     put(f.payload,at+2,read(f.cache,entry+4,1),1,0x55ae8,next.writes);put(f.payload,at+3,read(f.cache,entry+6,1),1,0x55b08,next.writes);put(f.payload,at+1,slot,1,0x55b1c,next.writes);put(f.cache,entry,glyph,2,0x55b38,next.writes);
     auto source=std::uint64_t(f.bitmap_base-f.payload.coordinate)+read(f.payload,at+4,2);const auto height=read(f.payload,0,1);const auto dest=(read(f.payload,at+3,1)*24u+(read(f.payload,at+2,1)>>3))*4u;
     for(unsigned y=0;y<height;++y)for(unsigned x=0;x<width;x+=8){const auto bits=read(f.payload,source++,1),target=dest+y*96+(x/8)*4;put(f.scratch,target,profile.expand()[bits>>4],2,0x55850,next.writes);put(f.scratch,target+2,profile.expand()[bits&15],2,0x5585c,next.writes);next.decoded_bytes+=4;}
     f.glyph_dirty_known=true;f.glyph_dirty=true;next.writes.push_back({0x55b70,0x78a90,1,1});
    }
   }
  }else baseline+=glyph==64?0xfffffffbu:1u;
  const auto emit=[&](unsigned pc,unsigned offset,std::uint32_t value,unsigned bytes=4){next.writes.push_back({pc,in.cursor+offset,value,bytes});};
  emit(0x19844,3,4,1);emit(0x1984c,4,in.colour);emit(0x19850,7,0x64,1);emit(0x19870,8,in.x,2);emit(0x19880,10,baseline-read(f.payload,1,1),2);emit(0x1988c,16,width,2);emit(0x19898,18,read(f.payload,at+6,1),2);
  const auto base_x=in.font_x-sar(in.font_x,6)*64u;emit(0x198b4,12,read(f.payload,at+2,1)+base_x*4u,1);emit(0x198d8,13,read(f.payload,at+3,1)+(in.font_y&255u),1);const auto clut=std::uint16_t(((in.font_y+flag)<<6)|((sar(in.font_x-16u,4))&63u));emit(0x19930,14,clut,2);
  emit(0x19954,0,0x04000000u|(in.head&0xffffffu));auto head=(in.head&0xff000000u)|(in.cursor&0xffffffu);next.writes.push_back({0x1996c,in.table_coordinate,head,4});
  const auto tx=sar(in.font_x,6)*64u,ty=sar(in.font_y,8)*256u,tpage=((ty&256u)>>4)|((tx&1023u)>>6)|((ty&512u)<<2);
  emit(0x5d14c,23,2,1);emit(0x5d168,24,0xe1000200u|(tpage&0x9ffu));emit(0x5d1c0,28,0);emit(0x199a8,20,0x02000000u|(head&0xffffffu));head=(head&0xff000000u)|((in.cursor+20)&0xffffffu);next.writes.push_back({0x199bc,in.table_coordinate,head,4});next.cursor=in.cursor+32;next.writes.push_back({0x199d4,0x78e80+4*in.index,next.cursor,4});next.head=head;next.emitted=next.known=true;out=std::move(next);error.clear();return true;
 }catch(const std::exception& e){error=std::string("FINU glyph transaction: ")+e.what();return false;}
}
struct NativeFinuFlushPlan {FinuLoadPrefixSnapshot font;std::vector<FinuWrite> writes;bool known=false,upload=false;};
inline bool plan_native_finu_flush(const NativeFinuGlyphProfile& profile,const FinuLoadPrefixSnapshot& before,NativeFinuFlushPlan& out,std::string& error){
 if(!profile.ready()||!before.known){error="FINU flush actual owner/source unavailable";return false;}
 try{using namespace native_finu_detail;NativeFinuFlushPlan next;next.font=before;auto& f=next.font;const auto count=read(f.payload,4,2);if(!count){next.known=true;out=std::move(next);error.clear();return true;}
  if(!f.glyph_dirty_known){throw std::runtime_error("FINU pending upload flag unknown");}next.upload=f.glyph_dirty;if(next.upload){f.glyph_dirty=false;next.writes.push_back({0x55bec,0x78a90,0,1});}
  for(unsigned n=0;n<96;++n)put(f.cache,8*n+2,0,1,0x55c08,next.writes);
  if(f.icon_count_coordinate){const auto icons=read(f.payload,f.icon_count_coordinate-f.payload.coordinate,4);if(icons>profile.icons().size())throw std::runtime_error("FINU icon remap exceeds original15-entry source table");for(unsigned n=0;n<icons;++n){const auto target=profile.icons()[n];if(target>=count)throw std::runtime_error("FINU icon glyph outside actual table");const auto at=16ull+8ull*target,desc=std::uint64_t(f.icon_table-f.payload.coordinate)+16*n;put(f.payload,at+2,read(f.payload,desc,1),1,0x55c74,next.writes);put(f.payload,at+3,read(f.payload,desc+2,1),1,0x55c94,next.writes);put(f.payload,at,read(f.payload,desc+8,1),1,0x55cb4,next.writes);put(f.payload,at+6,read(f.payload,desc+10,1),1,0x55cd4,next.writes);put(f.payload,at+7,read(f.payload,desc+6,1),1,0x55cf8,next.writes);put(f.payload,at+1,0xfffffffeu-n,1,0x55d10,next.writes);}}
  next.known=true;out=std::move(next);error.clear();return true;
 }catch(const std::exception& e){error=std::string("FINU flush transaction: ")+e.what();return false;}
}
inline bool measure_native_finu_string(const NativeFinuGlyphProfile& profile,const FinuLoadPrefixSnapshot& font,const std::vector<std::uint16_t>& glyphs,std::uint32_t& out,std::string& error){
 if(!profile.ready()){error="FINU measure source unavailable";return false;}try{std::uint32_t width=0;std::size_t at=0;for(unsigned count=0;count<4096;++count){if(at>=glyphs.size())throw std::runtime_error("FINU measure string lacks bounded terminator");const auto g=glyphs[at];if(!g){out=width;error.clear();return true;}if(g==35)at+=4;else{width+=native_finu_detail::read(font.payload,16ull+8ull*g,1);++at;}}throw std::runtime_error("FINU native string budget exceeded");}catch(const std::exception& e){error=e.what();return false;}
}
struct NativeFinuStringPlan {std::vector<std::uint32_t> glyph_commands;FinuLoadPrefixSnapshot font;std::vector<FinuWrite> writes;std::uint32_t cursor=0,head=0,final_x=0;unsigned glyphs=0,emitted=0,hits=0,misses=0,full=0;bool known=false;};
inline bool plan_native_finu_string(const NativeFinuGlyphProfile& profile,NativeFinuGlyphInput input,const std::vector<std::uint16_t>& glyphs,NativeFinuStringPlan& out,std::string& error){
 if(!profile.ready()||!input.font){error="FINU string source/current owner unavailable";return false;}
 try{NativeFinuStringPlan next;next.font=*input.font;next.cursor=input.cursor;next.head=input.head;next.final_x=input.x;input.colour=0x808080;std::size_t at=0;for(unsigned budget=0;budget<4096;++budget){if(at>=glyphs.size())throw std::runtime_error("FINU string lacks bounded terminator");const auto g=glyphs[at];if(!g){next.known=true;out=std::move(next);error.clear();return true;}if(g==35){at+=4;continue;}input.glyph=g;input.font=&next.font;input.cursor=next.cursor;input.head=next.head;input.x=next.final_x;NativeFinuGlyphPlan plan;if(!plan_native_finu_glyph(profile,input,plan,error))return false;if(plan.emitted)next.glyph_commands.push_back(input.cursor+4);next.font=std::move(plan.font);next.cursor=plan.cursor;next.head=plan.head;next.final_x+=plan.advance;++next.glyphs;next.emitted+=plan.emitted;next.hits+=plan.cache_hit;next.misses+=plan.cache_miss;next.full+=plan.cache_full;next.writes.insert(next.writes.end(),plan.writes.begin(),plan.writes.end());++at;}throw std::runtime_error("FINU native string budget exceeded");}catch(const std::exception& e){error=e.what();return false;}
}

}
