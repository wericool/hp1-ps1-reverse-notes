#pragma once
#include "native-world-labels.h"
#include "renderer_d3d11.h"
#include "hp1_text_layout.h"
#include <map>
#include <algorithm>
namespace hp1native {
// Windows presentation policy: modern square-DIP font/kerning, source512x256
// anchors. No original glyph widths, primitive lists or simulation updates.
class NativeWorldLabelView {
    struct Entry {unsigned width=0,height=0;hp1_text::Result layout;std::vector<std::uint8_t> rgba,shadow;};
    std::map<std::u16string,Entry> cache_;
public:
    std::uint64_t draws=0;
    void reset(){cache_.clear();}
    bool draw(RendererD3D11& renderer,const NativeWorldLabelState& state,std::string& error){
        for(const auto& label:state.visible){
            if(label.text.empty())continue;
            if(!cache_.count(label.text)&&cache_.size()>=64)cache_.clear();
            auto& entry=cache_[label.text];
            if(entry.width!=renderer.width()||entry.height!=renderer.height()){
                hp1_text::Request request;request.text=label.text;request.wrap=false;
                request.font_size=std::clamp(float(renderer.width())/40.f,18.f,42.f);
                request.max_width=float(renderer.width());request.max_height=float(renderer.height());
                if(!hp1_text::layout(request,entry.layout)){error=std::string("World label layout: ")+hp1_text::error_name(entry.layout.error);return false;}
                entry.rgba.resize(entry.layout.alpha.size()*4);
                entry.shadow.assign(entry.rgba.size(),0);
                for(std::size_t p=0;p<entry.layout.alpha.size();++p){entry.rgba[4*p]=entry.rgba[4*p+1]=entry.rgba[4*p+2]=255;entry.rgba[4*p+3]=entry.layout.alpha[p];}
                for(std::size_t p=0;p<entry.layout.alpha.size();++p)entry.shadow[4*p+3]=std::uint8_t(unsigned(entry.layout.alpha[p])*3/4);
                entry.width=renderer.width();entry.height=renderer.height();
            }
            if(entry.rgba.empty())continue;
            const auto& l=entry.layout;
            const auto x=float(label.x)*float(renderer.width())/512.f-l.width*(label.left_aligned?0.f:label.right_aligned?1.f:.5f)+float(l.ink_left);
            const auto y=float(label.y)*float(renderer.height())/256.f-l.baseline+float(l.ink_top);
            if(!renderer.draw_text_rgba(entry.shadow.data(),unsigned(l.ink_width),unsigned(l.ink_height),unsigned(l.ink_width)*4,x+1,y+1,float(l.ink_width),float(l.ink_height),1,error))return false;
            if(!renderer.draw_text_rgba(entry.rgba.data(),unsigned(l.ink_width),unsigned(l.ink_height),unsigned(l.ink_width)*4,x,y,float(l.ink_width),float(l.ink_height),1,error))return false;
            ++draws;
        }
        return true;
    }
};
}
