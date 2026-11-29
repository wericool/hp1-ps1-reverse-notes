#pragma once
// r607 item 84 (NATIVE PC VIEW, cosmetic): the front end's backdrop (12660) and the title's own picture (169A4 logo, 19F04 items,
// 1A044 copyright) drawn from the original IMG files. The IMG layout is 1183C's: a 256-entry CLUT (512 bytes) then w x h 8-bit
// indices (trailing bytes ignored); colour 0x0000 is transparent as on the PS1.
// 12660: two sky layers at the back of the frame, each a 512-pixel window wrapping over its 512 x 256 image: the opaque one
// scrolls by 7BA54 >> 1 (SKY.IMG, VRAM 0x300,0), the 50% one by 7BA54 (VRAM 0x300,0x100: item 87, 25D18 loads SKY.IMG with
// 1183C mode 2, which uploads the image again at y + 0x100 row by row from its last row = SKY.IMG flipped vertically); the bolt FORKLIGT.IMG (218 x 128 of it, additive: approximated by alpha = brightest
// channel) at (7C820, 7C824) while 12660 says so. 169A4 (item 86) draws UK_TEXT.IMG (448 x 160) as its 16 x 16 grid
// (native_title_logo_quads: x 16..496, y 18..175) with the diagonal glint: a cell's 0x80..0xFF shade (PS1 modulation 1x..2x) is
// approximated by the cell, then a doubled-brightness copy at opacity (mean shade - 0x80) / 0x7F. Coordinates are the menus'
// 512 x 240 display.
#include "native-front-end.h"
#include "native-save-screen-view.h"
#include "renderer_d3d11.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <vector>
namespace hp1native {
struct NativeTitleView {
    struct Picture {std::vector<std::uint8_t> rgba;std::uint32_t width=0,height=0;};
    Picture sky,cloud,bolt,logo,logo_bright;std::array<std::uint32_t,289> logo_sxy{};bool loaded=false,failed=false;std::string refusal;
    std::uint64_t draws=0;
    static bool load_img(const std::filesystem::path& path,std::uint32_t width,std::uint32_t height,Picture& out,std::string& error){
        std::ifstream file(path,std::ios::binary);std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>());
        if(bytes.size()<512u+std::size_t(width)*height){error="Title image "+path.filename().string()+" missing or short";return false;}
        Picture p;p.width=width;p.height=height;p.rgba.resize(std::size_t(width)*height*4);
        for(std::size_t i=0;i<std::size_t(width)*height;++i){
            const auto index=bytes[512+i];const auto colour=std::uint16_t(bytes[2*index]|(bytes[2*index+1]<<8));
            for(unsigned c=0;c<3;++c)p.rgba[4*i+c]=std::uint8_t(((((colour>>(5*c))&31u)*527u)+23u)>>6);
            p.rgba[4*i+3]=colour?255:0;
        }
        out=std::move(p);return true;
    }
    // A 512-wide image twice side by side: any wrapped 512-pixel window is one rectangle (one texture size per layer).
    static void doubled(Picture& p){
        Picture d;d.width=p.width*2;d.height=p.height;d.rgba.resize(std::size_t(d.width)*d.height*4);
        for(std::uint32_t y=0;y<p.height;++y)for(unsigned half=0;half<2;++half)
            std::copy_n(p.rgba.begin()+std::size_t(y)*p.width*4,p.width*4,d.rgba.begin()+(std::size_t(y)*d.width+half*p.width)*4);
        p=std::move(d);
    }
    bool load(const std::filesystem::path& archive,std::string& error){
        if(loaded)return true;
        if(failed){error=refusal;return false;}
        if(!load_img(archive/"SKY.IMG",512,256,sky,error)||
           !load_img(archive/"FORKLIGT.IMG",218,128,bolt,error)||!load_img(archive/"UK_TEXT.IMG",448,160,logo,error)){failed=true;refusal=error;return false;}
        cloud=sky;   // 1183C mode 2: the second copy at VRAM y + 0x100, rows reversed
        for(std::uint32_t y=0;y<sky.height;++y)std::copy_n(sky.rgba.begin()+std::size_t(sky.height-1-y)*sky.width*4,sky.width*4,cloud.rgba.begin()+std::size_t(y)*sky.width*4);
        doubled(sky);doubled(cloud);
        logo_bright=logo;for(std::size_t i=0;i<logo_bright.rgba.size();i+=4)for(unsigned c=0;c<3;++c)logo_bright.rgba[i+c]=std::uint8_t(std::min(255u,2u*logo.rgba[i+c]));
        native_title_logo_vertices(logo_sxy);
        for(std::size_t i=0;i<bolt.rgba.size();i+=4){   // additive bolt: alpha = brightest channel, colour normalised
            const auto peak=std::max({bolt.rgba[i],bolt.rgba[i+1],bolt.rgba[i+2]});
            if(!bolt.rgba[i+3]||!peak){bolt.rgba[i+3]=0;continue;}
            for(unsigned c=0;c<3;++c)bolt.rgba[i+c]=std::uint8_t(unsigned(bolt.rgba[i+c])*255u/peak);
            bolt.rgba[i+3]=peak;
        }
        loaded=true;return true;
    }
    // 12660's layers: behind the background world's geometry, so call it right after begin_frame.
    bool draw_backdrop(RendererD3D11& r,const NativeFrontEndBackdrop& b,std::string& error){
        const float sx=float(r.width())/512.0f,sy=float(r.height())/240.0f;
        const auto layer=[&](const Picture& p,std::uint32_t scroll,float opacity){
            const auto u=scroll&0x1ffu;
            return r.draw_text_rgba(p.rgba.data()+std::size_t(u)*4,512,256,p.width*4,0,0,512*sx,256*sy,opacity,error);};
        if(!layer(sky,b.scroll_7ba54>>1,1)||!layer(cloud,b.scroll_7ba54,0.5f))return false;
        if(b.lightning&&!r.draw_text_rgba(bolt.rgba.data(),bolt.width,bolt.height,bolt.width*4,float(b.x_7c820)*sx,float(b.y_7c824)*sy,
            float(bolt.width)*sx,float(bolt.height)*sy,1,error))return false;
        ++draws;return true;
    }
    // Item 85: the front-end fade's phase (284F4) over everything drawn, black at min(phase, 256) / 256.
    static bool draw_fade(RendererD3D11& r,const NativeFrontEndFade& fade,std::string& error){
        if(fade.draw<=0){error.clear();return true;}
        static const std::uint8_t black[4]={0,0,0,255};
        return r.draw_text_rgba(black,1,1,4,0,0,float(r.width()),float(r.height()),float(std::min(fade.draw,256))/256.0f,error);
    }
    // The title's calls (native_front_end_title_step): logo, the 19F04 items (cursor = gold), the copyright line.
    bool draw_title(RendererD3D11& r,NativeSaveScreenView& text,const NativeSaveMenuResult& calls,const NativePcText* pc,
        const hp1_native::text::GameStrings* original,std::string& error){
        const float sx=float(r.width())/512.0f,sy=float(r.height())/240.0f,cx=float(r.width())/2;
        if(!loaded){error="Title view not loaded";return false;}
        for(const auto& c:calls.calls){
            if(c.pc==native_title_logo){
                std::array<NativeTitleLogoQuad,256> quads{};native_title_logo_quads(logo_sxy,c.a[0],quads);
                for(std::uint32_t i=0;i<256;++i){
                    const auto& q=quads[i];const std::uint32_t col=i%16,row=i/16;
                    const float x0=float(std::int16_t(q.xy[0]))*sx,y0=float(std::int16_t(q.xy[0]>>16))*sy;
                    const float x1=float(std::int16_t(q.xy[3]))*sx,y1=float(std::int16_t(q.xy[3]>>16))*sy;
                    const auto offset=(std::size_t(row)*10*logo.width+std::size_t(col)*28)*4;
                    if(!r.draw_text_rgba(logo.rgba.data()+offset,28,10,logo.width*4,x0,y0,x1-x0,y1-y0,1,error))return false;
                    const unsigned mean=(unsigned(q.shade[0])+q.shade[1]+q.shade[2]+q.shade[3])/4;
                    if(mean>0x80&&!r.draw_text_rgba(logo_bright.rgba.data()+offset,28,10,logo.width*4,x0,y0,x1-x0,y1-y0,float(mean-0x80)/127.0f,error))return false;
                }
            }else if(c.pc==native_menu_title_option){
                if(!text.text(r,NativeSaveScreenView::pc_text(pc,original,c.a[0]),cx,float(c.a[1])*sy,c.a[2]==c.a[3]?0xffd84a:0xb4b4b4,error))return false;
            }else if(c.pc==native_menu_text){
                // 1A044's y is the line's top; the PC centres its text, so the bottom line stays inside the frame.
                if(!text.text(r,NativeSaveScreenView::pc_text(pc,original,c.a[0]),cx,std::min(float(c.a[1]),229.0f)*sy,0xc8c8c8,error))return false;
            }
        }
        return true;
    }
};
}
