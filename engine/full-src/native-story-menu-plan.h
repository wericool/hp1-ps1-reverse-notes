#pragma once
#include "native-save-menu.h"
namespace hp1native {
struct NativeStoryDrawPlan {
    struct Picture {unsigned source_x,screen_y,clut_y,semi,shade;};
    std::vector<Picture> pictures;
    NativeSaveMenuResult labels;
    bool reset_text=false;
};
inline NativeStoryDrawPlan plan_native_story_draw(unsigned pad,unsigned cursor,unsigned bonus){
    NativeStoryDrawPlan p;
    if(pad<2){
        p.reset_text=true;
        if(!pad){p.labels.calls.push_back({native_menu_text,{127,100}});p.labels.calls.push_back({native_menu_text,{128,120}});}
        else p.labels.calls.push_back({native_menu_text,{193,100}});
        return p;
    }
    const unsigned row0=cursor?64:128,row1=cursor?128:64;
    p.pictures={{512,24,501,0,row0},{640,120,502,bonus?0u:1u,row1}};
    p.labels.calls.push_back({0x19d98,{141,72,row0,row0,row0,0},290});
    p.labels.calls.push_back({0x19d98,{143,168,row1,row1,row1,0},290});
    p.labels.calls.push_back({native_menu_line,{173,220,128,128,128}});
    return p;
}
struct NativeStoryCheckPlan {
    unsigned cursor=0,next=0;
    bool fade=false,restore=false,back=false;
    struct Sound {unsigned kind;bool up;};
    std::vector<Sound> sounds;
};
inline NativeStoryCheckPlan plan_native_story_check(unsigned callback,unsigned done,unsigned pressed,unsigned cursor,unsigned bonus,unsigned next_mode){
    NativeStoryCheckPlan p;p.cursor=cursor;p.next=next_mode;
    if(callback){p.restore=done!=0;return p;}
    if(pressed&0x4000){
        if(cursor!=1||bonus){p.next=cursor==1?12:3;p.fade=true;p.sounds.push_back({1,false});}
    }else if(pressed&0x1000){
        p.next=6;p.fade=p.back=true;p.sounds.push_back({2,false});
    }else{
        if((pressed&0x10)&&p.cursor==1){p.cursor=0;p.sounds.push_back({0,true});}
        if((pressed&0x40)&&p.cursor==0){p.cursor=1;p.sounds.push_back({0,false});}
    }
    return p;
}
}
