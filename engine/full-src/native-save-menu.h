#pragma once
// r607: the game's save/load screen (frame body 0x318B8, state word 0x7C7F0 / table 0x763EC, pad handlers 24D34 -> 33844 / 33910 /
// 33968 / 3129C, slot cursor 336C4) as native code over the PC save file (native-save-storage.h). Game logic (states, choices,
// slot cursor, timers, which text lines and Yes/No options are shown, every pad decision) is the original, transliterated and
// checked against the original code. The PS1 memory-card I/O is replaced, state by state:
//   state 0  "Checking": card poll + 30CBC/31148 result -> one read of the save file, then the ORIGINAL 30F4C.. result branches
//            (file found = HP save block found; missing = no block; folder unavailable = no card (state 1); damaged = state 2).
//   state 11 create block (33FD8 + 30B8C + 5F71C/5F170) -> write a file of three zero slots; result -> 337E0 (30 ok / 27 failed).
//   state 16/17/18 save (172DC/173CC/17470/5E7C8 write) -> 16 keeps the original "Saving" countdown, 17 = native_save_prepare_slot
//            (33D88 + 17470), 18 = write that one slot; ok -> the original 32C9C.. success words, failure -> 30C14 (state 27).
//   state 23 load read (5EAD8/5ECA4) -> re-read the file; 30B44 sum check as the original (13 ok / 24 failed).
//   states 7/8/10/28 (card unformatted / formatting) cannot occur with a PC file and refuse.
// Calls that change game data or presentation outside this screen (3407C new-game slot init, 25F70 default options, 33AE0 /
// 33BAC progress tables, 2A2C8, 4C6F8, 535A0 slot list, 33C34 load apply of state 13) are returned as typed calls, in the
// original order, for the frame driver (step 4). Text calls carry the ENGLISH.BIN string id; native draws them through
// native-pc-text.h (PC wording), never from heap bytes.
#include "native-save-storage.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>
namespace hp1native {
struct NativeSaveMenuState {
    std::uint32_t state=0;                 // 7C7F0
    std::int32_t slot=-1;                  // 7D324 (-1 = none)
    std::uint32_t slot_d358=0,slot_77940=0;// 7D358, 77940
    std::uint32_t choice_934=0,choice_938=0,choice_93c=0,choice_95c=0; // 77934/38/3C/5C (Yes = 1)
    std::int32_t timer=0;                  // 781A8
    std::uint8_t finished=0,flag_475=0;    // 78474 (= GP+E7C), 78475
    std::uint32_t mode_77600=0,control_77610=0,bonus_7ba38=0;
    std::uint32_t pad=0;                   // 78E38 pressed-edge bits (0x4000 cleared by some handlers)
    std::uint32_t pause_789cc=0,controller_78de4=2,text_7d304=0;
    bool pad_words_cleared=false;           // 12D74 ran (the caller clears its other pad words)
    std::uint32_t clear_78e0c=0,clear_78dfc=0,clear_78df8=0;
    std::uint32_t write_status_79154=0,found_7794c=0,write_progress_77954=0,used_blocks_77948=0;
    std::uint32_t total_sum_82f20=0;       // 0x811A0+0x1D80
    std::uint32_t card_index_78ef8=0;
    // GP = 0x775F8: E64 0x7845C, E68 0x78460, E74 0x7846C, E78 0x78470 (Yes/No of "save?"), E80 0x78478, E84 0x7847C (screen opened
    // from the front end = load menu; 0 = in-game save), E8C 0x78484 (new game being started), E90 0x78488, E94 0x7848C (loading),
    // E98 0x78490 (saving), E9C 0x78494.
    std::uint32_t gp_e64=0,gp_e68=0,gp_e74=0,gp_e78=0,gp_e80=0,gp_e84=0,gp_e8c=0,gp_e90=0,gp_e94=0,gp_e98=0,gp_e9c=0;
};
struct NativeSaveMenuCall {std::uint32_t pc=0;std::array<std::uint32_t,6> a{};std::uint32_t arg6=0;};
// Leaves/effects (pc of the original callee).
inline constexpr std::uint32_t native_menu_text=0x1A044,native_menu_line=0x19E98,native_menu_option=0x19F44,
    native_menu_sound=0x4CDD0,native_menu_sound_play=0x4CD3C,native_menu_slot_list=0x535A0,
    native_menu_new_game_slot=0x3407C,native_menu_default_options=0x25F70,native_menu_reset_tables=0x33AE0,
    native_menu_merge_tables=0x33BAC,native_menu_front_end_exit=0x2A2C8,native_menu_resume=0x4C6F8,native_menu_load_apply=0x33C34;
struct NativeSaveMenuResult {std::vector<NativeSaveMenuCall> calls;};
// PC storage seam (the memory card's replacement). Missing file = no saves; Damaged/IoFailure as native-save-storage.h.
struct NativeSaveMenuBackend {
    virtual ~NativeSaveMenuBackend()=default;
    virtual NativeSaveFileStatus read(SelectedSaveSlots&,std::string&)=0;
    virtual bool write_slot(const SelectedSaveSlots&,std::size_t,std::string&)=0;
    virtual bool create(std::string&)=0; // a fresh file of three zero slots
};
struct NativeSaveFileMenuBackend final:NativeSaveMenuBackend {
    std::filesystem::path path;
    explicit NativeSaveFileMenuBackend(std::filesystem::path p):path(std::move(p)){}
    NativeSaveFileStatus read(SelectedSaveSlots& s,std::string& e)override{return read_native_save_file(path,s,e);}
    bool write_slot(const SelectedSaveSlots& s,std::size_t i,std::string& e)override{return write_native_save_slot(path,s,i,e);}
    bool create(std::string& e)override{
        SelectedSaveSlots zero;for(std::size_t i=0;i<native_save_slot_count;++i){zero.bytes[i].fill(0);zero.known[i].set();}
        std::error_code ec;if(std::filesystem::exists(path,ec))std::filesystem::remove(path,ec);
        for(std::size_t i=0;i<native_save_slot_count;++i)if(!write_native_save_slot(path,zero,i,e))return false;
        return true;
    }
};
namespace save_menu_detail {
struct Run {
    NativeSaveMenuState& m;NativeSaveMenuResult& out;
    void call(std::uint32_t pc,std::array<std::uint32_t,6> a={}){out.calls.push_back({pc,a});}
    void sound(std::uint32_t kind){call(native_menu_sound,{0,kind});call(native_menu_sound_play);}
    void text(std::uint32_t id,std::uint32_t y){call(native_menu_text,{id,y});}
    void line(std::uint32_t id,std::uint32_t y){call(native_menu_line,{id,y,128,128,128});}
    void option(std::uint32_t id,std::uint32_t y,std::uint32_t value,std::uint32_t selected,std::uint32_t tag,std::uint32_t x){
        call(native_menu_option,{id,y,value,selected,tag,x});}
    void yes_no(std::uint32_t y,std::uint32_t selected){option(201,y,1,selected,5,224);option(126,y,0,selected,4,288);}
    // Left (0x80) selects Yes, right (0x20) selects No; one sound per change.
    void toggle_left_first(std::uint32_t& w){
        if((m.pad&0x80)&&w==0){sound(0);w=1;}else if((m.pad&0x20)&&w!=0){sound(0);w=0;}
    }
    // 336C4.
    void slot_cursor(){
        if(m.slot==-1)m.slot=0;
        if((m.pad&0x80)&&m.slot!=0){--m.slot;sound(0);}
        else if((m.pad&0x20)&&std::uint32_t(m.slot)<2){++m.slot;sound(0);}
    }
    void open_menu(){m.state=5;slot_cursor();}           // 30BE8
    void clear_slot(){m.slot=-1;m.slot_d358=0;}           // 30BCC
    void write_failed(){m.timer=30;m.state=27;}           // 30C14
};
inline bool slot_used(const SelectedSaveSlots& slots,std::int32_t slot,std::uint8_t& out,std::string& error){
    if(slot<0||slot>2){error="Save menu slot cursor outside the three game slots";return false;}
    if(!slots.known[std::size_t(slot)][0]){error="Save menu slot used byte unknown";return false;}
    out=slots.bytes[std::size_t(slot)][0];return true;
}
}
// 30F4C..31124 (card read result, s3 = 0 used bytes): what the game decides once the HP save file was looked up and (if found)
// its three slots read into 0x813A0.
inline bool native_save_menu_check_result(NativeSaveMenuState& m,bool found,const SelectedSaveSlots& slots,const SelectedProgressImage&,
    NativeSaveMenuResult& out,std::string& error){
    save_menu_detail::Run run{m,out};m.found_7794c=found?1:0;
    if(found){
        if(m.state==0){
            if(m.gp_e84==0)m.choice_938=0;
            run.open_menu();
            for(std::size_t i=0;i<native_save_slot_count;++i){
                if(!slots.known[i].all()){error="Save menu slot bytes unknown";return false;}
                if(!native_save_slot_valid(slots.bytes[i])){
                    m.choice_938=0;if(m.state!=2){m.state=2;m.choice_934=0;}
                    error.clear();return true;
                }
            }
            if(m.gp_e84==0&&m.total_sum_82f20!=0&&native_save_total_sum(slots)!=m.total_sum_82f20){m.choice_938=0;m.state=33;}
        }
    }else{
        m.gp_e90=1;
        if(m.state!=14&&m.state!=12){if(m.state!=6)m.choice_93c=0;m.state=6;}
    }
    m.used_blocks_77948=0;error.clear();return true;
}
// 311C8: the card layer reported "no card" (1) / "damaged" (2).
inline void native_save_menu_card_state(NativeSaveMenuState& m,std::uint32_t state){
    if(m.state!=state){m.state=state;m.choice_934=0;}
}
// 3129C (cross pressed): returns 0 stay, 1 finished, 2 back (24CA4(1)), 3 leave (24CA4(0)).
inline bool native_save_menu_cross(NativeSaveMenuState& m,SelectedSaveSlots& slots,SelectedProgressImage& progress,
    NativeSaveMenuResult& out,std::uint32_t& result,std::string& error){
    using namespace save_menu_detail;Run run{m,out};result=0;const auto s=m.state;
    if(s==12||s==14||s==1||s==2){
        run.clear_slot();run.sound(1);
        if(m.choice_934==0){result=2;return true;}
        if(m.gp_e84==0){result=3;return true;}
        run.call(native_menu_default_options);result=3;return true;
    }
    if(s==33){
        if(m.choice_938==0){result=3;return true;}
        run.sound(1);run.open_menu();return true;
    }
    if(s==21){
        m.pad&=~0x4000u;run.sound(1);
        if(m.gp_e78!=0){if(m.slot==-1)run.open_menu();else m.state=31;}
        else{m.gp_e78=0;m.state=32;}
        return true;
    }
    if(s==31){m.pad&=~0x4000u;run.sound(1);m.state=m.gp_e78!=0?15:21;return true;}
    if(s==32){m.pad&=~0x4000u;run.sound(1);if(m.gp_e78==0){m.state=21;return true;}result=3;return true;}
    if(s==4){
        if(m.choice_938==0){run.sound(1);run.open_menu();return true;}
        run.sound(1);
        if(m.gp_e84!=0){
            run.call(native_menu_new_game_slot,{std::uint32_t(m.slot),0});
            if(m.gp_e8c==0)run.call(native_menu_reset_tables,{1});
        }
        run.slot_cursor();
        if(m.gp_e8c==0){m.state=15;return true;}
        std::uint8_t used=0;if(!slot_used(slots,m.slot,used,error))return false;
        if(used){m.state=22;m.timer=40;}else m.state=15;
        return true;
    }
    if(s==5){
        run.sound(1);m.slot_d358=1;m.slot_77940=std::uint32_t(m.slot);
        std::uint8_t used=0;if(!slot_used(slots,m.slot,used,error))return false;
        if(used){
            if(m.gp_e84!=0&&m.gp_e8c==0){m.state=22;m.timer=40;}
            else{m.choice_938=0;m.state=4;}
            return true;
        }
        if(m.gp_e84!=0){
            run.call(native_menu_new_game_slot,{std::uint32_t(m.slot),0});
            if(m.gp_e8c==0)run.call(native_menu_reset_tables,{1});
            m.state=15;return true;
        }
        if(m.gp_e8c!=0){
            if(!progress.primary_known[0xa]||!progress.primary_known[0xb]||!progress.primary_known[0xc]||!progress.primary_known[0xd]){
                error="Save menu new-game location bytes unknown";return false;}
            run.call(native_menu_new_game_slot,{std::uint32_t(m.slot),1});
            progress.primary[0xa]=1;progress.primary[0xb]=1;progress.primary[0xc]=7;progress.primary[0xd]=0;
        }
        m.state=15;return true;
    }
    if(s==6){
        run.sound(1);
        if(m.choice_93c!=0){m.state=29;m.timer=20;return true;}   // 3424C
        if(m.state!=14)m.choice_934=0;
        m.state=14;return true;
    }
    return true;
}
// 33844 (circle): load menu on a used slot -> "Overwrite and start new game" question. Always returns 0 to 24D34.
inline bool native_save_menu_circle(NativeSaveMenuState& m,const SelectedSaveSlots& slots,NativeSaveMenuResult& out,std::string& error){
    save_menu_detail::Run run{m,out};
    if(m.state!=5||m.gp_e84==0)return true;
    std::uint8_t used=0;if(!save_menu_detail::slot_used(slots,m.slot,used,error))return false;
    if(used){run.sound(1);m.choice_938=0;m.state=4;}
    return true;
}
// 33910 (square): load menu -> "Begin new game without saving".
inline bool native_save_menu_square(NativeSaveMenuState& m,NativeSaveMenuResult& out){
    if(m.state!=5||m.gp_e84==0)return false;
    out.calls.push_back({native_menu_new_game_slot,{256,0}});m.state=26;return true;
}
// 33968 (triangle): may this state go back?
inline bool native_save_menu_triangle(const NativeSaveMenuState& m)noexcept{
    if(m.gp_e84!=0){const auto s=m.state;return s==5||s==12||s==14||s==6||s==1||s==7||s==2;}
    return m.state==5;
}
// 24CA4.
inline void native_save_menu_leave(NativeSaveMenuState& m,bool back,NativeSaveMenuResult& out){
    m.flag_475=0;
    if(m.gp_e84!=0){m.mode_77600=back?2:(m.bonus_7ba38!=0?13:3);return;}
    m.control_77610=0;out.calls.push_back({native_menu_resume});
}
// 24D34: the screen's pad step.
inline bool native_save_menu_input(NativeSaveMenuState& m,SelectedSaveSlots& slots,SelectedProgressImage& progress,
    NativeSaveMenuResult& out,std::string& error,bool bonus_known=true){
    using namespace save_menu_detail;Run run{m,out};
    const auto leave_forward=[&](){
        // 24CA4 reads 7BA38 only for a forward exit from the load menu.
        if(m.gp_e84&&!bonus_known){error="Load24CA4 forward exit needs actual 7BA38";return false;}
        native_save_menu_leave(m,false,out);return true;
    };
    const auto exit_front_end=[&]{if(m.gp_e84!=0)run.call(native_menu_front_end_exit,{1});};
    if(m.finished!=0){
        exit_front_end();if(!leave_forward())return false;
        if(m.state==26){m.slot=-1;m.slot_d358=0;}
        error.clear();return true;
    }
    if(m.timer==0&&(m.state==19||m.state==25)){m.finished=1;error.clear();return true;}
    if(m.pad&0x2000){if(!native_save_menu_circle(m,slots,out,error))return false;}
    if((m.pad&0x8000)&&native_save_menu_square(m,out)){m.finished=1;run.sound(1);}
    if((m.pad&0x1000)&&native_save_menu_triangle(m)){run.sound(2);exit_front_end();native_save_menu_leave(m,true,out);}
    if(m.pad&0x4000){
        std::uint32_t r=0;if(!native_save_menu_cross(m,slots,progress,out,r,error))return false;
        if(r==1){run.sound(1);m.finished=1;}
        else if(r==2){run.sound(1);exit_front_end();native_save_menu_leave(m,true,out);}
        else if(r==3){run.sound(1);exit_front_end();if(!leave_forward())return false;}
    }
    error.clear();return true;
}
// 318B8: one frame of the screen (drawing, Yes/No toggles, timers, PC storage steps).
inline bool native_save_menu_frame(NativeSaveMenuState& m,SelectedSaveSlots& slots,SelectedProgressImage& progress,
    NativeSaveMenuBackend& storage,NativeSaveMenuResult& out,std::string& error){
    using namespace save_menu_detail;Run run{m,out};
    // 12D74 (scene callback 789CC active): clears the pad words 78E04/08/10/14/2C/34/38 and 78D90; of these the screen reads 78E38.
    if(m.pause_789cc!=0){m.pad=0;m.pad_words_cleared=true;}
    m.clear_78e0c=m.clear_78dfc=m.clear_78df8=0;
    if(m.controller_78de4<2){
        m.text_7d304=0;
        if(m.controller_78de4==0){run.text(127,110);run.text(128,130);}else run.text(193,110);
        error.clear();return true;
    }
    switch(m.state){
    case 0:{
        // PC replacement of the card poll + 30CBC: one look at the save file.
        SelectedSaveSlots read=slots;std::string e;const auto status=storage.read(read,e);
        if(status==NativeSaveFileStatus::IoFailure)native_save_menu_card_state(m,1);
        else if(status==NativeSaveFileStatus::Damaged)native_save_menu_card_state(m,2);
        else{
            const bool found=status==NativeSaveFileStatus::Ok;if(found)slots=read;
            m.gp_e90=0;if(!native_save_menu_check_result(m,found,slots,progress,out,error))return false;
        }
        if(m.gp_e9c!=0)break;
        if(m.write_status_79154==15&&m.found_7794c==0)break;
        run.text(86,100);break;
    }
    case 1:case 2:case 12:case 14:{
        if(m.state==1){run.text(106,70);run.text(107,90);run.text(108,110);run.text(109,130);}
        else if(m.state==2){run.text(95,80);run.text(112,110);run.text(113,130);}
        else if(m.state==12){run.text(98,70);run.text(99,87);run.text(100,104);run.text(101,121);run.text(102,138);run.text(103,155);}
        else run.text(105,80);
        const std::uint32_t question=m.state==1||m.state==12?121:87;
        const std::uint32_t qy=m.state==1?170:m.state==2?160:m.state==12?180:120;
        const std::uint32_t oy=m.state==1?190:m.state==2?180:m.state==12?200:140;
        if(m.gp_e84!=0){
            run.line(173,30);run.text(question,qy);run.yes_no(oy,m.choice_934);run.toggle_left_first(m.choice_934);
        }else{
            run.text(198,m.state==12?200:m.state==14?140:160);m.choice_934=1;
        }
        break;
    }
    case 4:
        run.line(161,30);run.text(110,80);run.yes_no(120,m.choice_938);run.toggle_left_first(m.choice_938);break;
    case 5:{
        m.gp_e68=m.card_index_78ef8;run.call(native_menu_slot_list);
        if(m.gp_e84!=0){
            std::uint8_t used=0;if(!slot_used(slots,m.slot,used,error))return false;
            if(used){run.line(80,30);run.line(81,47);run.line(5,64);}else{run.line(125,30);run.line(5,48);}
        }else{run.line(157,30);run.line(22,48);}
        run.line(176,220);run.slot_cursor();break;
    }
    case 6:
        run.line(m.gp_e84!=0?173:161,30);run.text(105,80);run.text(88,120);run.yes_no(140,m.choice_93c);
        run.toggle_left_first(m.choice_93c);break;
    case 21:case 31:case 32:{
        m.choice_938=0;
        if((m.pad&0x20)&&m.gp_e78!=0){run.sound(0);m.gp_e78=0;}
        else if((m.pad&0x80)&&m.gp_e78==0){run.sound(0);m.gp_e78=1;}
        run.line(161,30);run.line(m.state==21?94:4,80);run.yes_no(120,m.gp_e78);break;
    }
    case 11:{
        run.text(89,80);run.text(119,120);run.text(120,140);
        // 33FD8 (+ 3407C(256,0) in the load menu) + 30B8C + create/write: a file of three zero slots.
        for(std::size_t i=0;i<native_save_slot_count;++i){slots.bytes[i].fill(0);slots.known[i].set();}
        if(m.gp_e84!=0)run.call(native_menu_new_game_slot,{256,0});
        m.total_sum_82f20=native_save_total_sum(slots);
        std::string e;const bool ok=storage.create(e);
        run.clear_slot();m.gp_e90=1;
        if(m.write_status_79154==15){m.write_status_79154=4;m.gp_e9c=0;}               // 337E0
        if(ok){m.state=30;m.timer=20;}else run.write_failed();
        m.gp_e64=0;break;
    }
    case 13:{
        run.text(83,80);run.text(32,120);
        if(m.timer!=0){--m.timer;if(m.timer!=0)break;}
        if(m.finished!=0)break;
        // 33C34 (+ the option bytes kept when gp E8C) and 1120C / volumes: step 4 applies it.
        run.call(native_menu_load_apply,{m.gp_e8c!=0?1u:0u});
        m.state=m.gp_e8c!=0?34:25;break;
    }
    case 15:m.gp_e98=1;m.timer=20;m.state=16;break;
    case 16:{
        run.text(114,80);run.text(119,120);run.text(120,140);m.write_status_79154=4;
        if(m.timer>=2){--m.timer;break;}
        m.state=17;break;
    }
    case 17:{
        if(m.slot<0||m.slot>2){error="Save menu save slot unknown";return false;}
        if(!native_save_prepare_slot(progress,std::size_t(m.slot),slots,error))return false;
        m.state=18;break;
    }
    case 18:{
        m.total_sum_82f20=native_save_total_sum(slots);
        std::string e;
        if(!storage.write_slot(slots,std::size_t(m.slot),e)){run.write_failed();break;}
        m.write_status_79154=4;m.state=19;m.timer=0;m.gp_e98=0;break;
    }
    case 22:
        m.gp_e94=1;
        if(m.timer<11){m.state=23;break;}
        run.text(83,80);run.text(119,120);run.text(120,140);--m.timer;break;
    case 23:{
        if(m.slot<0||m.slot>2){error="Save menu load slot unknown";return false;}
        SelectedSaveSlots read=slots;std::string e;const auto status=storage.read(read,e);
        bool ok=status==NativeSaveFileStatus::Ok;
        if(ok){slots.bytes[std::size_t(m.slot)]=read.bytes[std::size_t(m.slot)];slots.known[std::size_t(m.slot)].set();
            ok=native_save_slot_valid(slots.bytes[std::size_t(m.slot)]);}
        if(ok){m.timer=45;m.state=13;}else{m.timer=60;m.state=24;}
        break;
    }
    case 24:
        run.text(83,80);run.text(96,120);
        if(m.timer!=0)--m.timer;else{m.gp_e94=0;m.state=0;}
        break;
    case 25:m.total_sum_82f20=native_save_total_sum(slots);m.gp_e94=0;break;
    case 27:
        run.text(114,80);run.text(96,120);
        if(m.timer!=0)--m.timer;else{m.write_status_79154=4;m.gp_e98=0;m.state=0;}
        break;
    case 29:
        if(m.timer!=0)--m.timer;else m.state=11;
        run.text(89,80);run.text(119,120);run.text(120,140);break;
    case 30:
        if(m.timer!=0)--m.timer;else m.state=0;
        run.text(89,80);run.text(133,120);break;
    case 33:
        run.text(90,70);run.text(116,90);run.text(117,110);run.text(110,150);run.line(161,30);run.yes_no(170,m.choice_938);
        run.toggle_left_first(m.choice_938);break;
    case 34:m.total_sum_82f20=native_save_total_sum(slots);m.gp_e94=0;run.call(native_menu_merge_tables);m.state=15;break;
    case 3:case 9:case 19:case 20:case 26:break;
    case 7:case 8:case 10:case 28:error="Memory card format states do not exist with a PC save file";return false;
    default:break;
    }
    error.clear();return true;
}
// r607 item 88: the slot details of 535A0 (slots at 0x813A0, stride 0x580 = the primary layout). A used slot (byte 0) shows
// sprintf("%d%%", ((word +0x3E4 >> 12) * 100) / 47) at y 0xA5, x 0x78 + 0x78 * slot, and 3426C's play time (word +0x56C, frames at
// 30 per second) at y 0xB6, x 0x66 + 0x78 * slot: > 0xA4CB7F -> "99'59'59", else hours / minutes / seconds, each "0%d" below 10,
// joined by "'". An empty slot shows [7D350]+0x88 at y 0xA5, x 0x6E + 0x78 * slot. 19D98's a1 is y, sp+0x18 x; shade 0x40, the
// cursor slot 0x80 + (sine 6C940[(78AFC << 6) & 0xFC0] >> 7).
inline std::int32_t native_slot_percent_535a0(std::int32_t word){return ((word>>12)*100)/47;}
inline std::string native_slot_time_3426c(std::int32_t frames){
    if(frames>0xa4cb7f)return "99'59'59";
    const std::int32_t hours=frames/108000,rest=frames%108000,minutes=rest/1800,seconds=(rest%1800)/30;
    const auto part=[](std::int32_t v){return (v<10?"0":"")+std::to_string(v);};
    return part(hours)+"'"+part(minutes)+"'"+part(seconds);
}
inline bool native_slot_details(const SelectedSaveSlots& slots,unsigned slot,std::int32_t& percent,std::string& time){
    if(slot>=3)return false;
    const auto& k=slots.known[slot];const auto& b=slots.bytes[slot];
    for(unsigned i=0;i<4;++i)if(!k[0x3e4+i]||!k[0x56c+i])return false;
    const auto word=[&](unsigned at){return std::int32_t(std::uint32_t(b[at])|(std::uint32_t(b[at+1])<<8)|(std::uint32_t(b[at+2])<<16)|(std::uint32_t(b[at+3])<<24));};
    percent=native_slot_percent_535a0(word(0x3e4));time=native_slot_time_3426c(word(0x56c));return true;
}
}
