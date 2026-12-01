#include "native-packet-storage.h"
#include "native-source-audio-policy.h"
#include "native-graphics-sdk-prefix.h"
#include "native-graphics-live-layout.h"
#include "native-graphics-display-publish.h"
#include "native-graphics-ordering-owner.h"
#include "native-graphics-game-frame.h"
#include "native-loading-backdrop.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstring>
#include <cstdlib>
#include <objbase.h>
#include "native-pc-session.h"
#include "native-sdk-pad-window.h"
#include "native-window-input.h"
#include "native-window-resize.h"
#include "native-video-preview.h"
#include "native-main-host-check.h"
#include "native-main-source-menu-check.h"
#include "native-main-audio-carry-check.h"
#include "native-main-gpu-pause-check.h"
#include "native-main-gpu-options-check.h"
#include "native-main-gpu-quit-check.h"
#include "native-main-gpu-memorychest-check.h"
#include "native-main-speech-check.h"
#include "native-main-lesson-trace.h"
#include "native-main-class-exit-check.h"
#include "native-main-library-check.h"
#include "native-main-library-return.h"
#include "native-main-hub-broom.h"
#include "native-main-hub-door.h"
#include "native-main-broom-trial.h"
#include "native-main-castle-front.h"
#include "native-main-malfoy-boss.h"
#include "native-main-house-points.h"
#include "native-main-herbology-route.h"
#include "native-main-herbology-cast.h"
#include "native-main-quidditch-route.h"
#include "native-main-forest-entry.h"
#include "native-main-hagrid-route.h"
#include "native-main-gargoyle.h"
#include "native-main-fireseeds.h"
#include "native-main-fireseeds-collect.h"
#include "native-main-fireseeds-return.h"
#include "native-main-hagrid-return.h"
#include "native-main-remembrall-entry.h"
#include "native-main-remembrall-race.h"
#include "native-main-first-quidditch.h"
#include "native-main-first-match.h"
#include "native-main-sewer.h"
#include "native-main-horklump-entry.h"
#include "native-main-sloth-return.h"
#include "native-main-dungeons-entry.h"
#include "native-main-potions-snape.h"
#include "native-main-potions-onward.h"
#include "native-main-dada-lesson.h"
#include "native-main-potions-portrait.h"
#include "native-main-potions-mix.h"
#include "native-main-fireflies-route.h"
#include "native-main-puffapod-check.h"
#include "native-main-fireflies-dungeon.h"
#include "native-main-post-lesson.h"
#include "native-main-next-lesson.h"
#include "native-main-charms-route.h"
#include "native-main-route-save.h"
#include "native-main-render-failure.h"
#include "native-main-spell-check.h"
#include "native-main-book-trace.h"
#include <cmath>
#include "renderer_d3d11.h"
#include "native-book-presentation.h"
#include "native-scene-fade-draw.h"
#include "native-world-renderer.h"
#include "native-world-label-view.h"
#include "native_menu.h"
#include "native_menu_view.h"
#include "native-save-screen-view.h"
#include "native-title-view.h"
#include "native-screen-overlay.h"
#include "hp1_text_layout.h"
#include "text_decode.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>
#include <algorithm>
namespace fs=std::filesystem;
using namespace hp1native;
using Clock=std::chrono::steady_clock;
namespace {
struct TextView {
    std::u16string cached;
    std::vector<std::uint8_t> rgba;
    hp1_text::Result layout;
    unsigned width=0;
    std::uint64_t draws=0;
    bool draw(RendererD3D11& renderer,const NativeTextWindow* window,std::string& error){
        if(!window||!window->active||!window->page_lines)return true;
        std::u16string text;
        for(unsigned line=0;line<window->page_lines&&window->first_line+line<window->lines.size();++line){
            if(line)text.push_back(u' ');
            for(auto glyph:window->lines[window->first_line+line]){const auto* metric=hp1_native::text::glyph_metric(glyph,false);if(!metric){error="Native text contains an unsupported glyph";return false;}text.push_back(char16_t(metric->unicode));}
        }
        if(text!=cached||width!=renderer.width()){
            hp1_text::Request request;request.text=text;request.font_size=std::clamp(float(renderer.width())/40.0f,18.0f,42.0f);
            request.max_width=float(renderer.width())*0.86f;request.max_height=float(renderer.height())*0.3f;request.alignment=hp1_text::Alignment::center;
            if(!hp1_text::layout(request,layout)){error=std::string("Native text layout: ")+hp1_text::error_name(layout.error);return false;}
            rgba.resize(layout.alpha.size()*4);
            for(std::size_t pixel=0;pixel<layout.alpha.size();++pixel){rgba[4*pixel]=rgba[4*pixel+1]=rgba[4*pixel+2]=255;rgba[4*pixel+3]=layout.alpha[pixel];}
            cached=text;width=renderer.width();
        }
        if(rgba.empty())return true;
        const bool ok=renderer.draw_text_rgba(rgba.data(),unsigned(layout.ink_width),unsigned(layout.ink_height),unsigned(layout.ink_width)*4,
            renderer.width()*0.07f+float(layout.ink_left),renderer.height()*0.78f+float(layout.ink_top),float(layout.ink_width),float(layout.ink_height),1,error);
        if(ok)++draws;
        return ok;
    }
};
void capture(RendererD3D11& renderer,const fs::path& path){
    std::vector<std::uint8_t> pixels;std::uint32_t width=0,height=0;std::string error;
    if(!renderer.readback_rgba(pixels,width,height,error))throw std::runtime_error(error);
    std::ofstream file(path,std::ios::binary);file.write(reinterpret_cast<const char*>(pixels.data()),std::streamsize(pixels.size()));
    if(!file)throw std::runtime_error("Capture write failed");
    std::ofstream metadata(path.string()+".json");metadata<<"{\"width\":"<<width<<",\"height\":"<<height<<"}\n";
}
}
int main(int argc,char** argv){try{
    const auto com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    if(FAILED(com))throw std::runtime_error("Native COM initialization failed");
    struct ComGuard {~ComGuard(){CoUninitialize();}} comGuard;
    if(argc!=2&&argc!=4){std::cerr<<"usage: HP1Native ROOT [--profile DIRECTORY | SMOKE_STEPS CAPTURE_RGBA | --host-check FRESH_OUTPUT | --new-game-check FRESH_OUTPUT | --load-check OUTPUT_WITH_WORKING_SAVE | --load-route-check OUTPUT_WITH_WORKING_SAVE_AND_INPUTS]\n";return 2;}
    const bool profileMode=argc==4&&std::string(argv[2])=="--profile";
    const fs::path profileDirectory=profileMode?fs::path(argv[3]):fs::path{};
    if(profileMode)fs::create_directories(profileDirectory);
    const fs::path root=argv[1];const bool hostCheckMode=argc==4&&std::string(argv[2])=="--host-check";
    const bool speechCheckMode=argc==4&&std::string(argv[2])=="--speech-check";
    const bool traceNoSpeech=argc==4&&std::string(argv[2])=="--lesson-trace-no-speech";
    const bool liveHallTransition=argc==4&&std::string(argv[2])=="--hall-transition-check";
    const bool profiledRoute=liveHallTransition&&std::getenv("HP1_PROFILE_ACTOR_HISTORY");
    const bool liveClassExit=liveHallTransition||(argc==4&&std::string(argv[2])=="--class-exit-check");
    const bool livePractice=liveClassExit||(argc==4&&std::string(argv[2])=="--practice-check");
    const bool liveLesson=livePractice||(argc==4&&std::string(argv[2])=="--lesson-check");
    const bool traceLesson=liveLesson||traceNoSpeech||(argc==4&&std::string(argv[2])=="--lesson-trace");
    const bool spellCheck=argc==4&&std::string(argv[2])=="--spell-check";
    const bool loadRouteCheck=spellCheck||traceLesson||(argc==4&&std::string(argv[2])=="--load-route-check");
    const bool actorTraceLoad=argc==4&&std::string(argv[2])=="--actor-trace-load";
    std::unique_ptr<NativeMainSourceMenuCheck> sourceMenuCheck;
    if(actorTraceLoad&&std::getenv("HP1_SOURCE_AUDIO_MENU_INPUT_CHECK"))sourceMenuCheck=std::make_unique<NativeMainSourceMenuCheck>(argv[3]);
    std::unique_ptr<NativeMainGpuPauseCheck> gpuPauseCheck;
    if(actorTraceLoad&&std::getenv("HP1_SOURCE_GPU_PAUSE_INPUT_CHECK"))gpuPauseCheck=std::make_unique<NativeMainGpuPauseCheck>(argv[3]);
    std::unique_ptr<NativeMainGpuOptionsCheck> gpuOptionsCheck;
    if(actorTraceLoad&&std::getenv("HP1_SOURCE_GPU_OPTIONS_INPUT_CHECK"))gpuOptionsCheck=std::make_unique<NativeMainGpuOptionsCheck>(argv[3]);
    std::unique_ptr<NativeMainGpuQuitCheck> gpuQuitCheck;
    if(actorTraceLoad&&std::getenv("HP1_SOURCE_GPU_QUIT_INPUT_CHECK"))gpuQuitCheck=std::make_unique<NativeMainGpuQuitCheck>(argv[3]);
    std::unique_ptr<NativeMainGpuMemoryChestCheck> gpuSaveCheck;
    if(actorTraceLoad&&std::getenv("HP1_SOURCE_GPU_MEMORYCHEST_INPUT_CHECK"))gpuSaveCheck=std::make_unique<NativeMainGpuMemoryChestCheck>(argv[3]);
    const bool booksExitCheck=argc==4&&std::string(argv[2])=="--books-exit-resume";
    const bool jinxResumeCheck=booksExitCheck||(argc==4&&std::string(argv[2])=="--flying-books-resume");
    const bool savedSceneWalkCheck=argc==4&&std::string(argv[2])=="--saved-scene-walk-check";
    const bool libraryExitCheck=argc==4&&std::string(argv[2])=="--library-exit-resume";
    const bool libraryGateCheck=libraryExitCheck||(argc==4&&std::string(argv[2])=="--library-gate-resume");
    const bool libraryReturnCheck=libraryGateCheck||(argc==4&&std::string(argv[2])=="--library-return-resume");
    const bool potionsClassCheck=argc==4&&std::string(argv[2])=="--potions-class-resume";
    const bool potionsPortraitCheck=argc==4&&std::string(argv[2])=="--potions-portrait-resume";
    const bool dadaLessonCheck=argc==4&&std::string(argv[2])=="--dada-lesson-resume";
    const bool potionsOnwardCheck=argc==4&&std::string(argv[2])=="--potions-onward-resume";
    const bool potionsSnapeCheck=argc==4&&std::string(argv[2])=="--potions-snape-resume";
    const bool dungeonsEntryCheck=argc==4&&std::string(argv[2])=="--dungeons-entry-resume";
    const bool slothReturnCheck=argc==4&&std::string(argv[2])=="--sloth-return-resume";
    const bool horklumpBrainCheck=argc==4&&std::string(argv[2])=="--horklump-brain-resume";
    const bool horklumpEntryCheck=horklumpBrainCheck||(argc==4&&std::string(argv[2])=="--horklump-entry-resume");
    const bool forgottenLeverCheck=argc==4&&std::string(argv[2])=="--forgotten-lever-resume";
    const bool sewerCheck=forgottenLeverCheck||(argc==4&&std::string(argv[2])=="--sewer-brain-resume");
    const bool firstMatchCheck=argc==4&&std::string(argv[2])=="--first-match-resume";
    const bool firstQuidditchCheck=argc==4&&std::string(argv[2])=="--first-quidditch-resume";
    const bool remembrallRaceCheck=argc==4&&std::string(argv[2])=="--remembrall-race-resume";
    const bool remembrallEntryCheck=argc==4&&std::string(argv[2])=="--remembrall-entry-resume";
    const bool hagridReturnCheck=argc==4&&std::string(argv[2])=="--hagrid-return-resume";
    const bool fireseedsReturnCheck=argc==4&&std::string(argv[2])=="--fireseeds-return-resume";
    const bool fireseedsCollectCheck=argc==4&&std::string(argv[2])=="--fireseeds-collect-resume";
    const bool fireseedsHighCheck=argc==4&&std::string(argv[2])=="--fireseeds-high-resume";
    const bool fireseedsLeverCheck=argc==4&&std::string(argv[2])=="--fireseeds-lever-resume";
    const bool fireseedsContinueCheck=fireseedsHighCheck||fireseedsLeverCheck||(argc==4&&std::string(argv[2])=="--fireseeds-continue-resume");
    const bool fireseedsStartCheck=fireseedsContinueCheck||(argc==4&&std::string(argv[2])=="--fireseeds-start-resume");
    const bool gargoyleGateCheck=argc==4&&std::string(argv[2])=="--gargoyle-gate-resume";
    const bool gargoyleFightCheck=gargoyleGateCheck||(argc==4&&std::string(argv[2])=="--gargoyle-fight-resume");
    const bool fireseedEntryCheck=argc==4&&std::string(argv[2])=="--fireseed-entry-resume";
    const bool hagridRouteCheck=fireseedEntryCheck||(argc==4&&std::string(argv[2])=="--hagrid-route-resume");
    const bool forestEntryCheck=argc==4&&std::string(argv[2])=="--forest-entry-resume";
    const bool quidditchCourseCheck=argc==4&&std::string(argv[2])=="--quidditch-course-resume";
    const bool quidditchStartCheck=quidditchCourseCheck||(argc==4&&std::string(argv[2])=="--quidditch-start-resume");
    const bool herbologyFullCheck=argc==4&&std::string(argv[2])=="--herbology-full-resume";
    const bool herbologyCastleCheck=herbologyFullCheck||(argc==4&&std::string(argv[2])=="--herbology-castle-resume");
    const bool herbologyCastCheck=herbologyCastleCheck||(argc==4&&std::string(argv[2])=="--herbology-cast-resume");
    const bool herbologyPracticeCheck=herbologyFullCheck||(argc==4&&std::string(argv[2])=="--herbology-practice-resume");
    const bool herbologyLearnCheck=herbologyPracticeCheck||(argc==4&&std::string(argv[2])=="--herbology-learn-resume");
    const bool herbologyCourseCheck=herbologyLearnCheck||(argc==4&&std::string(argv[2])=="--herbology-course-resume");
    const bool herbologyRouteCheck=herbologyCastCheck||herbologyCourseCheck||(argc==4&&std::string(argv[2])=="--herbology-route-resume");
    const bool housePointsCheck=argc==4&&std::string(argv[2])=="--house-points-resume";
    const bool castleHallCheck=argc==4&&std::string(argv[2])=="--castle-hall-resume";
    const bool malfoyExitCheck=argc==4&&std::string(argv[2])=="--malfoy-exit-resume";
    const bool malfoyFightCheck=malfoyExitCheck||(argc==4&&std::string(argv[2])=="--malfoy-fight-resume");
    const bool malfoyBossCheck=malfoyFightCheck||(argc==4&&std::string(argv[2])=="--malfoy-boss-resume");
    const bool castleFrontCheck=potionsClassCheck||potionsPortraitCheck||dadaLessonCheck||potionsOnwardCheck||potionsSnapeCheck||dungeonsEntryCheck||slothReturnCheck||horklumpEntryCheck||sewerCheck||firstMatchCheck||firstQuidditchCheck||remembrallRaceCheck||remembrallEntryCheck||hagridReturnCheck||fireseedsReturnCheck||fireseedsCollectCheck||fireseedsStartCheck||gargoyleFightCheck||hagridRouteCheck||forestEntryCheck||quidditchStartCheck||herbologyRouteCheck||housePointsCheck||malfoyBossCheck||castleHallCheck||(argc==4&&std::string(argv[2])=="--castle-front-resume");
    const bool hubBroomCheck=argc==4&&std::string(argv[2])=="--hub-broom-resume";
    const bool postCharmsDoorCheck=argc==4&&std::string(argv[2])=="--post-charms-door-resume";
    const bool hubDoorCheck=postCharmsDoorCheck||(argc==4&&std::string(argv[2])=="--hub-door-resume");
    const bool broomLessonCheck=argc==4&&std::string(argv[2])=="--broom-lesson-resume";
    const bool broomCourseCheck=broomLessonCheck||(argc==4&&std::string(argv[2])=="--broom-course-resume");
    const bool broomFlightCheck=broomCourseCheck||(argc==4&&std::string(argv[2])=="--broom-flight-resume");
    const bool broomTrialCheck=argc==4&&std::string(argv[2])=="--broom-trial-resume";
    const bool broomIntroCheck=broomTrialCheck||broomFlightCheck||(argc==4&&std::string(argv[2])=="--broom-intro-resume");
    const bool postLessonCheck=argc==4&&std::string(argv[2])=="--post-lesson-resume";
    const bool nextLessonCheck=argc==4&&std::string(argv[2])=="--next-lesson-resume";
    const bool charmsPostCastCheck=argc==4&&std::string(argv[2])=="--charms-post-cast-resume";
    const bool charmsCastCheck=charmsPostCastCheck||(argc==4&&std::string(argv[2])=="--charms-cast-resume");
    const bool charmsDemoCheck=charmsCastCheck||(argc==4&&std::string(argv[2])=="--charms-demo-resume");
    const bool charmsPracticeCheck=charmsDemoCheck||(argc==4&&std::string(argv[2])=="--charms-practice-resume");
    const bool charmsLearnCheck=charmsPracticeCheck||(argc==4&&std::string(argv[2])=="--charms-learn-resume");
    const bool charmsClassCheck=charmsLearnCheck||(argc==4&&std::string(argv[2])=="--charms-class-resume");
    const bool charmsHallCheck=charmsClassCheck||(argc==4&&std::string(argv[2])=="--charms-hall-resume");
    const bool charmsRouteCheck=charmsHallCheck||(argc==4&&std::string(argv[2])=="--charms-route-resume");
    const bool savedSceneCheck=castleFrontCheck||charmsRouteCheck||nextLessonCheck||postLessonCheck||broomIntroCheck||hubDoorCheck||hubBroomCheck||libraryReturnCheck||savedSceneWalkCheck||(argc==4&&std::string(argv[2])=="--saved-scene-check");
    const bool potionsMixCheck=savedSceneCheck&&std::getenv("HP1_POTIONS_MIX_CHECK");
    const bool firefliesDungeonCheck=savedSceneCheck&&std::getenv("HP1_FIREFLIES_DUNGEON_CHECK");
    const bool puffapodCheck=savedSceneCheck&&std::getenv("HP1_PUFFAPOD_CHECK");
    const bool firefliesRouteCheck=savedSceneCheck&&std::getenv("HP1_FIREFLIES_ROUTE_CHECK");
    unsigned savedSceneCheckFrames=120;
    if(argc==4&&std::string(argv[2])=="--saved-scene-check"){
        if(const char* frames=std::getenv("HP1_SAVED_SCENE_CHECK_FRAMES")){
            char* end=nullptr;const auto count=std::strtoul(frames,&end,10);
            if(!*frames||*end||count<120||count>36000)throw std::runtime_error("Saved scene check frames must be 120..36000");
            savedSceneCheckFrames=unsigned(count);
        }
    }
    const bool loadCheck=savedSceneCheck||jinxResumeCheck||actorTraceLoad||loadRouteCheck||(argc==4&&std::string(argv[2])=="--load-check");
    const bool flyingBooksCheck=jinxResumeCheck||(argc==4&&std::string(argv[2])=="--flying-books-check");
    const bool upperFeatherCheck=flyingBooksCheck||(argc==4&&std::string(argv[2])=="--upper-feather-check");
    const bool eastBalconyCheck=upperFeatherCheck||(argc==4&&std::string(argv[2])=="--east-balcony-check");
    const bool balconyCheck=eastBalconyCheck||(argc==4&&std::string(argv[2])=="--west-balcony-check");
    const bool upperBlockCheck=balconyCheck||(argc==4&&std::string(argv[2])=="--upper-block-check");
    const bool jinxUpperCheck=upperBlockCheck||(argc==4&&std::string(argv[2])=="--jinx-upper-check");
    const bool jinxLedgeCheck=jinxUpperCheck||(argc==4&&std::string(argv[2])=="--jinx-ledge-check");
    const bool jinxBlockCheck=jinxLedgeCheck||(argc==4&&std::string(argv[2])=="--jinx-block-check");
    const bool jinxDoorCheck=jinxBlockCheck||(argc==4&&std::string(argv[2])=="--jinx-door-check");
    const bool libraryTowerCheck=jinxDoorCheck||(argc==4&&std::string(argv[2])=="--library-tower-check");
    const bool libraryItemsCheck=libraryTowerCheck||(argc==4&&std::string(argv[2])=="--library-items-check");
    const bool libraryPortalCheck=libraryItemsCheck||(argc==4&&std::string(argv[2])=="--library-portal-check");
    const bool libraryCheck=libraryPortalCheck||(argc==4&&std::string(argv[2])=="--library-check");
    const bool newGameCheck=!jinxResumeCheck&&(libraryCheck||(argc==4&&std::string(argv[2])=="--new-game-check"));
    std::unique_ptr<NativeMainAudioCarryCheck> audioCarryCheck;
    if(newGameCheck&&std::getenv("HP1_SOURCE_MAIN_AUDIO_CARRY_CHECK"))audioCarryCheck=std::make_unique<NativeMainAudioCarryCheck>();
    const bool frontEndCheck=loadCheck||newGameCheck;
    const fs::path loadOutput=frontEndCheck?fs::path(argv[3]):fs::path{};
    const auto testSave=loadOutput/"working.sav";
    if(loadCheck&&(!fs::is_regular_file(testSave)||fs::exists(loadOutput/"frame.rgba")))
        throw std::runtime_error("Load check requires an actual scratch save and a fresh capture path");
    std::array<std::uint8_t,4> savedSceneLocation{};std::string savedSceneFilename;
    if(savedSceneCheck){
        SelectedSaveSlots expected;std::string savedError;
        if(read_native_save_file(testSave,expected,savedError)!=NativeSaveFileStatus::Ok||
           !expected.bytes[0][0]||!native_save_slot_valid(expected.bytes[0]))
            throw std::runtime_error("Saved scene check requires a valid used slot0: "+savedError);
        auto restored=expected.bytes[0];native_save_restore_location(restored);
        for(unsigned i=0;i<4;++i)savedSceneLocation[i]=restored[1+i];
    }
    if(newGameCheck&&(!fs::is_directory(loadOutput)||fs::exists(testSave)||fs::exists(loadOutput/"book.rgba")||
                     fs::exists(loadOutput/"frame.rgba")||fs::exists(loadOutput/"library.rgba")||
                     fs::exists(loadOutput/"gallery.rgba")||fs::exists(loadOutput/"items.rgba")))
        throw std::runtime_error("New game check requires a fresh output directory without a save");
    constexpr std::array<unsigned,10> routeKeys{{'W','A','S','D','X',VK_SPACE,'C','E',VK_SHIFT,'R'}};
    std::vector<unsigned> routeInput;
    std::vector<std::string> expectedRouteScenes;
    if(spellCheck){routeInput.assign(1800,0);}
    else if(loadRouteCheck){
        std::ifstream input(loadOutput/"inputs.txt");
        unsigned mask=0;
        while(input>>mask){
            if(mask>=1u<<routeKeys.size()||routeInput.size()>=10000)
                throw std::runtime_error("Load route check input is out of range");
            routeInput.push_back(mask);
        }
        if(!input.eof()||routeInput.empty()||routeInput.back()!=0)
            throw std::runtime_error("Load route check requires a finite sequence ending with neutral input");
        const auto sceneList=loadOutput/"scenes.txt";
        if(fs::exists(sceneList)){
            std::ifstream scenes(sceneList);
            for(std::string scene;scenes>>scene;){
                if(expectedRouteScenes.size()>=64||fs::path(scene).filename()!=scene||fs::path(scene).extension()!=".WAD")
                    throw std::runtime_error("Invalid load route scene list");
                expectedRouteScenes.push_back(scene);
            }
            if(!scenes.eof()||expectedRouteScenes.empty())throw std::runtime_error("Empty or unreadable load route scene list");
        }else expectedRouteScenes.push_back("T1L1M001.WAD");
    }
    auto loadBudget=std::chrono::seconds((flyingBooksCheck?1750:upperFeatherCheck?1600:eastBalconyCheck?1450:balconyCheck?1350:upperBlockCheck?1250:jinxUpperCheck?1140:jinxLedgeCheck?1040:jinxBlockCheck?900:jinxDoorCheck?760:libraryTowerCheck?660:libraryItemsCheck?450:libraryCheck?320:newGameCheck?220:profiledRoute?150:60)+routeInput.size()/30);
    if(frontEndCheck)if(const char* text=std::getenv("HP1_MAIN_CHECK_TIMEOUT_SECONDS")){
        unsigned seconds=0;
        if(!*text)throw std::runtime_error("Main check timeout must be1..3600 decimal seconds");
        for(const char* p=text;*p;++p){
            if(*p<'0'||*p>'9')throw std::runtime_error("Main check timeout must be1..3600 decimal seconds");
            seconds=seconds*10+unsigned(*p-'0');
            if(seconds>3600)throw std::runtime_error("Main check timeout must be1..3600 decimal seconds");
        }
        if(!seconds)throw std::runtime_error("Main check timeout must be1..3600 decimal seconds");
        loadBudget=std::chrono::seconds(seconds);
    }
    if(frontEndCheck)std::cout<<"PC_MAIN_CHECK_BUDGET seconds="<<loadBudget.count()<<" gameplay_state_changed=0\n";
    if(liveHallTransition&&(expectedRouteScenes.size()<3||expectedRouteScenes.back()!="T1L4M001.WAD"))
        throw std::runtime_error("Hall transition check requires the next scene in the route fixture");
    const auto hallSceneIndex=expectedRouteScenes.size()-(liveHallTransition?1:0);
    if(liveClassExit&&(hallSceneIndex<2||expectedRouteScenes[hallSceneIndex-1]!="T1L3M008.WAD"||
       expectedRouteScenes[hallSceneIndex-2]!="T1L8M001.WAD"))
        throw std::runtime_error("Class exit check requires the class and its destination in the route fixture");
    const auto lessonSceneIndex=hallSceneIndex-(liveClassExit?1:0);
    std::unique_ptr<NativeMainLessonTrace> lessonTrace;
    if(traceLesson)lessonTrace=std::make_unique<NativeMainLessonTrace>(loadOutput/"lesson.csv");
    const bool smoke=argc==4&&!profileMode&&!hostCheckMode&&!speechCheckMode&&!frontEndCheck,menuOnly=smoke&&std::string(argv[2])=="menu";
    configure_native_source_audio_player(!smoke&&!hostCheckMode&&!speechCheckMode&&!frontEndCheck);
    const bool quietPlayer=native_source_audio_player_default&&!std::getenv("HP1_VERBOSE_LOG");
    if(quietPlayer){
        std::cout<<"HP1_PLAYER_START audio=source profile="<<(profileMode?"separate":"default")<<"\n";
        std::cout.setstate(std::ios_base::failbit);
    }
    // Item 85: SMOKE_STEPS "title[:N]" = the real front end (title, background scene, sky) captured after N front-end frames.
    const bool titleSmoke=smoke&&std::string(argv[2]).rfind("title",0)==0;
    std::unique_ptr<NativeMainHostCheck> hostCheck;
    if(hostCheckMode)hostCheck=std::make_unique<NativeMainHostCheck>(root,argv[3]);
    std::unique_ptr<NativeMainSpeechCheck> speechCheck;
    if(speechCheckMode)speechCheck=std::make_unique<NativeMainSpeechCheck>(root,argv[3]);
    const std::string smokeSpec=smoke?argv[2]:"";const auto separator=smokeSpec.find(':');
    const auto smokeSteps=titleSmoke?(separator==std::string::npos?150ul:std::stoul(smokeSpec.substr(separator+1))):smoke&&!menuOnly?std::stoul(smokeSpec.substr(0,separator)):0;
    const auto repaints=titleSmoke||separator==std::string::npos?1ul:std::stoul(smokeSpec.substr(separator+1));
    if(!repaints||repaints>16)throw std::runtime_error("Smoke repaint count outside1..16");
    UserPreferences preferences;preferences.width=960;preferences.height=640;preferences.vsync=!smoke;
    const fs::path prefs=hostCheck?hostCheck->preferences():(speechCheck?speechCheck->preferences():(frontEndCheck?loadOutput/"preferences.cfg":(profileMode?profileDirectory/"preferences.cfg":root/"user-data/native-pc-preview/preferences.cfg")));
    std::string error;if(!smoke)load_user_preferences(prefs.wstring(),preferences,error);
    if(hostCheck||speechCheck||frontEndCheck){preferences.width=960;preferences.height=640;preferences.vsync=false;preferences.fps_limit=60;}
    if(!smoke){ // r607 item 102: 1 ms scheduler granularity, so the frame limiter / 30 Hz pacing do not round to 15.6 ms ticks
        if(const HMODULE winmm=LoadLibraryW(L"winmm.dll")){
            if(const FARPROC proc=GetProcAddress(winmm,"timeBeginPeriod")){UINT(WINAPI*begin)(UINT)=nullptr;std::memcpy(&begin,&proc,sizeof begin);begin(1);}
        }
    }
    const bool hiddenWindow=smoke||bool(hostCheck)||bool(speechCheck)||frontEndCheck;
    NativeMenu menu;menu.open_main(preferences);menu.save_allowed=false;menu.checkpoint_available=false;
    NativeMenuView menuView;if(!menuView.load(root,error))throw std::runtime_error(error);
    NativeWindowInputState state;state.menu=&menu;state.view=&menuView;state.preferences=&preferences;
    const auto instance=GetModuleHandleW(nullptr);WNDCLASSW cls{};cls.lpfnWndProc=native_window_input_proc;cls.hInstance=instance;cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));cls.lpszClassName=L"HP1NativePcWorld571";
    if(!RegisterClassW(&cls))throw std::runtime_error("Native game window class failed");
    const auto window=CreateWindowW(cls.lpszClassName,L"Harry Potter",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,preferences.width,preferences.height,nullptr,nullptr,instance,&state);
    if(!window)throw std::runtime_error("Native game window failed");
    int exitCode=0;
    {
        RendererD3D11 renderer;if(!renderer.init(window,error)||!renderer.boot_source_graphics_sdk(root/"extracted/disc/EURO1.GAM",error))throw std::runtime_error(error);
        const auto* graphicsSdk=renderer.source_graphics_sdk();if(!graphicsSdk||!graphicsSdk->prefix_ready)throw std::runtime_error("Native graphics SDK boot did not publish its device-owned prefix");
        const auto graphicsDeviceIdentity=graphicsSdk->device_identity;
        std::cout<<"PC_NATIVE_GRAPHICS_SDK source_caller=106A8 colour_argument=77808 reset_mode=3 source_GPU_type=0 width="<<(unsigned(graphicsSdk->bytes[4])|(unsigned(graphicsSdk->bytes[5])<<8))<<" height="<<(unsigned(graphicsSdk->bytes[6])|(unsigned(graphicsSdk->bytes[7])<<8))<<" known="<<graphicsSdk->known.count()<<" device="<<graphicsSdk->device_identity<<" fence="<<graphicsSdk->fence_sequence<<" native_GPU_completed=1 next=11288 pixels_initialized=0 full_startup_completed=0\n";
        if(!renderer.boot_source_graphics_layout(root/"extracted/disc/EURO1.GAM",error))throw std::runtime_error(error);
        const auto* graphicsLayout=renderer.source_graphics_layout();
        if(!graphicsLayout||graphicsLayout->device_identity!=graphicsDeviceIdentity)throw std::runtime_error("Source graphics layout lost its SDK device binding");
        if(!renderer.boot_source_draw_environment(root/"extracted/disc/EURO1.GAM",error))throw std::runtime_error(error);
        std::cout<<"PC_NATIVE_GRAPHICS_FIRST_DRAW device="<<graphicsSdk->device_identity<<" fence="<<graphicsSdk->fence_sequence<<" command_words=9 state_words=6 black_rect=0,0,512,256 readback_pixels="<<graphicsSdk->source_known_pixels<<" DRAWENV_cache=92 published="<<graphicsSdk->first_draw_published<<" next=11468 full_surface_initialized="<<graphicsSdk->pixels_initialized<<" full_startup_completed="<<graphicsSdk->full_startup_completed<<"\n";
        if(!renderer.boot_source_display_environment(root/"extracted/disc/EURO1.GAM",error))throw std::runtime_error(error);
        const auto* sourceDisplay=renderer.source_graphics_display();if(!sourceDisplay||sourceDisplay->device!=graphicsDeviceIdentity)throw std::runtime_error("Source display resources missing device owner");
        std::cout<<"PC_NATIVE_GRAPHICS_DISPLAY device="<<sourceDisplay->device<<" fence="<<sourceDisplay->fence<<" origin="<<sourceDisplay->parameters[0]<<','<<sourceDisplay->parameters[1]<<" size="<<sourceDisplay->width<<','<<sourceDisplay->height<<" controls=4 GPU_parameter_words=16 masked_black_pixels="<<sourceDisplay->output_known_pixels<<" source_pixels_unchanged="<<graphicsSdk->source_known_pixels<<" DISPENV_cache=20 next=11484 full_startup_completed=0\n";
        if(!renderer.boot_source_ordering(root/"extracted/disc/EURO1.GAM",error))throw std::runtime_error(error);
        const auto* sourceOrdering=renderer.source_graphics_ordering();if(!sourceOrdering||sourceOrdering->device!=graphicsDeviceIdentity)throw std::runtime_error("Source ordering process owner missing");
        std::cout<<"PC_NATIVE_GRAPHICS_ORDERING device="<<sourceOrdering->device<<" OT_index="<<sourceOrdering->frame.index<<" display_index="<<graphicsLayout->display_index<<" table="<<std::hex<<sourceOrdering->frame.current_table<<" sdk_link="<<sourceOrdering->frame.sdk_link<<std::dec<<" selected_words=1024 known_tables=2048 arena_bases=0,0 native_OTC_memory=1 GPU_submission=0 next=1148C full_startup_completed=0\n";
        if(!renderer.boot_source_first_frame(root/"extracted/disc/EURO1.GAM",error))throw std::runtime_error(error);
        if(!renderer.boot_source_first_submission(root/"extracted/disc/EURO1.GAM",error))throw std::runtime_error(error);
        if(!renderer.boot_source_graphics_tail(root/"extracted/disc/EURO1.GAM",error))throw std::runtime_error(error);
        const auto initialSourceDrawState=*renderer.source_graphics_draw_state();
        const auto initialOrderingTables=sourceOrdering->frame.tables;
        const auto graphicsSdkAfterDisplayBytes=graphicsSdk->bytes;const auto graphicsInitialFence=graphicsSdk->fence_sequence;
        const auto graphicsLayoutInitialBytes=graphicsLayout->layout.bytes;
        std::cout<<"PC_NATIVE_GRAPHICS_LAYOUT source_caller=106A8 width=512 height=256 known="<<graphicsLayout->layout.known.count()<<" stores="<<graphicsLayout->applied_source_stores<<" device="<<graphicsLayout->device_identity<<" prefix_fence="<<graphicsLayout->prefix_fence_sequence<<" colour_pointer=77808 colour_calls=1 next=106B0 GPU_submission=1 full_startup_completed=1\n";
        NativeWorldRenderer worldView;NativeWorldLabelView worldLabels;
        NativeWindowsXInput controller;NativeWindowsPadBindings bindings;NativeWindowsPadFocusGate padFocus;
        const auto sendRumble=[&](unsigned port,std::uint16_t left,std::uint16_t right)noexcept{
            return controller.vibrate(port,left,right);
        };
        NativeWindowsRumble rumble;
        struct RumbleStop {
            NativeWindowsRumble& state;
            const decltype(sendRumble)& send;
            ~RumbleStop(){state.apply(XUSER_MAX_COUNT,{},send);}
        } rumbleStop{rumble,sendRumble};
        std::unique_ptr<NativePcSession> session;bool blocked=false;std::string blockedError;
        // r607: the original load menu (mode 6) runs in its own session until it starts the game (interactive runs only).
        std::unique_ptr<NativePcSession> frontSession;bool optionsKeyHeld=false,frontEndBooted=false;std::uint64_t frontFrames=0,screenOverlayFrames=0;NativeTitleView titleView;
        std::uint64_t checkedGpuTitleBoundary=0;
        bool nativeSpeechPlayed=false;
        const auto stopSpeech=[&]{if(session){
            nativeSpeechPlayed|=session->native_speech_status().starts!=0;
            std::string why;if(!session->stop_native_speech(why))std::cerr<<"PC_NATIVE_SPEECH_CLEANUP_ERROR "<<why<<"\n";
            if(speechCheck)speechCheck->stopped(session->native_speech_status());
        }};
        RendererD3D11::MeshId bookMesh=0;bool bookUploaded=false;TextView dialogue,narration;NativeSaveScreenView saveView;
        std::shared_ptr<const NativeBookDisplayPose> displayedBook;
        std::uint64_t bookDraws=0,bookPoseUploads=0,bookTextureUploads=0;
        std::uint64_t capturedFade=0;
        UserPreferences beforePreview=preferences;
        NativeVideoPreview videoPreview;
        const auto apply=[&]{
            SetWindowLongPtrW(window,GWL_STYLE,(preferences.window_mode==WindowMode::Borderless?WS_POPUP:WS_OVERLAPPEDWINDOW)|(hiddenWindow?0:WS_VISIBLE));
            if(preferences.window_mode==WindowMode::Borderless){MONITORINFO info{};info.cbSize=sizeof(info);GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&info);SetWindowPos(window,nullptr,info.rcMonitor.left,info.rcMonitor.top,info.rcMonitor.right-info.rcMonitor.left,info.rcMonitor.bottom-info.rcMonitor.top,SWP_NOZORDER|SWP_FRAMECHANGED);}
            else {RECT rect{0,0,preferences.width,preferences.height};AdjustWindowRectEx(&rect,WS_OVERLAPPEDWINDOW,FALSE,0);SetWindowPos(window,nullptr,0,0,rect.right-rect.left,rect.bottom-rect.top,SWP_NOMOVE|SWP_NOZORDER|SWP_FRAMECHANGED);}
        };
        const auto persist=[&](const UserPreferences& previous){
            std::error_code directory_error;
            fs::create_directories(prefs.parent_path(),directory_error);
            std::string save_error;
            if(directory_error)save_error=directory_error.message();
            if(directory_error||!save_user_preferences(prefs.wstring(),preferences,save_error)){
                preferences=previous;
                apply();
                menu.set_applied_preferences(preferences);
                std::cerr<<"PC_PREFERENCES_SAVE_FAILED "<<save_error<<'\n';
                if(!hiddenWindow)MessageBoxW(window,L"Settings could not be saved. Previous settings were restored.",
                                             L"Settings",MB_OK|MB_ICONWARNING);
                return;
            }
            menu.set_applied_preferences(preferences);
        };
        const auto publish=[&](std::unique_ptr<NativePcSession> candidate,const char* source){
            if(!smoke&&!hostCheck&&!traceNoSpeech&&!candidate->enable_native_speech(bool(speechCheck),error))throw std::runtime_error(error);
            candidate->enable_native_music(!smoke&&!hostCheck&&!speechCheck);   // item 76: the scene's manager-2 stream
            if(speechCheck&&!candidate->set_native_speech_master_volume(0,error))throw std::runtime_error(error);
            NativeRawPad neutral;neutral.type=4;
            if(!candidate->advance(neutral,0,error))throw std::runtime_error("Native startup frame: "+error);
            if(newGameCheck){
                SelectedSaveSlots slots;
                NativeSaveFileMenuBackend storage(testSave);
                const auto* entry=candidate->world()->entry();
                if(std::strcmp(source,"FrontEnd")||!entry||entry->filename!="T1L1M007.WAD"||
                   storage.read(slots,error)!=NativeSaveFileStatus::Ok||
                   !slots.bytes[0][0]||slots.bytes[1][0]||slots.bytes[2][0])
                    throw std::runtime_error("New game check did not create slot 0 and enter the opening book: "+error);
                std::cout<<"PC_MAIN_NEW_GAME_STARTED scene="<<entry->filename<<" slot=0 save_created=1\n";
            }
            if(jinxResumeCheck){
                const auto* world=candidate->world();
                if(!world->entry()||world->entry()->filename!="T1L1M008.WAD"||!world->progress()||candidate->completed_frames()!=1)
                    throw std::runtime_error("Jinx resume requires an actual loaded T1L1M008 save at its first native frame");
                std::cout<<"PC_MAIN_ROUTE_RESUME scene=T1L1M008.WAD actual_save_load=1 updates=1 source_fields_forced=0 prefix_replayed=0\n";
            }
            if(savedSceneCheck){
                const auto* world=candidate->world();const auto* p=world->progress();
                if(std::strcmp(source,"FrontEnd")||!world->entry()||!p||candidate->completed_frames()!=1)
                    throw std::runtime_error("Saved scene check did not use actual front-end load and its first native frame");
                for(unsigned i=0;i<4;++i)if(!p->primary_known.test(1+i)||p->primary[1+i]!=savedSceneLocation[i])
                    throw std::runtime_error("Saved scene location differs from the original slot restoration");
                savedSceneFilename=world->entry()->filename;
                std::cout<<"PC_MAIN_SAVED_SCENE_STARTED scene="<<savedSceneFilename<<" slot=0 actual_save_load=1 location_matches=1 updates=1 source_fields_forced=0 prefix_replayed=0\n";
            }
            if(loadRouteCheck){
                const auto* world=candidate->world();
                const auto* progress=world->gameplay_progress();
                if(!world->entry()||world->entry()->filename!="T1L1M004.WAD"||!progress||!progress->ready||
                   progress->scalars[0]!=30||progress->scalars[45]!=15||candidate->completed_frames()!=1)
                    throw std::runtime_error("Load route check did not restore the Book137 starting frame");
                std::cout<<"PC_MAIN_ROUTE_RESTORED checkpoint=30 curse_mask=15 updates=1\n";
            }
            stopSpeech();
            worldView.reset();
            if(bookUploaded)renderer.release_mesh(bookMesh);
            displayedBook.reset();session=std::move(candidate);blocked=false;blockedError.clear();bookUploaded=false;menu.screen=MenuScreen::Hidden;state.clear_keys();
            if(hostCheck)hostCheck->started(*session,state,renderer);
            if(speechCheck)speechCheck->started(*session);
            std::cout<<"PC_MAIN_STARTED source="<<source<<" scripts_preexecuted=0 globals_counter="<<session->world()->actor_globals()->script_frame_counter<<"\n";
        };
        const auto start=[&]{
            if(session&&!session->pause_native_speech(true,error))throw std::runtime_error(error);
            auto candidate=std::make_unique<NativePcSession>();
            if(std::getenv("HP1_SOURCE_GAMEPLAY_GPU")&&!candidate->enable_gameplay_gpu_frames(error))throw std::runtime_error(error);
            if((!smoke||titleSmoke)&&!hostCheck&&!speechCheck){
                if(frontEndCheck)candidate->use_save_file(testSave);
                else if(profileMode)candidate->use_save_file(profileDirectory/"HP1.sav");
                // Item 84: the original title (mode 2): after boot with mode 1's 80-frame wait, again after Quit Game (77600 := 2).
                if(!candidate->start_front_end(root/"extracted/disc/EURO1.GAM",root/"extracted/archive",renderer,error,2048,
                    frontEndBooted?NativeFrontEndEntry::Title:NativeFrontEndEntry::TitleBoot))throw std::runtime_error(error);
                frontEndBooted=true;
                if(!candidate->front_end_background_error().empty())std::cerr<<"PC_FRONT_END_BACKGROUND "<<candidate->front_end_background_error()<<"\n";
                if(std::getenv("HP1_SOURCE_AUDIO_MASTER_INPUT_CHECK")){
                    if(!candidate->set_native_speech_master_volume(0.375f,error))throw std::runtime_error(error);
                    std::cout<<"SOURCE_MASTER_INPUT requested=0.375 native_host_control=1 source_fields_forced=0\n";
                }
                candidate->enable_native_music(true);
                stopSpeech();worldView.reset();if(bookUploaded)renderer.release_mesh(bookMesh);bookUploaded=false;displayedBook.reset();session.reset();
                frontSession=std::move(candidate);blocked=false;blockedError.clear();menu.screen=MenuScreen::Hidden;state.clear_keys();
                std::cout<<"PC_MAIN_FRONT_END title=1 background="<<(frontSession->world()?1:0)<<"\n";
                return;
            }
            if(!candidate->start_new_game(root/"extracted/disc/EURO1.GAM",root/"extracted/archive",renderer,error))throw std::runtime_error(error);
            publish(std::move(candidate),"CRT_NewGame");
        };
        apply();
        if(frontEndCheck&&!PostMessageW(window,WM_SETFOCUS,0,0))
            throw std::runtime_error("Main load check could not focus its window");
        if((smoke&&!menuOnly)||frontEndCheck){PostMessageW(window,WM_KEYDOWN,VK_RETURN,0);PostMessageW(window,WM_KEYUP,VK_RETURN,0);}else if(!hiddenWindow)ShowWindow(window,SW_SHOW);
        auto nextUpdate=Clock::now();std::uint64_t displays=0;const auto began=Clock::now();
        std::uint64_t nextLoadPress=20,loadPressedAt=0;
        unsigned frontKey=0;
        bool loadTitlePresented=false,loadMenuPresented=false,sourceLoadMenuCaptured=false;
        const bool sourceFrontReturnCheck=std::getenv("HP1_SOURCE_AUDIO_FRONT_RETURN_CHECK")!=nullptr;
        unsigned sourceFrontReturnStage=0;
        std::uint64_t sourceFrontReturnedAt=0;
        NativeSourceAudioRuntimeSnapshot sourceFrontHeld;
        bool newGameBookCaptured=false,newGameControlLocked=false,newGameWalkComplete=false;
        std::optional<std::size_t> newGameWalkStart;
        std::array<std::int32_t,3> newGameStartPosition{};
        unsigned newGameWalkSamples=0;
        unsigned libraryMask=0;
        unsigned portalJumpSamples=0,towerInteractionSamples=0,towerExitInteractionSamples=0;
        bool towerCaptured=false,jinxEntryCaptured=false,portraitCaptured=false,blockCaptured=false,ledgeCaptured=false,upperCaptured=false,upperBlockCaptured=false,westBalconyCaptured=false,eastBalconyCaptured=false,booksCaptured=false,booksBattleCaptured=false;
        unsigned upperInteractionSamples=0;
        unsigned jinxDoorSamples=0,jinxJumpSamples=0,jinxCastSamples=0;
        bool libraryCaptured=false,galleryCaptured=false;
        NativeMainLibraryCheck libraryRoute;
        NativeMainLibraryReturnCheck libraryReturnRoute(libraryGateCheck,libraryExitCheck);
        NativeMainHubBroomCheck hubBroomRoute;
        NativeMainHubDoorCheck hubDoorRoute(postCharmsDoorCheck);
        NativeMainPostLessonCheck postLessonRoute;
        NativeMainNextLessonCheck nextLessonRoute;
        NativeMainCharmsRoute charmsRoute(charmsClassCheck?2u:charmsHallCheck?1u:0u,charmsLearnCheck,loadOutput,charmsPracticeCheck,charmsDemoCheck,charmsCastCheck,charmsPostCastCheck);
        NativeMainBroomIntroCheck broomIntroRoute(broomFlightCheck,broomCourseCheck,broomLessonCheck);
        NativeMainBroomTrialCheck broomTrialRoute(loadOutput,broomTrialCheck);
        NativeMainCastleFrontCheck castleFrontRoute(loadOutput,castleFrontCheck&&!malfoyBossCheck,castleHallCheck);
        NativeMainForestEntry forestEntry(loadOutput,forestEntryCheck);
        NativeMainHagridRoute hagridRoute(loadOutput,hagridRouteCheck,fireseedEntryCheck);
        NativeMainGargoyle gargoyleFight(loadOutput,gargoyleFightCheck,gargoyleGateCheck);
        NativeMainPotionsPortrait potionsPortrait(loadOutput,potionsPortraitCheck||potionsClassCheck,potionsClassCheck);
        NativeMainDadaLesson dadaLesson(loadOutput,dadaLessonCheck);
        NativeMainPotionsMix potionsMix(loadOutput,potionsMixCheck);
        NativeMainFirefliesRoute firefliesRoute(loadOutput,firefliesRouteCheck);
        NativeMainPuffapodCheck puffapod(loadOutput,puffapodCheck);
        NativeMainFirefliesDungeon firefliesDungeon(loadOutput,firefliesDungeonCheck);
        NativeMainPotionsOnward potionsOnward(loadOutput,potionsOnwardCheck);
        NativeMainPotionsSnape potionsSnape(loadOutput,potionsSnapeCheck);
        NativeMainDungeonsEntry dungeonsEntry(loadOutput,dungeonsEntryCheck);
        NativeMainSlothReturn slothReturn(loadOutput,slothReturnCheck);
        NativeMainHorklumpEntry horklumpEntry(loadOutput,horklumpEntryCheck,horklumpBrainCheck);
        NativeMainSewer sewer(loadOutput,sewerCheck,forgottenLeverCheck);
        NativeMainFirstMatch firstMatch(loadOutput,firstMatchCheck);
        NativeMainFirstQuidditch firstQuidditch(loadOutput,firstQuidditchCheck);
        NativeMainRemembrallRace remembrallRace(loadOutput,remembrallRaceCheck);
        NativeMainRemembrallEntry remembrallEntry(loadOutput,remembrallEntryCheck);
        NativeMainHagridReturn hagridReturn(loadOutput,hagridReturnCheck);
        NativeMainFireseedsReturn fireseedsReturn(loadOutput,fireseedsReturnCheck);
        NativeMainFireseedsCollect fireseedsCollect(loadOutput,fireseedsCollectCheck);
        NativeMainFireseeds fireseedsStart(loadOutput,fireseedsStartCheck,fireseedsContinueCheck,fireseedsLeverCheck,fireseedsHighCheck);
        NativeMainQuidditchRoute quidditchRoute(loadOutput,quidditchStartCheck,quidditchCourseCheck);
        NativeMainHerbologyCast herbologyCast(loadOutput,herbologyCastCheck,herbologyCastleCheck);
        NativeMainHerbologyRoute herbologyRoute(loadOutput,herbologyRouteCheck&&(!herbologyCastCheck||herbologyFullCheck),herbologyCourseCheck,herbologyLearnCheck,herbologyPracticeCheck);
        NativeMainHousePoints housePointsRoute(loadOutput,housePointsCheck);
        NativeMainMalfoyBoss malfoyBossRoute(loadOutput,malfoyBossCheck,malfoyFightCheck,malfoyExitCheck);
        std::uint64_t booksExitRenderedUpdates=0,booksExitLastRenderedUpdate=0;
        unsigned savedWalkStage=0,savedWalkAttempt=0;std::array<std::int32_t,3> savedWalkStart{};
        std::optional<std::uint64_t> savedWalkControlSince;
        std::uint64_t savedWalkBegin=0,savedWalkRelease=0,savedWalkHeldSamples=0,savedWalkHeldLast=UINT64_MAX;
        const auto savedWalkPose=[&](bool* control=nullptr){
            NativeActorUpdateOrder order;NativeActorVmSnapshot pose;
            const auto* world=session?session->world():nullptr;
            if(!world||!world->actor_pools()||!world->snapshot_actor_update_order(order,error))
                throw std::runtime_error("Saved scene walk primary order unavailable: "+error);
            const auto primary=world->actor_pools()->shared_words[9][1];
            const auto found=std::find_if(order.normal.begin(),order.normal.end(),[&](const auto& m){return m.slot==primary;});
            if(!primary||found==order.normal.end()||!world->snapshot_actor_vm(root/"extracted/disc/EURO1.GAM",found->record_index,pose,error))
                throw std::runtime_error("Saved scene walk primary pose unavailable: "+error);
            if(control){
                const auto* g=world->actor_globals();const auto* text=world->dialogue_window();
                *control=g&&text&&pose.state.local_count>63&&!g->values[4]&&!g->values[12]&&!g->script_frame_counter&&!pose.state.locals[63]&&!text->active;
            }
            return pose.state.position_q12;
        };
        std::optional<std::uint64_t> routeSavedScene;
        const auto postLibraryInput=[&](unsigned desired){
            const std::array<int,10> keys{{preferences.move_forward,preferences.move_left,
                preferences.move_back,preferences.move_right,'X',VK_SPACE,'C','E',VK_SHIFT,'R'}};
            for(unsigned i=0;i<keys.size();++i){
                const unsigned bit=1u<<i;
                if(!((libraryMask^desired)&bit))continue;
                const bool down=(desired&bit)!=0;
                if(!PostMessageW(window,down?WM_KEYDOWN:WM_KEYUP,keys[i],down?0:LPARAM(0xc0000000u)))
                    throw std::runtime_error("Library check could not post its key");
            }
            libraryMask=desired;
        };
        const auto savedWalkDirection=[&](){
            if(!std::getenv("HP1_SAVED_WALK_WORLD_Z"))return 1u;
            const auto* input=session->world()->primary_input();
            if(!input||!input->pad_known)throw std::runtime_error("World-axis walk needs actual source camera yaw");
            static constexpr std::array<unsigned,8> directions{{1,3,2,6,4,12,8,9}};
            unsigned selected=0;double best=-2;
            for(unsigned i=0;i<8;++i){const auto score=std::cos((double(input->pad.camera_yaw)+512*i)*6.283185307179586/4096.0);if(score>best){best=score;selected=i;}}
            return directions[selected];
        };

        NativeMainSpellCheck spellObserver;bool spellCaptured=false;
        NativeMainBookTrace bookTrace;
        if(spellCheck)spellObserver.open(loadOutput);
        std::size_t routeIndex=0;
        auto lastRouteAdvance=Clock::now();
        bool routeSamplingStarted=false;
        std::size_t routeSceneIndex=0;
        unsigned postedRouteMask=0;
        unsigned lessonPresses=0;
        std::uint64_t lessonSpeechBaseline=0;
        bool lessonManagerSeen=false,lessonManagerPresent=false;
        bool practiceStarted=false;
        NativeMainClassExitCheck classExit;
        bool capturedHall=false,observedHallRequest=false;
        std::size_t hallNeutralUpdates=0;
        unsigned practiceCasts=0;
        std::size_t nextPracticeCast=0;
        std::optional<std::size_t> lastPracticeSample;
        std::ofstream practiceTrace;
        if(livePractice){
            practiceTrace.open(loadOutput/"practice.csv");
            if(!practiceTrace)throw std::runtime_error("Practice check could not open its trace");
            practiceTrace<<"input,player_x,player_y,player_z,player_cursor,statue_cursor,g4,g12,script_frames,target,l3,l4,l5,l37,l38,l46,ring_active,window,mask\n";
        }
        NativeWindowResize windowResize;
        bool surfacePaused=false;
        // r607 item 102: PC performance telemetry (stderr, every 5 s): world updates / displayed frames per second and the
        // average milliseconds of one world update and of one whole loop iteration (update + render + present).
        auto perfSince=Clock::now();Clock::duration perfUpdate{},perfLoop{};std::uint64_t perfUpdates=0,perfDisplays=0;
        auto portalProgressTime=Clock::now();
        std::array<std::uint64_t,2> portalProgress{};
        std::uint64_t sourceWindowPresented=0;
        while(!state.stop){
            if(frontEndCheck){
                if(blocked){
                    if((castleFrontCheck||libraryReturnCheck||hubBroomCheck||hubDoorCheck||broomIntroCheck||postLessonCheck||nextLessonCheck||charmsRouteCheck)&&session){std::string why;
                        if(!export_native_render_failure(*session,loadOutput/"world-refusal",blockedError,why,root/"extracted/disc/EURO1.GAM"))
                            std::cerr<<"PC_MAIN_WORLD_REFUSAL_EXPORT_FAILED "<<why<<'\n';}
                    throw std::runtime_error("Main load check failed to reach the capture: "+blockedError);
                }
                if(Clock::now()-began>loadBudget)
                    throw std::runtime_error("Main load check wall timeout after "+std::to_string(loadBudget.count())+"s; completed_updates="+std::to_string(session?session->completed_frames():0));
                const auto* front=frontSession?frontSession->front_end():nullptr;
                if(sourceFrontReturnCheck&&front&&sourceFrontReturnStage>=1&&sourceFrontReturnStage<=2&&front->screen==2){
                    NativeSourceAudioRuntimeSnapshot current;std::string why;
                    if(!frontSession->world()->source_audio_runtime_snapshot(current,why))throw std::runtime_error(why);
                    if(current.clock_voice.owner!=sourceFrontHeld.clock_voice.owner||current.clock_voice.value!=sourceFrontHeld.clock_voice.value)
                        throw std::runtime_error("Title return replaced the retained native source clock");
                    if(sourceFrontReturnStage==1){sourceFrontReturnedAt=current.published_frames;sourceFrontReturnStage=2;}
                    if(current.published_frames>=sourceFrontReturnedAt+30){
                        if(current.irq_counter<=sourceFrontHeld.irq_counter)throw std::runtime_error("Title return did not resume actual source clock IRQ");
                        std::cout<<"SOURCE_FRONT_RETURN checks=4 failures=0 same_device="<<current.clock_voice.owner<<" same_clock="<<current.clock_voice.value
                                 <<" IRQ_before="<<sourceFrontHeld.irq_counter<<" IRQ_after="<<current.irq_counter<<" source_fields_forced=0 own_window_keyboard=1\n";
                        sourceFrontReturnStage=3;nextLoadPress=frontFrames+1;
                    }
                }
                if((frontSession||session)&&!state.focused&&(!sourceMenuCheck||!sourceMenuCheck->holding_focus_loss())){
                    // The diagnostic owns this hidden HWND and posts the initial focus event itself.
                    if(!PostMessageW(window,WM_SETFOCUS,0,0))
                        throw std::runtime_error("Main front-end check could not refocus its hidden window");
                    frontKey=0;
                    libraryMask=0;
                    if(newGameWalkStart&&!newGameWalkComplete&&
                       !PostMessageW(window,WM_KEYDOWN,preferences.move_forward,0))
                        throw std::runtime_error("Library portal check could not resume its movement input");
                    std::cerr<<"PC_MAIN_PORTAL_REFOCUS front="<<frontFrames
                             <<" updates="<<(session?session->completed_frames():0)<<'\n';
                }
                if(frontKey&&(!front||frontFrames>loadPressedAt)){
                    if(!PostMessageW(window,WM_KEYUP,frontKey,LPARAM(0xc0000000u)))
                        throw std::runtime_error("Main load check could not release its key");
                    frontKey=0;
                }else if(!frontKey&&front&&frontFrames>=nextLoadPress){
                    if(front->screen==2&&loadTitlePresented&&!front->title_state.delay_1e5c&&(!sourceFrontReturnCheck||sourceFrontReturnStage==0||sourceFrontReturnStage==3))frontKey=VK_SPACE;
                    if(front->screen==6&&loadMenuPresented){
                        if(!newGameCheck){
                            if(sourceFrontReturnCheck&&sourceFrontReturnStage==0){
                                if(native_save_menu_triangle(front->menu)&&!front->fade.callback_789cc){
                                    std::string why;
                                    if(!frontSession->world()->source_audio_runtime_snapshot(sourceFrontHeld,why))throw std::runtime_error(why);
                                    sourceFrontReturnStage=1;frontKey='E';
                                }
                            }else if(!sourceFrontReturnCheck||sourceFrontReturnStage==3)frontKey=VK_SPACE;
                        }
                        else if(!front->fade.callback_789cc){
                            if(front->menu.state==6)frontKey=front->menu.choice_93c?VK_SPACE:preferences.move_left;
                            if(front->menu.state==5&&front->menu.slot==0&&!front->slots.bytes[0][0])frontKey=VK_SPACE;
                        }
                    }
                    if(!newGameCheck&&front->screen==13)frontKey=VK_SPACE;
                    if(audioCarryCheck&&!audioCarryCheck->ready())
                        frontKey=audioCarryCheck->choose_key(*front,preferences.move_forward,preferences.move_back,preferences.move_left,preferences.move_right);
                    if(frontKey){
                        if(!PostMessageW(window,WM_KEYDOWN,frontKey,0))
                            throw std::runtime_error("Main front-end check could not press its key");
                        loadPressedAt=frontFrames;
                        nextLoadPress=frontFrames+40;
                    }
                }
            }
            if(loadRouteCheck&&session&&routeIndex<routeInput.size()){
                if(profiledRoute&&!state.focused){
                    // This diagnostic owns a hidden HWND and posts its own focus events.
                    if(!PostMessageW(window,WM_SETFOCUS,0,0))
                        throw std::runtime_error("Profile route could not refocus its hidden window");
                    postedRouteMask=0;
                    std::cerr<<"PC_MAIN_PROFILE_REFOCUS input="<<routeIndex+1<<'\n';
                }
                unsigned desired=routeInput[routeIndex];
                if(spellCheck)desired=spellObserver.input(*session,root/"extracted/disc/EURO1.GAM");
                if(classExit.running()){
                    desired=routeSceneIndex==lessonSceneIndex ?
                        classExit.input(*session,root/"extracted/disc/EURO1.GAM",routeIndex) : 0;
                }else if(practiceStarted){
                    desired=0;
                    const auto* world=session->world();
                    const auto* globals=world->actor_globals();
                    const auto* pad=world->primary_input();
                    NativeActorVmSnapshot player,statue;
                    const auto gam=root/"extracted/disc/EURO1.GAM";
                    if(!world->snapshot_actor_vm(gam,54,player,error)||
                       !world->snapshot_actor_vm(gam,63,statue,error)||
                       player.slot!=world->actor_pools()->shared_words[9][1]||statue.entry.script_index!=23)
                        throw std::runtime_error("Practice check could not read the player and statue");
                    const bool ringActive=statue.state.cursor==334&&statue.state.locals[4]>0&&!statue.state.locals[3];
                    const auto& local=statue.state.locals;
                    // The indicator advances after the script reads Cross.
                    const auto lower=0x400000-std::int64_t(0x180000)*local[1]/4096;
                    const auto upper=0x400000+std::int64_t(0x200000)*local[1]/4096;
                    const bool practiceWindow=local[37]>lower&&local[37]<upper&&!local[38];
                    if(ringActive&&!world->dialogue_window()->active){
                        // The statue reads Cross in this loop while it owns player movement.
                        if(practiceWindow&&routeIndex>=nextPracticeCast)desired=1u<<5;
                    }else if(pad&&pad->pad_known&&!globals->values[4]&&!globals->values[12]&&!globals->script_frame_counter&&
                       !player.state.locals[63]&&!world->dialogue_window()->active&&!statue.state.locals[3]){
                        std::uint32_t targetSlot=0;
                        const bool locked=globals->values[59]&&
                            world->snapshot_actor_reference(globals->values[59],129,targetSlot,error)&&targetSlot==statue.slot;
                        const double dx=double(statue.state.position_q12[0])-player.state.position_q12[0];
                        const double dz=double(statue.state.position_q12[2])-player.state.position_q12[2];
                        const double distance=std::hypot(dx,dz);
                        if(locked&&distance<3200.0){
                            if(!statue.state.locals[38]&&routeIndex>=nextPracticeCast)desired=1u<<5;
                        }else desired=route_direction(pad->pad.camera_yaw,dx,dz);
                    }
                    if(lastPracticeSample!=routeIndex){
                        lastPracticeSample=routeIndex;
                        const auto& position=player.state.position_q12;
                        practiceTrace<<routeIndex+1<<','<<position[0]<<','<<position[1]<<','<<position[2]<<','
                                     <<player.state.cursor<<','<<statue.state.cursor<<','<<globals->values[4]<<','
                                     <<globals->values[12]<<','<<globals->script_frame_counter<<','<<globals->values[59]<<','
                                     <<local[3]<<','<<local[4]<<','<<local[5]<<','<<local[37]<<','
                                     <<local[38]<<','<<local[46]<<','<<ringActive<<','<<practiceWindow<<','<<desired<<'\n';
                        if(!practiceTrace)throw std::runtime_error("Practice check could not write its trace");
                    }
                }else if(liveLesson&&routeSceneIndex==lessonSceneIndex){
                    desired=0;
                    NativeActorVmSnapshot actor;
                    lessonManagerPresent=lessonTrace->read(*session,root/"extracted/disc/EURO1.GAM",actor);
                    if(lessonManagerPresent){
                        lessonManagerSeen=true;
                        const auto symbol=actor.state.locals[13]>>12;
                        if((routeIndex&1u)&&symbol>=1&&symbol<=4&&NativeMainLessonTrace::window_open(actor)){
                            constexpr std::array<unsigned,4> masks{{1u<<6,1u<<7,1u<<4,1u<<5}};
                            desired=masks[std::size_t(symbol-1)];
                        }
                    }
                }
                for(unsigned i=0;i<routeKeys.size();++i){
                    const unsigned bit=1u<<i;
                    if(!((postedRouteMask^desired)&bit))continue;
                    const bool down=(desired&bit)!=0;
                    if(!PostMessageW(window,down?WM_KEYDOWN:WM_KEYUP,routeKeys[i],down?0:LPARAM(0xc0000000u)))
                        throw std::runtime_error("Load route check could not post its input");
                }
                postedRouteMask=desired;
            }
            if(audioCarryCheck)audioCarryCheck->observe_book(session.get());
            if(sourceMenuCheck)sourceMenuCheck->before_messages(window,session.get(),preferences.move_back);
            if(gpuPauseCheck)gpuPauseCheck->before_messages(window,session.get(),preferences.move_back);
            if(gpuOptionsCheck)gpuOptionsCheck->before_messages(window,session.get(),preferences.move_forward,preferences.move_back,preferences.move_left,preferences.move_right);
            if(gpuQuitCheck)gpuQuitCheck->before_messages(window,session.get(),preferences.move_back,preferences.move_left);
            if(gpuSaveCheck)gpuSaveCheck->before_messages(window,session.get(),preferences.move_forward,preferences.move_left,preferences.move_back,preferences.move_right,root/"extracted/disc/EURO1.GAM");
            if(hostCheck)hostCheck->before_messages(window);
            if(speechCheck)speechCheck->before_messages(window);
            const auto renderStart=Clock::now();MSG message;
            while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)){if(message.message==WM_QUIT)state.stop=true;TranslateMessage(&message);DispatchMessageW(&message);}
            if(state.stop)break;
            const auto command=menu.take_command();
            if(command==MenuCommand::Exit)break;
            if(command==MenuCommand::NewGame){start();nextUpdate=Clock::now();}
            if(command==MenuCommand::MainMenu){stopSpeech();worldView.reset();worldLabels.reset();session.reset();frontSession.reset();if(bookUploaded)renderer.release_mesh(bookMesh);bookUploaded=false;displayedBook.reset();menu.open_main(preferences);state.clear_keys();}
            if(command==MenuCommand::ApplyPreferences&&!videoPreview.active()){
                if(!validate_user_preferences(menu.draft,error))throw std::runtime_error(error);
                beforePreview=preferences;
                preferences=menu.draft;
                apply();
                if(preferences.width!=beforePreview.width||preferences.height!=beforePreview.height||
                   preferences.window_mode!=beforePreview.window_mode){
                    videoPreview.begin(NativeVideoPreview::Mode::Confirm,Clock::now());
                    menu.begin_video_confirmation();
                }else persist(beforePreview);
            }
            if(videoPreview.active()&&(command==MenuCommand::RevertVideo||videoPreview.expired(Clock::now()))){
                const bool confirmationMenu=menu.screen==MenuScreen::ConfirmVideo||command==MenuCommand::RevertVideo;
                videoPreview.finish();
                preferences=beforePreview;
                apply();
                menu.set_applied_preferences(preferences);
                if(confirmationMenu)menu.screen=MenuScreen::Settings;
            }
            if(state.toggle_fullscreen){   // r607 item 91: Alt+Enter, saved like the Settings window mode
                state.toggle_fullscreen=false;
                if(!videoPreview.active()){
                    beforePreview=preferences;
                    preferences.window_mode=preferences.window_mode==WindowMode::Borderless?WindowMode::Windowed:WindowMode::Borderless;
                    apply();
                    videoPreview.begin(NativeVideoPreview::Mode::Automatic,Clock::now());
                }
            }
            if(!session&&!frontSession&&!menu.active())menu.open_main(preferences);
            RECT client{};
            const bool minimized=IsIconic(window)!=FALSE;
            const bool hasClient=native_window_client_surface(window,minimized,client);
            const auto surface=windowResize.prepare(renderer,hasClient?unsigned(client.right):0,
                                                    hasClient?unsigned(client.bottom):0,Clock::now(),error);
            if(surface==NativeWindowSurface::Fatal)throw std::runtime_error(error);
            if(surface==NativeWindowSurface::Waiting&&!error.empty())
                std::cerr<<"PC_MAIN_RESIZE_WAIT width="<<client.right<<" height="<<client.bottom<<" error="<<error<<"\n";
            const bool surfaceReady=surface==NativeWindowSurface::Ready;
            if(!surfaceReady)videoPreview.hide();
            if(surfaceReady&&command==MenuCommand::ConfirmVideo&&
               !videoPreview.expired(Clock::now())&&videoPreview.can_confirm(renderer.width(),renderer.height())){
                videoPreview.finish();
                persist(beforePreview);
                continue;
            }
            const bool runnable=surfaceReady&&(smoke?bool(session&&!blocked):native_window_gameplay_ready(state,bool(session),blocked,minimized));
            const bool frontRunnable=native_window_front_end_ready(state,bool(frontSession),surfaceReady,minimized,titleSmoke);
            if(libraryPortalCheck&&(frontSession||session)){
                const std::array<std::uint64_t,2> progress{{frontFrames,session?session->completed_frames():0}};
                if(progress!=portalProgress){portalProgress=progress;portalProgressTime=Clock::now();}
                else if(Clock::now()-portalProgressTime>=std::chrono::seconds(8)){
                    std::cerr<<"PC_MAIN_PORTAL_STALL front="<<frontFrames<<" updates="<<progress[1]
                             <<" focused="<<state.focused<<" surface="<<surfaceReady<<" minimized="<<minimized
                             <<" menu="<<menu.active()<<" front_runnable="<<frontRunnable<<" runnable="<<runnable<<'\n';
                    throw std::runtime_error("Library portal check stopped receiving updates");
                }
            }
            if(profiledRoute&&session){
                if(!routeSamplingStarted){lastRouteAdvance=Clock::now();routeSamplingStarted=true;}
                if(Clock::now()-lastRouteAdvance>=std::chrono::seconds(8)){
                    std::cerr<<"PC_MAIN_PROFILE_STALL input="<<routeIndex<<" focused="<<state.focused
                             <<" menu="<<menu.active()<<" minimized="<<minimized<<" surface="<<surfaceReady
                             <<" runnable="<<runnable<<" blocked="<<blocked<<'\n';
                    throw std::runtime_error("Profile route stopped delivering updates");
                }
            }
            if(state.gamepad_rearm_requested||(!runnable&&!frontRunnable)){
                padFocus.reset();
                if(auto* receiver=renderer.source_pad_transport())receiver->reset_host_focus();
                state.gamepad_rearm_requested=false;
            }
            if(!runnable&&!frontRunnable)rumble.apply(XUSER_MAX_COUNT,{},sendRumble);
            if(session&&!session->pause_native_speech(!runnable,error))throw std::runtime_error(error);
            if(frontSession&&frontSession->world()&&!frontSession->pause_native_speech(!frontRunnable,error))
                throw std::runtime_error(error);
            if(!surfaceReady){
                surfacePaused=true;
                Sleep(20);
                continue;
            }
            if(surfacePaused){
                nextUpdate=Clock::now();
                surfacePaused=false;
            }
            if(!runnable&&!frontSession)nextUpdate=Clock::now();
            if(frontRunnable){
                // Mode 6 frames at the game's 30 Hz; once 24CA4 chose mode 3 the session holds the started world.
                for(unsigned catchup=0;catchup<4&&frontSession&&Clock::now()>=nextUpdate;++catchup){
                    NativeWindowsGamepad pad;unsigned padPort=0;for(;padPort<4;++padPort){controller.read(padPort,pad);if(pad.connected)break;}bindings.movement(preferences);
                    frontSession->set_vibration_pad(pad.connected);
                    // PC key O on the load menu also opens the original options screen (the title's Options item is the original way).
                    const bool optionsKey=state.keys['O'];
                    if(optionsKey&&!optionsKeyHeld&&frontSession->front_end()&&frontSession->front_end()->screen==6&&
                       !frontSession->open_front_end_options(error))std::cerr<<"PC_FRONT_END_OPTIONS_REFUSED error="<<error<<"\n";
                    optionsKeyHeld=optionsKey;
                    if(!frontSession->advance(native_windows_raw_pad(state.consume_keys(),padFocus.filter(pad,padPort),bindings,true),0,error)){
                        if(frontEndCheck)throw std::runtime_error("Main front-end source/logic barrier: "+error);
                        std::cerr<<"PC_MAIN_FRONT_END_BARRIER error="<<error<<"\n";frontSession.reset();worldView.reset();
                        menu.open_main(preferences);menu.notice=u"This part of the game is still being restored.";break;
                    }
                    // The options screen's motor words (2B4D8) drive the connected pad (131CC).
                    rumble.apply(padPort,frontSession->rumble(),sendRumble);
                    nextUpdate+=std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0/30.0));++frontFrames;
                    if(!frontSession->front_end()){publish(std::move(frontSession),"FrontEnd");nextUpdate=Clock::now();break;}
                }
            }else if(frontSession)nextUpdate=Clock::now();
            // r607 item 102: when one world update costs more than its 1/30 s slot the old 4-step catch-up rendered only every
            // fourth update (a ~6 fps display). Keep at most 2 updates per displayed frame and drop an older backlog instead:
            // the game then runs slightly slower than real time on such a frame but the picture keeps refreshing.
            if(!smoke&&runnable){const auto slot=std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0/30.0));
                if(Clock::now()-nextUpdate>2*slot)nextUpdate=Clock::now()-slot;}
            for(unsigned catchup=0;runnable&&(!smoke||displays%repaints==0)&&catchup<((smoke||loadRouteCheck||libraryTowerCheck)?1u:2u)&&(smoke||Clock::now()>=nextUpdate);++catchup){
                //An admitted source GPU iteration already builds a complete
                //frame. Present it before another catch-up iteration replaces
                //its scanout;unfinished actor slices retain the existing cap.
                const auto gpuFrameBefore=renderer.source_game_frame()?renderer.source_game_frame()->frames:0;
                NativeWindowsGamepad pad;
                unsigned padPort=0;
                if(!smoke&&!loadRouteCheck){for(;padPort<XUSER_MAX_COUNT;++padPort){controller.read(padPort,pad);if(pad.connected)break;}}
                bindings.movement(preferences);
                if(hostCheck)hostCheck->controller(pad);
                if(loadRouteCheck){
                    unsigned deliveredMask=0;
                    for(unsigned i=0;i<routeKeys.size();++i)
                        if(state.keys[routeKeys[i]])deliveredMask|=1u<<i;
                    if(routeIndex>=routeInput.size()||deliveredMask!=postedRouteMask)
                        throw std::runtime_error("Load route check did not receive the recorded input at update "+std::to_string(routeIndex));
                }
                const auto raw=native_windows_raw_pad(state.consume_keys(),padFocus.filter(pad,padPort),bindings,true);
                if(newGameWalkStart&&!newGameWalkComplete&&!(raw.buttons&0x10))++newGameWalkSamples;
                if(libraryPortalCheck&&session->scene_activations()==2&&(libraryMask&(1u<<5))&&
                   !(raw.buttons&0x4000))++portalJumpSamples;
                if(libraryItemsCheck&&session->scene_activations()==2&&(libraryMask&(1u<<4))&&
                   !(raw.buttons&0x8000)){
                    if(towerCaptured)++towerExitInteractionSamples;
                    else ++towerInteractionSamples;
                }
                if(jinxDoorCheck&&session->scene_activations()+(jinxResumeCheck?3u:0u)==3){
                    if((libraryMask&(1u<<4))&&!(raw.buttons&0x8000)){
                        ++jinxDoorSamples;
                        std::cout<<"PC_MAIN_JINX_RAW_X update="<<session->completed_frames()<<'\n';
                    }
                    if((libraryMask&(1u<<5))&&!(raw.buttons&0x4000)){
                        if(portraitCaptured)++jinxCastSamples;
                        else ++jinxJumpSamples;
                    }
                }
                if(jinxUpperCheck&&ledgeCaptured&&(libraryMask&(1u<<4))&&!(raw.buttons&0x8000))
                    ++upperInteractionSamples;
                if(libraryItemsCheck&&session->scene_activations()==2&&libraryMask)
                    std::cout<<"PC_MAIN_LIBRARY_RAW update="<<session->completed_frames()
                             <<" desired="<<libraryMask<<" buttons="<<raw.buttons<<'\n';
                if(balconyCheck&&upperBlockCaptured&&(libraryMask&(1u<<5)))
                    std::cout<<"PC_MAIN_DRAWER_RAW update="<<session->completed_frames()
                             <<" mask="<<libraryMask<<" buttons="<<raw.buttons<<'\n';
                const bool inHall=liveHallTransition&&routeSceneIndex==hallSceneIndex;
                if(inHall&&(raw.buttons!=0xffff||raw.left_x!=128||raw.left_y!=128||
                            raw.right_x!=128||raw.right_y!=128))
                    throw std::runtime_error("Hall transition check received non-neutral input");
                if(lessonTrace)lessonTrace->observe(*session,root/"extracted/disc/EURO1.GAM",routeIndex+1,raw);
                const auto advanceBegin=Clock::now();const bool advanced=session->advance(raw,std::uint32_t(session->completed_frames()*2),error);
                perfUpdate+=Clock::now()-advanceBegin;++perfUpdates;
                if(!advanced){
                    blocked=true;blockedError=error;std::cerr<<"PC_MAIN_BARRIER frame="<<session->completed_frames()<<" error="<<error<<"\n";
                    stopSpeech();
                    std::cerr<<"PC_MAIN_PHASE world_completed="<<session->report()->completed<<" presentation_pending="<<session->presentation_pending()<<"\n";
                    if(!smoke){menu.open_pause(preferences);menu.notice=u"This part of the game is still being restored.";}else exitCode=3;
                    if(smoke){if(const auto* book=session->world()->story_book()){
                        const fs::path path=std::string(argv[3])+".book-input";
                        const auto write=[&](const char* suffix,const auto& bytes){std::ofstream file(path.string()+suffix,std::ios::binary);file.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));};
                        write(".bin",book->bytes);write(".known",book->known);write(".grid",book->grid);write(".grid-known",book->grid_known);
                    }}
                    break;
                }
                if(actorTraceLoad&&!session->front_end()&&session->world()->actor_pools()&&session->world()->actor_pools()->shared_words[9][1]){bookTrace.open(loadOutput/"actor-trace");bookTrace.observe(*session,root/"extracted/disc/EURO1.GAM");}
                if(spellCheck)spellObserver.observe(*session,root/"extracted/disc/EURO1.GAM");
                if(speechCheck)speechCheck->updated(*session);
                if(inHall){
                    ++hallNeutralUpdates;
                    const auto* world=session->world();
                    const auto* request=world->scene_transition_request();
                    if(!observedHallRequest&&request&&world->entry()->filename=="T1L3M008.WAD"){
                        const auto* history=world->actor_quanta();
                        if(!history)throw std::runtime_error("Hall transition check could not read the request origin");
                        const auto origin=std::find_if(history->rbegin(),history->rend(),
                            [&](const auto& quantum){return quantum.sequence==request->sequence;});
                        NativeActorVmSnapshot actor;
                        if(request->target!=141||origin==history->rend()||origin->special_actor||
                           origin->record_index!=6||!world->snapshot_actor_vm(root/"extracted/disc/EURO1.GAM",6,actor,error)||
                           actor.entry.script_index!=2)
                            throw std::runtime_error("Hall transition check observed an unexpected request origin");
                        observedHallRequest=true;
                        std::cout<<"PC_MAIN_HALL_REQUEST input="<<routeIndex+1<<" neutral="<<hallNeutralUpdates
                                 <<" actor="<<origin->record_index<<" script="<<actor.entry.script_index
                                 <<" target="<<request->target<<'\n';
                    }
                }
                if(loadRouteCheck){
                    if(practiceStarted&&!classExit.running()&&postedRouteMask==(1u<<5)){
                        ++practiceCasts;
                        nextPracticeCast=routeIndex+10;
                        std::cout<<"PC_MAIN_PRACTICE_CAST input="<<routeIndex+1<<" casts="<<practiceCasts<<'\n';
                    }else if(liveLesson&&!practiceStarted&&routeSceneIndex==lessonSceneIndex&&postedRouteMask)++lessonPresses;
                    ++routeIndex;
                    if(profiledRoute)lastRouteAdvance=Clock::now();
                    if(session->scene_activations()!=routeSceneIndex){
                        const auto* activation=session->last_activation();
                        if(session->scene_activations()!=routeSceneIndex+1||!activation||
                           routeSceneIndex>=expectedRouteScenes.size()||activation->filename!=expectedRouteScenes[routeSceneIndex])
                            throw std::runtime_error("Load route check hit an unexpected transition at input "+std::to_string(routeIndex));
                        ++routeSceneIndex;
                        if(liveLesson&&activation->filename=="T1L8M001.WAD"){
                            const auto speech=session->native_speech_status();
                            lessonSpeechBaseline=speech.natural_ends+speech.source_queries_finished;
                        }
                        std::cout<<"PC_MAIN_ROUTE_SCENE input="<<routeIndex<<" index="<<routeSceneIndex
                                 <<" scene="<<activation->filename<<'\n';
                    }
                }
                nextUpdate+=std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0/30.0));
                if(std::getenv("HP1_SOURCE_GAMEPLAY_GPU")&&renderer.source_game_frame()&&renderer.source_game_frame()->frames>gpuFrameBefore)break;
            }
            // The original pause menu's Quit Game -> Yes goes to the title (mode 2); the PC's title place is the front end.
            if(session&&!blocked&&session->quit_requested()){
                if(std::getenv("HP1_SOURCE_GAMEPLAY_GPU")){
                    const auto* frame=renderer.source_game_frame();const auto* layout=renderer.source_graphics_layout();const auto* sdk=renderer.source_graphics_sdk();
                    if(!frame||!layout||!sdk||renderer.source_game_frame_pending()||!frame->framebuffer_committed||frame->layout_revision!=layout->revision||frame->fence!=sdk->fence_sequence||frame->device!=layout->device_identity)
                        throw std::runtime_error("GPU Quit needs the actual completed source publication before title entry");
                    checkedGpuTitleBoundary=frame->layout_revision;
                }
                std::cout<<"PC_MAIN_QUIT_TO_FRONT_END\n";worldLabels.reset();start();nextUpdate=Clock::now();
            }
            if(session&&!blocked){
                const auto* book=session->world()->story_book();
                if(book&&book->loaded){if(worldView.ready())worldView.reset();}
                else{
                    if(bookUploaded){renderer.release_mesh(bookMesh);bookUploaded=false;displayedBook.reset();}
                    if(!worldView.synchronize(root,*session->world(),renderer,error,session->source_view_snapshot())){
                        blocked=true;blockedError=error;std::cerr<<"PC_RENDER_BARRIER frame="<<session->completed_frames()<<" error="<<error<<"\n";
                        stopSpeech();
                        if(smoke)exitCode=5;else{menu.open_pause(preferences);menu.notice=u"This part of the game is still being restored.";}
                    }
                }
            }
            {   // The game's motor words (script opcodes 3977C / 3973C, actor-tail decay, pause options) drive the first connected pad.
                NativeWindowsGamepad pad;unsigned padPort=0;for(;padPort<4;++padPort){controller.read(padPort,pad);if(pad.connected)break;}
                std::array<std::uint16_t,2> motors{{0,0}};
                if(session&&!frontSession&&!blocked&&!menu.active()){session->set_vibration_pad(pad.connected);if(runnable)motors=session->rumble();}
                else if(frontRunnable&&frontSession)motors=frontSession->rumble();
                rumble.apply(padPort,motors,sendRumble);
            }
            {   // Center Screen (77814 / 77818, in the 512x240 display the menus draw in) moves the game's frame; the PC menus stay put.
                std::array<std::int32_t,2> shift{{0,0}};
                if(!menu.active()){if(frontSession)shift=frontSession->display_offset();else if(session)shift=session->display_offset();}
                renderer.set_display_offset(float(shift[0])*float(client.right)/512.0f,float(shift[1])*float(client.bottom)/240.0f);
            }
            const bool nativeWindow=session&&std::getenv("HP1_SOURCE_GAMEPLAY_GPU");
            const float clear[4]={nativeWindow?0.0f:0.015f,nativeWindow?0.0f:0.015f,nativeWindow?0.0f:0.02f,1};
            if(!renderer.begin_frame(error,clear))throw std::runtime_error(error);
            if(nativeWindow){
                if(renderer.source_game_frame()&&!renderer.draw_source_display(error))throw std::runtime_error(error);
                const auto* cpu=session->world()->source_cpu_frame();const auto* game=renderer.source_game_frame();
                if(cpu&&game&&game->framebuffer_committed&&game->cpu_ordinal==cpu->ordinal&&cpu->book_checked&&!cpu->book_skipped&&cpu->book_quads)++bookDraws;
            }else if(session){
                if(const auto* book=session->world()->story_book();book&&book->loaded&&book->presentation){
                    const auto& pose=book->presentation;
                    const bool textureChanged=!displayedBook||displayedBook->upper!=pose->upper||displayedBook->lower!=pose->lower||displayedBook->page!=pose->page;
                    const bool geometryChanged=!displayedBook||displayedBook->flip_geometry!=pose->flip_geometry||displayedBook->animated_grid!=pose->animated_grid||displayedBook->base_grid!=pose->base_grid;
                    if(!bookUploaded||textureChanged||geometryChanged){
                        Mesh mesh;if(!make_native_book_presentation_mesh(*pose,mesh,error))throw std::runtime_error(error);
                        if(!bookUploaded){if(!renderer.upload_mesh(mesh,bookMesh,error))throw std::runtime_error(error);bookUploaded=true;++bookTextureUploads;}
                        else if(textureChanged){if(!renderer.replace_mesh_material(bookMesh,mesh.vertices,mesh.texture_width,mesh.texture_height,mesh.rgba,error))throw std::runtime_error(error);++bookTextureUploads;}
                        else if(!renderer.update_vertices(bookMesh,mesh.vertices,error))throw std::runtime_error(error);
                        ++bookPoseUploads;
                    }
                    displayedBook=pose;
                    const float photoWidth=std::min(renderer.width()*0.9f,renderer.height()*0.62f*512.0f/240.0f),photoHeight=photoWidth*240.0f/512.0f;
                    float mvp[16]{};mvp[0]=photoWidth/renderer.width();mvp[5]=photoHeight/renderer.height();mvp[13]=0.2f;mvp[10]=mvp[15]=1;
                    if(!renderer.draw_mesh(bookMesh,mvp,error))throw std::runtime_error(error);
                    ++bookDraws;
                }
                const auto* currentBook=session->world()->story_book();
                const auto* visibility=session->world()->source_visibility();
                const auto* renderPools=session->world()->actor_pools();
                // 27300/13C90 consumes the camera at the render boundary BEFORE
                // the following27684 actor quantum. The first native quantum
                // can bind C6 after that boundary; its retained view still
                // belongs to the prior scene (or process startup). Do not draw
                // current resources through that stale camera. Await the next
                // actual visibility pass, without changing source state.
                const bool cameraViewPending=visibility&&visibility->known&&!visibility->camera_present&&
                    renderPools&&renderPools->shared_words[6][0]==0x78a28&&renderPools->shared_words[6][1]&&
                    session->scene_completed_frames()==1;
                if((!currentBook||!currentBook->loaded)&&cameraViewPending){
                    std::cout<<"PC_WORLD_RENDER_DEFERRED reason=current_camera_bound_after_visibility scene="<<session->world()->entry()->filename
                             <<" update="<<session->completed_frames()<<" scene_updates="<<session->scene_completed_frames()
                             <<" camera="<<renderPools->shared_words[6][1]<<" source_view_recomputed=0 source_fields_forced=0\n";
                }else if((!currentBook||!currentBook->loaded)&&!worldView.draw(renderer,*session->source_view_snapshot(),error)){
                    auto reason=error;
                    if(const char* directory=std::getenv("HP1_CAPTURE_RENDER_FAILURE")){
                        std::string why;
                        if(!export_native_render_failure(*session,directory,reason,why,root/"extracted/disc/EURO1.GAM"))reason+="; render export: "+why;
                        if(booksExitCheck&&booksBattleCaptured&&session->scene_activations()==1&&session->world()->entry()->filename=="T1L1M002.WAD"&&session->scene_completed_frames()>=1){
                            if(!export_native_route_save(*session,loadOutput/"render-failure-route-save",why,1))reason+="; actual entered-scene save: "+why;
                        }
                    }
                    throw std::runtime_error(reason);
                }
                if(booksExitCheck&&booksBattleCaptured&&worldView.ready()&&!cameraViewPending&&visibility&&visibility->camera_present&&session->world()->entry()->filename=="T1L1M002.WAD"&&
                   booksExitLastRenderedUpdate!=session->completed_frames()){
                    booksExitLastRenderedUpdate=session->completed_frames();++booksExitRenderedUpdates;
                }
                 if(!worldLabels.draw(renderer,session->source_view_snapshot()->labels,error))throw std::runtime_error(error);
                if(!dialogue.draw(renderer,session->world()->dialogue_window(),error)||!narration.draw(renderer,session->world()->narration_window(),error))throw std::runtime_error(error);
                // r607 item 90: 2A594 screen overlay (ASL 0x150 / 0x151) on the OT head, over the world and its text windows.
                if(const auto* g=session->world()->actor_globals();g&&g->screen_overlay.enabled){
                    if(!draw_native_screen_overlay(renderer,g->screen_overlay,error))throw std::runtime_error(error);
                    ++screenOverlayFrames;
                }
                if(const auto* save=session->save_screen();save&&session->world()->save_menu()&&session->world()->save_screen_slots()&&
                   !saveView.draw(renderer,*save,*session->world()->save_menu(),*session->world()->save_screen_slots(),session->world()->pc_text(),session->world()->game_strings(),error))throw std::runtime_error(error);
                if(const auto* pause=session->pause_menu();pause&&session->pause_screen()&&
                   !saveView.draw_options(renderer,*session->pause_screen(),*pause,session->world()->pc_text(),session->world()->game_strings(),error))throw std::runtime_error(error);
                 if(const auto* fade=session->transition_fade();fade&&!draw_native_scene_fade(renderer,*fade,error))throw std::runtime_error(error);
                // r607 item 103: the 24790 fade before game over (over the world), then mode 8 itself.
                if(session->game_over_screen()){
                    if(!saveView.draw_game_over(renderer,root/"extracted/archive",*session->game_over_screen(),session->game_over_black(),
                        session->world()->pc_text(),session->world()->game_strings(),error))throw std::runtime_error(error);
                }else if(const float black=session->game_over_black();black>0){
                    static const std::uint8_t black4[4]={0,0,0,255};
                    if(!renderer.draw_text_rgba(black4,1,1,4,0,0,float(renderer.width()),float(renderer.height()),black,error))throw std::runtime_error(error);
                }
                 if(smoke&&session->transition_fade()){
                     const auto tick=session->transition_ticks();
                     if(tick!=capturedFade&&(tick==1||tick==5||tick==11)){
                         capture(renderer,std::string(argv[3])+".fade-"+std::to_string(tick)+".rgba");capturedFade=tick;
                     }
                 }
            }
            // Item 84: 12660's sky layers and bolt at the back of every front-end screen (cosmetic: a refusal drops them).
            if(frontSession&&frontSession->front_end()&&!titleView.failed){
                if(!titleView.load(root/"extracted/archive",error)||!titleView.draw_backdrop(renderer,frontSession->front_end()->backdrop,error)){
                    std::cerr<<"PC_FRONT_END_TITLE_VIEW error="<<error<<"\n";titleView.failed=true;}
            }
            // The front end's background scene (mode 6) under the load menu; the session drops it when it refuses (cosmetic).
            if(frontSession&&frontSession->front_end()){
                if(!frontSession->world()){if(worldView.ready())worldView.reset();}
                else if(!worldView.synchronize(root,*frontSession->world(),renderer,error,frontSession->source_view_snapshot())||!worldView.draw(renderer,*frontSession->source_view_snapshot(),error)){
                    std::cerr<<"PC_FRONT_END_BACKGROUND_RENDER error="<<error<<"\n";worldView.reset();
                }
            }
            if(frontSession&&frontSession->front_end()&&frontSession->front_end()->screen==5&&
               !saveView.draw_options(renderer,*frontSession->front_end_screen(),frontSession->front_end()->options,
                   frontSession->front_end_pc_text(),frontSession->front_end_strings(),error))throw std::runtime_error(error);
            if(frontSession&&frontSession->front_end()&&frontSession->front_end()->screen==2&&titleView.loaded&&
               !titleView.draw_title(renderer,saveView,*frontSession->front_end_screen(),frontSession->front_end_pc_text(),frontSession->front_end_strings(),error))throw std::runtime_error(error);
            if(frontSession&&frontSession->front_end()&&(frontSession->front_end()->screen==6||frontSession->front_end()->screen==13)&&
               !saveView.draw(renderer,*frontSession->front_end_screen(),frontSession->front_end()->menu,frontSession->front_end()->slots,
                   frontSession->front_end_pc_text(),frontSession->front_end_strings(),error))throw std::runtime_error(error);
            if(frontSession&&frontSession->front_end()&&!NativeTitleView::draw_fade(renderer,frontSession->front_end()->fade,error))throw std::runtime_error(error);
            if(menu.active()&&!menuView.draw(renderer,menu,std::chrono::duration<double>(Clock::now()-began).count(),error))throw std::runtime_error(error);
            const bool smokeDone=smoke&&(menuOnly||blocked||(titleSmoke?frontFrames>=smokeSteps:session&&session->completed_frames()>=smokeSteps));
            if(smokeDone&&titleSmoke&&frontSession&&frontSession->front_end()){const auto& b=frontSession->front_end()->backdrop;
                std::cout<<"PC_MAIN_TITLE_SMOKE frames="<<frontFrames<<" screen="<<frontSession->front_end()->screen<<" background="<<(frontSession->world()?1:0)
                    <<" view="<<titleView.loaded<<" draws="<<titleView.draws<<" bolts="<<b.bolts<<" scroll="<<b.scroll_7ba54<<'\n';}
            if(smokeDone){
                capture(renderer,argv[3]);
                if(session){
                    const auto* pool=session->world()->actor_pools();const auto* arena=session->world()->actor_arena();
                    const auto write=[&](const char* suffix,const auto& bytes){std::ofstream f(std::string(argv[3])+suffix,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));};
                    write(".pool",pool->normal.bytes);write(".pool-known",pool->normal.byte_known);write(".arena",arena->bytes);write(".arena-known",arena->byte_known);
                    write(".special",pool->special.bytes);write(".special-known",pool->special.byte_known);
                    const auto* scene=session->world()->scene();const auto* trop=session->world()->trop();const auto* zones=session->world()->cells();const auto* view=session->source_view_snapshot();
                    write(".scene",scene->bytes);write(".scene-known",scene->known_bytes);write(".trop",trop->bytes);write(".trop-known",trop->known_bytes);write(".aux",scene->map.aux_bytes);write(".aux-known",scene->map.aux_known);
                    write(".zones",zones->bytes);write(".zones-known",zones->known_bytes);
                    if(view){write(".portal-queue",view->queue);write(".portal-queue-known",view->queue_known);
                        const auto& p=view->projection;std::ofstream projectionFile(std::string(argv[3])+".projection.json");
                        const auto* transition=session->world()->scene_transition_globals();
                        projectionFile<<"{\"known\":"<<p.known<<",\"width\":"<<p.width<<",\"height\":"<<p.height<<",\"focal_word\":"<<p.focal_word<<",\"h\":"<<p.h_focal
                            <<",\"saved_h_known\":"<<(transition?unsigned(transition->fade_known[3]):0)<<",\"saved_h\":"<<(transition?transition->fade[3]:0)<<"}\n";
                    }
                    std::ofstream sourceFile(std::string(argv[3])+".source.json");
                    sourceFile<<"{\"normal_base\":"<<pool->normal.base<<",\"special_base\":"<<pool->special.base<<",\"normal_head\":"<<pool->shared_words[10][1]<<",\"special_head\":"<<pool->shared_words[12][1]<<",\"camera\":"<<pool->shared_words[6][1]<<",\"scene_base\":"<<scene->base<<",\"header\":"<<scene->map.header<<",\"aux\":"<<scene->map.aux_coordinate<<",\"zone_base\":"<<zones->coordinate<<",\"trop_base\":"<<trop->base<<",\"trop_records\":"<<trop->records<<",\"trop_descriptors\":"<<trop->descriptors<<",\"trop_tail\":"<<trop->tail<<",\"source_renders\":"<<(view?view->renders:0)<<",\"tag\":"<<(view?unsigned(view->tag):0)<<"}\n";
                    const auto* visibility=session->world()->source_visibility();
                    std::ofstream layoutFile(std::string(argv[3])+".layout.json");layoutFile<<"{\"terrain_base\":"<<scene->terrain_base<<",\"terrain_count\":"<<scene->terrain_count<<",\"cells\":"<<scene->map.cells<<",\"pieces\":"<<scene->map.pieces<<",\"descriptor_count\":"<<trop->descriptor_count<<",\"record_count\":"<<trop->record_count<<",\"records_base\":"<<(visibility?visibility->records.coordinate:0)<<",\"vectors_base\":"<<(visibility?visibility->vectors.coordinate:0)<<",\"stamp\":"<<(visibility?visibility->stamp:0)<<",\"far_clip\":"<<(visibility?visibility->far_clip:0)<<",\"range\":"<<(visibility?visibility->range:0)<<"}\n";
                    const auto& random=session->process_snapshot()->native_random;const auto& clock=*session->actor_clock();
                    std::ofstream stateFile(std::string(argv[3])+".game.json");
                    stateFile<<"{\"updates\":"<<session->completed_frames()<<",\"clock\":"<<clock.value<<",\"ordinal\":"<<clock.last_quantum<<",\"rng\":"<<random.value<<",\"draws\":"<<random.draws<<",\"process_sequence\":"<<session->process_snapshot()->last_sequence<<",\"pool_revision\":"<<pool->last_sequence<<"}\n";
                }
            }
            const bool sourceRuntimeCheck=actorTraceLoad&&std::getenv("HP1_SOURCE_AUDIO_RUNTIME_CHECK");
            if(firefliesDungeonCheck&&session){postLibraryInput(firefliesDungeon.input(*session,root/"extracted/disc/EURO1.GAM"));}
            if(puffapodCheck&&session){postLibraryInput(puffapod.input(*session,root/"extracted/disc/EURO1.GAM"));}
            if(firefliesRouteCheck&&session){postLibraryInput(firefliesRoute.input(*session,root/"extracted/disc/EURO1.GAM"));}
            if(potionsMixCheck&&session){postLibraryInput(potionsMix.input(*session,root/"extracted/disc/EURO1.GAM"));}
            if(savedSceneWalkCheck&&session){
                const auto update=session->completed_frames();bool controlled=false;const auto position=savedWalkPose(&controlled);
                if(!savedWalkStage&&update>=120){
                    if(!controlled)savedWalkControlSince.reset();
                    else if(!savedWalkControlSince)savedWalkControlSince=update;
                    else if(update>=*savedWalkControlSince+30){
                        if(!worldView.ready()||!session->world()->source_visibility()||!session->world()->source_visibility()->camera_present)
                            throw std::runtime_error("Saved scene walk needs an actual current rendered camera");
                        ++savedWalkAttempt;savedWalkHeldSamples=0;savedWalkHeldLast=UINT64_MAX;
                        savedWalkStart=position;savedWalkBegin=update;capture(renderer,loadOutput/("before-walk-"+std::to_string(savedWalkAttempt)+".rgba"));
                        if(!export_native_render_failure(*session,loadOutput/("walk-start-state-"+std::to_string(savedWalkAttempt)),"Read-only state before ordinary forward input; original locks clear",error,root/"extracted/disc/EURO1.GAM"))throw std::runtime_error(error);
                        postLibraryInput(savedWalkDirection());savedWalkStage=1;
                        std::cout<<"PC_MAIN_SAVED_SCENE_WALK_START update="<<update<<" pos="<<savedWalkStart[0]<<','<<savedWalkStart[1]<<','<<savedWalkStart[2]<<" ordinary_keyboard=1 attempt="<<savedWalkAttempt<<" original_locks_clear=1 source_fields_forced=0\n";
                    }
                }else if(savedWalkStage){
                    if(!controlled){
                        postLibraryInput(0);savedWalkStage=0;savedWalkControlSince.reset();
                        std::cout<<"PC_MAIN_SAVED_SCENE_WALK_INTERRUPTED update="<<update<<" attempt="<<savedWalkAttempt<<" source_cutscene_not_counted=1 source_fields_forced=0\n";
                        if(savedWalkAttempt>=3)throw std::runtime_error("Saved scene walk repeatedly entered source cutscenes; no free-control walking acceptance");
                    }
                    if(savedWalkStage==1)postLibraryInput(savedWalkDirection());
                    const auto* input=session->world()->primary_input();
                    if(savedWalkStage==1&&input&&input->known&&(input->held&(std::getenv("HP1_SAVED_WALK_WORLD_Z")?0xf0u:0x10u))&&savedWalkHeldLast!=update){++savedWalkHeldSamples;savedWalkHeldLast=update;}
                    if(savedWalkStage==1&&update>=savedWalkBegin+60){postLibraryInput(0);savedWalkStage=2;savedWalkRelease=update;std::cout<<"PC_MAIN_SAVED_SCENE_WALK_RELEASE update="<<update<<'\n';}
                }
            }
            if((castleFrontCheck||libraryReturnCheck||hubBroomCheck||hubDoorCheck||broomIntroCheck||postLessonCheck||nextLessonCheck||charmsRouteCheck)&&session){
                if(castleFrontCheck&&session->world()->dialogue_window()->active&&session->world()->dialogue_window()->timer>0){
                    const auto target=loadOutput/("castle-dialogue-"+std::to_string(session->world()->dialogue_window()->owner_ctx)+".rgba");
                    if(!fs::exists(target))capture(renderer,target.string().c_str());
                }
                if(charmsRouteCheck&&session->world()->dialogue_window()->active&&session->world()->dialogue_window()->choice&&
                   !fs::exists(loadOutput/"charms-choice.rgba"))capture(renderer,(loadOutput/"charms-choice.rgba").string().c_str());
                try{postLibraryInput((potionsPortraitCheck||potionsClassCheck)?potionsPortrait.input(*session,root/"extracted/disc/EURO1.GAM"):dadaLessonCheck?dadaLesson.input(*session,root/"extracted/disc/EURO1.GAM"):potionsOnwardCheck?potionsOnward.input(*session,root/"extracted/disc/EURO1.GAM"):potionsSnapeCheck?potionsSnape.input(*session,root/"extracted/disc/EURO1.GAM"):dungeonsEntryCheck?dungeonsEntry.input(*session,root/"extracted/disc/EURO1.GAM"):slothReturnCheck?slothReturn.input(*session,root/"extracted/disc/EURO1.GAM"):horklumpEntryCheck?horklumpEntry.input(*session,root/"extracted/disc/EURO1.GAM"):sewerCheck?sewer.input(*session,root/"extracted/disc/EURO1.GAM"):firstMatchCheck?firstMatch.input(*session,root/"extracted/disc/EURO1.GAM"):firstQuidditchCheck?firstQuidditch.input(*session,root/"extracted/disc/EURO1.GAM"):remembrallRaceCheck?remembrallRace.input(*session,root/"extracted/disc/EURO1.GAM"):remembrallEntryCheck?remembrallEntry.input(*session,root/"extracted/disc/EURO1.GAM"):hagridReturnCheck?hagridReturn.input(*session,root/"extracted/disc/EURO1.GAM"):fireseedsReturnCheck?fireseedsReturn.input(*session,root/"extracted/disc/EURO1.GAM"):fireseedsCollectCheck?fireseedsCollect.input(*session,root/"extracted/disc/EURO1.GAM"):fireseedsStartCheck?fireseedsStart.input(*session,root/"extracted/disc/EURO1.GAM"):gargoyleFightCheck?gargoyleFight.input(*session,root/"extracted/disc/EURO1.GAM"):hagridRouteCheck?hagridRoute.input(*session,root/"extracted/disc/EURO1.GAM"):forestEntryCheck?forestEntry.input(*session,root/"extracted/disc/EURO1.GAM"):quidditchStartCheck?quidditchRoute.input(*session,root/"extracted/disc/EURO1.GAM"):herbologyFullCheck&&!herbologyRoute.done()?herbologyRoute.input(*session,root/"extracted/disc/EURO1.GAM"):herbologyCastCheck?herbologyCast.input(*session,root/"extracted/disc/EURO1.GAM"):herbologyRouteCheck?herbologyRoute.input(*session,root/"extracted/disc/EURO1.GAM"):housePointsCheck?housePointsRoute.input(*session,root/"extracted/disc/EURO1.GAM"):malfoyBossCheck?malfoyBossRoute.input(*session,root/"extracted/disc/EURO1.GAM"):castleFrontCheck?castleFrontRoute.input(*session,root/"extracted/disc/EURO1.GAM"):charmsRouteCheck?charmsRoute.input(*session,root/"extracted/disc/EURO1.GAM"):nextLessonCheck?nextLessonRoute.input(*session,root/"extracted/disc/EURO1.GAM"):postLessonCheck?postLessonRoute.input(*session,root/"extracted/disc/EURO1.GAM"):broomTrialCheck?broomTrialRoute.input(*session,root/"extracted/disc/EURO1.GAM"):broomIntroCheck?broomIntroRoute.input(*session,root/"extracted/disc/EURO1.GAM"):hubDoorCheck?hubDoorRoute.input(*session,root/"extracted/disc/EURO1.GAM"):hubBroomCheck?hubBroomRoute.input(*session,root/"extracted/disc/EURO1.GAM"):libraryReturnRoute.input(*session,root/"extracted/disc/EURO1.GAM"));}
                catch(const std::exception& e){std::string why;
                    capture(renderer,(loadOutput/"route-refusal.rgba").string().c_str());
                    if(!export_native_render_failure(*session,loadOutput/"route-refusal",e.what(),why,root/"extracted/disc/EURO1.GAM"))
                        std::cerr<<"PC_MAIN_ROUTE_REFUSAL_EXPORT_FAILED "<<why<<'\n';
                    throw;
                }
            }
            const bool loadDone=loadCheck&&(!gpuSaveCheck||gpuSaveCheck->done())&&(!firefliesDungeonCheck||firefliesDungeon.done())&&(!puffapodCheck||puffapod.done())&&(!firefliesRouteCheck||firefliesRoute.done())&&(!potionsMixCheck||potionsMix.done())&&!loadRouteCheck&&!jinxResumeCheck&&session&&(!castleFrontCheck||((potionsPortraitCheck||potionsClassCheck)?potionsPortrait.done():dadaLessonCheck?dadaLesson.done():potionsOnwardCheck?potionsOnward.done():potionsSnapeCheck?potionsSnape.done():dungeonsEntryCheck?dungeonsEntry.done():slothReturnCheck?slothReturn.done():horklumpEntryCheck?horklumpEntry.done():sewerCheck?sewer.done():firstMatchCheck?firstMatch.done():firstQuidditchCheck?firstQuidditch.done():remembrallRaceCheck?remembrallRace.done():remembrallEntryCheck?remembrallEntry.done():hagridReturnCheck?hagridReturn.done():fireseedsReturnCheck?fireseedsReturn.done():fireseedsCollectCheck?fireseedsCollect.done():fireseedsStartCheck?fireseedsStart.done():gargoyleFightCheck?gargoyleFight.done():hagridRouteCheck?hagridRoute.done():forestEntryCheck?forestEntry.done():quidditchStartCheck?quidditchRoute.done():herbologyRouteCheck?(herbologyCastCheck?herbologyCast.done():herbologyRoute.done()):housePointsCheck?housePointsRoute.done():malfoyBossCheck?malfoyBossRoute.done():castleFrontRoute.done()))&&(!libraryReturnCheck||libraryReturnRoute.done())&&(!hubBroomCheck||hubBroomRoute.done())&&(!hubDoorCheck||hubDoorRoute.done())&&(!broomIntroCheck||(broomTrialCheck?broomTrialRoute.done():broomIntroRoute.done()))&&(!postLessonCheck||postLessonRoute.done())&&(!nextLessonCheck||nextLessonRoute.done())&&(!charmsRouteCheck||charmsRoute.done())&&(!savedSceneWalkCheck||(savedWalkStage==2&&session->completed_frames()>=savedWalkBegin+90))&&session->completed_frames()>=(sourceRuntimeCheck?1u:savedSceneCheckFrames);
            bool lessonDone=false;
            if((newGameCheck||jinxResumeCheck)&&session){
                const auto* world=session->world();
                // Only the diagnostic route index is rebased; actual session/world counters are untouched.
                const auto routeActivations=session->scene_activations()+(jinxResumeCheck?3u:0u);
                if(std::getenv("HP1_MAIN_ROUTE_SAVE_CHECKPOINTS")&&session->scene_completed_frames()>=30&&
                   (!routeSavedScene||*routeSavedScene!=session->scene_activations())){
                    if(!export_native_route_save(*session,loadOutput/"route-saves",error))throw std::runtime_error("Native route save artifact: "+error);
                    routeSavedScene=session->scene_activations();
                }
                const auto speechProgress=session->native_speech_status();
                const auto ends=speechProgress.natural_ends+speechProgress.source_queries_finished;
                const auto gam=root/"extracted/disc/EURO1.GAM";
                const auto primaryPose=[&]{
                    NativeActorUpdateOrder order;
                    const auto slot=world->actor_pools()->shared_words[9][1];
                    if(!slot||!world->snapshot_actor_update_order(order,error))
                        throw std::runtime_error("New game check could not read the primary binding: "+error);
                    const auto player=std::find_if(order.normal.begin(),order.normal.end(),
                        [slot](const auto& member){return member.slot==slot;});
                    NativeActorVmSnapshot pose;
                    if(player==order.normal.end()||!world->snapshot_actor_vm(gam,player->record_index,pose,error))
                        throw std::runtime_error("New game check could not observe player position: "+error);
                    return pose;
                };
                const auto controlsLocked=[&](const NativeActorVmSnapshot& pose){
                    const auto* globals=world->actor_globals();
                    return globals->values[4]||globals->values[12]||globals->script_frame_counter||
                           pose.state.locals[63]||world->dialogue_window()->active;
                };
                if(!newGameBookCaptured&&!routeActivations&&bookDraws&&ends>=2){
                    capture(renderer,loadOutput/"book.rgba");
                    newGameBookCaptured=true;
                    std::cout<<"PC_MAIN_NEW_GAME_BOOK speech_completions="<<ends<<" native_natural_ends="<<speechProgress.natural_ends<<" source_queries_finished="<<speechProgress.source_queries_finished<<" draws="<<bookDraws<<'\n';
                }
                if(libraryTowerCheck&&routeActivations>2){
                    const auto pressed=libraryRoute.tower_exit_press();
                    if(!(booksExitCheck&&booksBattleCaptured)&&
                       ((!jinxResumeCheck&&(!towerCaptured||!pressed||!towerExitInteractionSamples))||routeActivations!=3||
                        world->entry()->filename!="T1L1M008.WAD"))
                        throw std::runtime_error("Library tower check hit an unexpected scene or missed exit input");
                    if(!jinxEntryCaptured&&session->scene_completed_frames()>=30&&worldView.stats().draw_calls){
                        capture(renderer,loadOutput/"jinx-rooms.rgba");
                        std::cout<<"PC_MAIN_LIBRARY_JINX_DONE scene=T1L1M008.WAD update="<<session->completed_frames()
                                 <<" scene_updates="<<session->scene_completed_frames()
                                 <<" interaction_samples="<<towerExitInteractionSamples<<'\n';
                        jinxEntryCaptured=true;
                        lessonDone=!jinxDoorCheck;
                    }
                    if(booksExitCheck&&booksBattleCaptured&&session->scene_completed_frames()==0)postLibraryInput(0);
                    if(jinxDoorCheck&&jinxEntryCaptured&&session->scene_completed_frames()>0){
                        const auto pose=primaryPose();
                        if(upperFeatherCheck&&upperCaptured)libraryRoute.observe_upper_feathers(*session,gam);
                        if(booksCaptured){
                            if(booksExitCheck&&booksBattleCaptured){
                                postLibraryInput(libraryRoute.books_exit_input(*session,gam,pose,controlsLocked(pose)));
                                const auto arrival=libraryRoute.books_exit_arrival();
                                if(arrival&&session->completed_frames()>=*arrival+30&&session->scene_completed_frames()>=30&&booksExitRenderedUpdates>=30&&worldView.stats().draw_calls){
                                    capture(renderer,loadOutput/"books-exit-library.rgba");
                                    std::cout<<"PC_MAIN_BOOKS_EXIT_DONE update="<<session->completed_frames()<<" arrival="<<*arrival
                                        <<" scene="<<world->entry()->filename<<" actual_activations="<<session->scene_activations()
                                        <<" destination_rendered_updates="<<booksExitRenderedUpdates<<'\n';
                                    lessonDone=true;
                                }
                            }else{
                            if(flyingBooksCheck){bookTrace.open(loadOutput/"book-trace");bookTrace.observe(*session,gam);}
                            postLibraryInput(libraryRoute.book_input(*session,gam,pose,controlsLocked(pose)));
                            const auto cleared=libraryRoute.book_cleared();
                            if(cleared&&session->completed_frames()>=*cleared+30&&worldView.stats().draw_calls){
                                capture(renderer,loadOutput/"flying-books.rgba");
                                std::cout<<"PC_MAIN_FLYING_BOOKS_DONE update="<<session->completed_frames()
                                         <<" cleared="<<*cleared<<'\n';
                                booksBattleCaptured=true;lessonDone=!booksExitCheck;
                            }
                            }
                        }else if(eastBalconyCaptured){
                            try{postLibraryInput(libraryRoute.upper_route_input(*session,gam,pose,controlsLocked(pose)));}
                            catch(...){capture(renderer,loadOutput/"upper-route-barrier.rgba");throw;}
                            const auto arrival=libraryRoute.books_arrival();
                            if(arrival&&session->completed_frames()>=*arrival+30&&worldView.stats().draw_calls){
                                capture(renderer,loadOutput/"books-room.rgba");
                                std::cout<<"PC_MAIN_BOOKS_DONE update="<<session->completed_frames()
                                         <<" arrival="<<*arrival<<'\n';
                                booksCaptured=true;
                                lessonDone=!flyingBooksCheck;
                            }
                        }else if(westBalconyCaptured){
                            postLibraryInput(libraryRoute.east_input(*session,gam,pose,controlsLocked(pose)));
                            const auto arrival=libraryRoute.east_arrival();
                            if(arrival&&session->completed_frames()>=*arrival+30&&worldView.stats().draw_calls){
                                capture(renderer,loadOutput/"east-balcony.rgba");
                                std::cout<<"PC_MAIN_EAST_BALCONY_DONE update="<<session->completed_frames()
                                         <<" arrival="<<*arrival<<'\n';
                                eastBalconyCaptured=true;
                                lessonDone=!upperFeatherCheck;
                            }
                        }else if(upperBlockCaptured){
                            postLibraryInput(libraryRoute.balcony_input(*session,gam,pose,controlsLocked(pose)));
                            const auto arrival=libraryRoute.balcony_arrival();
                            if(arrival&&session->completed_frames()>=*arrival+30&&worldView.stats().draw_calls){
                                capture(renderer,loadOutput/"west-balcony.rgba");
                                std::cout<<"PC_MAIN_WEST_BALCONY_DONE update="<<session->completed_frames()
                                         <<" arrival="<<*arrival<<'\n';
                                westBalconyCaptured=true;
                                lessonDone=!eastBalconyCheck;
                            }
                        }else if(upperCaptured){
                            postLibraryInput(libraryRoute.upper_block_input(*session,gam,pose,controlsLocked(pose)));
                            const auto settled=libraryRoute.upper_block_settled();
                            if(settled&&session->completed_frames()>=*settled+30&&worldView.stats().draw_calls){
                                capture(renderer,loadOutput/"upper-block.rgba");
                                std::cout<<"PC_MAIN_UPPER_BLOCK_DONE update="<<session->completed_frames()
                                         <<" settled="<<*settled<<'\n';
                                upperBlockCaptured=true;
                                lessonDone=!balconyCheck;
                            }
                        }else if(ledgeCaptured){
                            postLibraryInput(libraryRoute.upper_input(*session,gam,pose,controlsLocked(pose)));
                            const auto arrival=libraryRoute.upper_arrival();
                            if(arrival&&session->completed_frames()>=*arrival+30&&worldView.stats().draw_calls){
                                if(!upperInteractionSamples)throw std::runtime_error("Jinx upper check missed interaction input");
                                capture(renderer,loadOutput/"upper-room.rgba");
                                std::cout<<"PC_MAIN_JINX_UPPER_DONE update="<<session->completed_frames()
                                         <<" interaction_samples="<<upperInteractionSamples<<'\n';
                                upperCaptured=true;
                                lessonDone=!upperBlockCheck;
                            }
                        }else if(blockCaptured){
                            postLibraryInput(libraryRoute.ledge_input(*session,gam,pose,controlsLocked(pose)));
                            const auto feathers=libraryRoute.ledge_feathers_done();
                            if(feathers&&session->completed_frames()>=*feathers+30&&worldView.stats().draw_calls){
                                capture(renderer,loadOutput/"north-ledge.rgba");
                                std::cout<<"PC_MAIN_JINX_LEDGE_DONE update="<<session->completed_frames()
                                         <<" feathers="<<*feathers<<'\n';
                                ledgeCaptured=true;
                                lessonDone=!jinxUpperCheck;
                            }
                        }else if(portraitCaptured){
                            postLibraryInput(libraryRoute.block_input(*session,gam,pose,controlsLocked(pose)));
                            const auto settled=libraryRoute.block_settled();
                            if(settled&&session->completed_frames()>=*settled+30&&worldView.stats().draw_calls){
                                if(!jinxCastSamples)throw std::runtime_error("Jinx Rooms check missed spell input");
                                capture(renderer,loadOutput/"block.rgba");
                                std::cout<<"PC_MAIN_JINX_BLOCK_DONE update="<<session->completed_frames()
                                         <<" settled="<<*settled<<" cast_samples="<<jinxCastSamples<<'\n';
                                blockCaptured=true;
                                lessonDone=!jinxLedgeCheck;
                            }
                        }else postLibraryInput(libraryRoute.jinx_input(*session,gam,pose,controlsLocked(pose)));
                        const auto arrival=libraryRoute.jinx_arrival();
                        if(!portraitCaptured&&arrival&&session->completed_frames()>=*arrival+30&&worldView.stats().draw_calls){
                            if(!jinxDoorSamples)
                                throw std::runtime_error("Jinx Rooms check missed door input");
                            capture(renderer,loadOutput/"portrait-room.rgba");
                            std::cout<<"PC_MAIN_JINX_PORTRAIT_DONE update="<<session->completed_frames()
                                     <<" interaction_samples="<<jinxDoorSamples<<" jump_samples="<<jinxJumpSamples<<'\n';
                            portraitCaptured=true;
                            lessonDone=!jinxBlockCheck;
                        }
                    }else postLibraryInput(0);
                }else if(libraryCheck&&routeActivations>1){
                    if(!libraryRoute.reached_corridor()||routeActivations!=2||world->entry()->filename!="T1L1M002.WAD")
                        throw std::runtime_error("Library check hit an unexpected scene");
                    if(!libraryCaptured)postLibraryInput(0);
                    if(!libraryCaptured&&session->scene_completed_frames()>=60){
                        if(!worldView.stats().draw_calls)throw std::runtime_error("Library check did not render the destination");
                        capture(renderer,loadOutput/"library.rgba");
                        std::cout<<"PC_MAIN_LIBRARY_DONE scene=T1L1M002.WAD updates="<<session->scene_completed_frames()
                                 <<" total="<<session->completed_frames()<<" speech_completions="<<ends<<'\n';
                        libraryCaptured=true;
                        lessonDone=!libraryPortalCheck;
                    }
                    if(libraryCaptured&&libraryPortalCheck){
                        const auto pose=primaryPose();
                        if(!galleryCaptured)postLibraryInput(libraryRoute.room_input(*session,gam,pose,controlsLocked(pose)));
                        const auto portal=libraryRoute.portal_update();
                        if(!galleryCaptured&&portal&&session->completed_frames()>=*portal+30){
                            if(!portalJumpSamples||!worldView.stats().draw_calls)
                                throw std::runtime_error("Library gallery check did not observe jump input and a rendered frame");
                            capture(renderer,loadOutput/"gallery.rgba");
                            std::cout<<"PC_MAIN_LIBRARY_GALLERY_DONE update="<<session->completed_frames()
                                     <<" jump_samples="<<portalJumpSamples<<'\n';
                            galleryCaptured=true;
                            lessonDone=!libraryItemsCheck;
                        }
                        if(galleryCaptured&&libraryItemsCheck){
                            if(towerCaptured){
                                postLibraryInput(libraryRoute.tower_input(*session,gam,pose,controlsLocked(pose)));
                            }else {
                                postLibraryInput(libraryRoute.item_input(*session,gam,pose,controlsLocked(pose)));
                                const auto arrival=libraryRoute.tower_arrival();
                                if(arrival&&session->completed_frames()>=*arrival+30){
                                    if(!towerInteractionSamples)throw std::runtime_error("Library tower check did not observe interaction input");
                                    capture(renderer,loadOutput/"items.rgba");
                                    std::cout<<"PC_MAIN_LIBRARY_TOWER_DONE update="<<session->completed_frames()
                                             <<" interaction_samples="<<towerInteractionSamples<<'\n';
                                    towerCaptured=true;
                                    lessonDone=!libraryTowerCheck;
                                }
                            }
                        }
                    }
                }else if(routeActivations==1&&session->scene_completed_frames()){
                    if(world->entry()->filename!="T1L1M001.WAD")
                        throw std::runtime_error("New game check hit an unexpected scene");
                    const auto pose=primaryPose();
                    const bool locked=controlsLocked(pose);
                    if(locked)newGameControlLocked=true;
                    const auto update=session->completed_frames();
                    const auto& position=pose.state.position_q12;
                    if(!newGameWalkStart&&newGameControlLocked&&!locked&&ends>=13){
                        newGameWalkStart=update;
                        newGameStartPosition=position;
                        if(!PostMessageW(window,WM_KEYDOWN,preferences.move_forward,0))
                            throw std::runtime_error("New game check could not press movement");
                    }
                    if(newGameWalkStart&&!newGameWalkComplete&&update-*newGameWalkStart>=60){
                        const auto distance=std::hypot(double(position[0])-newGameStartPosition[0],
                                                       double(position[2])-newGameStartPosition[2]);
                        if(newGameWalkSamples<60||distance<64||!worldView.stats().draw_calls||
                           !loadTitlePresented||!loadMenuPresented||!newGameBookCaptured)
                            throw std::runtime_error("New game check did not observe the expected movement and frames");
                        capture(renderer,loadOutput/"frame.rgba");
                        std::cout<<"PC_MAIN_NEW_GAME_DONE scene=T1L1M001.WAD updates="<<update
                                 <<" movement_samples="<<newGameWalkSamples<<" distance="<<int(distance)
                                 <<" speech_completions="<<ends<<'\n';
                        if(audioCarryCheck)audioCarryCheck->finish(*session);
                        newGameWalkComplete=true;
                        lessonDone=!libraryCheck;
                        if(libraryCheck){
                            libraryMask=1;
                            postLibraryInput(0);
                        }
                    }else if(libraryCheck&&newGameWalkComplete){
                        postLibraryInput(libraryRoute.input(*session,root/"extracted/disc/EURO1.GAM",pose,locked));
                    }
                }
            }
            if(liveLesson&&!practiceStarted&&session&&routeSceneIndex==lessonSceneIndex&&lessonManagerSeen&&
               !lessonManagerPresent&&!postedRouteMask&&lessonPresses){
                const auto* world=session->world();
                const auto* globals=world->actor_globals();
                NativeActorVmSnapshot player;
                if(world->entry()->filename=="T1L8M001.WAD"&&!world->dialogue_window()->active&&
                   !globals->values[4]&&!globals->values[12]&&!globals->script_frame_counter&&
                   world->snapshot_actor_vm(root/"extracted/disc/EURO1.GAM",54,player,error)&&
                   player.slot==world->actor_pools()->shared_words[9][1]&&!player.state.locals[63]&&
                   std::abs(player.state.position_q12[0]-64571)<300&&std::abs(player.state.position_q12[2]-33218)<300){
                    const auto speechProgress=session->native_speech_status();
                const auto ends=speechProgress.natural_ends+speechProgress.source_queries_finished;
                    if(ends<=lessonSpeechBaseline||!session->native_effects().output)
                        throw std::runtime_error("Lesson check did not retain native speech and effects");
                    if(!livePractice)capture(renderer,(loadOutput/"frame.rgba").string().c_str());
                    std::cout<<"PC_MAIN_LESSON_READY inputs="<<routeIndex<<" presses="<<lessonPresses
                             <<" speech_ends="<<(ends-lessonSpeechBaseline)<<" x="<<player.state.position_q12[0]
                             <<" y="<<player.state.position_q12[1]<<" z="<<player.state.position_q12[2]<<'\n';
                    practiceStarted=livePractice;
                    lessonDone=!livePractice;
                }
            }
            if(practiceStarted&&practiceCasts&&!classExit.running()){
                const auto* world=session->world();
                NativeActorVmSnapshot statue;
                if(world->snapshot_actor_vm(root/"extracted/disc/EURO1.GAM",63,statue,error)&&
                   statue.entry.script_index==23&&statue.state.locals[3]==4096&&statue.state.locals[46]==4096){
                    capture(renderer,loadOutput/(liveClassExit?"flight.rgba":"frame.rgba"));
                    std::cout<<"PC_MAIN_PRACTICE_TRANSFORMED inputs="<<routeIndex<<" casts="<<practiceCasts
                             <<" record=63 state="<<statue.state.locals[3]<<" flight="<<statue.state.locals[46]<<'\n';
                    if(liveClassExit)classExit.begin(routeIndex);
                    else lessonDone=true;
                }
            }
            if(classExit.running()&&!capturedHall&&routeSceneIndex==hallSceneIndex&&session->scene_completed_frames()>=30){
                if(!classExit.rode_platform()||!worldView.stats().draw_calls)
                    throw std::runtime_error("Class exit check did not observe the platform ride and destination frame");
                capture(renderer,loadOutput/(liveHallTransition?"hall.rgba":"frame.rgba"));
                std::cout<<"PC_MAIN_CLASS_EXIT_DONE inputs="<<routeIndex<<" scene=T1L3M008.WAD updates="
                         <<session->scene_completed_frames()<<'\n';
                capturedHall=true;
                lessonDone=!liveHallTransition;
            }
            if(liveHallTransition&&routeSceneIndex==expectedRouteScenes.size()&&session->scene_completed_frames()>=30){
                if(!capturedHall||!observedHallRequest||!worldView.stats().draw_calls)
                    throw std::runtime_error("Hall transition check did not observe the hall, its request, and the destination frame");
                capture(renderer,loadOutput/"frame.rgba");
                std::cout<<"PC_MAIN_HALL_TRANSITION_DONE inputs="<<routeIndex<<" scene=T1L4M001.WAD updates="
                         <<session->scene_completed_frames()<<" neutral="<<hallNeutralUpdates<<'\n';
                lessonDone=true;
            }
            if(spellCheck&&spellObserver.released()&&!spellCaptured){capture(renderer,loadOutput/"release.rgba");spellCaptured=true;}
            if(spellCheck&&spellObserver.done()){capture(renderer,loadOutput/"frame.rgba");lessonDone=true;}
            const bool routeDone=loadRouteCheck&&session&&routeIndex==routeInput.size();
            if(routeDone&&!lessonDone){
                if(liveHallTransition)throw std::runtime_error("Hall transition check ran out of updates before reaching the destination");
                if(liveClassExit)throw std::runtime_error("Class exit check ran out of updates before reaching the destination");
                if(liveLesson)throw std::runtime_error("Lesson check ran out of updates before practice became ready");
                const auto* activation=session->last_activation();
                const auto effects=session->native_effects();
                if(!loadTitlePresented||!loadMenuPresented||routeSceneIndex!=expectedRouteScenes.size()||!activation||
                   session->scene_completed_frames()<30||
                   !effects.output||!effects.starts||!worldView.stats().draw_calls)
                    throw std::runtime_error("Load route check did not finish on the rendered destination with native effects");
                capture(renderer,(loadOutput/"frame.rgba").string().c_str());
                std::cout<<"PC_MAIN_ROUTE_CHECK inputs="<<routeIndex<<" scene="<<activation->filename
                         <<" scene_updates="<<session->scene_completed_frames()<<" effects_output=1"
                         <<" effect_starts="<<effects.starts<<" effect_ends="<<effects.ends<<'\n';
            }
            if(loadDone){
                if(std::getenv("HP1_SOURCE_AUDIO_MASTER_INPUT_CHECK")){
                    if(session->world()->native_audio_device().master_volume!=0.375f)throw std::runtime_error("Requested source master was lost after game start");
                    std::cout<<"SOURCE_MASTER_OWNER checks=5 failures=0 requested=0.375 after120=0.375 teardown_mute_not_inherited=1 source_fields_forced=0\n";
                }
                if(sourceFrontReturnCheck&&sourceFrontReturnStage!=3)throw std::runtime_error("Actual front-end return cycle incomplete");
                const auto* world=session->world();
                const auto* progress=world->gameplay_progress();
                const bool savedDestination=world->entry()&&(firefliesDungeonCheck?firefliesDungeon.destination_matches(*session):firefliesRouteCheck?firefliesRoute.done():potionsClassCheck?
                    world->entry()->filename=="T1L3M004.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=120:dadaLessonCheck?dadaLesson.destination_matches(*session):potionsPortraitCheck?
                    world->entry()->filename=="T1L3M001.WAD"&&session->scene_activations()==0&&session->scene_completed_frames()>=120:potionsOnwardCheck?
                    world->entry()->filename=="T1L3M001.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=120:potionsSnapeCheck?
                    world->entry()->filename=="T1L1M004.WAD"&&session->scene_activations()==0&&session->scene_completed_frames()>=120:dungeonsEntryCheck?
                    world->entry()->filename=="T1L1M004.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=120:slothReturnCheck?
                    session->scene_activations()>=2&&world->entry()->filename!="T1L3M008.WAD"&&session->scene_completed_frames()>=120:(horklumpEntryCheck||sewerCheck)?
                    world->entry()->filename=="T1L2M003.WAD"&&session->scene_activations()==0&&session->scene_completed_frames()>=120:firstMatchCheck?
                    ((world->entry()->filename=="T1L2M002.WAD"&&session->scene_activations()>=1)||(world->entry()->filename=="T1L2M003.WAD"&&session->scene_activations()>=2))&&session->scene_completed_frames()>=120:firstQuidditchCheck?
                    world->entry()->filename=="T1L2M007.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=120:remembrallRaceCheck?
                    world->entry()->filename=="T1L2M002.WAD"&&session->scene_activations()==2&&session->scene_completed_frames()>=120:remembrallEntryCheck?
                    world->entry()->filename=="T1L2M005.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=120:hagridReturnCheck?
                    world->entry()->filename=="T1L2M002.WAD"&&session->scene_activations()==3&&session->scene_completed_frames()>=120:fireseedsReturnCheck?
                    world->entry()->filename=="T1L2M003.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=120:(fireseedsCollectCheck||fireseedsStartCheck)?
                    world->entry()->filename=="T1L2M006.WAD"&&session->scene_activations()==0&&session->scene_completed_frames()>=120:gargoyleGateCheck?
                    world->entry()->filename=="T1L2M006.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=120:gargoyleFightCheck?
                    world->entry()->filename=="T1L2M003.WAD"&&session->scene_activations()==0&&session->scene_completed_frames()>=120:fireseedEntryCheck?
                    world->entry()->filename=="T1L2M003.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=120:hagridRouteCheck?
                    world->entry()->filename=="T1L2M002.WAD"&&session->scene_activations()==0&&session->scene_completed_frames()>=120:forestEntryCheck?
                    world->entry()->filename=="T1L2M002.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=120:quidditchCourseCheck?
                    world->entry()->filename=="T1L2M001.WAD"&&session->scene_activations()==3&&session->scene_completed_frames()>=120:quidditchStartCheck?
                    world->entry()->filename=="T1L3M005.WAD"&&session->scene_activations()==2&&session->scene_completed_frames()>=240:herbologyCastleCheck?
                    world->entry()->filename=="T1L1M001.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=120:herbologyRouteCheck?
                    world->entry()->filename=="T1L2M001.WAD"&&session->scene_activations()==0&&session->scene_completed_frames()>=120:housePointsCheck?
                    world->entry()->filename!="T1L3M008.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=30:malfoyExitCheck?
                    world->entry()->filename!="T1L1M006.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=30:malfoyBossCheck?
                    world->entry()->filename=="T1L1M006.WAD"&&session->scene_activations()==0&&session->scene_completed_frames()>=120:castleHallCheck?
                    world->entry()->filename=="T1L1M001.WAD"&&session->scene_activations()==0&&session->scene_completed_frames()>=120:castleFrontCheck?
                    world->entry()->filename!="T1L1M001.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=30:(broomTrialCheck||charmsPostCastCheck)?
                    world->entry()->filename=="T1L1M001.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=30:nextLessonCheck?
                    world->entry()->filename=="T1L1M004.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=30:broomLessonCheck?
                    world->entry()->filename=="T1L1M001.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=30:hubDoorCheck?
                    world->entry()->filename=="T1L1M003.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=30:libraryExitCheck?
                    world->entry()->filename=="T1L1M001.WAD"&&session->scene_activations()==1&&session->scene_completed_frames()>=30:
                    world->entry()->filename==savedSceneFilename&&session->scene_activations()==0&&session->scene_completed_frames()>=savedSceneCheckFrames);
                const bool savedSceneReady=savedSceneCheck&&!savedSceneFilename.empty()&&savedDestination&&
                    worldView.ready()&&world->source_visibility()&&world->source_visibility()->camera_present;
                const bool book137Ready=!savedSceneCheck&&world->entry()&&world->entry()->filename=="T1L1M004.WAD"&&
                    progress&&progress->ready&&progress->scalars[0]==30&&progress->scalars[45]==15;
                const bool book151Ready=gpuSaveCheck&&gpuSaveCheck->m141_complete()&&world->entry()&&world->entry()->filename=="T1L4M001.WAD"&&
                    progress&&progress->ready&&progress->scalars[0]==26;
                if(!loadTitlePresented||!loadMenuPresented||(!savedSceneReady&&!book137Ready&&!book151Ready)||!worldView.stats().draw_calls)
                    throw std::runtime_error("Main load check did not restore Book137 progression and render its scene");
                if(savedSceneWalkCheck){
                    const auto position=savedWalkPose();
                    const auto dx=double(position[0])-savedWalkStart[0],dz=double(position[2])-savedWalkStart[2];
                    const auto moved=std::hypot(dx,dz);
                    if(savedWalkStage!=2||savedWalkHeldSamples<20||moved<256)throw std::runtime_error("Saved scene ordinary forward input did not produce observable movement");
                    std::cout<<"PC_MAIN_SAVED_SCENE_WALK_DONE update="<<session->completed_frames()<<" pos="<<position[0]<<','<<position[1]<<','<<position[2]
                             <<" horizontal_moved="<<moved<<" key_down="<<savedWalkBegin<<" key_up="<<savedWalkRelease<<" held_source_samples="<<savedWalkHeldSamples<<" attempt="<<savedWalkAttempt<<" original_locks_clear=1 source_fields_forced=0\n";
                }
                capture(renderer,(loadOutput/"frame.rgba").string().c_str());
                if(savedSceneCheck&&std::getenv("HP1_MAIN_ROUTE_SAVE_CHECKPOINTS")){
                    if(!export_native_render_failure(*session,loadOutput/"saved-scene-view","Bounded saved-scene capture; gameplay and camera usability not accepted",error,root/"extracted/disc/EURO1.GAM"))
                        throw std::runtime_error("Saved scene read-only view export: "+error);
                    if(!export_native_route_save(*session,loadOutput/"completed-route-save",error))
                        throw std::runtime_error("Completed library route normal save: "+error);
                }
                if(savedSceneCheck)std::cout<<"PC_MAIN_SAVED_SCENE_CHECK scene="<<world->entry()->filename<<" location_matches=1 source_fields_forced=0 prefix_replayed=0 updates="
                         <<session->completed_frames()<<" front_frames="<<frontFrames<<"\n";
                else if(book151Ready)std::cout<<"PC_MAIN_MEMORYCHEST_CHECK scene=T1L4M001.WAD checkpoint=26 updates="<<session->completed_frames()<<'\n';
                else std::cout<<"PC_MAIN_LOAD_CHECK scene=T1L1M004.WAD checkpoint=30 curse_mask=15 updates="
                         <<session->completed_frames()<<" front_frames="<<frontFrames<<"\n";
                if(sourceRuntimeCheck)std::cout<<"PC_MAIN_SOURCE_AUDIO_RUNTIME_PROBE updates="<<session->completed_frames()<<" gameplay_acceptance=not_claimed\n";
            }
            if(sourceMenuCheck)sourceMenuCheck->observe(session.get(),renderer);
            if(gpuPauseCheck)gpuPauseCheck->observe(session.get(),renderer);
            if(gpuOptionsCheck)gpuOptionsCheck->observe(session.get(),renderer);
            if(gpuQuitCheck)gpuQuitCheck->observe(session.get(),frontSession.get(),renderer);
            if(gpuSaveCheck)gpuSaveCheck->observe(session.get(),renderer);
            if(hostCheck)hostCheck->observe(window,session.get(),state,menu,blocked,worldView,renderer,nextUpdate,blockedError);
            if(speechCheck)speechCheck->observe(window,session.get(),state,menu,blocked,worldView,renderer,blockedError);
            if(frontEndCheck&&native_source_front_audio_enabled()&&frontSession&&frontSession->front_end()){
                const auto& front=*frontSession->front_end();
                if(front.screen==2&&titleView.loaded&&!front.title_state.delay_1e5c&&!loadTitlePresented)capture(renderer,loadOutput/"title.rgba");
                if(front.screen==6&&loadTitlePresented&&!front.fade.callback_789cc&&!sourceLoadMenuCaptured){capture(renderer,loadOutput/"load-menu.rgba");sourceLoadMenuCaptured=true;}
            }
            bool displayed=false;
            if(!renderer.present(preferences.vsync,error,&displayed))throw std::runtime_error(error);
            if(displayed&&nativeWindow&&renderer.source_game_frame())++sourceWindowPresented;
            if(frontEndCheck&&displayed&&frontSession&&frontSession->front_end()){
                const auto& front=*frontSession->front_end();
                if(front.screen==2&&titleView.loaded&&!front.title_state.delay_1e5c&&!loadTitlePresented){
                    loadTitlePresented=true;
                    std::cout<<"PC_MAIN_LOAD_TITLE_PRESENTED front_frames="<<frontFrames<<'\n';
                }
                if(front.screen==6&&loadTitlePresented&&!loadMenuPresented){
                    loadMenuPresented=true;
                    std::cout<<"PC_MAIN_LOAD_MENU_PRESENTED front_frames="<<frontFrames<<'\n';
                }
            }
            if(!videoPreview.expired(Clock::now())&&videoPreview.observe_present(displayed,renderer.width(),renderer.height())){
                videoPreview.finish();
                persist(beforePreview);
            }
            ++displays;
            {   const auto now=Clock::now();perfLoop+=now-renderStart;++perfDisplays;
                if(now-perfSince>=std::chrono::seconds(5)){
                    const double seconds=std::chrono::duration<double>(now-perfSince).count();
                    const auto ms=[](Clock::duration d,std::uint64_t n){return n?std::chrono::duration<double,std::milli>(d).count()/double(n):0.0;};
                    std::cerr<<"PC_PERF updates_per_s="<<double(perfUpdates)/seconds<<" frames_per_s="<<double(perfDisplays)/seconds
                        <<" update_ms="<<ms(perfUpdate,perfUpdates)<<" loop_ms="<<ms(perfLoop,perfDisplays)<<" scene_frames="<<(session?session->completed_frames():0)<<"\n";
                    perfSince=now;perfUpdate=perfLoop=Clock::duration{};perfUpdates=perfDisplays=0;
                }
            }
            if(smokeDone||loadDone||routeDone||lessonDone||(gpuQuitCheck&&gpuQuitCheck->done())||(gpuSaveCheck&&gpuSaveCheck->done()))break;
            if(!smoke&&preferences.fps_limit>0)std::this_thread::sleep_until(renderStart+std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0/preferences.fps_limit)));
        }
        stopSpeech();
        const auto speechFinal=session?session->native_speech_status():NativeTextSpeechStatus{};
        const auto* nativeGpu=renderer.source_game_frame();
        if(sourceWindowPresented)std::cout<<"PC_NATIVE_SCANOUT_WINDOW displayed="<<sourceWindowPresented<<" source_frame="<<(nativeGpu?nativeGpu->frames:0)<<" GPU_texture_direct=1 legacy_world_drawn=0 whole_game_frame_completed=0\n";
        const bool gpuTimeline=nativeGpu&&nativeGpu->split_phase&&nativeGpu->framebuffer_committed;
        if(gpuTimeline)std::cout<<"PC_NATIVE_FRAMEBUFFER_BITS known_words="<<nativeGpu->framebuffer_known_pixels<<" bit15_pixels="<<nativeGpu->framebuffer_bit15_pixels<<" feedback_packets="<<nativeGpu->framebuffer_feedback<<" whole_VRAM_known=0\n";
        if(session&&session->world()->source_cpu_frame()&&session->world()->source_cpu_frame()->screen_effects_checked){
            const auto& effects=*session->world()->source_cpu_frame();std::cout<<"PC_NATIVE_SCREEN_EFFECTS ordinal="<<effects.ordinal<<" packets="<<effects.screen_effect_packets
                <<" cooldown="<<unsigned(effects.screen_effect_cooldown)<<" latch="<<effects.screen_effect_latch<<" e04="<<effects.screen_effect_e04<<" e08="<<effects.screen_effect_e08<<" feedback_packets="<<effects.screen_feedback_packets<<" feedback_source_index="<<effects.screen_feedback_index<<" source=30394/302B0\n";
        }
        if(renderer.source_game_frame_pending())throw std::runtime_error("Native GPU presentation remains pending at Main exit");
        const auto* retainedSdk=renderer.source_graphics_sdk();
        const auto loadingProcess=renderer.source_loading_process();const auto loadingPicture=renderer.source_loading_backdrop();
        const auto loadingDisplay=renderer.source_loading_display();
        // Actual11700 publishes two fences per picture; alternate11630 also
        // publishes two per loading GPU callback. These precede the ordinary
        // game's three-fence frames and must remain in the same SDK history.
        if(loadingDisplay.GPU_callbacks!=loadingProcess.completed_GPU_callbacks||
           loadingPicture.loads>UINT64_MAX/2||loadingDisplay.GPU_callbacks>UINT64_MAX/2-loadingPicture.loads)
            throw std::runtime_error("Loading GPU fence history is incomplete/exhausted");
        const auto loadingFences=2*(loadingPicture.loads+loadingDisplay.GPU_callbacks);
        const auto gameFences=gpuTimeline?3*nativeGpu->frames:0;
        const auto sourceImageFences=renderer.source_image_uploads();
        if(graphicsInitialFence>UINT64_MAX-loadingFences||gameFences>UINT64_MAX-graphicsInitialFence-loadingFences||sourceImageFences>UINT64_MAX-graphicsInitialFence-loadingFences-gameFences)
            throw std::runtime_error("Combined source GPU fence history exhausted");
        if(sourceImageFences)std::cout<<"PC_NATIVE_SOURCE_IMAGE_FENCES uploads="<<sourceImageFences<<" actual11C44=1 same_process_owner=1\n";
        if(loadingFences)std::cout<<"PC_NATIVE_LOADING_FENCES images="<<loadingPicture.loads<<" callbacks="<<loadingDisplay.GPU_callbacks<<" added="<<loadingFences<<" ordinary="<<gameFences<<" same_process_owner=1\n";
        if(!retainedSdk||retainedSdk->device_identity!=graphicsDeviceIdentity||!retainedSdk->prefix_ready||!retainedSdk->known.all()||!retainedSdk->first_draw_published||retainedSdk->fence_sequence!=graphicsInitialFence+loadingFences+gameFences+sourceImageFences||!retainedSdk->first_display_published||!retainedSdk->first_frame_prepared||!retainedSdk->first_ordering_submitted||!retainedSdk->full_startup_completed||!retainedSdk->source_display_enabled||retainedSdk->pixels_initialized||retainedSdk->source_known_pixels!=(gpuTimeline?nativeGpu->framebuffer_known_pixels:523265u)||(!gpuTimeline&&retainedSdk->bytes!=graphicsSdkAfterDisplayBytes))throw std::runtime_error("Graphics SDK process owner was lost across scene/window work");
        if(!renderer.source_graphics_draw_state()||*renderer.source_graphics_draw_state()!=(gpuTimeline?nativeGpu->draw_after:initialSourceDrawState))throw std::runtime_error("Source draw state lost across scene work");
        const auto* retainedLayout=renderer.source_graphics_layout();
        if(!retainedLayout||retainedLayout!=graphicsLayout||retainedLayout->device_identity!=graphicsDeviceIdentity||!retainedLayout->layout.known.all())throw std::runtime_error("Source graphics layout owner changed across frontend/scene activation");
        if(gpuTimeline){
            // Title entry legitimately journals its new scene colour after the
            // last game receipt. That receipt was checked before retiring its
            // owner; the SDK,draw state,display cache and unrelated bytes below
            // must still match. A live game receipt always requires exact revision.
            const bool titleAfterGpu=frontSession&&!session&&checkedGpuTitleBoundary==nativeGpu->layout_revision;
            if(nativeGpu->device!=graphicsDeviceIdentity||nativeGpu->fence!=retainedSdk->fence_sequence||
               (titleAfterGpu?nativeGpu->layout_revision>retainedLayout->revision:nativeGpu->layout_revision!=retainedLayout->revision)||nativeGpu->frames!=nativeGpu->prefix_id)throw std::runtime_error("Native GPU publication receipt differs from current process owners");
            for(unsigned i=0;i<108;++i)if(retainedSdk->bytes[i]!=graphicsSdkAfterDisplayBytes[i])throw std::runtime_error("Native GPU overwrote unrelated SDK bytes");
            const auto at=0x78bd0+20*retainedLayout->display_index-NativeGraphicsLayoutState::base;
            for(unsigned i=0;i<20;++i)if(retainedSdk->bytes[108+i]!=retainedLayout->layout.bytes[at+i])throw std::runtime_error("Native GPU display cache differs from actual current environment");
        }
        for(unsigned i=0;i<graphicsLayoutInitialBytes.size();++i){const auto address=NativeGraphicsLayoutState::base+i;
            const bool colour=(address>=0x78c28&&address<=0x78c2b)||(address>=0x78c84&&address<=0x78c87);
            const bool gpuStore=gpuTimeline&&((address>=0x78bb8&&address<0x78bbc)||(address>=0x78bc4&&address<0x78bc8)||(address>=0x78bf8&&address<0x78bfc)||(address>=0x78c04&&address<0x78c08)||address==0x78be2||address==0x78bf6);
            if(!colour&&!gpuStore&&retainedLayout->layout.bytes[i]!=graphicsLayoutInitialBytes[i])throw std::runtime_error("Scene colour journal overwrote non-colour graphics state");
        }
        const auto* retainedOrdering=renderer.source_graphics_ordering();
        const auto* packetWorld=session?session->world():frontSession?frontSession->world():nullptr;
        const auto* cpuFrame=packetWorld?packetWorld->source_cpu_frame():nullptr;
        const bool cpuPublished=cpuFrame&&cpuFrame->published;
        const bool cpuBegun=cpuFrame&&cpuFrame->begun;
        const bool gpuPublished=cpuBegun&&nativeGpu&&nativeGpu->split_phase&&nativeGpu->framebuffer_committed&&nativeGpu->cpu_ordinal==cpuFrame->ordinal;
        if(!retainedOrdering||retainedOrdering!=sourceOrdering||retainedOrdering->device!=graphicsDeviceIdentity||!retainedOrdering->frame.index_known||retainedOrdering->frame.index>1)throw std::runtime_error("Source ordering owner lost across scene work");
        if(cpuBegun){if(retainedOrdering->revision!=(gpuPublished?nativeGpu->ordering_revision:cpuFrame->ordering_revision)||retainedOrdering->frame.index!=cpuFrame->index||retainedOrdering->scene_owner!=cpuFrame->scene_owner||retainedOrdering->frame.current_table!=0x7f1a0+4096*cpuFrame->index||!retainedOrdering->frame.tables[cpuFrame->index].known.all())throw std::runtime_error("CPU/GPU frame ordering owner differs from actual phase");}
        else{if(retainedOrdering->frame.index!=1)throw std::runtime_error("Unpublished source ordering index changed");for(unsigned table=0;table<2;++table)if(retainedOrdering->frame.tables[table].words!=initialOrderingTables[table].words||retainedOrdering->frame.tables[table].known!=initialOrderingTables[table].known)throw std::runtime_error("Scene arena binding reset process ordering tables");}
        const bool packetBasesChecked=packetWorld&&packetWorld->source_packet_arenas();
        if(packetBasesChecked&&retainedOrdering->frame.packet_bases!=packetWorld->source_packet_arenas()->bases)throw std::runtime_error("Current process packet bases differ from actual scene arenas");
        const auto* packetStorage=packetWorld?packetWorld->source_packet_storage():nullptr;
        if(packetBasesChecked&&(!packetStorage||retainedOrdering->scene_owner!=packetWorld->scene_reference_owner()||retainedOrdering->heap_generation!=packetStorage->heap_generation||retainedOrdering->allocation_sequence!=packetStorage->allocation_sequence))throw std::runtime_error("Current graphics binding differs from accepted scene/allocation identity");
        std::cout<<"PC_NATIVE_GRAPHICS_ORDERING_RETAINED device="<<retainedOrdering->device<<" bindings="<<retainedOrdering->arena_bindings<<" OT_index="<<retainedOrdering->frame.index<<" source_tables_preserved="<<!cpuBegun<<" cpu_frame_published="<<cpuPublished<<" cpu_frames="<<(cpuPublished?cpuFrame->ordinal:0)<<" arena_bases_from_current_scene="<<packetBasesChecked<<" binding_identity_checked="<<packetBasesChecked<<"\n";
        std::cout<<"PC_NATIVE_GRAPHICS_SHARED_COLOUR pointer="<<std::hex<<retainedLayout->colour_pointer<<std::dec<<" calls="<<retainedLayout->colour_calls<<" scene_commits="<<retainedLayout->scene_colour_commits<<" current_colour_known="<<retainedLayout->colour_pointer_known<<"\n";
        if(gpuPublished)std::cout<<"PC_NATIVE_GPU_PHASES frames="<<nativeGpu->frames<<" cpu_ordinal="<<nativeGpu->cpu_ordinal<<" prefix="<<nativeGpu->prefix_id<<" font_before="<<nativeGpu->font_before<<" font_after="<<nativeGpu->font_sequence<<" actual_display_and_clear=1 actual_final_draw=1 whole_game_frame_completed=0\n";
        if(cpuBegun)std::cout<<"PC_NATIVE_HUD_CPU checked="<<cpuFrame->hud_checked<<" admitted="<<cpuFrame->hud_admitted<<" control="<<cpuFrame->hud_control<<" ordinal="<<cpuFrame->ordinal<<" sequence="<<cpuFrame->hud_sequence<<" glyphs="<<cpuFrame->hud_glyphs<<" sprites="<<cpuFrame->hud_sprites<<" fade_pending="<<cpuFrame->hud_fade_packets<<" RNG_draws="<<cpuFrame->hud_random_draws<<" whole_game_frame_completed=0\n";
        std::cout<<"PC_NATIVE_GRAPHICS_LAYOUT_RETAINED device="<<retainedLayout->device_identity<<" known="<<retainedLayout->layout.known.count()<<" frontend_frames="<<frontFrames<<" source_owner_reinitialized=0 next=106B0 full_startup_completed=1\n";
        std::cout<<"PC_NATIVE_GRAPHICS_SDK_RETAINED device="<<retainedSdk->device_identity<<" fence="<<retainedSdk->fence_sequence<<" known="<<retainedSdk->known.count()<<" frontend_frames="<<frontFrames<<" source_owner_reinitialized=0 full_startup_completed="<<retainedSdk->full_startup_completed<<"\n";
        std::cout<<"PC_NATIVE_SPEECH_FINAL enabled="<<speechFinal.enabled<<" starts="<<speechFinal.starts<<" source_starts="<<speechFinal.source_starts<<" source_queries_finished="<<speechFinal.source_queries_finished<<" source_declines="<<speechFinal.source_declines<<" natural_ends="<<speechFinal.natural_ends<<" cancellations="<<speechFinal.cancellations<<" destructions="<<speechFinal.destructions<<" live="<<speechFinal.device.live_voices<<"\n";
        std::cout<<"PC_MAIN_RESULT displays="<<displays<<" updates="<<(session?session->completed_frames():0)<<" smoke="<<smoke<<" menu_only="<<menuOnly<<" book_draws="<<bookDraws<<" pose_uploads="<<bookPoseUploads<<" texture_uploads="<<bookTextureUploads<<" dialogue_draws="<<dialogue.draws<<" narration_draws="<<narration.draws<<" world_label_draws="<<worldLabels.draws<<" physical_input_accepted=0 PCM_playback="<<nativeSpeechPlayed<<" level_render_composed="<<(worldView.stats().draw_calls!=0)<<"\n";
        if(sourceMenuCheck)sourceMenuCheck->finish();
        if(gpuPauseCheck)gpuPauseCheck->finish();
        if(gpuOptionsCheck)gpuOptionsCheck->finish();
        if(gpuQuitCheck)gpuQuitCheck->finish();
        if(gpuSaveCheck)gpuSaveCheck->finish();
        if(hostCheck)hostCheck->finish();
        if(speechCheck)speechCheck->finish();
        const auto& renderStats=worldView.stats();const auto residency=renderer.mesh_residency();
        const auto* visibility=session?session->world()->source_visibility():nullptr;
        std::cout<<"PC_WORLD_RENDER map_piece_vertices="<<renderStats.map_piece_vertices<<" map_matched="<<renderStats.map_matched<<" map_unmatched="<<renderStats.map_unmatched<<" map_ambiguous="<<renderStats.map_ambiguous<<" lit_frames="<<renderStats.lit_frames<<" actor_lit_draws="<<renderStats.actor_lit_draws<<" actor_unlit_draws="<<renderStats.actor_unlit_draws<<" actor_fade_hidden="<<renderStats.actor_fade_hidden<<" actor_colour_uploads="<<renderStats.actor_colour_uploads<<" actor_light_state="<<renderStats.actor_light_state<<" actor_fog_draws="<<renderStats.actor_fog_draws<<" actor_fog_hidden="<<renderStats.actor_fog_hidden<<" actor_fog_near="<<renderStats.actor_fog_near<<" actor_fog_far="<<renderStats.actor_fog_far<<" actor_depth_max="<<renderStats.actor_depth_max<<" map_fog_near="<<renderStats.map_fog_near<<" map_fog_far="<<renderStats.map_fog_far<<" loads="<<renderStats.scene_loads<<" refreshes="<<renderStats.refreshes<<" pose_uploads="<<renderStats.pose_uploads<<" material_uploads="<<renderStats.material_uploads<<" draw_calls="<<renderStats.draw_calls<<" model_bound="<<renderStats.model_bound<<" eligible="<<renderStats.eligible<<" source_hidden="<<renderStats.source_hidden<<" animated="<<renderStats.animated<<" live_meshes="<<residency[0]<<" mesh_slots="<<residency[1]<<" source_A0_visibility_composed="<<(visibility&&visibility->renders)<<" secondary_pose_uploads="<<renderStats.secondary_pose_uploads<<" secondary_full_body_composed=1 primary_masked_composed=1 primary_pose_uploads="<<renderStats.primary_pose_uploads<<" particle_sprite_draws="<<renderStats.particle_sprite_draws<<" particle_sprite_culled="<<renderStats.particle_sprite_culled<<" particle_image_uploads="<<renderStats.particle_image_uploads<<" particle_trail_draws="<<renderStats.particle_trail_draws<<" particle_trail_culled="<<renderStats.particle_trail_culled<<" counter_effect_draws="<<renderStats.counter_effect_draws<<" morph_vertices_composed=0\n";
        if(visibility)std::cout<<"PC_SOURCE_VISIBILITY renders="<<visibility->renders<<" candidates="<<visibility->candidates<<" normal="<<visibility->normal<<" special="<<visibility->special<<" admitted="<<visibility->admitted<<" zone="<<visibility->zone_rejected<<" cell="<<visibility->cell_rejected<<" range="<<visibility->range_rejected<<" stamp="<<visibility->stamp<<" camera="<<visibility->camera_present<<" portal="<<visibility->portal<<"\n";
        if(session){const auto& p=session->source_view_snapshot()->projection;
            std::cout<<"PC_SOURCE_PROJECTION width="<<p.width<<" height="<<p.height<<" focal_word="<<p.focal_word<<" h="<<p.h_focal<<" source_lens_composed=1 aspect_preserves_vertical=1 word_7c6ec="<<session->source_view_snapshot()->word_7c6ec<<"\n";
            std::cout<<"PC_MAIN_LIFECYCLE scene_activations="<<session->scene_activations()<<" fade_ticks="<<session->transition_ticks()<<" entry_fade_ticks="<<session->entry_fade_ticks()<<" scene_frames="<<session->scene_completed_frames()<<" screen_overlay_frames="<<screenOverlayFrames<<" scene="<<session->world()->entry()->filename<<"\n";
        }
    }
    if(quietPlayer){std::cout.clear();std::cout<<"HP1_PLAYER_EXIT code="<<exitCode<<"\n";}
    DestroyWindow(window);UnregisterClassW(cls.lpszClassName,instance);return exitCode;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
