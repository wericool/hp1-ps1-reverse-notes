#pragma once
#include "native-finu-glyph.h"
#include "tpsx_image.h"
namespace hp1native {
// Closed native composition of already-owned FINU image resources and the
// actual55B84 48word*248row scratch upload. No arbitrary VRAM/device access.
inline bool compose_native_finu_image(const NativeFinuGlyphProfile& profile,const FinuLoadPrefixSnapshot& font,const TpsxImage& before,bool bind_assets,bool upload_scratch,TpsxImage& out,std::string& error){
 if(!profile.ready()||!font.handler_returned||!font.cache_palette.snapshot().resident||!valid_tpsx_image_extent(before)){error="FINU shared image needs actual completed font/current image";return false;}
 try{TpsxImage next=before;const auto offset=[](unsigned x,unsigned y){if(x<512||x>1023||y>511)throw std::runtime_error("FINU physical image coordinate outside owned right-half layout");return (y+512*((x-512)/256))*512+2*((x-512)%256);};
  const auto need=[&](std::size_t end){if(end>4*0x20000u)throw std::runtime_error("FINU sparse image extent exceeds native layout");if(end>next.page.size()){if(next.page_known.empty())next.page_known.assign(next.page.size(),1);next.page.resize(4*0x20000);next.page_known.resize(next.page.size(),0);next.rows=4;}};
  const auto word=[&](unsigned x,unsigned y,unsigned value,unsigned low_known=1,unsigned high_known=1){const auto at=offset(x,y);need(at+2);next.page[at]=std::uint8_t(value);next.page[at+1]=std::uint8_t(value>>8);if(!low_known||!high_known){if(next.page_known.empty())next.page_known.assign(next.page.size(),1);}if(!next.page_known.empty()){next.page_known[at]=std::uint8_t(low_known);next.page_known[at+1]=std::uint8_t(high_known);}};
  if(bind_assets){const auto& palette=font.cache_palette.snapshot();for(unsigned j=0;j<16;++j)word(palette.source_x+j,palette.source_y,profile.palette()[j]);if(!font.icons_uploaded||font.icons.size()!=font.icon_count)throw std::runtime_error("FINU actual icon resources unavailable");for(const auto& icon:font.icons){if(!icon.gpu_bitmap.snapshot().resident||!icon.gpu_palette.snapshot().resident||icon.pixel_width%4||icon.words.size()!=std::size_t(icon.pixel_width/4)*icon.height)throw std::runtime_error("FINU icon owned extent unavailable");for(unsigned j=0;j<16;++j)word(icon.palette_x+j,icon.palette_y,icon.palette[j]);for(unsigned y=0;y<icon.height;++y)for(unsigned x=0;x<icon.pixel_width/4;++x)word(icon.bitmap_x+x,icon.bitmap_y+y,icon.words[y*(icon.pixel_width/4)+x]);}}
  if(upload_scratch){const auto& palette=font.cache_palette.snapshot();const unsigned x=unsigned(palette.source_x)+16,y=std::uint16_t(palette.source_y-65u);if(x+48>1024||y+248>512||font.scratch.bytes.size()<48*248*2||font.scratch.known.size()!=font.scratch.bytes.size())throw std::runtime_error("FINU55B84 actual48x248 scratch upload footprint unavailable");for(unsigned row=0;row<248;++row)for(unsigned col=0;col<48;++col){const auto at=96*row+2*col;word(x+col,y+row,unsigned(font.scratch.bytes[at])|(unsigned(font.scratch.bytes[at+1])<<8),font.scratch.known[at],font.scratch.known[at+1]);}}
  out=std::move(next);error.clear();return true;
 }catch(const std::exception& e){error=std::string("FINU shared image composition: ")+e.what();return false;}
}
}
