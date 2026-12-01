#include "native-load-menu-entry.h"
#include "native-story-menu-entry.h"
#include "native-sdk-pad-window.h"
#include "native-menu-palette.h"
#include "native-title-post.h"
#include "native-main-tail-budget.h"
#include "native-mode-camera-return.h"
#include "native-title-draw-caller.h"
#include "native-main-pad-boot.h"
#include "native-main-text-reset.h"
#include "native-main-frame-budget.h"
#include "native-loading-backdrop.h"
#include "native-mode2-return-entry.h"
#include "native-loading-caller.h"
#include "native-world-renderer.h"
#include "native-graphics-game-frame.h"
#include "native-mode8-entry.h"
#include "native-game-over-frame.h"
#include "native-main-mode-owner.h"
#include "native-main-dada-curses.h"
#include "native-windows-pad.h"
#include "main-frame-fixed-clock-fixture.h"
#include "native-load-menu-draw.h"
#include "native-load-slot.h"
#include "native-mode3-return-entry.h"
#include <fstream>
// Capture after the state-5 slot-draw frame, then compare the immediately
// following scanout with the same VRAM bytes that preceded its GPU prefix.
struct LoadMenuDisplayWitness {
    std::uint64_t ordinal=0;
    unsigned display_index=0;
    std::vector<std::uint8_t> vram;

    struct Rect { int left=0,top=0,right=0,bottom=0; };
    std::array<Rect,3> cards{};
    std::array<std::vector<Rect>,3> text;
    std::array<std::uint32_t,6> draw_state{};
    bool after_fade=false;std::string packet_error;
    static int signed11(unsigned n){n&=2047u;return n<1024?int(n):int(n)-2048;}
    bool locate_slot_packets(const hp1native::NativeColdSceneContext& world,const hp1native::NativeOrderingFrameState& order,std::string& error){
        const auto* storage=world.source_packet_storage();
        if(!storage||order.index>1||!order.tables[order.index].known[0]){error="Slot ordering table or packet storage unavailable";return false;}
        const auto& buf=storage->buffers[order.index];auto link=order.tables[order.index].words[0]&0xffffffu;
        const auto word=[&](std::size_t n){std::uint32_t v=0;for(unsigned i=0;i<4;++i)v|=std::uint32_t(buf.bytes[n+i])<<(8*i);return v;};
        std::size_t visits=0;
        while(link>=buf.base&&link<order.packet_cursors[order.index]){
            const auto offset=std::size_t(link-buf.base);
            if(++visits>buf.bytes.size()/4||offset+4>buf.bytes.size()||buf.bytes.size()!=buf.known.size()){
                error="Invalid slot ordering chain";return false;}
            const auto header=word(offset);const auto count=header>>24;
            const auto known=[&](unsigned at,unsigned n){return std::all_of(buf.known.begin()+offset+at,buf.known.begin()+offset+at+n,[](auto x){return x!=0;});};
            if(offset+4u*(1u+count)>buf.bytes.size()||!known(0,4)||(count&&!known(7,1))){
                error="Invalid extent or unknown tag/command in menu ordering chain";return false;}
            const auto op=count?word(offset+4)>>24:0u;
            if((count==9&&(op==0x2c||op==0x2e))||(count==4&&op==0x64)){
                if(!known(8,4)||!known(count==9?32:16,4)){error="Unknown slot quad or glyph coordinates";return false;}
                const auto xy=word(offset+8);const int x=signed11(xy),y=signed11(xy>>16);
                if(count==9&&y==85){
                    for(int i=0;i<3;++i)if(x==100+120*i){
                        const auto end=word(offset+32);cards[i]={x,y,signed11(end),signed11(end>>16)};
                    }
                }else if(count==4&&y>=145&&y<=190&&x>=90&&x<450){
                    const auto wh=word(offset+16);text[std::min((x-90)/120,2)].push_back({x,y,x+int(wh&0xffffu),y+int(wh>>16)});
                }
            }
            link=header&0xffffffu;
        }
        for(unsigned i=0;i<3;++i)if(cards[i].left>=cards[i].right||cards[i].top>=cards[i].bottom||text[i].empty()){
            error="Cannot identify all three 535A0 card quads and slot labels in real OT0";return false;}
        return true;
    }
    bool capture(hp1native::RendererD3D11& renderer,const hp1native::NativeColdSceneContext& world,
                 const std::filesystem::path& out,std::string& error,bool visible=false) {
        const auto* cpu=world.source_cpu_frame();
        const auto* frame=renderer.source_game_frame();
        const auto* ordering=renderer.source_graphics_ordering();
        if(!cpu||!cpu->load_menu_prefix||!cpu->published||!frame||!frame->framebuffer_committed||
           !frame->display_completed||renderer.source_game_frame_pending()||frame->cpu_ordinal!=cpu->ordinal||
           !ordering||cpu->index>1||ordering->scene_owner!=cpu->scene_owner) {
            error="Missing committed Main6 draw-buffer frame";return false;
        }
        if(!renderer.readback_source_surface(vram,error))return false;
        if(vram.size()!=1024*512*4){error="Unexpected source VRAM dimensions";return false;}
        ordinal=frame->cpu_ordinal;display_index=frame->display_index;
        after_fade=visible;draw_state=frame->draw_after;
        std::ofstream ot(out/(after_fade?"load-slots-visible-ot.txt":"load-slots-ot.txt"));
        ot<<"cpu "<<ordinal<<" scene "<<cpu->scene_owner<<" index "<<cpu->index<<" cursor "
          <<ordering->frame.packet_cursors[cpu->index]<<" revision "<<ordering->revision<<'\n';
        const auto& table=ordering->frame.tables[cpu->index];
        for(unsigned n=0;n<table.words.size();++n)if(table.known[n])ot<<n<<' '<<table.words[n]<<'\n';
        ot.close();if(!ot){error="Cannot save slot frame ordering table";return false;}
        if(after_fade)locate_slot_packets(world,ordering->frame,packet_error);
        error.clear();return true;
    }

    bool verify_next(hp1native::RendererD3D11& renderer,const std::filesystem::path& out,std::string& error)const{
        const auto* frame=renderer.source_game_frame();const auto* display=renderer.source_graphics_display();
        if(!ordinal||!frame||frame->cpu_ordinal!=ordinal+1||frame->display_index==display_index||
           !frame->display_completed||!frame->framebuffer_committed||renderer.source_game_frame_pending()||!display) {
            error="Missing next committed native scanout";return false;
        }
        const auto& p=display->parameters;
        if(p[0]>512||p[1]>256||p[2]!=512||p[3]!=256){error="Unexpected PAL scanout rectangle";return false;}
        std::vector<std::uint8_t> scanned;if(!renderer.readback_source_display(scanned,error))return false;
        if(scanned.size()!=512*256*4){error="Incomplete display readback";return false;}
        for(unsigned y=0;y<256;++y)for(unsigned x=0;x<512;++x){
            const auto i=4u*(512*y+x),j=4u*(1024u*(p[1]+y)+p[0]+x);
            if(scanned[i]!=vram[j]||scanned[i+1]!=vram[j+1]||scanned[i+2]!=vram[j+2]||scanned[i+3]!=255){
                error="Displayed slot pixel differs from previous committed draw buffer";return false;
            }
        }
        std::ofstream file(out/(after_fade?"load-slots-visible.rgba":"load-slots-displayed.rgba"),std::ios::binary);
        file.write(reinterpret_cast<const char*>(scanned.data()),static_cast<std::streamsize>(scanned.size()));
        file.close();if(!file){error="Cannot save displayed slot image";return false;}
        if(after_fade){
            const auto left=draw_state[0]&1023u,top=(draw_state[0]>>10)&1023u;
            const auto right=draw_state[1]&1023u,bottom=(draw_state[1]>>10)&1023u;
            const auto dx=signed11(draw_state[2])-int(p[0]),dy=signed11(draw_state[2]>>11)-int(p[1]);
            std::ofstream stats(out/"load-slots-visible-pixels.txt");
            stats<<"draw "<<left<<' '<<top<<' '<<right<<' '<<bottom<<" display "<<p[0]<<' '<<p[1]<<' '<<p[2]<<' '<<p[3]<<" screen offset "<<dx<<' '<<dy<<'\n';
            if(left!=p[0]||top!=p[1]||right!=p[0]+511||bottom!=p[1]+255){error="Scanout differs from the preceding submitted drawing area";return false;}
            if(!packet_error.empty()){stats<<packet_error<<'\n';error=packet_error;return false;}
            std::size_t lit=0;for(std::size_t j=0;j<scanned.size();j+=4)lit+=bool(scanned[j]|scanned[j+1]|scanned[j+2]);
            stats<<"nonblack "<<lit<<'\n';
            const auto patterned=[&](const Rect& rect,unsigned& coloured,unsigned& differences){
                unsigned previous=0;bool first=true;
                for(int y=std::max(0,rect.top+dy);y<std::min(256,rect.bottom+dy);++y)for(int x=std::max(0,rect.left+dx);x<std::min(512,rect.right+dx);++x){
                    const auto pos=4u*(unsigned(y)*512u+unsigned(x));
                    const unsigned rgb=scanned[pos]|(unsigned(scanned[pos+1])<<8)|(unsigned(scanned[pos+2])<<16);
                    coloured+=rgb!=0;differences+=!first&&rgb!=previous;first=false;previous=rgb;
                }
            };
            bool detailed=lit>0;
            for(unsigned i=0;i<3;++i){
                unsigned cardLit=0,cardChanges=0,textLit=0,textChanges=0;
                patterned(cards[i],cardLit,cardChanges);for(const auto& rect:text[i])patterned(rect,textLit,textChanges);
                stats<<"slot "<<i<<" card "<<cards[i].left<<' '<<cards[i].top<<' '<<cards[i].right<<' '<<cards[i].bottom<<" nonblack "<<cardLit<<" changes "<<cardChanges<<" glyph_rects "<<text[i].size()<<" nonblack "<<textLit<<" changes "<<textChanges<<'\n';
                detailed&=cardLit>0&&cardChanges>0&&textLit>0&&textChanges>0;
            }
            stats.close();if(!stats){error="Cannot save visible slot pixel diagnostics";return false;}
            if(!detailed){error="Post-fade scanout has missing contrast in slot-card or glyph packet regions";return false;}
        }
        error.clear();return true;
    }
};
static void verify(bool v,const std::string& e){ck(v,e.c_str());}
int main(int argc,char** argv){try{
 const bool directSlot=argc==4&&std::string(argv[3])=="--direct-slot";
 const bool checkBack=argc==4&&std::string(argv[3])=="--back";
 const bool followContinue=directSlot||checkBack||(argc==4&&std::string(argv[3])=="--continue");
 verify(argc==3||followContinue,"workspace, NEW output and optional --continue, --direct-slot or --back required");const std::filesystem::path root=argv[1],out=argv[2],p=root/"tests/fixtures/menu",gam=root/"data/extracted/disc/EURO1.GAM",archive=root/"data/extracted/archive";
 verify(!std::filesystem::exists(out),"new output required");std::filesystem::create_directory(out);std::filesystem::copy_file(p/"bonus.sav",out/"working.sav");
 if(directSlot){
     // Build a two-book QA profile before the game opens it. Copy the complete
     // accepted M122 record to book 1 without modifying it or the original DADA book.
     std::string why;SelectedSaveSlots initial,early,verified;
     verify(read_native_save_file(out/"working.sav",initial,why)==NativeSaveFileStatus::Ok,"DADA profile: "+why);
     verify(read_native_save_file(p/"m122.sav",early,why)==NativeSaveFileStatus::Ok,"accepted M122: "+why);
     verify(initial.bytes[0][0]&&early.bytes[0][0]&&initial.bytes[1][0]==0&&native_save_slot_valid(initial.bytes[0])&&
         early.known[0].all()&&early.bytes[0][0x59]==10&&native_save_slot_valid(early.bytes[0])&&(initial.bytes[0][0x27b]&0x80)&&!(early.bytes[0][0x27b]&0x80),"occupied unmodified bonus and ordinary source records");
     auto paired=initial;paired.bytes[1]=early.bytes[0];paired.known[1]=early.known[0];
     verify(write_native_save_slot(out/"working.sav",paired,1,why),"two-book QA profile write: "+why);
     verify(read_native_save_file(out/"working.sav",verified,why)==NativeSaveFileStatus::Ok&&verified.bytes==paired.bytes&&
         verified.bytes[0]==initial.bytes[0]&&verified.bytes[1]==early.bytes[0]&&verified.bytes[2]==initial.bytes[2],"all three records retained byte-for-byte");
     std::cout<<"DIRECT_SLOT_PROFILE composed_qa=1 slot0=DADA slot1=M122 checkpoint=10 slot2=unchanged slot_bytes=1408 no_runtime_file_swap=1\n";
 }
 Window window;auto time=std::make_shared<BoundaryTime>(gam);RendererD3D11 renderer(time);time->renderer=&renderer;std::string error;
 verify(renderer.init(window.value,error)&&renderer.boot_source_graphics_sdk(gam,error)&&renderer.boot_source_graphics_layout(gam,error)&&renderer.boot_source_draw_environment(gam,error)&&renderer.boot_source_display_environment(gam,error)&&renderer.boot_source_ordering(gam,error)&&renderer.boot_source_first_frame(gam,error)&&renderer.boot_source_first_submission(gam,error)&&renderer.boot_source_graphics_tail(gam,error),error);
 NativePcSession session;verify(session.enable_gameplay_gpu_frames(error),error);session.use_save_file(out/"working.sav");verify(session.start_front_end(gam,archive,renderer,error,2048,NativeFrontEndEntry::TitleBoot),error);
 verify(session.front_end()&&session.front_end()->title_state.enters==1&&session.front_end()->globals.known_7944c&&session.front_end()->globals.word_7944c==0&&session.front_end()->globals.known_79448&&session.front_end()->globals.word_79448==0,"first title executed264B4 before any later Quit");
 unsigned lastFrontScreen=0;NativeTitleProcessState observedTitle;NativeRawPad neutral;neutral.type=4;bool loaded=false;for(unsigned n=0;n<600;++n){time->now+=20000000;if(const auto* f=session.front_end())if(f->backdrop.known){lastFrontScreen=f->screen;observedTitle.known=true;observedTitle.item_78af4=f->title_state.item_78af4;observedTitle.boot_79458=f->title_state.boot_79458;observedTitle.delay_79454=f->title_state.delay_1e5c;observedTitle.backdrop=f->backdrop;observedTitle.pause_wrapper_known=true;observedTitle.pause_wrapper_77b7c=f->gp_584;}auto raw=neutral;if(n%40==20)raw.buttons=std::uint16_t(~0x4000u);verify(session.advance(raw,0,error),error);if(!session.front_end()){loaded=true;break;}}
 verify(loaded&&session.world(),"actual title/save entry");
 if(directSlot)verify(session.world()->entry()&&session.world()->entry()->filename=="T1L3M002.WAD","first real menu opens the original DADA book");const auto* retained=session.source_title_process();
 // The last source12660 runs DURING the final front advance,after this fixture's
 // pre-call observation. Its original scroll store adds2;no later25D18 resets it.
 if(lastFrontScreen==2||lastFrontScreen==13)observedTitle.backdrop.scroll_7ba54+=2;
 std::cout<<"TITLE_FINAL_FRONT_OBSERVATION screen="<<lastFrontScreen<<" expected_scroll="<<observedTitle.backdrop.scroll_7ba54<<" retained_scroll="<<(retained?retained->backdrop.scroll_7ba54:0)<<" last12660_accounted=1\n";
 verify(observedTitle.known&&retained&&retained->known&&retained->process==session.process_snapshot()->process_id&&retained->origin_enters&&retained->item_78af4==observedTitle.item_78af4&&retained->boot_79458==observedTitle.boot_79458&&retained->delay_79454==observedTitle.delay_79454&&retained->backdrop.scroll_7ba54==observedTitle.backdrop.scroll_7ba54&&retained->pause_wrapper_known&&retained->pause_wrapper_77b7c==observedTitle.pause_wrapper_77b7c,"exact final title fields retained at real front exit");NativeMainDadaCurses route(out,true);NativeWindowsPadBindings bindings;const std::array<int,10> keys{{bindings.up,bindings.left,bindings.down,bindings.right,'X',VK_SPACE,'C','E',VK_SHIFT,'R'}};
 const auto originalStart=session.completed_frames();std::vector<NativeRawPad> recordedGameplay;
 SceneFinishSnapshot lastGameFinish;NativeWorldRenderer hostCompositor;unsigned deaths=0,uiFrames=0,actionPoll=0,totalSounds=0;bool acting=false,rightSeen=false,leftSeen=false,doubleSound=false,pixels=false,passed=false;std::uint64_t lastUi=0,lastActorSteps=0;const auto start=std::chrono::steady_clock::now();
 std::ifstream img(archive/"GAMEOVER.IMG",std::ios::binary);verify(bool(img),"actual GAMEOVER image");std::vector<std::uint16_t> original(512*256);for(auto& word:original){const auto lo=img.get(),hi=img.get();verify(lo>=0&&hi>=0,"IMG source extent");word=std::uint16_t(lo|(hi<<8));if(word)word|=0x8000;}
 for(unsigned poll=0;poll<17000;++poll){
  if(std::chrono::steady_clock::now()-start>std::chrono::minutes(14))throw std::runtime_error("natural route timeout");time->now+=20000000;
  if(session.world()->finished()&&session.world()->finished()->returned&&session.world()->finished()->mode==3)lastGameFinish=*session.world()->finished();
  const auto* progress=session.world()->progress();verify(progress!=nullptr,"source progress");std::uint32_t health=0;for(unsigned j=0;j<4;++j){verify(progress->primary_known[0x560+j],"health known");health|=std::uint32_t(progress->primary[0x560+j])<<(8*j);}
  unsigned mask=0;NativeRawPad raw=neutral;
  if(!health&&!deaths){deaths=1;lastActorSteps=session.completed_frames();std::cout<<"MODE8_UI_HEALTH_ZERO poll="<<poll<<" updates="<<lastActorSteps<<" source_fields_forced=0\n";}
  if(!deaths){mask=route.input(session,gam);std::array<bool,256> keyboard{};for(unsigned k=0;k<keys.size();++k)keyboard[keys[k]]=(mask&(1u<<k))!=0;raw=native_windows_raw_pad(keyboard,{},bindings,true);}
  if(followContinue&&!deaths){
   const auto at=std::size_t(session.completed_frames()-originalStart);
   if(recordedGameplay.size()<=at)recordedGameplay.resize(at+1,neutral);
   recordedGameplay[at]=raw;
  }
  if(acting){const unsigned stage=actionPoll/3;unsigned buttons=stage==0||stage==4||stage==8?0x20:stage==2?0x80:stage==6?0xa0:stage==10?0x4000:0;raw.buttons=std::uint16_t(~buttons);++actionPoll;}
  const auto gpuBefore=renderer.source_game_frame()?renderer.source_game_frame()->frames:0;
  if(!session.advance(raw,0,error)){
   const auto* entry=session.source_game_over_entry();const auto* ui=session.source_game_over_candidate();const auto* frame=ui?ui->source_game_over_frame():nullptr;
   std::cerr<<"MODE8_UI_BOUNDARY phase="<<(entry?entry->phase:"gameplay")<<" UI_planned="<<(frame?frame->planned:0)<<" UI_failed="<<(frame?frame->failed:0)<<" ordinal="<<(frame?frame->ordinal:0)<<" pending_GPU="<<(renderer.source_game_frame_pending()!=nullptr)<<'\n';throw std::runtime_error(error);
  }
  const auto* mode=session.source_main_mode();const auto* ui=session.source_game_over_candidate();const auto* frame=ui?ui->source_game_over_frame():nullptr;
  if(mode&&frame&&frame->ordinal!=lastUi&&frame->cpu_published){
   verify(hostCompositor.synchronize(root/"data",*ui,renderer,error,session.source_view_snapshot()),error);
   lastUi=frame->ordinal;totalSounds+=frame->sounds;rightSeen|=frame->control.after.selection==1;leftSeen|=rightSeen&&frame->control.after.selection==0;
   doubleSound|=frame->sounds==2&&frame->control.before.selection==1&&frame->control.after.selection==1;
   verify(frame->process==mode->process&&frame->pad.source_call==0x279d8&&frame->pad.source_return==0x279e0,"actual UI13A20 and same Main process");
   if(frame->return_value){
    verify(acting&&deaths==1&&mode->current==2&&mode->next==2&&mode->awaiting_entry,"actual2516C Quit2 return on same owner");
    verify(renderer.source_game_frame()->frames==gpuBefore&&!renderer.source_game_frame_pending(),"return1 skips GPU tail preserving last publication");
    verify(rightSeen&&leftSeen&&doubleSound&&pixels&&totalSounds>=6,"live selections,two sounds,Cross and actual pixels observed");
    std::vector<std::uint16_t> words;std::vector<std::uint8_t> known;verify(renderer.readback_source_framebuffer(words,known,error),error);
    for(unsigned y=0;y<256;++y)for(unsigned x=0;x<512;++x){const auto at=(y+256)*1024+x+512;verify(known[at]&&words[at]==original[y*512+x],"all right-side IMG words/STP survive every UI frame");}
    const auto actorBefore=session.completed_frames(),processBefore=session.process_snapshot()->process_id;
    const auto cpuBefore=frame->ordinal,returnSequence=frame->sequence;
    const auto inputBefore=*session.primary_input_state();const auto clockBefore=*session.actor_clock();
    verify(ui->scene_transition_globals()->known_7944c&&ui->scene_transition_globals()->word_7944c==0&&ui->scene_transition_globals()->known_79448&&ui->scene_transition_globals()->word_79448==0,"prior title264B4 policy survives real game and GameOver before new entry");
    const auto backdropBefore=renderer.source_loading_backdrop().loads;
    const auto loadingBefore=renderer.source_loading_process();const auto randomBefore=session.process_snapshot()->native_random.draws;const auto imagesBefore=renderer.source_image_uploads();verify(session.source_title_process()&&session.source_title_process()->pause_wrapper_known&&session.source_title_process()->pause_wrapper_77b7c==observedTitle.pause_wrapper_77b7c,"GP584 preimage retained BEFORE future26048 store");
    const auto languageBefore=*session.world()->source_language();const auto backupBefore=*session.world()->progress();
    verify(session.advance(neutral,0,error),"Quit2 activates actual prepared Main2: "+error);
    const auto* resumed=session.source_game_over_quit();
    if(!resumed||resumed->failed)throw std::runtime_error("Quit2 prefix failed: "+error+" phase="+(resumed?resumed->phase:"absent"));
    verify(resumed->audio_retired&&resumed->common_prepared&&resumed->new_game_returned&&resumed->keys_returned&&resumed->background_prefix_returned,"actual Quit common/3407C/25F04/26748 returned");
    verify(resumed->process==processBefore&&resumed->ordinal==cpuBefore&&resumed->return_sequence==returnSequence,"same actual2516C Quit return");
    verify(resumed->target==std::array<std::uint32_t,4>{1,0,0,3}&&resumed->busy_known&&resumed->busy_7d40c==0,"actual title target and final busy clear after callback return");
    verify(!resumed->pending&&!resumed->title.awaiting_return&&resumed->title.completed,"actual26458 completed after native wait and26048");
    NativeSceneReuseState loadedKeys;loadedKeys.mode_known=true;loadedKeys.mode=2;
    verify(capture_native_scene_reuse_keys(lastGameFinish,loadedKeys,error),error);
    verify(resumed->loaded_keys==loadedKeys.loaded_keys&&resumed->loaded_keys_known==loadedKeys.keys_known&&resumed->loaded_keys_known[0]&&resumed->loaded_keys_known[1]&&resumed->loaded_keys[0]==1&&resumed->loaded_keys[1]!=0,"actual pre-UI193C8 keys survive999 and select fresh heap,not guessed UI/title keys");
    const auto* prepared=session.world();verify(prepared&&prepared!=ui&&prepared->heap()&&prepared->heap()->known,"separate actual common owner");
    verify(prepared->finished()&&prepared->finished()->returned&&prepared->finished()->mode==2&&prepared->actor_pools()&&prepared->actor_bootstrap_return()&&!prepared->source_cpu_frame()&&prepared->source_main_frame_budget()&&prepared->source_main_frame_budget()->returned,"actual mode2 constructors returned without CPU/Main-budget invention");
    const auto* language=prepared->source_language();verify(language&&language->table_base==languageBefore.table_base&&language->bytes==languageBefore.bytes&&language->pointers==languageBefore.pointers&&language->generation==languageBefore.generation+1,"same retained language without archive/pointer rewrite");
    const auto* save=prepared->progress();verify(save&&save->backup==backupBefore.backup&&save->backup_known==backupBefore.backup_known,"3407C preserves actual backup bytes and knownness");
    verify(save->primary[1]==1&&save->primary[2]==0&&save->primary[3]==3&&save->primary[4]==0&&save->primary[5]==0,"actual25F04 current save target");
    const auto* slots=prepared->save_slots();verify(slots&&slots->generation&&prepared->startup_reset()&&prepared->startup_reset()->returned&&prepared->startup_reset()->cleared_slots==3,"actual3407C result retains existing slot API");
    for(unsigned slot=0;slot<3;++slot)for(unsigned j=0;j<0x580;++j)verify(slots->known[slot][j]&&slots->bytes[slot][j]==0,"actual3407C clears all three stored records");
    verify(prepared->scene_transition_globals()&&prepared->scene_transition_globals()->known_78adc&&prepared->scene_transition_globals()->mode_78adc==0,"actual26484 mode clear");
    const auto* projection=prepared->source_main_projection();const auto* reset=prepared->source_main_actor_clock();
    verify(projection&&projection->returned&&projection->process==processBefore&&reset&&reset->stored&&reset->process==processBefore,"actual same-process common projection and actor clock");
    verify(session.actor_clock()->owner==clockBefore.owner&&session.actor_clock()->value==0&&session.actor_clock()->last_quantum==clockBefore.last_quantum,"only actual10110 value reset,no synthetic actor quanta");
    const auto* input=session.primary_input_state();verify(input->owner==inputBefore.owner&&input->lifetime==inputBefore.lifetime&&input->last_ordinal==inputBefore.last_ordinal&&input->previous==0&&input->auxiliary_reset_known&&input->auxiliary_reset_words==std::array<std::uint32_t,3>{0,0,0}&&input->secondary_previous==0&&input->main_boot_known&&input->recording_limit_1824==99&&input->secondary_pressed==inputBefore.secondary_pressed,"actual12D74 resets port1 and auxiliary words,preserves owner/port2/ordinal");
    verify(session.completed_frames()==actorBefore&&session.world()!=ui&&session.world()->actor_pools()&&resumed->activated,"UI remains retiring owner,no old game actor reactivation");
    const auto* mainAfter=session.source_main_mode();verify(mainAfter&&mainAfter->process==processBefore&&mainAfter->current==2&&mainAfter->next==2&&!mainAfter->awaiting_entry,"Main2 actual entry and colour acknowledged after current-root qualification");
    verify(resumed->heap_before>resumed->heap_reclaimed&&prepared->heap()->frontier==resumed->main_heap&&resumed->main_heap>resumed->images_heap&&resumed->picture_heap>resumed->actor_heap&&resumed->actor_heap>resumed->resource_heap,"same heap reclaimed before common preparation");
    verify(resumed->loading_attempted&&resumed->prelude_returned&&resumed->caller_prepared&&resumed->picture_policy_known&&resumed->picture_policy_7944c==0,"actual mode2/16D58 uses retained policy,not a future clear");
    verify(resumed->raw_77848==prepared->startup_reset()->raw_77848&&resumed->raw_7784a==prepared->startup_reset()->raw_7784a&&resumed->raw_7784a==1&&resumed->target[2]==0,"mode2 preserves actual3407C halfwords while25F04 selectedlevel0");
    const auto caller=renderer.source_loading_caller();
    verify(caller.prefix_prepared&&caller.prefix_returned&&caller.completed&&caller.retained_world&&caller.retained_owner==resumed->old_scene&&caller.serial==resumed->loading_serial&&caller.prelude_sequence==resumed->prelude_sequence,"actual UI-owned loading controller");
    verify(caller.prelude.input.mode_known&&caller.prelude.input.current_mode==2&&!caller.prelude.input.episode_first_known&&!caller.prelude.input.level_known&&caller.prelude.progression.returned,"actual mode2,unused table/episode/level not invented");
    verify(caller.prelude.progression.state.slots[0]==caller.prelude.input.state.slots[2]&&caller.prelude.progression.state.slots[1]==caller.prelude.input.state.slots[3]&&caller.prelude.progression.state.slots[2]==caller.prelude.input.state.slots[2]&&caller.prelude.progression.state.slots[3]==caller.prelude.input.state.slots[3]&&caller.prelude.progression.state.slots[4]==caller.prelude.input.state.slots[4],"actual16D58 preserves current cursors and row,only copies previous");
    verify(caller.control&&caller.control->cursor.completed&&!caller.control->call&&caller.control_tail_connected,"actual264F4 returned after save/input/HUD/light/fade");
    verify(caller.backdrop_before==caller.backdrop_after&&renderer.source_loading_backdrop().loads==backdropBefore&&renderer.source_loading_process().gate_writer==0x26720&&renderer.source_loading_process().gate_79190==0&&caller.word_77618==0,"actual no-picture branch skips26120 and264F4finally clears gate at26720");
    verify(resumed->resources_attempted&&resumed->resources_returned&&resumed->heap_getter_returned,"actual WAD/getter returned");
    verify(prepared->finished()->source_return==0x19410&&prepared->entry()->arguments==resumed->target&&prepared->entry()->filename=="T1I0M000.WAD"&&resumed->filename==prepared->entry()->filename,"actual mode2 title WAD identity");
    verify(prepared->scene_reference_owner()==resumed->new_scene&&resumed->new_scene!=resumed->old_scene&&resumed->new_scene!=resumed->donor_scene&&resumed->map==prepared->finished()->return_value,"new title resource scene,not old game/UI");
    const auto* font=prepared->source_font();verify(font&&font->handler_returned&&font->icons_uploaded&&font->glyph_metadata_initialized,"actual ready FINU returned in mode2");
    for(const auto& w:font->writes)verify(w.pc!=0x17e3c&&w.pc!=0x17e44&&w.pc!=0x17e48,"actual policy0 skips all three loading-enable writes");
    const auto* texture=prepared->source_texture_state();verify(texture&&texture->known&&texture->input_mode==2,"TPSX actual mode2,not fake3");
    verify(caller.control_loader_connected&&!caller.postloader_heap_return_ready&&caller.control_heap_connected&&caller.title_scene_owner==resumed->new_scene&&caller.loaded_map==resumed->map&&caller.postloader_heap_return==resumed->resource_heap&&caller.saved_scene_heap_7760c==resumed->resource_heap,"actual10804 result consumed once before actor allocations");
    verify(resumed->actors_attempted&&resumed->heap_returned&&resumed->texture_flag_adopted&&resumed->actor_storage_prepared&&resumed->static_prepared&&resumed->bootstrap_returned&&resumed->visibility_returned,"actual title actor stage returned");
    verify(resumed->actor_sequence>resumed->texture_flag_sequence&&resumed->visibility_sequence>resumed->actor_sequence,"actual texture/constructor/setup source order");
    verify(caller.control_camera_connected&&caller.bootstrap_return_sequence==resumed->actor_sequence&&caller.setup_return_sequence==resumed->visibility_sequence&&caller.camera_return_sequence>resumed->visibility_sequence,"current title child receipts acknowledged once");
    verify(prepared->source_camera_reset()&&prepared->source_camera_reset()->process==processBefore&&prepared->source_camera_reset()->scene==resumed->new_scene,"same process/new title camera");
    verify(resumed->entry_attempted&&resumed->entry_returned&&resumed->entry_sequence>resumed->visibility_sequence,"actual title264F4 entry tail returned");
    const auto* order=prepared->source_entry_order();verify(order&&order->tail_prepared&&order->original_caller_complete&&order->allocations_after_tail&&order->scene==resumed->new_scene&&order->process==processBefore,"actual ordered entry before Main post-entry allocations");
    verify(order->save_returned&&order->input_returned&&order->hud_returned&&order->light_returned&&order->fade_returned&&order->control_reset&&order->save_sequence>caller.camera_return_sequence&&order->save_sequence<order->input_sequence&&order->input_sequence<order->hud_sequence&&order->hud_sequence<order->light_sequence&&order->light_sequence<order->fade_sequence,"actual child producer order");
    verify(prepared->source_hud_state()&&prepared->source_hud_state()->initialized&&prepared->source_actor_light_boot()&&prepared->source_actor_light_boot()->initialized,"actual HUD and light boot");
    const auto* padBoot=prepared->source_main_pad_boot();const auto* textReset=prepared->source_main_text_reset();const auto* budget=prepared->source_main_frame_budget();
    verify(resumed->main_post_attempted&&resumed->main_post_returned&&padBoot&&padBoot->returned&&textReset&&textReset->returned&&budget&&budget->returned,"actual Main post-callback kernels completed");
    verify(padBoot->process==processBefore&&textReset->process==processBefore&&budget->process==processBefore&&padBoot->sequence>resumed->parent_return_sequence&&textReset->sequence>padBoot->sequence&&resumed->main_effect_sequence>textReset->sequence&&order->particle_sequence>resumed->main_effect_sequence&&order->arena_sequence>order->particle_sequence&&budget->sequence>order->arena_sequence,"actual Main pad/text/effects/particles/packets/budget order");
    verify(padBoot->before.owner==padBoot->after.owner&&padBoot->before.lifetime==padBoot->after.lifetime&&padBoot->before.last_ordinal==padBoot->after.last_ordinal&&padBoot->after.secondary_pressed==padBoot->before.secondary_pressed&&padBoot->after.secondary_previous==0,"Main pad keeps exact original ownership and port2 pressed");
    verify(session.process_snapshot()->texture_effect_relocation_known&&session.process_snapshot()->texture_effect_relocation_77b08==0,"actual initializer consumes actual1934C relocation producer");
    verify(prepared->dialogue_window()->close_flag==4096&&prepared->dialogue_window()->active==0&&prepared->narration_window()->close_flag==4096&&prepared->narration_window()->active==0&&textReset->writes.size()==16,"both actual windows reset by52F70");
    verify(prepared->particle_boot()&&prepared->particle_boot()->known&&prepared->particle_boot()->allocation_base==resumed->images_heap&&resumed->particle_logo_overlap==512,"actual4DAB4 allocation begins at rewound IMG frontier");
    const auto counterBefore=ui->counter_region(),counterAfter=prepared->counter_region();
    verify(counterBefore.process==processBefore&&counterAfter.process==processBefore,"same process counter preimage");
    for(unsigned j=0;j<counterBefore.records.size();++j)for(unsigned n=0;n<588;++n){const bool resetField=n>=0x234&&n<0x23c;verify(counterAfter.records[j].bytes[n]==(resetField?0:counterBefore.records[j].bytes[n])&&counterAfter.records[j].known[n]==(resetField?true:counterBefore.records[j].known[n]),"4DAB4 preserves every counter byte except actual234/238 reset");}
    const auto* title=session.source_title_process();verify(title&&title->known&&title->process==processBefore&&title->item_78af4==observedTitle.item_78af4&&title->boot_79458==observedTitle.boot_79458&&title->delay_79454==observedTitle.delay_79454&&title->backdrop.scroll_7ba54==observedTitle.backdrop.scroll_7ba54,"actual prior title state survives gameplay/UI/new25D18 without zero substitution");
    verify(resumed->parent_attempted&&resumed->background_child_returned&&resumed->parent_hud_returned&&resumed->pictures_prefix_returned,"actual parent26734 and2D3A4 then25D18 prefix");
    verify(resumed->parent_hud_sequence>resumed->entry_sequence&&prepared->source_hud_state()->sequence==resumed->parent_hud_sequence&&resumed->pictures_sequence>resumed->parent_hud_sequence,"actual second HUD and later picture constructor order");
    verify(title->logo_prepared&&title->logo_scene==resumed->new_scene&&title->logo_heap_generation==prepared->heap()->generation&&title->logo_flag_78ef0==0&&title->vectors.coordinate==resumed->actor_heap&&title->projected.coordinate==title->vectors.coordinate+0x908&&resumed->picture_heap==title->projected.coordinate+0xd8c,"actual16504 source heap allocations and pointers");
    verify(title->vectors.bytes.size()==0x908&&title->projected.bytes.size()==0xd8c,"actual logo buffer extents");for(auto v:title->vectors.known)verify(v==0,"source vector bytes remain unknown until16534");for(unsigned j=0;j<title->projected.known.size();++j)verify(title->projected.known[j]==unsigned(j>=title->projected.known.size()-512),"original scratch-minus512 aliases only projected suffix");
    verify(resumed->pictures_random_before==randomBefore&&resumed->pictures_random_after==randomBefore+2&&session.process_snapshot()->native_random.draws==randomBefore+2&&session.process_snapshot()->word_7b584_known&&session.process_snapshot()->word_7b584==0,"two actual same-process random draws and25D50 word store after parentHUD");
    verify(title->backdrop.timer_7b588==100&&title->backdrop.thunder_7b58c==0&&title->backdrop.state_7c7dc==0&&title->backdrop.x_7c820>=128&&title->backdrop.x_7c820<=383&&title->backdrop.y_7c824>=64&&title->backdrop.y_7c824<=191,"existing25D18 backdrop reset executed with actual random producer");
    verify(resumed->picture_calls.size()==5&&resumed->picture_calls[0].pc==0x25dd8&&resumed->picture_calls[0].filename=="SKY.IMG"&&resumed->picture_calls[4].filename=="UK_TEXT.IMG"&&resumed->picture_calls[4].arguments[8]==1&&renderer.source_image_uploads()==imagesBefore+5,"all five actual1183C images returned;parent remains suspended at VSync");
    verify(resumed->images_attempted&&resumed->images_returned&&resumed->pictures_child_returned&&resumed->image_returns.size()==5&&resumed->images_heap==resumed->picture_heap-512,"actual25D18 image children and exact negative512 heap result");
    verify(resumed->parent_stores_sequence>resumed->images_sequence&&resumed->parent_returned&&resumed->resume_returned&&resumed->parent_return_sequence>resumed->resume_sequence,"actual25D18/VSync/26048/26458 return order");
    verify(resumed->parent_image_stores.size()==2&&resumed->parent_image_stores[0].pc==0x264b0&&resumed->parent_image_stores[1].pc==0x264b4,"actual retainedboot0 skips delaystores,not guessednew80delay");
    const auto* currentTexture=prepared->source_texture_state();verify(currentTexture&&currentTexture->gpu_image.snapshot().resident&&prepared->source_font()->glyph_resources_bound,"actual current atlas and constructor font assets precede title overrides");
    std::vector<std::uint8_t> atlas,atlasKnown;verify(renderer.readback_tpsx_image(currentTexture->gpu_image,atlas,atlasKnown,error),error);auto wantedKnown=currentTexture->image.page_known;if(wantedKnown.empty())wantedKnown.assign(currentTexture->image.page.size(),1);verify(atlas==currentTexture->image.page&&atlasKnown==wantedKnown,"actual GPU atlas bytes/knownness coherent with CPU owner");
    std::map<unsigned,std::uint16_t> expectedWords;std::vector<std::uint8_t> skyPalette,logoPalette,logoPixels;
    unsigned totalUploads=0;for(unsigned fileIndex=0;fileIndex<5;++fileIndex){const auto& call=resumed->picture_calls[fileIndex];const auto& a=call.arguments;const auto& receipt=resumed->image_returns[fileIndex];
        verify(receipt.returned&&receipt.gpu_published&&receipt.atlas_published&&receipt.processing==a[8]&&receipt.palette_entries==256&&receipt.return_value==0,"actual current file GPU/scratch return");
        verify(receipt.uploads==(fileIndex?2:258)&&receipt.heap_after==resumed->images_heap&&receipt.rewind_argument==(fileIndex?receipt.scratch:receipt.scratch-512),"actual SKY row uploads and original rewind pointer");totalUploads+=receipt.uploads;
        std::ifstream inputFile(archive/call.filename,std::ios::binary);std::vector<std::uint8_t> sourceBytes{std::istreambuf_iterator<char>(inputFile),{}};verify(sourceBytes.size()>=512+a[2]*a[3],"original image bytes present");
        for(unsigned j=0;j<256;++j){auto word=std::uint16_t(unsigned(sourceBytes[2*j])|(unsigned(sourceBytes[2*j+1])<<8));if(a[8]!=2&&word==0x8000)word=0;expectedWords[a[7]*1024+a[6]+j]=word;}
        for(unsigned y=0;y<a[3];++y)for(unsigned x=0;x<a[2]/2;++x){const auto at=512+y*a[2]+2*x;const auto word=std::uint16_t(unsigned(sourceBytes[at])|(unsigned(sourceBytes[at+1])<<8));expectedWords[(a[5]+y)*1024+a[4]+x]=word;if(a[8]==2)expectedWords[(a[5]+256+a[3]-1-y)*1024+a[4]+x]=word;}
        if(!fileIndex)skyPalette.assign(sourceBytes.begin(),sourceBytes.begin()+512);if(fileIndex==4){logoPalette.assign(sourceBytes.begin(),sourceBytes.begin()+512);logoPixels.assign(sourceBytes.begin()+512,sourceBytes.begin()+1024);}
    }
    verify(totalUploads==266,"all actual SDK LoadImage operations including flipped sky rows");
    std::vector<std::uint16_t> finalWords;std::vector<std::uint8_t> finalKnown;verify(renderer.readback_source_framebuffer(finalWords,finalKnown,error),error);
    for(const auto& pair:expectedWords){const auto x=pair.first%1024,y=pair.first/1024,at=(y+512*((x-512)/256))*512+2*((x-512)%256);verify(finalKnown[pair.first]&&finalWords[pair.first]==pair.second,"physical sourceVRAM exact original file word andSTP");verify(at+1<atlas.size()&&atlasKnown[at]&&atlasKnown[at+1]&&(unsigned(atlas[at])|(unsigned(atlas[at+1])<<8))==pair.second,"same expected source word in current sampling atlas");}
    for(unsigned j=0;j<256;++j){auto word=std::uint16_t(unsigned(logoPalette[2*j])|(unsigned(logoPalette[2*j+1])<<8));if(word==0x8000)word=0;verify(title->palette_known[2*j]&&title->palette_known[2*j+1]&&title->palette_bytes[2*j]==skyPalette[2*j]&&title->palette_bytes[2*j+1]==skyPalette[2*j+1],"actual7B610 SKY palette copy");verify(title->palette_known[512+2*j]&&title->palette_known[513+2*j]&&(unsigned(title->palette_bytes[512+2*j])|(unsigned(title->palette_bytes[513+2*j])<<8))==word,"actual7B810 logo palette transformation");}
    const auto* particle=prepared->particle_boot();
    for(unsigned j=0;j<512;++j){const auto& r=particle->records[j/68];const auto at=j%68;const bool poolStore=at<8;verify(r.known[at]&&title->projected.known[title->projected.bytes.size()-512+j]&&r.bytes[at]==title->projected.bytes[title->projected.bytes.size()-512+j],"both real RAM views see identical known particle/logo bytes");if(!poolStore)verify(r.bytes[at]==logoPixels[j],"unwritten particle bytes retain actual UK_TEXT payload");}
    for(unsigned j=512;j<particle->records.size()*68;++j)verify(particle->records[j/68].known[j%68]==(j%68<8),"unwritten particle bytes beyond actual IMG remain unknown");
    const auto& wait=resumed->vblank;verify(wait.returned&&wait.host_output_observed&&!wait.source_return_value_known&&!wait.whole_source_SDK_proven&&wait.process==processBefore&&wait.scene==resumed->new_scene&&wait.invocation==resumed->return_sequence,"qualified nativeWindows wait,unused source return remains unknown");
    verify(wait.source_call==0x264d0&&wait.caller_return==0x264d8&&wait.sequence>resumed->parent_stores_sequence&&wait.host_events_after==wait.host_events_before+1&&wait.engine_counter_before==wait.engine_counter_after,"one actual DXGI output event without counter rewriting");
    verify(wait.fence==resumed->image_returns.back().fence&&resumed->resume_sequence>wait.sequence,"wait does not invent GPU transfer fence or frame");
    verify(resumed->pause_wrapper_before==observedTitle.pause_wrapper_77b7c&&resumed->pause_wrapper_before==1&&resumed->pause_wrapper_after==0&&title->pause_wrapper_known&&title->pause_wrapper_77b7c==0&&resumed->resume_fresh==1&&!resumed->resume_audio,"actualretainedGP584/fresh1 clears wrapper without4C6F8");
    verify(resumed->resume_stores.size()==1&&resumed->resume_stores[0].pc==0x26060&&resumed->resume_stores[0].coordinate==0x77b7c&&resumed->resume_stores[0].value==0&&resumed->resume_stores[0].width==4,"actual26060 store provenance");
    verify(resumed->parent_tail_stores.size()==1&&resumed->parent_tail_stores[0].pc==0x264e8&&resumed->parent_tail_stores[0].address==0x7d40c&&resumed->parent_tail_stores[0].width==1&&resumed->parent_tail_stores[0].value==0,"actualfinal264E8 busy byte clear");
    const auto loadingAfter=renderer.source_loading_process();
    verify(loadingAfter.archives==loadingBefore.archives+1&&loadingAfter.gate_79190==0&&loadingAfter.IRQ_history_completed&&!loadingAfter.pending_IRQ_opportunities,"one real archive,gate inactive,clock history complete");
    verify(loadingAfter.completed_loading_callbacks==loadingBefore.completed_loading_callbacks&&loadingAfter.completed_GPU_callbacks==loadingBefore.completed_GPU_callbacks&&!renderer.source_loading_scene_lease().current(),"policy0 invents no active FINU/GPU loading borrow or callbacks");
    const auto sequence=session.process_snapshot()->last_sequence,common=resumed->common_sequence,background=resumed->background_sequence;
    const auto frontier=prepared->heap()->frontier;const auto gpuFrames=renderer.source_game_frame()->frames;
    verify(resumed->root_pool_generation==prepared->actor_pools()->generation&&prepared->actor_pools()->shared_words[4][0]==0x78a1c&&resumed->root_slot==prepared->actor_pools()->shared_words[4][1],"activation qualifies CURRENT title root,not retained UI root");
    const auto listenerBefore=*session.listener();const auto viewBefore=*session.source_view_snapshot();const auto poolBefore=*prepared->actor_pools();
    const bool titleAdvanced=session.advance(neutral,0,error);
    std::cout<<"TITLE_WORLD_ADMISSION accepted="<<titleAdvanced<<" error="<<error<<" listener_known="<<listenerBefore.known<<" cache="<<listenerBefore.process_cache<<" owner="<<listenerBefore.owner<<" generation="<<listenerBefore.generation<<" camera="<<prepared->actor_pools()->shared_words[6][1]<<" primary_lifetime="<<prepared->primary_input()->lifetime<<'\n';
    verify(titleAdvanced&&!resumed->failed,error);
    const auto* tf=session.source_title_frame();verify(tf&&tf->geometry.cpu_published&&tf->world_tail.gates_returned,error);
    const auto& tail=tf->world_tail;
    std::cout<<"TITLE_TAIL_OBSERVED gates="<<tail.gates_returned<<" actors_admitted="<<tail.actors_admitted<<" returned="<<tail.world_returned<<" next="<<std::hex<<tail.next_pc<<std::dec<<" budget="<<session.process_snapshot()->budget<<" batches="<<session.process_snapshot()->batch_index_7ba6c<<" error="<<error<<'\n';
    verify(tail.world_returned,error);
    verify(session.report()&&session.report()->completed&&session.report()->actors==7&&session.report()->special_actors==0,"seven current Title actors,not previous scene diagnostics");
    verify(tf->cursor.completed&&!tf->pending,"actual27028 return completes source26E54 cursor");
    verify(tail.begun&&tail.windows_returned&&tail.book_returned&&tail.actors_admitted&&tail.process==processBefore&&tail.ordinal==cpuBefore+1&&tail.scene==resumed->new_scene,"same real Main2 world tail returned");
    verify(prepared->source_window_text_frame()&&prepared->source_window_text_frame()->cpu_ordinal==tail.ordinal&&prepared->source_cpu_frame()->book_checked,"actual53568 and conditional155F8 boundary");
    verify(session.source_mode_pad_edges()&&session.source_mode_pad_edges()->ordinal==tail.ordinal,"actual27630/13A20 before primary actor input");
    verify(prepared->source_mode_camera_return()&&prepared->source_mode_camera_return()->returned&&prepared->source_mode_camera_return()->ordinal==tail.ordinal,"actual2772C camera returned");
    verify(!session.process_snapshot()->step_open&&!session.process_snapshot()->loop_open&&session.process_snapshot()->batch_index_7ba6c==1,"one actual mode2 world batch before Main tail");
    const auto* post=session.source_title_check();
    std::cout<<"TITLE_CHECK_OBSERVED present="<<bool(post)<<" returned="<<(post?post->returned:false)<<" error="<<error<<'\n';
    verify(post&&post->returned&&!post->child_failed&&post->process==processBefore&&post->ordinal==tail.ordinal,error);
    verify(session.source_main_mode()->last_title_ordinal==tail.ordinal&&session.source_main_mode()->current==post->current&&session.source_main_mode()->next==post->next,"actual24418 adopted by same Main owner");
    verify(!post->plan.returned&&post->current==2,"first actual Title check leaves current mode2");
    const auto* titleBudget=session.source_tail_budget();verify(titleBudget&&titleBudget->returned&&titleBudget->ordinal==tail.ordinal&&titleBudget->process==processBefore,error);
    verify(titleBudget->before.budget==0&&titleBudget->production.order.source_pc==0x53fec&&titleBudget->production.order.observed&&titleBudget->after.budget==session.process_snapshot()->budget,"actual mode2 enters53FC4/53FEC and produces following frame budget");
    verify(session.source_title_process()->idle_known&&session.source_title_process()->idle_source_sequence&&session.source_title_process()->idle_77608==resumed->stamp_77608,"idle value retained from actual26748,not invented0");
    std::cout<<"TITLE_MAIN_TAIL_OBSERVED budget_before="<<titleBudget->before.budget<<" budget_after="<<titleBudget->after.budget<<" previous="<<titleBudget->after.previous_sample<<" post_effects="<<post->committed<<" source1150C_returned=1 error="<<error<<'\n';
    verify(renderer.source_game_frame()->frames==gpuFrames+1&&renderer.source_game_frame()->cpu_ordinal==tail.ordinal&&renderer.source_game_frame()->framebuffer_committed&&renderer.source_game_frame()->display_completed,"one actual complete Title GPU frame");
    const auto* menu=prepared->source_menu_palette_frame();verify(menu&&menu->prepared&&menu->returned&&!menu->failed&&menu->ordinal==tail.ordinal&&menu->process==processBefore&&menu->scene==resumed->new_scene,"actual12C50 current menu owner returned");
    verify(menu->caller.count==2&&menu->completed==2&&!menu->caller.table_read,"actual callback branch performs both palettes");
    verify(menu->uploads[0].slot==2&&menu->uploads[1].slot==1&&menu->uploads[0].direct&&menu->uploads[1].direct,"original full-strength sky and logo palettes");
    verify(menu->receipts[0].returned&&menu->receipts[1].returned&&menu->receipts[0].words==256&&menu->receipts[1].words==256&&menu->receipts[1].fence==menu->receipts[0].fence+1,"two actual ordered native LoadImage returns");
    verify(!renderer.source_game_frame_pending()&&prepared->source_font_frame()&&prepared->source_font_frame()->cpu_ordinal==tail.ordinal,"actual55B84/141C4 finish closes the private GPU prefix");
    std::vector<std::uint16_t> vramWords;std::vector<std::uint8_t> vramKnown;verify(renderer.readback_source_framebuffer(vramWords,vramKnown,error),error);
    for(unsigned n=0;n<2;++n){const auto& upload=menu->uploads[n];for(unsigned j=0;j<256;++j){const auto at=unsigned(upload.rectangle[1])*1024+upload.rectangle[0]+j;verify(vramKnown.at(at)&&vramWords.at(at)==upload.words[j],"actual GPU physical palette word and STP survive full frame");}}
    std::vector<std::uint8_t> surface,display;verify(renderer.readback_source_surface(surface,error)&&renderer.readback_source_display(display,error),error);
    {std::ofstream file(out/"title-vram.rgba",std::ios::binary);file.write(reinterpret_cast<const char*>(surface.data()),surface.size());verify(bool(file),"full source VRAM saved");}
    {std::ofstream file(out/"title-display.rgba",std::ios::binary);file.write(reinterpret_cast<const char*>(display.data()),display.size());verify(bool(file),"actual previous-buffer display saved");}
    std::cout<<"TITLE_MENU_GPU_OBSERVED calls="<<menu->completed<<" words=512 frame="<<renderer.source_game_frame()->frames<<" cpu="<<renderer.source_game_frame()->cpu_ordinal<<" source_first_frame=1 palettes_exact=1 previous_buffer_protocol=1 next10710_pending=1\n";
    for(unsigned next=1;next<=120;++next){
        const auto oldGpu=renderer.source_game_frame()->frames,oldCpu=prepared->source_cpu_frame()->ordinal;
        bool completed=false;
        for(unsigned pollNext=0;pollNext<8&&!completed;++pollNext){
            time->now+=20000000;
            const bool ok=session.advance(neutral,0,error);
            std::cout<<"TITLE_NEXT_FRAME number="<<next<<" poll="<<pollNext<<" accepted="<<ok<<" error="<<error<<'\n';
            verify(ok,error);completed=renderer.source_game_frame()->frames!=oldGpu;
            if(!completed){
                const auto poolSeq=prepared->actor_pools()->last_sequence,rng=session.process_snapshot()->native_random.draws;
                const auto cameraCalls=prepared->source_mode_camera_return()->total_calls,counterUpdate=prepared->counter_effect_frame()->update;
                const auto budgetSeq=session.process_snapshot()->last_sequence,postSeq=session.source_title_check()->sequence;
                const auto audio=prepared->audio()->tail.engine;
                verify(session.advance(neutral,0,error),error);
                verify(renderer.source_game_frame()->frames==oldGpu&&prepared->source_cpu_frame()->ordinal==oldCpu+1,"same-clock pending wait does not submit or restart");
                verify(prepared->actor_pools()->last_sequence==poolSeq&&session.process_snapshot()->native_random.draws==rng&&prepared->source_mode_camera_return()->total_calls==cameraCalls&&prepared->counter_effect_frame()->update==counterUpdate,"wait does not replay actors RNG camera counters");
                verify(session.process_snapshot()->last_sequence==budgetSeq&&session.source_title_check()->sequence==postSeq&&prepared->audio()->tail.engine.bytes==audio.bytes&&prepared->audio()->tail.engine.known==audio.known,"wait does not replay Main check audio budget");
                std::cout<<"TITLE_WAIT_RETRY_PRESERVED number="<<next<<" actor_RNG_camera_counters_audio_budget=1\n";
            }
        }
        verify(completed,"subsequent Title presentation returned after genuine wait");
        const auto* cpu=prepared->source_cpu_frame();const auto* current=session.source_title_frame();
        verify(cpu->ordinal==oldCpu+1&&renderer.source_game_frame()->frames==oldGpu+1,"one real subsequent CPU/GPU frame");
        verify(current&&current->world_tail.world_returned&&current->world_prefix.camera_slot&&current->world_prefix.map_returned,"actual nonnull map and world return");
        verify(session.process_snapshot()->process_id==processBefore&&prepared->scene_reference_owner()==resumed->new_scene,"same Main process/world");
        if(next==120){
            std::vector<std::uint8_t> image;verify(renderer.readback_source_display(image,error),error);
            std::ofstream file(out/"title-120-display.rgba",std::ios::binary);file.write(reinterpret_cast<const char*>(image.data()),image.size());verify(bool(file),"subsequent display saved");
        }
    }
    const auto titleFrame=[&](const NativeRawPad& raw,const char* label){
        const auto oldGpu=renderer.source_game_frame()->frames;
        for(unsigned n=0;n<8;++n){
            time->now+=20000000;const bool ok=session.advance(raw,0,error);
            std::cout<<"TITLE_INPUT_POLL action="<<label<<" poll="<<n<<" accepted="<<ok<<" item="<<session.source_title_process()->item_78af4<<" current="<<session.source_main_mode()->current<<" next="<<session.source_main_mode()->next<<" error="<<error<<'\n';
            if(!ok)return false;
            if(session.source_load_menu_entry()&&session.source_load_menu_entry()->parent_returned&&session.source_load_menu_entry()->main_budget.returned&&!session.source_main_mode()->awaiting_entry)return true;
            if(renderer.source_game_frame()->frames!=oldGpu){
                NativeSourceAudioOutputSnapshot output;verify(prepared->source_audio_output_snapshot(output,error),error);
                for(const auto& v:output.voices)if(!v.clock&&!v.stream)
                    std::cout<<"TITLE_INPUT_NATIVE_VOICE action="<<label<<" bank="<<v.prepared.bank<<" sample="<<v.prepared.sample_index<<" keyon="<<v.prepared.source_keyon_consumed<<" playback="<<v.prepared.native.playback_admitted<<" samples="<<v.prepared.native.samples_played<<" source_fields_forced=0\n";
                return true;
            }
        }
        error="Title input presentation failed to complete";return false;
    };
    verify(session.source_title_process()->item_78af4==0,"initial Start Game selection");
    NativeRawPad down=neutral;down.buttons=std::uint16_t(~0x40u);
    for(unsigned n=0;n<3;++n)verify(titleFrame(down,"down"),error);
    verify(session.source_title_process()->item_78af4==1,"real Down selects Options");
    for(unsigned n=0;n<2;++n)verify(titleFrame(neutral,"release-down"),error);
    NativeRawPad up=neutral;up.buttons=std::uint16_t(~0x10u);
    for(unsigned n=0;n<3;++n)verify(titleFrame(up,"up"),error);
    verify(session.source_title_process()->item_78af4==0,"real Up selects Start Game");
    for(unsigned n=0;n<2;++n)verify(titleFrame(neutral,"release-up"),error);
    std::vector<std::uint8_t> selected;verify(renderer.readback_source_display(selected,error),error);
    {std::ofstream f(out/"title-input-display.rgba",std::ios::binary);f.write(reinterpret_cast<const char*>(selected.data()),selected.size());verify(bool(f),"selected source Title saved");}
    const auto retainedDevice=prepared->native_audio_device().owner;const auto retainedHeap=prepared->heap()->frontier;const auto retainedPool=prepared->actor_pools()->generation;
    NativeRawPad cross=neutral;cross.buttons=std::uint16_t(~0x4000u);bool nextMode=false;
    for(unsigned n=0;n<60;++n){
        const bool ok=titleFrame(n<3?cross:neutral,"cross-fade");
        if(!ok||(session.source_load_menu_entry()&&session.source_load_menu_entry()->parent_returned)){
            const auto* main=session.source_main_mode();const auto* entry=session.source_load_menu_entry();
            std::cout<<"TITLE_INPUT_TRANSITION current="<<main->current<<" next="<<main->next<<" awaiting="<<main->awaiting_entry<<" load_request="<<session.source_title_process()->load_request_7847c<<" error="<<error<<'\n';
            verify(ok,error);verify(main->current==6&&!main->awaiting_entry&&entry&&entry->parent_returned&&entry->main_budget.returned,"actual Main6 entry must return before acknowledgement");
            verify(entry->process==processBefore&&entry->scene==resumed->new_scene&&entry->pool_generation==retainedPool&&prepared->native_audio_device().owner==retainedDevice,"same retained Main/world/pools/audio graph");
            verify(entry->completed_children==8&&entry->entry.cursor.completed&&!entry->entry.call&&entry->background_returned&&entry->menu_returned&&entry->pictures_returned,"all8 original26864 children returned");
            verify(entry->pictures_heap_before==retainedHeap&&entry->pictures_heap_after==retainedHeap+0x908+0xd8c&&prepared->heap()->frontier==entry->pictures_heap_after,"real16504 allocation on retained heap,not constructor replay");
            verify(entry->random_after_pictures==entry->random_before_pictures+2&&session.process_snapshot()->native_random.draws==entry->random_after_pictures,"only actual25D18 random draws");
            verify(entry->wrapper_stores.size()==5&&entry->menu_stores.size()==15&&entry->menu_new_game.returned&&entry->menu_new_game.cleared_slots==3,"source wrapper/menu3407C and stores");
            const auto* menuState=prepared->source_load_menu_state();verify(menuState&&menuState->flag_475==1&&menuState->gp_e84==1&&menuState->gp_e8c==0&&menuState->slot==-1&&menuState->state==0&&menuState->gp_e90==1,"real267BC/30C54 state,ready for backend read in first frame");
            verify(entry->card_sync_native_idle_observed&&!entry->card_sync_source_return_known,"native synchronous file adapter,unused source SDK return unknown");
            for(unsigned w=0;w<2;++w){const auto& wait=entry->waits[w];verify(wait.returned&&wait.host_output_observed&&!wait.source_return_value_known&&!wait.whole_source_SDK_proven&&wait.source_call==(w?0x268cc:0x268bc)&&wait.host_events_after==wait.host_events_before+1&&wait.engine_counter_before==wait.engine_counter_after,"two real qualified output waits,without forced engine clock");}
            verify(entry->waits[1].host_events_before==entry->waits[0].host_events_after&&entry->waits[1].fence==entry->waits[0].fence,"consecutive waits with no fake GPU/IMG transfers");
            verify(session.actor_clock()->value==0&&entry->clock.before.last_quantum==entry->clock.after.last_quantum&&entry->clock.before.owner==entry->clock.after.owner,"Main clock value reset,ordinal/lifetime preserved");
            verify(session.source_view_snapshot()->projection.focal_word==native_source_focal_word(entry->projection.before.height,160)&&read_native_projection_h(session.source_view_snapshot()->projection)==read_native_projection_h(entry->projection.after)&&session.process_snapshot()->fresh_known&&session.process_snapshot()->fresh_7d36c==0,"scale160 and actual retained fresh0");
            verify(session.process_snapshot()->budget==256&&session.process_snapshot()->main_loop_entry_sequence==entry->main_budget.sequence&&entry->main_budget.budget_store_pc==0x101b0&&entry->main_budget.previous_store_pc==0x101b4,"new actual Main loop budget after entry,fresh boot skipped");
            verify(renderer.source_game_frame()->cpu_ordinal+1==entry->ordinal&&prepared->source_cpu_frame()->ordinal==entry->ordinal,"entry adds no fake CPU/GPU gameplay frame");
            const auto entrySeq=entry->sequence;unsigned loadCount=0;
            const auto completeLoadFrame=[&](const NativeRawPad& raw,const char* stage){
                const auto oldGpu=renderer.source_game_frame()->frames,priorOrdinal=prepared->source_cpu_frame()->ordinal;
                const auto priorPolls=session.source_main_pad_prefix()->total_polls;
                const auto priorScroll=session.source_title_process()->backdrop.scroll_7ba54;
                const auto priorBudgetSeq=loadCount?session.source_tail_budget()->sequence:entry->main_budget.sequence;
                bool displayed=false;
                for(unsigned attempt=0;attempt<12&&!displayed;++attempt){
                    time->now+=20000000;
                    if(!session.advance(raw,0,error)){
                        std::cerr<<"MAIN6_FRAME_REFUSAL stage="<<stage<<" frame="<<(loadCount+1)<<" attempt="<<attempt<<" error="<<error<<'\n';
                        throw std::runtime_error(std::string(stage)+": "+error);
                    }
                    displayed=renderer.source_game_frame()->frames!=oldGpu;
                }
                verify(displayed,std::string("GPU did not finish load frame: ")+stage);
                const auto* load=prepared->source_load_menu_frame();const auto* cpu=prepared->source_cpu_frame();
                const auto* draw=prepared->source_load_menu_318b8();const auto* tail=session.source_tail_budget();
                const auto* gpu=renderer.source_game_frame();const auto* pad=session.source_pad_window();const auto* palette=prepared->source_menu_palette_frame();
                verify(load&&draw&&tail&&pad&&palette&&load->process==entry->process&&load->scene==entry->scene&&load->ordinal==priorOrdinal+1&&load->world_call_pc==0x27784&&load->entry_sequence==entry->main_budget.sequence,"retained2777C caller and Main entry");
                verify(cpu->load_menu_prefix&&!cpu->title_prefix&&cpu->published&&cpu->ordinal==load->ordinal&&cpu->budget_source_pc==(loadCount?0x53fecu:0x101b0u)&&cpu->budget_carried&&cpu->budget_sample_sequence==priorBudgetSeq&&session.source_main_pad_prefix()->total_polls==priorPolls+1,"one actual10710/input and carried Main budget per load frame");
                verify(load->world_prefix.returned&&load->world_prefix.frustum_stores&&load->world_prefix.map_returned==bool(load->world_prefix.camera_slot)&&load->actor_zones.returned&&load->geometry.cpu_published&&load->geometry.counters_returned&&load->world_tail.world_returned&&prepared->source_mode_camera_return()->ordinal==load->ordinal,"actual camera/map/actor zones, models and same-ordinal camera return");
                if(!loadCount)verify(cpu->black_fade_stepped&&load->world_prefix.camera_slot==entry->camera&&load->world_tail.actors_admitted,"first carried101B0 world uses retained camera and admitted actor batch");
                const auto& sky=load->backdrop;
                verify(load->backdrop_returned&&sky.mode==6&&sky.pictures.size()==4&&!sky.after.lightning&&sky.before.scroll_7ba54==priorScroll&&sky.after.scroll_7ba54==priorScroll+2u,"four original mode6 sky calls and single scroll update");
                verify(load->backdrop_strips>0&&!load->backdrop_commands.empty()&&sky.random_values.empty()&&sky.words_7b584.empty()&&load->backdrop_random_before==load->backdrop_random_after,"mode6 backdrop emits packets without random draws or stores7B584");
                verify(draw->returned&&draw->ordinal==load->ordinal&&draw->backdrop_sequence==load->backdrop_sequence&&load->world_tail.sequence<load->backdrop_sequence&&load->backdrop_sequence<draw->sequence&&draw->sequence<=load->post_sequence,"ordered 27784/2778C/27794 return before 25104");
                verify(load->post_returned&&!load->post_failed&&!load->post_result&&session.source_main_mode()->current==6&&session.source_main_mode()->last_load_ordinal==load->ordinal,"25104 was acknowledged once by the active Main6");
                verify(tail->returned&&tail->ordinal==cpu->ordinal&&tail->entry==entry->main_budget.sequence&&tail->production.order.source_pc==0x53fec&&pad->frame.closed&&pad->frame.ordinal==cpu->ordinal&&pad->frame.scene==cpu->scene_owner,"real53FEC and closed same-frame pad window");
                verify(palette->returned&&palette->ordinal==cpu->ordinal&&palette->before.mode&&*palette->before.mode==6&&palette->completed==0&&gpu->frames==oldGpu+1&&gpu->cpu_ordinal==cpu->ordinal&&gpu->framebuffer_committed&&gpu->display_completed&&!renderer.source_game_frame_pending(),"actual mode6 palette and completed GPU submission");
                verify(entry->sequence==entrySeq&&entry->completed_children==8,"entry children did not replay");
                ++loadCount;
                std::cout<<"MAIN6_FRAME_OBSERVED stage="<<stage<<" frame="<<loadCount<<" ordinal="<<cpu->ordinal<<" camera="<<load->world_prefix.camera_slot<<" backdrop_pictures="<<sky.pictures.size()<<" menu_before="<<draw->state_before<<" menu_after="<<draw->state_after<<" labels="<<draw->labels<<" glyphs="<<draw->glyphs<<" sprites="<<draw->sprites<<" selected="<<prepared->source_load_menu_state()->slot<<" fade="<<prepared->scene_transition_globals()->callback_789cc<<"\n";
            };
            const auto callCount=[](const NativeSaveMenuResult& calls,std::uint32_t pc){
                return std::count_if(calls.calls.begin(),calls.calls.end(),[&](const NativeSaveMenuCall& call){return call.pc==pc;});
            };
            completeLoadFrame(neutral,"read-save");
            const auto& firstDraw=*prepared->source_load_menu_318b8();
            verify(firstDraw.state_before==0&&firstDraw.state_after==5&&firstDraw.glyphs>0&&firstDraw.input.cleared&&prepared->source_load_menu_state()->slot==0,"real state0 reads save into state5;active fade clears pad");
            verify(std::any_of(firstDraw.calls.calls.begin(),firstDraw.calls.calls.end(),[](const NativeSaveMenuCall& call){return call.pc==native_menu_text&&call.a[0]==86;})&&callCount(firstDraw.calls,native_menu_slot_list)==0,"read-status text86 precedes first slot list");
            completeLoadFrame(neutral,"draw-slots");
            const auto& slotDraw=*prepared->source_load_menu_318b8();
            verify(slotDraw.state_before==5&&slotDraw.state_after==5&&slotDraw.glyphs>0&&slotDraw.labels>0&&slotDraw.sprites==3&&callCount(slotDraw.calls,native_menu_slot_list)==1,"one actual535A0, three slot sprites and English slot labels");
            LoadMenuDisplayWitness witness;
            const bool captured=witness.capture(renderer,*prepared,out,error);verify(captured,error);
            completeLoadFrame(neutral,"display-slots");
            const bool scanned=witness.verify_next(renderer,out,error);verify(scanned,error);
            std::cout<<"MAIN6_SLOT_SCANOUT pixels=131072 differences=0 three_sprites=1 glyphs=1 source_OT_saved=1 previous_draw_buffer=1\n"<<std::flush;
            for(unsigned n=0;n<32&&prepared->scene_transition_globals()->callback_789cc;++n)completeLoadFrame(neutral,"finish-entry-fade");
            verify(prepared->scene_transition_globals()->callback_known&&!prepared->scene_transition_globals()->callback_789cc&&prepared->source_load_menu_state()->slot==0,"real entry fade completed before cursor input");
            NativeRawPad right=neutral;right.buttons=std::uint16_t(~0x20u);
            for(unsigned n=0;n<3&&!prepared->source_load_menu_state()->slot;++n)completeLoadFrame(right,"right");
            verify(prepared->source_load_menu_state()->slot==1&&(prepared->source_load_menu_318b8()->input.supplied&0x20u)&&!prepared->source_load_menu_318b8()->input.cleared,"original318B8 uses the delivered right edge and moves slot0 to1");
            const auto* move=prepared->source_load_menu_318b8();
            verify(move->drawn_slot==0&&move->selected_slot==1&&move->sound.known,"Right first draws slot0 then moves to slot1 and publishes its native menu sound");
            completeLoadFrame(right,"held-right");
            const auto* held=prepared->source_load_menu_318b8();
            verify(held->drawn_slot==1&&held->selected_slot==1&&held->sprites==3&&!held->sound.known&&!(held->input.supplied&0x20u),"held Right draws slot1 without replaying the edge or cursor sound");
            verify(!prepared->scene_transition_globals()->callback_789cc&&prepared->source_cpu_frame()->black_fade_packets==0,"held selection captured only after the fade finished");
            LoadMenuDisplayWitness visible;
            const bool finalCapture=visible.capture(renderer,*prepared,out,error,true);verify(finalCapture,error);
            completeLoadFrame(neutral,"display-after-fade");
            const bool finalScan=visible.verify_next(renderer,out,error);verify(finalScan,error);
            std::cout<<"MAIN6_POST_FADE_SCANOUT pixels=131072 differences=0 three_card_regions=1 three_text_regions=1 selected=1\n"<<std::flush;
            std::cout<<"MAIN6_LOAD_MENU_OBSERVED frames="<<loadCount<<" source2777C=1 source25104=1 source53FEC=1 selected=1 cursor_sound=1 held_replay=0 scanout=1\n";
            if(followContinue){
                SelectedSaveSlots disk;const auto status=read_native_save_file(out/"working.sav",disk,error);
                const int chosenSlot=directSlot?1:0;
                verify(status==NativeSaveFileStatus::Ok&&disk.known[chosenSlot].all()&&disk.bytes[chosenSlot][0]&&native_save_slot_valid(disk.bytes[chosenSlot]),"occupied and checksummed chosen book");
                const auto& fileSlot=disk.bytes[chosenSlot];
                const std::array<std::uint32_t,4> target{fileSlot[0xa],fileSlot[0xb],fileSlot[0xc],fileSlot[0xd]};
                const auto sourceOwner=session.process_snapshot()->process_id;
                const auto button=[&](unsigned bits){auto pad=neutral;pad.buttons=std::uint16_t(~bits);return pad;};
                const auto details=[&](std::ostream& out,const char* stage,unsigned cycle){
                    const auto* main=session.source_main_mode();const auto* w=session.world();const auto* menu=w?w->source_load_menu_state():nullptr;
                    const auto* g=w?w->scene_transition_globals():nullptr;const auto* actual=session.source_loaded_game_return();
                    out<<" cycle="<<cycle<<" stage="<<stage<<" process="<<session.process_snapshot()->process_id<<" mode="<<(main?int(main->current):-1)<<" next="<<(main?int(main->next):-1)<<" awaiting="<<(main&&main->awaiting_entry)<<" scene="<<(w?w->scene_reference_owner():0)<<" wad="<<(w&&w->entry()?w->entry()->filename:"?")<<" state="<<(menu?int(menu->state):-1)<<" slot="<<(menu?menu->slot:-1)<<" requested="<<(g&&g->known_78adc?int(g->mode_78adc):-1)<<" callback="<<(g&&g->callback_known?int(g->callback_789cc):-1)<<" old_scene="<<(actual?actual->old_scene:0)<<" new_scene="<<(actual?actual->new_scene:0)<<" apply_seq="<<(actual?actual->load_slot_sequence:0)<<" return_seq="<<(actual?actual->return_sequence:0)<<" frame="<<session.completed_frames();
                };
                const auto advance=[&](const NativeRawPad& raw,const char* stage,unsigned cycle){
                    time->now+=20000000;
                    if(!session.advance(raw,0,error)){std::cerr<<"CONTINUE_REFUSAL";details(std::cerr,stage,cycle);std::cerr<<" error="<<error<<std::endl;throw std::runtime_error(std::string(stage)+": "+error);}
                };
                const unsigned cycles=directSlot?1u:2u;
                for(unsigned cycle=1;cycle<=cycles;++cycle){
                    const auto* menuWorld=session.world();const auto oldScene=menuWorld->scene_reference_owner();
                    bool back_requested=false,selected=false,read=false,applied=false,activated=false,story_ready=false,story_cross=false,story_up=false;unsigned release=0;
                    std::uint64_t story_first=0;
                    std::vector<std::uint8_t> story_surface;
                    NativeActorUpdateOrder born;
                    std::uint32_t loadedScene=0;
                    std::uint64_t applySeq=0;int priorState=-1;
                    for(unsigned poll=0;poll<1200&&!activated;++poll){
                        auto pad=neutral;const auto* w=session.world();const auto* state=w==menuWorld?w->source_load_menu_state():nullptr;
                        if(session.source_main_mode()->current==6&&state&&state->state==5&&!selected&&!w->scene_transition_globals()->callback_789cc){
                            if(state->slot!=chosenSlot){pad=button(state->slot>chosenSlot?0x80:0x20);release=0;}
                            else if(++release>3)pad=button(0x4000);
                        }
                        if(session.source_main_mode()->current==13&&!session.source_main_mode()->awaiting_entry&&w){
                            const auto* entry=w->source_story_menu_entry();const auto* story=w->source_story_menu_frame();
                            const auto* gpu=renderer.source_game_frame();const auto* globals=w->scene_transition_globals();
                            if(story&&story->post_returned&&gpu&&gpu->framebuffer_committed&&gpu->cpu_ordinal==story->ordinal&&
                               globals&&globals->callback_known&&!globals->callback_789cc){
                                verify(entry&&entry->parent_returned&&entry->main_budget.returned&&entry->saved_keys==target&&
                                    entry->slot_sequence==applySeq&&story->entry_sequence==entry->main_budget.sequence&&
                                    story->process==sourceOwner&&story->scene==oldScene&&story->world_call_pc==0x2799c&&
                                    story->backdrop_returned&&story->backdrop.mode==13&&story->backdrop.pictures.size()==4&&
                                    story->pictures==2&&story->labels==3&&story->glyphs&&story->world_tail.world_returned&&
                                    story->post_current==13&&!story->post_result,"actual 268E4 and post-fade 277AC Play rows, 27028,25508 and GPU");
                                story_up=story->cursor==1;
                                if(story_up){
                                    story_first=0;pad=button(0x10);
                                }else if(!story_first){
                                    const bool captured=renderer.readback_source_surface(story_surface,error);
                                    verify(captured&&story_surface.size()==1024u*512u*4u,"post-fade 277AC framebuffer readback");
                                    story_first=story->ordinal;
                                }else if(story->ordinal>story_first&&story->cursor==0){
                                    if(!story_ready){
                                        const auto* display=renderer.source_graphics_display();
                                        verify(story->ordinal==story_first+1&&display&&display->parameters[2]==512&&display->parameters[3]==256&&
                                            display->parameters[0]<=512&&display->parameters[1]<=256,"Play menu swapped to the previous PAL framebuffer");
                                        std::vector<std::uint8_t> displayed;
                                        const bool read_pixels=renderer.readback_source_display(displayed,error);
                                        verify(read_pixels&&displayed.size()==512u*256u*4u,"Play menu scanout readback");
                                        unsigned lit=0;std::array<unsigned,4> edges{};
                                        for(unsigned y=0;y<256;++y)for(unsigned x=0;x<512;++x){
                                            const auto i=4u*(512*y+x),j=4u*(1024u*(display->parameters[1]+y)+display->parameters[0]+x);
                                            if(displayed[i+3]!=255||!std::equal(displayed.begin()+i,displayed.begin()+i+3,story_surface.begin()+j))
                                                throw std::runtime_error("Play menu scanout differs from its submitted framebuffer");
                                            lit+=bool(displayed[i]|displayed[i+1]|displayed[i+2]);
                                            const bool changed=x&&(!std::equal(displayed.begin()+i,displayed.begin()+i+3,displayed.begin()+i-4));
                                            if(!changed)continue;
                                            if(x>=24&&x<280&&y>=24&&y<104)++edges[0];
                                            if(x>=24&&x<280&&y>=120&&y<200)++edges[1];
                                            if(x>=290&&y>=72&&y<90)++edges[2];
                                            if(x>=290&&y>=168&&y<186)++edges[3];
                                        }
                                        std::ofstream image(out/("continue-play-"+std::to_string(cycle)+".rgba"),std::ios::binary);
                                        image.write(reinterpret_cast<const char*>(displayed.data()),std::streamsize(displayed.size()));image.close();
                                        verify(bool(image)&&lit>256&&std::all_of(edges.begin(),edges.end(),[](auto n){return n>8;}),
                                            "visible Play and Quidditch images and their label regions");
                                        std::cout<<"CONTINUE_PLAY_DISPLAY ordinal="<<story->ordinal<<" lit="<<lit<<" edges="<<edges[0]<<','<<edges[1]<<','<<edges[2]<<','<<edges[3]<<std::endl;
                                        story_ready=true;
                                    }
                                    pad=button(checkBack?0x1000:0x4000);
                                }
                            }
                        }
                        // 53F58 can yield before the native pad receive window opens. Keep
                        // the control pressed through those host polls until 25508 observes it.
                        if(session.source_main_mode()->current==13){
                            if(story_up)pad=button(0x10);
                            else if(story_ready&&(checkBack?!back_requested:!story_cross))pad=button(checkBack?0x1000:0x4000);
                        }
                        advance(pad,story_first?"play-menu":"occupied-slot",cycle);w=session.world();
                        if(checkBack&&story_ready&&w){
                            const auto* story=w->source_story_menu_frame();const auto* modeNow=session.source_main_mode();
                            if(story&&story->post_returned&&!story->post_result&&story->post_next==6&&
                               story->post_current==13&&(story->pressed&0x1000))back_requested=true;
                            if(back_requested&&modeNow->current==6&&!modeNow->awaiting_entry){
                                const auto* fresh=w->source_load_menu_entry();const auto* books=w->source_load_menu_318b8();
                                const auto* gpu=renderer.source_game_frame();const auto* slots=w->source_load_menu_state();
                                const auto* globals=w->scene_transition_globals();
                                verify(w==menuWorld&&story&&story->post_returned&&story->post_result==1&&story->restored&&
                                    story->post_current==6&&story->post_next==6&&story->restored_keys==target&&
                                    fresh&&fresh->process==sourceOwner&&fresh->scene==oldScene&&fresh->parent_returned&&
                                    fresh->ordinal==story->ordinal&&fresh->return_sequence==story->post_sequence&&
                                    fresh->return_probe.reuses_scene&&fresh->entry_probe.reuses_scene&&fresh->main_budget.returned,
                                    "Triangle returned through 25508 and fresh 26864 on the live retained scene");
                                if(slots&&slots->state==5&&books&&books->state_before==5&&books->state_after==5&&
                                   books->sprites==3&&gpu&&gpu->display_completed&&gpu->framebuffer_committed&&gpu->cpu_ordinal==books->ordinal&&
                                   globals&&globals->callback_known&&!globals->callback_789cc){
                                    SelectedSaveSlots after;verify(slots->slot==0&&read_native_save_file(out/"working.sav",after,error)==NativeSaveFileStatus::Ok&&
                                        after.bytes==disk.bytes,"same save file and original first-book focus after 267BC reads the books again");
                                    std::cout<<"STORY_BACK_BOOKS ordinal="<<books->ordinal<<" entry="<<fresh->ordinal<<" selected="<<slots->slot
                                        <<" glyphs="<<books->glyphs<<" checks="<<checks<<" failures=0"<<std::endl;return 0;
                                }
                            }
                        }
                        if(w&&w->scene_reference_owner()==oldScene){
                            const auto* story=w->source_story_menu_frame();
                            if(story&&story_ready&&story->post_returned&&!story->post_result&&story->post_next==3&&
                               story->post_current==13&&(story->pressed&0x4000)&&story->cursor==0&&!story_cross){
                                story_cross=true;std::cout<<"CONTINUE_PLAY ordinal="<<story->ordinal<<" cursor="<<story->cursor<<" input="<<story->pressed<<" next="<<story->post_next<<std::endl;
                            }
                        }
                        if(w&&w->scene_reference_owner()==oldScene){
                            state=w->source_load_menu_state();const auto* draw=w->source_load_menu_318b8();
                            if(state&&int(state->state)!=priorState){
                                priorState=int(state->state);std::cout<<"CONTINUE_MENU";details(std::cout,"menu",cycle);std::cout<<std::endl;
                            }
                            if(state&&state->slot==chosenSlot&&state->state==22)selected=true;
                            if(draw&&draw->state_before==23&&draw->state_after==13&&draw->selected_slot==chosenSlot)read=true;
                            const auto* apply=w->source_load_slot_apply();
                            if(apply&&apply->returned&&!applied){
                                const auto& progress=apply->plan.progress;
                                std::cout<<"CONTINUE_APPLY_RECEIPT cycle="<<cycle<<" selected="<<selected<<" read="<<read<<" slot="<<apply->slot<<" scene="<<apply->scene<<" process="<<apply->process<<" target="<<apply->target<<" options="<<apply->completed_options<<" offsets="<<apply->offsets_stored<<" display_between_groups="<<apply->plan.display_between_groups<<" display_applied="<<apply->display_applied<<std::endl;
                                verify(selected&&read&&apply->slot==chosenSlot&&apply->scene==oldScene&&apply->process==sourceOwner&&apply->target==native_menu_load_apply,"actual33C34 after rereading the chosen occupied slot");
                                verify(apply->offsets_stored&&apply->completed_options==4&&apply->completed_options==apply->plan.option_count&&!apply->plan.display_between_groups&&!apply->display_applied,"ordinary load stores display offsets and issues exactly the first audio-options group");
                                verify(progress.backup_known.all()&&progress.backup==fileSlot&&progress.primary_known.all()&&progress.primary[1]==target[0]&&progress.primary[2]==target[1]&&progress.primary[4]==target[2]&&progress.primary[5]==0&&progress.primary[3]==target[3],"complete selected slot backup and restored26008 location");
                                verify(std::equal(fileSlot.begin()+0x52,fileSlot.begin()+0x55,progress.primary.begin()+0x52)&&std::equal(fileSlot.begin()+0x560,fileSlot.begin()+0x564,progress.primary.begin()+0x560),"33C34 restored saved volume settings and health");
                                if(directSlot)verify(apply->plan.globals.known_7ba38&&apply->plan.globals.word_7ba38==0&&
                                    (progress.primary[0x27b]&0x80u)==0,"actual 33C34 ordinary-book forward branch");
                                applySeq=apply->sequence;applied=true;
                                std::cout<<"CONTINUE_33C34";details(std::cout,"apply",cycle);std::cout<<" target="<<target[0]<<','<<target[1]<<','<<target[2]<<','<<target[3]<<" sequence="<<applySeq<<std::endl;
                            }
                        }
                        const auto* accepted=session.source_loaded_game_return();const auto* main=session.source_main_mode();
                        if(directSlot)verify(main&&main->current!=13,"ordinary book must never enter bonus mode");
                        if(accepted&&accepted->activated&&accepted->old_scene==oldScene&&main->current==3&&!main->awaiting_entry){
                            if(directSlot){
                                verify(accepted->ordinal&&accepted->ordinal==main->last_load_ordinal&&
                                    accepted->filename=="T1L2M002.WAD","direct 25104 v0=1 adopted the ordinary M122 slot");
                                std::cout<<"DIRECT_SLOT_25104 ordinal="<<accepted->ordinal<<" current="<<main->current
                                    <<" next="<<main->next<<" selected="<<chosenSlot<<" wad="<<accepted->filename<<std::endl;
                            }
                            if(fileSlot[0x27b]&0x80)verify(story_ready&&story_cross,"bonus-unlocked slot requires original Play selection using actual pad Cross");
                            verify(applied&&accepted->load_slot_sequence==applySeq&&accepted->process==sourceOwner&&accepted->return_sequence>applySeq&&accepted->target==target&&accepted->audio_retired&&accepted->load_heap_returned&&accepted->bootstrap_returned&&accepted->visibility_returned&&accepted->entry_returned&&accepted->budget_sequence,"actual25104,10230, fresh loader and Main3 entry for occupied slot");
                            verify(w&&w->scene_reference_owner()==accepted->new_scene&&accepted->new_scene!=oldScene&&w->finished()&&w->finished()->returned&&w->finished()->mode==3&&w->entry()&&w->entry()->arguments==target&&w->entry()->filename==accepted->filename&&w->actor_pools(),"new active character scene belongs to the loaded WAD");
                            const bool ordered=w->snapshot_actor_update_order(born,error);verify(ordered,error);
                            verify(born.known&&!born.normal.empty()&&born.generation==w->actor_pools()->generation&&
                                accepted->constructed&&accepted->actor_sequence&&accepted->actor_sequence<accepted->entry_sequence,
                                "fresh actor constructors and normal list committed before Main3 activation");
                            loadedScene=accepted->new_scene;
                            std::cout<<"CONTINUE_MAIN3";details(std::cout,"activated",cycle);
                            std::cout<<" map="<<accepted->map<<" constructed="<<accepted->constructed<<" normal="<<born.normal.size()
                                <<" player_before_VM="<<w->actor_pools()->shared_words[9][1]<<std::endl;
                            activated=true;
                        }
                    }
                    verify(activated,"selected slot did not activate Main3");
                    const auto gameplayStart=session.completed_frames();const auto gpuStart=renderer.source_game_frame()->frames;
                    for(unsigned n=0;n<12&&(session.completed_frames()==gameplayStart||renderer.source_game_frame()->frames==gpuStart);++n)advance(neutral,"player-frame",cycle);
                    verify(session.source_main_mode()->current==3&&session.completed_frames()>gameplayStart&&renderer.source_game_frame()->frames>gpuStart&&renderer.source_game_frame()->framebuffer_committed,"loaded player completed an ordinary gameplay update and GPU presentation");
                    // 36EC4 executes ASL C7 on the normal actor and publishes 78A30 during its first VM step.
                    const auto* playing=session.world();NativeActorUpdateOrder live;
                    verify(playing&&playing->scene_reference_owner()==loadedScene&&playing->snapshot_actor_update_order(live,error)&&
                        live.generation==born.generation&&playing->actor_pools()->shared_words[9][0]==0x78a30,
                        "first playable frame belongs to the newly constructed world");
                    const auto player=playing->actor_pools()->shared_words[9][1];
                    const auto matching=[&](const auto& member){return member.slot==player;};
                    const auto who=std::find_if(live.normal.begin(),live.normal.end(),matching);
                    const auto birth=std::find_if(born.normal.begin(),born.normal.end(),matching);
                    verify(player&&who!=live.normal.end()&&birth!=born.normal.end()&&who->record_index==birth->record_index,
                        "executed C7 bound the loaded normal-pool character to a slot constructed at activation");
                    NativeActorVmSnapshot actor;
                    verify(playing->snapshot_actor_vm(gam,who->record_index,actor,error)&&actor.known&&!actor.special&&
                        actor.slot==player&&actor.revision&&actor.state.local_count>63,"actual current character VM after the first update");
                    if(directSlot)verify(actor.entry.script_index==2&&actor.state.local_count==108,
                        "accepted M122 checkpoint10 Harry script and locals");
                    std::cout<<"CONTINUE_PLAYER cycle="<<cycle<<" scene="<<loadedScene<<" slot="<<player
                        <<" record="<<actor.record_index<<" script="<<actor.entry.script_index<<" locals="<<actor.state.local_count
                        <<" revision="<<actor.revision<<" position="<<actor.state.position_q12[0]<<','<<actor.state.position_q12[1]
                        <<','<<actor.state.position_q12[2]<<std::endl;
                    if(directSlot)std::cout<<"DIRECT_SLOT_FRAME scene="<<session.world()->scene_reference_owner()
                        <<" frame="<<session.completed_frames()<<" presented="<<renderer.source_game_frame()->frames
                        <<" ordinal="<<renderer.source_game_frame()->cpu_ordinal<<std::endl;
                    if(directSlot){
                        // Same saved-scene walking test as Main: 30 unlocked updates after the
                        // initial 120, then 60 updates forward and 30 updates with the key up.
                        const auto pose=[&](NativeActorVmSnapshot& sample){
                            const auto* world=session.world();
                            verify(world&&world->scene_reference_owner()==loadedScene&&world->actor_pools()&&
                                world->actor_pools()->shared_words[9][1]==player&&world->snapshot_actor_vm(gam,who->record_index,sample,error)&&
                                sample.slot==player&&sample.state.local_count>63,"same live C7 actor while checking saved-scene walking");
                            const auto* globals=world->actor_globals();const auto* dialogue=world->dialogue_window();
                            verify(globals&&dialogue,"saved-scene control owners");
                            return !globals->values[4]&&!globals->values[12]&&!globals->script_frame_counter&&
                                !sample.state.locals[63]&&!dialogue->active;
                        };
                        std::optional<std::uint64_t> controlSince;
                        NativeActorVmSnapshot sample;
                        bool ready=false;
                        for(unsigned poll=0;poll<2400&&session.completed_frames()-gameplayStart<900;++poll){
                            advance(neutral,"walk-unlock",cycle);
                            const auto update=session.completed_frames();
                            if(update-gameplayStart<120)continue;
                            if(!pose(sample))controlSince.reset();
                            else if(!controlSince)controlSince=update;
                            else if(update-*controlSince>=30){ready=true;break;}
                        }
                        const auto* visibility=session.world()->source_visibility();
                        verify(ready&&visibility&&visibility->camera_present,"actual current camera and 30 consecutive unlocked updates");
                        const auto from=sample.state.position_q12;
                        const auto down=session.completed_frames();
                        auto keyboard=std::array<bool,256>{};keyboard[bindings.up]=true;
                        const auto forward=native_windows_raw_pad(keyboard,{},bindings,true);
                        unsigned held=0;auto previous=down;
                        for(unsigned poll=0;poll<300&&session.completed_frames()-down<90;++poll){
                            const auto duration=session.completed_frames()-down;
                            advance(duration<60?forward:neutral,"walk-input",cycle);
                            const auto update=session.completed_frames();
                            if(previous==update)continue;
                            previous=update;
                            verify(pose(sample),"ordinary movement requires uninterrupted free control");
                            const auto* input=session.world()->primary_input();
                            verify(input&&input->known,"original held input during forward movement");
                            if(duration<60&&(input->held&0x10))++held;
                        }
                        const auto& to=sample.state.position_q12;
                        const auto moved=std::hypot(double(to[0])-from[0],double(to[2])-from[2]);
                        const auto* released=session.world()->primary_input();
                        verify(session.completed_frames()-down>=90&&held>=20&&moved>=256&&released&&released->known&&!(released->held&0x10)&&
                            renderer.source_game_frame()->framebuffer_committed,"ordinary forward input, physical displacement, release and presented frame");
                        std::cout<<"DIRECT_SLOT_WALK scene="<<loadedScene<<" record="<<who->record_index<<" input=forward"
                            <<" down="<<down<<" up="<<down+60<<" end="<<session.completed_frames()<<" held_source_samples="<<held
                            <<" from="<<from[0]<<','<<from[1]<<','<<from[2]<<" to="<<to[0]<<','<<to[1]<<','<<to[2]
                            <<" horizontal_moved="<<moved<<" locks_clear=1"<<std::endl;
                    }
                    if(cycle==cycles)break;
                    verify(!recordedGameplay.empty(),"first natural death route input was captured");
                    bool again=false;
                    for(unsigned n=0;n<17000&&!again;++n){
                        const auto* main=session.source_main_mode();const auto* w=session.world();auto pad=neutral;
                        if(main->current==3&&!main->awaiting_entry){
                            const auto index=session.completed_frames()-gameplayStart;
                            if(index<recordedGameplay.size())pad=recordedGameplay[std::size_t(index)];
                        }else if(main->current==8&&!main->awaiting_entry&&w->scene_transition_globals()&&!w->scene_transition_globals()->callback_789cc){
                            const auto* ui=w->source_game_over_frame();
                            if(ui&&ui->control.after.selection!=1){if(n%8<3)pad=button(0x20);}
                            else if(ui&&n%8<3)pad=button(0x4000);
                        }else if(main->current==2&&!main->awaiting_entry&&w->scene_transition_globals()&&!w->scene_transition_globals()->callback_789cc){
                            const auto* title=session.source_title_process();
                            if(title&&!title->delay_79454&&n%8<3)pad=button(title->item_78af4?0x10:0x4000);
                        }
                        advance(pad,"second-title-route",2);
                        const auto* m=session.source_main_mode();const auto* fresh=session.source_load_menu_entry();
                        again=m->current==6&&!m->awaiting_entry&&fresh&&fresh->parent_returned&&fresh->main_budget.returned&&fresh->scene!=oldScene;
                    }
                    verify(again,"second natural Title/Continue route did not re-enter load menu");
                }
                verify(!checkBack,"Triangle must reopen the actual books");
                if(directSlot){
                    SelectedSaveSlots after;verify(read_native_save_file(out/"working.sav",after,error)==NativeSaveFileStatus::Ok&&
                        after.bytes==disk.bytes,"same complete profile before and after the natural input");
                    std::cout<<"DIRECT_SLOT_RETURN selected=1 same_process=1 source33C34=1 source10230=1 loaded_character_frames=1"<<std::endl;
                }else std::cout<<"CONTINUE_TWICE same_process=1 source33C34=2 source10230=2 loaded_character_frames=2"<<std::endl;
            }
            nextMode=true;break;
        }
    }
    verify(nextMode,"Cross fade must reach Main6");
    std::cout<<"MAIN6_LOAD_MENU_NATURAL checks="<<checks<<" failures=0 same_Main=1 actual26864=1 actual2777C=1 actual25104=1 source_GPU=1 source_slot_scanout=1 source_right=1\n";passed=true;break;

   }
   const auto* gpu=renderer.source_game_frame();verify(gpu&&gpu->cpu_ordinal==frame->ordinal&&gpu->display_completed&&gpu->framebuffer_committed&&!mode->awaiting_entry,"actual UI GPU/frame and entry acknowledgement");
   verify(ui==session.world()&&!ui->actor_pools()&&!ui->actor_bootstrap_return(),"active actor-free UI source owner");++uiFrames;
  }
  if(!acting&&uiFrames>=28&&ui&&ui->scene_transition_globals()->callback_789cc==0){
   std::vector<std::uint8_t> rgba;verify(renderer.readback_source_display(rgba,error),error);verify(rgba.size()==512*256*4,"actual UI scanout extent");
   std::ofstream capture(out/"game-over.rgba",std::ios::binary);capture.write(reinterpret_cast<const char*>(rgba.data()),rgba.size());verify(bool(capture),"actual UI RGBA saved");
   unsigned differences=0;for(unsigned y=0;y<180;++y)for(unsigned x=0;x<512;++x){const auto source=original[y*512+x];const auto at=4*(y*512+x);const auto channel=[&](unsigned shift){return ((((source>>shift)&31)*527+23)>>6);};differences+=rgba[at]!=channel(0)||rgba[at+1]!=channel(5)||rgba[at+2]!=channel(10);}
   std::cout<<"MODE8_UI_IMAGE_REFERENCE pixels="<<512*180<<" differences="<<differences<<" fade_callback=0 source_IMG=1\n";verify(!differences,"actual loaded IMG matches UI GPU scanout outside text region");pixels=true;acting=true;
  }
  if(poll%500==0)std::cout<<"MODE8_UI_PROGRESS polls="<<poll<<" updates="<<session.completed_frames()<<" health="<<health<<" UI_frames="<<uiFrames<<'\n';
 }
 verify(passed,"live UI and actual Quit2 prefix required");return 0;
}catch(const std::exception& e){std::cerr<<"MAIN6_RETAINED_ENTRY_FAIL checks="<<checks<<" error="<<e.what()<<'\n';return 1;}}
