#include "native_menu_view.h"
#include "native_menu.h"
#include "scene_asset.h"
#include "hp1_text_layout.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace hp1native { namespace {
constexpr std::uint64_t max_pixels = 16u * 1024u * 1024u;
constexpr std::size_t max_labels = 96;
constexpr std::size_t max_label_pixels = 2u * 1024u * 1024u;
struct Image {
    std::uint32_t width=0, height=0;
    std::vector<std::uint8_t> rgba;
};
bool bounded(std::uint32_t w,std::uint32_t h) {
    return w&&h&&w<=8192&&h<=8192&&std::uint64_t(w)*h<=max_pixels;
}
bool paint(RendererD3D11& renderer,const Image& image,float x,float y,float opacity,std::string& error) {
    if(!image.width||!image.height)return true;
    return renderer.draw_text_rgba(image.rgba.data(),image.width,image.height,image.width*4,x,y,
        float(image.width),float(image.height),opacity,error);
}
struct Label {
    std::u16string text;
    int size=0,width=0,height=0;
    unsigned color=0;
    Image image;
    float layout_height=0;
};
struct Hit {float left=0,top=0,right=0,bottom=0;int row=-1;};
} // namespace
struct NativeMenuView::State {
    bool ready=false;
    Image sky,sky2,logo;
    std::uint32_t viewport_w=0,viewport_h=0;
    std::vector<Label> labels;
    std::size_t label_pixels=0;
    std::vector<Hit> hits;
    const Label& label(const std::u16string& text,int size,int width,int height,unsigned color) {
        for(const auto& item:labels)if(item.text==text&&item.size==size&&item.width==width&&item.height==height&&item.color==color)return item;
        hp1_text::Request request;request.text=text;request.family=u"Georgia";request.font_size=float(size);
        request.max_width=float(width);request.max_height=float(height);request.wrap=true;
        request.alignment=hp1_text::Alignment::center;
        hp1_text::Result result;
        for(;;) {
            if(!hp1_text::layout(request,result))throw std::runtime_error(std::string("Menu Georgia: ")+hp1_text::error_name(result.error));
            if(!result.overflow_x&&!result.overflow_y)break;
            if(request.font_size<=9)throw std::runtime_error("Menu label exceeds adaptive layout");
            request.font_size-=1;
        }
        Label next;next.text=text;next.size=size;next.width=width;next.height=height;next.color=color;next.layout_height=result.height;
        if(result.ink_width>0&&result.ink_height>0) {
            if(!bounded(std::uint32_t(result.ink_width),std::uint32_t(result.ink_height)))throw std::runtime_error("Menu label raster bound");
            next.image.width=std::uint32_t(result.ink_width);next.image.height=std::uint32_t(result.ink_height);
            next.image.rgba.resize(result.alpha.size()*4);
            const std::array<std::array<std::uint8_t,3>,4> colors{{{{238,224,194}},{{242,196,83}},{{142,142,144}},{{223,209,170}}}};
            const auto rgb=colors.at(color);
            for(std::size_t i=0;i<result.alpha.size();++i){for(unsigned c=0;c<3;++c)next.image.rgba[i*4+c]=rgb[c];next.image.rgba[i*4+3]=result.alpha[i];}
        }
        const auto pixels=next.image.rgba.size()/4;
        if(pixels>max_label_pixels)throw std::runtime_error("Menu label cache pixel bound");
        while(!labels.empty()&&(labels.size()>=max_labels||label_pixels+pixels>max_label_pixels)) {
            label_pixels-=labels.front().image.rgba.size()/4;labels.erase(labels.begin());
        }
        label_pixels+=pixels;labels.push_back(std::move(next));return labels.back();
    }
};
NativeMenuView::NativeMenuView():state_(std::make_unique<State>()) {}
NativeMenuView::~NativeMenuView()=default;
bool NativeMenuView::load(const std::filesystem::path& root,std::string& error) {
    error.clear();state_->hits.clear();
    try {
        auto next=std::make_unique<State>();
        const auto read=[&](const wchar_t* name,Image& image) {
            if(!load_rgba_png(root/L"extracted/assets/images"/name,image.rgba,image.width,image.height,error))return false;
            if(!bounded(image.width,image.height)||image.rgba.size()!=std::size_t(image.width)*image.height*4){error="Menu original bitmap extent";return false;}return true;
        };
        if(!read(L"SKY.PNG",next->sky)||!read(L"SKY2.PNG",next->sky2)||!read(L"UK_TEXT.PNG",next->logo))return false;
        if(next->logo.width!=448||next->logo.height!=160){error="Original gold title canvas must be448x160";return false;}
        next->ready=true;state_=std::move(next);return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
bool NativeMenuView::draw(RendererD3D11& renderer,const NativeMenu& menu,double seconds,std::string& error) {
    error.clear();auto& s=*state_;s.hits.clear();
    if(!menu.active())return true;
    if(!s.ready){error="Menu original art is not loaded";return false;}
    if(!renderer.width()||!renderer.height()||renderer.width()>8192||renderer.height()>8192||!std::isfinite(seconds)){error="Menu requires bounded viewport and finite time";return false;}
    try {
        const auto w=renderer.width(),h=renderer.height();const float fw=float(w),fh=float(h);
        if(s.viewport_w!=w||s.viewport_h!=h) {
            s.viewport_w=w;s.viewport_h=h;
            s.labels.clear();s.label_pixels=0;
        }
        const bool main=menu.screen==MenuScreen::Main;
        // This overlay is an explicit PC presentation policy, not an exact
        // recovery of original pause rendering or original cloud animation.
        const float opacity=main?1.0f:0.88f;
        const auto cloud=[&](const Image& image,float alpha) {
            const float scale=std::max(fw/image.width,fh/image.height);
            const float cw=image.width*scale,ch=image.height*scale;
            return renderer.draw_text_rgba(image.rgba.data(),image.width,image.height,image.width*4,
                (fw-cw)*0.5f,(fh-ch)*0.5f,cw,ch,alpha,error);
        };
        if(!cloud(s.sky,opacity)||!cloud(s.sky2,float(0.18+0.12*std::sin(seconds*0.13))*opacity))return false;
        const auto rows=menu.rows();if(rows.empty())return true;
        const bool long_list=rows.size()>7;
        const float top=std::max(6.0f,fh*0.025f);
        const float max_logo_height=fh*(main?0.40f:long_list?0.12f:0.19f);
        const float logo_scale=std::min(fw*0.90f/448.0f,max_logo_height/160.0f);
        const auto logo_w=std::max(1u,std::uint32_t(std::lround(448*logo_scale)));
        const auto logo_h=std::max(1u,std::uint32_t(std::lround(160*logo_scale)));
        if(!renderer.draw_text_rgba(s.logo.rgba.data(),s.logo.width,s.logo.height,s.logo.width*4,
            (fw-logo_w)*0.5f,top,float(logo_w),float(logo_h),1,error))return false;
        const int text_width=std::max(1,int(fw*0.86f));float y=top+logo_h+fh*0.025f;
        const auto text=[&](const std::u16string& content,int size,int height,unsigned color,float center_y) {
            const auto& label=s.label(content,size,text_width,height,color);
            return paint(renderer,label.image,(fw-label.image.width)*0.5f,center_y-label.image.height*0.5f,1,error);
        };
        if(!main) {
            const int title_size=std::max(12,int(std::min(fh*0.047f,34.0f)));
            const float title_space=title_size*2.6f;
            if(!text(menu.title(),title_size,int(title_space),1,y+title_space*0.5f))return false;
            y+=title_space+fh*0.015f;
        }
        const float bottom=fh-std::max(8.0f,fh*0.04f);
        const float notice_space=menu.notice.empty()?fh*0.025f:std::max(28.0f,fh*0.12f);
        const float row_space=std::min(std::max(18.0f,fh*0.077f),(bottom-y-notice_space)/float(rows.size()));
        if(row_space<12){error="Menu viewport cannot fit rows and notice";return false;}
        const int font_size=std::max(9,int(std::min(32.0f,row_space*0.60f)));
        std::vector<Hit> hits;hits.reserve(rows.size());
        for(std::size_t i=0;i<rows.size();++i) {
            const float row_y=y+float(i)*row_space;
            const unsigned color=!rows[i].enabled?2u:int(i)==menu.selected?1u:0u;
            if(!text(rows[i].text,font_size,int(row_space),color,row_y+row_space*0.5f))return false;
            if(rows[i].enabled)hits.push_back({fw*0.07f,row_y,fw*0.93f,row_y+row_space,int(i)});
        }
        if(!menu.notice.empty()) {
            const int size=std::max(9,int(std::min(23.0f,fh*0.033f)));
            if(!text(menu.notice,size,int(notice_space),3,y+float(rows.size())*row_space+notice_space*0.5f))return false;
        }
        s.hits=std::move(hits);return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
int NativeMenuView::hit_test(int x,int y) const {
    for(const auto& hit:state_->hits)if(x>=hit.left&&x<hit.right&&y>=hit.top&&y<hit.bottom)return hit.row;
    return -1;
}
} // namespace hp1native
