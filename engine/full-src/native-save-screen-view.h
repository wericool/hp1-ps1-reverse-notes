#pragma once
// r607: PC presentation of the in-game save screen (cosmetic layer over native-save-menu.h calls). Screen coordinates are the
// game's 512x240 frame scaled to the window; strings are the PC wording (native-pc-text.h), PS1 button glyphs become the PC
// keys ('>' cross = Space, ']' circle = C, '[' triangle = E, '<' square = X, '{' '}' = A / D). The 535A0 slot list is drawn
// natively (Game Save 1..3 / EMPTY, the cursor slot highlighted) with its details (item 88: 535A0 "%d%%" at y 0xA5 and the
// 3426C play time h'mm'ss at y 0xB6; the PC centres them under the slot name).
#include "native-save-menu.h"
#include "native-options-menu.h"
#include "native-game-over.h"
#include <fstream>
#include "native-pc-text.h"
#include "hp1_text_layout.h"
#include "renderer_d3d11.h"
#include <algorithm>
#include <map>
#include <tuple>
namespace hp1native {
struct NativeSaveScreenView {
    struct Image {std::vector<std::uint8_t> rgba;hp1_text::Result layout;};
    std::map<std::tuple<std::u16string,int,unsigned>,Image> cache;
    std::uint64_t draws=0;
    static std::u16string pc_text(const NativePcText* pc,const hp1_native::text::GameStrings* original,std::uint32_t id){
        if(!original||id>=hp1_native::text::game_string_count)return {};
        hp1_native::text::Decoded d;
        const NativePcText none;hp1_native::text::Options o;o.icons=hp1_native::text::IconPolicy::MonoOnly;  // icon glyphs keep their '>' ']' ... form
        if(decode_native_display_string(pc?*pc:none,*original,id,o,d)!=hp1_native::text::DecodeStatus::Ok)return {};
        std::u16string out;
        for(char16_t c:d.unicode){
            switch(c){
            case u'>':out+=u"[Space]";break;case u']':out+=u"[C]";break;case u'[':out+=u"[E]";break;case u'<':out+=u"[X]";break;
            case u'{':out+=u"[A]";break;case u'}':out+=u"[D]";break;case u'@':out+=u"[Enter]";break;case 0xFFFC:break;
            default:out.push_back(c);
            }
        }
        return out;
    }
    bool text(RendererD3D11& r,const std::u16string& s,float cx,float y,unsigned rgb,std::string& error){
        if(s.empty())return true;
        const int size=int(std::clamp(float(r.height())/22.0f,14.0f,40.0f));
        auto& image=cache[{s,size,rgb}];
        if(image.rgba.empty()&&image.layout.alpha.empty()){
            hp1_text::Request q;q.text=s;q.font_size=float(size);q.max_width=float(r.width());q.max_height=float(r.height());q.wrap=false;
            q.alignment=hp1_text::Alignment::left;
            if(!hp1_text::layout(q,image.layout)){error=std::string("Save screen text layout: ")+hp1_text::error_name(image.layout.error);return false;}
            image.rgba.resize(image.layout.alpha.size()*4);
            for(std::size_t i=0;i<image.layout.alpha.size();++i){image.rgba[4*i]=std::uint8_t(rgb>>16);image.rgba[4*i+1]=std::uint8_t(rgb>>8);
                image.rgba[4*i+2]=std::uint8_t(rgb);image.rgba[4*i+3]=image.layout.alpha[i];}
        }
        if(image.rgba.empty())return true;
        const auto& l=image.layout;
        if(!r.draw_text_rgba(image.rgba.data(),unsigned(l.ink_width),unsigned(l.ink_height),unsigned(l.ink_width)*4,
            cx-float(l.ink_width)/2,y-float(l.ink_height)/2,float(l.ink_width),float(l.ink_height),1,error))return false;
        ++draws;return true;
    }
    bool draw(RendererD3D11& r,const NativeSaveMenuResult& calls,const NativeSaveMenuState& m,const SelectedSaveSlots& slots,
        const NativePcText* pc,const hp1_native::text::GameStrings* original,std::string& error){
        const float sx=float(r.width())/512.0f,sy=float(r.height())/240.0f,cx=float(r.width())/2;
        static const std::uint8_t shade[4]={0,0,8,255};                     // PC backdrop: dims the paused world under the text
        if(!calls.calls.empty()&&!r.draw_text_rgba(shade,1,1,4,0,0,float(r.width()),float(r.height()),0.55f,error))return false;
        for(const auto& c:calls.calls){
            if(c.pc==native_menu_text||c.pc==native_menu_line){
                if(!text(r,pc_text(pc,original,c.a[0]),cx,float(c.a[1])*sy,0xffffff,error))return false;
            }else if(c.pc==native_menu_option){
                const bool chosen=c.a[2]==c.a[3];
                if(!text(r,pc_text(pc,original,c.a[0]),float(c.a[5])*sx,float(c.a[1])*sy,chosen?0xffd84a:0x8a8a8a,error))return false;
            }else if(c.pc==native_menu_option_xy){
                // Item 220 (mode 13): 19D98 rows at x, shade 0x80 = the cursor row (gold), 0x40 grey. NATIVE POLICY
                // (presentation): the 11D4C picture tiles 501 / 502 are not drawn (front-end VRAM pictures not exported).
                if(!text(r,pc_text(pc,original,c.a[0]),float(c.a[3])*sx,float(c.a[1])*sy,c.a[2]>=0x80?0xffd84a:0x8a8a8a,error))return false;
            }else if(c.pc==native_menu_slot_list){
                for(unsigned i=0;i<3;++i){
                    const bool used=slots.known[i][0]&&slots.bytes[i][0];const bool cursor=m.slot==std::int32_t(i);
                    const float x=float(136+120*i)*sx;
                    std::int32_t percent=0;std::string time;const bool details=used&&native_slot_details(slots,i,percent,time);
                    const auto wide=[](const std::string& t){return std::u16string(t.begin(),t.end());};
                    if(!text(r,pc_text(pc,original,37+i),x,140*sy,cursor?0xffd84a:0xc0c0c0,error)||
                       !text(r,details?wide(std::to_string(percent)+"%"):used?u"•":pc_text(pc,original,34),x,0xa5*sy,cursor?0xffd84a:0x8a8a8a,error)||
                       (details&&!text(r,wide(time),x,0xb6*sy,cursor?0xffd84a:0x8a8a8a,error)))return false;
                }
            }
        }
        return true;
    }
    // r607 item 103: mode 8 (native-game-over.h calls) over GAMEOVER.IMG (512 x 256 15-bit BGR, the 240 visible rows drawn to the
    // window); 19D98 options centred at their x, shade 0xA0 = chosen (gold), 0x40 = grey; 1A044 texts centred; then the fade.
    std::vector<std::uint8_t> game_over_rgba;bool game_over_loaded=false;
    bool load_game_over_image(const std::filesystem::path& archive,std::string& error){
        if(game_over_loaded)return true;
        std::ifstream f(archive/"GAMEOVER.IMG",std::ios::binary);std::vector<std::uint8_t> raw(512*256*2);
        if(!f||!f.read(reinterpret_cast<char*>(raw.data()),std::streamsize(raw.size()))){error="GAMEOVER.IMG unreadable";return false;}
        game_over_rgba.resize(512*256*4);
        for(std::size_t i=0;i<512*256;++i){
            const unsigned v=unsigned(raw[2*i])|(unsigned(raw[2*i+1])<<8);
            game_over_rgba[4*i]=std::uint8_t((v&31)<<3);game_over_rgba[4*i+1]=std::uint8_t(((v>>5)&31)<<3);
            game_over_rgba[4*i+2]=std::uint8_t(((v>>10)&31)<<3);game_over_rgba[4*i+3]=255;
        }
        game_over_loaded=true;return true;
    }
    bool draw_game_over(RendererD3D11& r,const std::filesystem::path& archive,const NativeSaveMenuResult& calls,float black,
        const NativePcText* pc,const hp1_native::text::GameStrings* original,std::string& error){
        if(!load_game_over_image(archive,error))return false;
        const float sx=float(r.width())/512.0f,sy=float(r.height())/240.0f,cx=float(r.width())/2;
        if(!r.draw_text_rgba(game_over_rgba.data(),512,240,512*4,0,0,float(r.width()),float(r.height()),1,error))return false;
        for(const auto& c:calls.calls){
            if(c.pc==native_menu_text){
                if(!text(r,pc_text(pc,original,c.a[0]),cx,float(c.a[1])*sy,0xffffff,error))return false;
            }else if(c.pc==native_menu_option_xy){
                if(!text(r,pc_text(pc,original,c.a[0]),float(c.a[3])*sx,float(c.a[1])*sy,c.a[2]>=0xa0?0xffd84a:0x8a8a8a,error))return false;
            }
        }
        static const std::uint8_t black4[4]={0,0,0,255};
        if(black>0&&!r.draw_text_rgba(black4,1,1,4,0,0,float(r.width()),float(r.height()),std::min(1.0f,black),error))return false;
        return true;
    }
    // r607: the title options screen (native-options-menu.h calls). 19F44 with a[4] == 1 = a row label, right-aligned at x; other
    // 19F44 = a value, left-aligned, the next value of the same row placed after it (the PC measures its own words instead of the
    // 2B488 widths); chosen = value == current, bright when the row is active (dim 0). 19ECC = a centred row ("Back"). Sliders are
    // eight blocks from x 0xF8, filled v * 9 / 128 as 2B354. 2B10C corners stay at their fixed coordinates: the display offset (77814 / 77818) moves the whole frame (RendererD3D11::set_display_offset).
    bool draw_options(RendererD3D11& r,const NativeSaveMenuResult& calls,const NativeOptionsState& /*o*/,const NativePcText* pc,
        const hp1_native::text::GameStrings* original,std::string& error){
        const float sx=float(r.width())/512.0f,sy=float(r.height())/240.0f,cx=float(r.width())/2;
        static const std::uint8_t shade[4]={0,0,8,255},white[4]={255,255,255,255},gold[4]={216,180,74,255},grey[4]={90,90,90,255};
        if(!r.draw_text_rgba(shade,1,1,4,0,0,float(r.width()),float(r.height()),0.55f,error))return false;
        const int size=int(std::clamp(float(r.height())/22.0f,14.0f,40.0f));
        const auto width=[&](const std::u16string& s){
            if(s.empty())return 0.0f;
            hp1_text::Request q;q.text=s;q.font_size=float(size);q.max_width=float(r.width());q.max_height=float(r.height());q.wrap=false;
            hp1_text::Result l;return hp1_text::layout(q,l)?float(l.ink_width):0.0f;};
        float nextX=0;std::uint32_t rowY=~0u;
        for(const auto& c:calls.calls){
            if(c.pc==native_menu_text){
                if(!text(r,pc_text(pc,original,c.a[0]),cx,float(c.a[1])*sy,0xffffff,error))return false;
            }else if(c.pc==native_menu_option){
                const auto s=pc_text(pc,original,c.a[0]);const float w=width(s);const bool chosen=c.a[2]==c.a[3];
                if(c.a[4]==1){
                    if(!text(r,s,float(c.a[5])*sx-w/2,float(c.a[1])*sy,chosen?0xffd84a:0xc0c0c0,error))return false;
                    rowY=~0u;
                }else{
                    float x=float(c.a[5])*sx+w/2;
                    if(rowY==c.a[1])x=nextX+w/2;
                    const unsigned rgb=chosen?(c.a[4]==0?0xffd84a:0xffffff):0x6a6a6a;
                    if(!text(r,s,x,float(c.a[1])*sy,rgb,error))return false;
                    rowY=c.a[1];nextX=x+w/2+float(size);
                }
            }else if(c.pc==native_options_option4){
                if(!text(r,pc_text(pc,original,c.a[0]),cx,float(c.a[1])*sy,c.a[2]==c.a[3]?0xffd84a:0xc0c0c0,error))return false;
            }else if(c.pc==native_options_slider){
                const auto v=std::int32_t(c.a[2]);const std::int32_t filled=(v*9)/128;
                for(std::int32_t i=0;i<8;++i){
                    const float x=(0xf8+12*float(i))*sx,y=float(c.a[1])*sy-4*sy;
                    const auto* colour=i<filled?(c.a[3]?gold:white):grey;
                    if(!r.draw_text_rgba(colour,1,1,4,x,y,9*sx,8*sy,1,error))return false;
                }
            }else if(c.pc==native_options_corner){
                const float x=float(std::int32_t(c.a[0]))*sx,y=float(std::int32_t(c.a[1]))*sy;
                if(!r.draw_text_rgba(gold,1,1,4,x,y,float(c.a[2])*sx,float(c.a[2])*sy,1,error))return false;
            }
        }
        return true;
    }
};
}
