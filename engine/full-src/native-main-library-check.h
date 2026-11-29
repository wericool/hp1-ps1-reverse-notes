#pragma once

#include "native-pc-session.h"
#include <array>
#include <cmath>
#include <iostream>
#include <map>
#include <optional>

namespace hp1native {

// Read-only route observer for the existing run-lib.sh route.
class NativeMainLibraryCheck {
    using Point=std::array<int,2>;
    inline static constexpr std::array<Point,7> approach{{
        {101888,22016},{99840,23040},{99840,26112},{99840,29184},
        {105000,28700},{110000,28700},{114000,28672}}};
    inline static constexpr std::array<Point,17> gallery{{
        {100864,74240},{98816,73216},{97792,71168},{94720,71168},{91648,71168},
        {88576,71168},{85504,71168},{82432,71168},{79360,71168},{79360,69120},
        {83843,67500},{83904,64807},{84800,63411},{83843,61258},{83826,59226},{86500,59267},{87133,56800}}};
    inline static constexpr std::array<Point,3> corridor{{{6144,27500},{9164,35456},{17565,40608}}};
    inline static constexpr std::array<unsigned,8> directions{{1,3,2,6,4,12,8,9}};
    enum class Phase {approach, hop, gallery, corridor, exit};
    Phase phase_=Phase::approach;
    std::optional<std::size_t> lastUpdate_,firstUpdate_;
    std::size_t waypoint_=0,pressedAt_=0,commitUntil_=0;
    std::array<std::int32_t,3> anchor_{};
    std::optional<std::int32_t> lastX_;
    unsigned direction_=0,mask_=0;
    std::map<Point,std::array<int,8>> failed_;
    std::map<Point,int> visits_;
    inline static constexpr std::array<Point,5> roomPath{{
        {22000,41000},{30000,34500},{34000,34500},{39500,34000},{43008,34816}}};
    std::optional<std::size_t> roomStart_,roomUpdate_,portalUpdate_;
    std::optional<std::array<std::int32_t,3>> previousRoomPosition_;
    Point portalSource_{},portalDestination_{};
    std::size_t roomWaypoint_=0,roomActiveUpdates_=0;
    unsigned roomMask_=0;
    std::int32_t jumpBaseHeight_=0;
    bool jumpIssued_=false,deskHeightSeen_=false;
    enum class StepKind {walk,jump,precise,preciseJump,takeoff,collect,landing};
    struct GalleryStep {Point point;StepKind kind;};
    inline static constexpr std::array<GalleryStep,24> itemPath{{
        {{69900,62800},StepKind::walk},{{70044,61000},StepKind::walk},{{68000,59700},StepKind::takeoff},
        {{68000,53600},StepKind::takeoff},{{68000,48200},StepKind::walk},
        {{68000,47400},StepKind::walk},{{68800,42922},StepKind::jump},{{68000,37000},StepKind::jump},
        {{68500,36000},StepKind::walk},{{70300,35500},StepKind::preciseJump},{{74500,35500},StepKind::precise},
        {{76500,35500},StepKind::precise},{{77500,35500},StepKind::preciseJump},{{80500,35500},StepKind::precise},
        {{81600,36943},StepKind::collect},{{81000,37500},StepKind::walk},{{81000,38600},StepKind::takeoff},
        {{81000,42496},StepKind::landing},{{82000,42496},StepKind::precise},{{85500,42496},StepKind::takeoff},
        {{91000,42496},StepKind::precise},{{91705,39185},StepKind::precise},{{90765,42300},StepKind::precise},
        {{91600,42600},StepKind::precise}}};
    inline static constexpr std::array<unsigned,4> itemRecords{{82,22,23,29}};
    struct ItemObservation {std::array<std::int32_t,3> initial{};bool nearCollector=false,accepted=false;};
    std::array<ItemObservation,itemRecords.size()> items_{};
    std::array<std::int32_t,3> collectorPosition_{};
    std::optional<std::size_t> itemUpdate_,itemSample_,towerDoorPress_,towerArrival_;
    std::size_t itemWaypoint_=0,itemActiveUpdates_=0,takeoffUntil_=0;
    unsigned itemMask_=0,towerAttempts_=0;

    inline static constexpr std::array<GalleryStep,41> towerPath{{
        {{17000,74000},StepKind::walk},
        {{19456,70500},StepKind::jump},
        {{19456,68600},StepKind::jump},
        {{19456,67926},StepKind::jump},
        {{20900,66900},StepKind::jump},
        {{22800,67400},StepKind::precise},
        {{24900,68600},StepKind::precise},
        {{25600,71500},StepKind::precise},
        {{25600,74000},StepKind::precise},
        {{25300,75800},StepKind::precise},
        {{25000,76600},StepKind::takeoff},
        {{24600,79600},StepKind::walk},
        {{24560,80299},StepKind::walk},
        {{23600,81800},StepKind::precise},
        {{23000,82200},StepKind::preciseJump},
        {{21500,83400},StepKind::precise},
        {{20700,83400},StepKind::preciseJump},
        {{18500,83400},StepKind::precise},
        {{13248,82400},StepKind::precise},
        {{11800,80400},StepKind::precise},
        {{10800,78300},StepKind::precise},
        {{10500,77400},StepKind::precise},
        {{10500,77000},StepKind::preciseJump},
        {{11000,73200},StepKind::precise},
        {{12480,70016},StepKind::precise},
        {{15000,68000},StepKind::precise},
        {{15400,68000},StepKind::preciseJump},
        {{17500,68000},StepKind::precise},
        {{19000,68000},StepKind::precise},
        {{19500,68100},StepKind::preciseJump},
        {{21500,68100},StepKind::precise},
        {{23000,68600},StepKind::precise},
        {{23500,69200},StepKind::preciseJump},
        {{24800,71000},StepKind::precise},
        {{25000,72700},StepKind::precise},
        {{25200,73100},StepKind::preciseJump},
        {{25600,75000},StepKind::precise},
        {{25856,74956},StepKind::precise},
        {{26200,75600},StepKind::precise},
        {{26300,75700},StepKind::precise},
        {{26500,75776},StepKind::precise}}};
    inline static constexpr std::array<unsigned,5> towerRecords{{30,51,52,53,54}};
    std::array<ItemObservation,towerRecords.size()> towerItems_{};
    std::array<std::int32_t,3> towerCollectorPosition_{};
    std::optional<std::size_t> towerUpdate_,towerExitPress_;
    std::size_t towerWaypoint_=0,towerActiveUpdates_=0,towerJumpUntil_=0;
    unsigned towerMask_=0,towerExitAttempts_=0;

    inline static constexpr std::array<Point,11> jinxPath{{
        {130560,44544},{136704,45568},{140156,45615},{141312,43008},
        {145408,42188},{144896,38400},{144896,33280},{145252,29696},
        {145252,29200},{145252,28450},{145408,26700}}};
    inline static constexpr std::array<unsigned,3> featherRecords{{71,70,38}};
    std::array<bool,featherRecords.size()> featherSeen_{},featherCollected_{};
    std::optional<std::size_t> jinxUpdate_,jinxPress_,jinxArrival_;
    std::size_t jinxWaypoint_=0,jinxJumpUntil_=0,jinxActiveUpdates_=0;
    unsigned jinxMask_=0,jinxAttempts_=0;
    bool jinxRetreat_=false;

    inline static constexpr std::array<Point,5> blockPath{{
        {182000,32500},{188000,32500},{194500,30720},{196500,33600},{199680,33600}}};
    struct BlockCast {Point point;std::size_t hold;};
    inline static constexpr std::array<BlockCast,4> blockCasts{{
        {{199680,32600},45},{{199680,32600},60},{{199680,30000},45},{{199680,26000},45}}};
    std::optional<std::size_t> blockUpdate_,blockReadyAt_,blockSettled_;
    std::optional<std::int32_t> blockLastZ_;
    std::size_t blockWaypoint_=0,blockCast_=0,blockPressedAt_=0,blockReleasedAt_=0,blockActiveUpdates_=0;
    unsigned blockMask_=0;
    std::int32_t blockPeakCharge_=0;

    struct LedgeStep {Point point;std::size_t hold;};
    inline static constexpr std::array<LedgeStep,10> ledgePath{{
        {{199680,21500},0},{{199680,19000},120},{{199680,17200},60},
        {{201800,16000},90},{{203500,15500},0},{{205000,17500},0},
        {{206415,20992},60},{{207175,27665},60},{{205200,22208},600},{{205200,22208},0}}};
    inline static constexpr std::array<unsigned,3> ledgeFeathers{{73,74,72}};
    std::array<bool,ledgeFeathers.size()> ledgeFeatherSeen_{},ledgeFeatherGone_{};
    std::optional<std::size_t> ledgeUpdate_,ledgeArrival_,ledgeFeathersDone_;
    std::size_t ledgeWaypoint_=0,ledgeHoldUntil_=0,ledgeActiveUpdates_=0;
    bool blockTopSeen_=false;
    unsigned ledgeMask_=0;

    std::optional<std::size_t> upperUpdate_,upperPress_,upperArrival_;
    std::size_t upperWaypoint_=0,upperActive_=0;
    unsigned upperMask_=0;
    inline static constexpr std::array<Point,3> upperPath{{{207000,30000},{206848,34000},{206848,34700}}};

    struct UpperBlockStep {Point point;std::size_t hold;bool spell;};
    inline static constexpr std::array<UpperBlockStep,7> upperBlockPath{{
        {{36864,113000},0,false},{{36864,110300},30,false},{{36864,110300},45,true},
        {{36864,110800},0,false},{{36864,110300},45,true},
        {{36864,110800},0,false},{{36864,110300},45,true}}};
    std::optional<std::size_t> upperBlockUpdate_,upperBlockHold_,upperBlockSettled_;
    std::size_t upperBlockStep_=0,upperBlockActive_=0;
    unsigned upperBlockMask_=0;
    std::size_t upperBlockWaitUntil_=0;
    std::int32_t upperBlockZ_=0,upperBlockPeak_=0;

    struct BalconyStep {Point point;bool jump;std::size_t wait;};
    inline static constexpr std::array<BalconyStep,9> balconyPath{{
        {{33000,106000},false,0},{{30000,102700},false,0},{{29200,102970},false,30},
        {{27850,102970},true,0},{{26900,103168},false,60},{{26900,102100},true,0},
        {{26900,100500},false,60},{{26900,99800},true,0},{{26900,98000},false,60}}};
    std::optional<std::size_t> balconyUpdate_,balconyArrival_;
    std::size_t balconyStep_=0,balconyWait_=0,balconyJump_=0,balconyActive_=0;
    unsigned balconyMask_=0;

    inline static constexpr std::array<BalconyStep,7> eastPath{{
        {{29000,98600},false,0},{{31000,99000},false,30},{{32300,99250},true,0},
        {{36864,100352},false,90},{{37400,99800},false,30},
        {{38000,99700},true,0},{{41800,98300},false,60}}};
    std::optional<std::size_t> eastUpdate_,bridgeArrival_,eastArrival_;
    std::size_t eastStep_=0,eastWait_=0,eastJump_=0,eastActive_=0;
    unsigned eastMask_=0;

    inline static constexpr std::array<unsigned,4> upperFeathers{{14,77,64,78}};
    std::array<bool,4> upperFeatherSeen_{},upperFeatherGone_{};
    std::optional<std::size_t> featherObserveUpdate_,upperRouteUpdate_,door11Press_,booksArrival_;
    // Precise edge markers guide movement. PS1 auto-jumps/climbs; Cross casts
    // spells, so upper-route navigation does not inject Cross/Space pulses.
    // Keep the return from feathers inside the real upper21863 deck footprint.
    inline static constexpr std::array<BalconyStep,12> upperRoute{{
        {{45500,97500},false,0},{{45500,98800},false,30},{{45500,99300},true,0},
        {{46000,102800},false,60},{{46300,103600},false,60},{{44800,100000},false,30},
        {{44200,100000},true,0},{{41800,100800},false,60},{{45000,101400},false,0},
        {{46600,105600},false,200},{{47000,104600},false,0},{{47000,104600},false,0}}};
    std::size_t upperRouteStep_=0,upperRouteWait_=0,upperRouteActive_=0;
    unsigned upperRouteMask_=0;

    inline static constexpr std::array<unsigned,3> bookRecords{{19,21,22}};
    inline static constexpr std::array<Point,6> bookPath{{
        {170000,113000},{170000,112000},{170000,105000},
        {170000,104000},{170000,97500},{170000,96500}}};
    std::array<bool,3> bookSeen_{},bookGone_{},bookDefeated_{};
    std::array<std::uint16_t,3> bookProgressSlots_{};
    std::optional<std::size_t> bookUpdate_,bookPressed_,bookCleared_;
    std::size_t bookGroup_=0,bookWaypoint_=0,bookWait_=0,bookAttempts_=0,bookActive_=0;
    unsigned bookMask_=0;
    std::int32_t bookCharge_=0;
    std::optional<std::size_t> booksExitStart_,booksExitUpdate_,booksExitArrival_;
    std::size_t booksExitStep_=0,booksExitActive_=0,booksExitActivation_=0;
    unsigned booksExitMask_=0;


    static double horizontal_distance(const std::array<std::int32_t,3>& p,
                                      const std::array<std::int32_t,3>& q){
        return std::hypot(double(p[0])-q[0],double(p[2])-q[2]);
    }

    template<std::size_t N>
    static std::size_t observe_items(const NativePcSession& session,const std::filesystem::path& gam,
                                    const NativeActorUpdateOrder& order,const std::array<unsigned,N>& records,
                                    std::array<ItemObservation,N>& items,
                                    const std::array<std::int32_t,3>& collector,bool initial,const char* group){
        for(std::size_t i=0;i<N;++i){
            auto& item=items[i];
            if(item.accepted)continue;
            const auto record=records[i];
            const auto live=[record](const auto& member){return member.record_index==record;};
            if(std::any_of(order.normal.begin(),order.normal.end(),live)){
                NativeActorVmSnapshot actor;
                std::string error;
                if(!session.world()->snapshot_actor_vm(gam,record,actor,error)||actor.entry.script_index!=15)
                    throw std::runtime_error("Library item check could not observe the item: "+error);
                const auto& position=actor.state.position_q12;
                if(initial)item.initial=position;
                if(!item.nearCollector&&horizontal_distance(position,item.initial)>2048&&
                   horizontal_distance(position,collector)<3000){
                    item.nearCollector=true;
                    std::cout<<"PC_MAIN_LIBRARY_"<<group<<"_ARRIVAL update="<<session.completed_frames()
                             <<" record="<<record<<" pos="<<position[0]<<','<<position[1]<<','<<position[2]<<'\n';
                }
            }else if(item.nearCollector){
                item.accepted=true;
                std::cout<<"PC_MAIN_LIBRARY_"<<group<<"_ACCEPTED update="<<session.completed_frames()
                         <<" record="<<record<<'\n';
            }else{
                throw std::runtime_error("Library item check lost record "+std::to_string(record)+
                                         " before observing it at the collector");
            }
        }
        return std::count_if(items.begin(),items.end(),[](const auto& item){return item.accepted;});
    }

    static Point cell(double x,double z){return {int(std::floor(x/3000)),int(std::floor(z/3000))};}

    unsigned advance(const NativePcSession& session,const std::filesystem::path& gam,
                     const NativeActorVmSnapshot& player,bool locked,std::size_t update){
        if(!firstUpdate_)firstUpdate_=update;
        if(update-*firstUpdate_>3600)throw std::runtime_error("Library check exceeded its navigation budget");
        const auto& position=player.state.position_q12;
        const bool enteredCorridor=phase_==Phase::gallery&&lastX_&&*lastX_>60000&&position[0]<15000;
        lastX_=position[0];
        if(enteredCorridor){
            phase_=Phase::corridor;
            waypoint_=0;
            commitUntil_=0;
            failed_.clear();
            visits_.clear();
            std::cout<<"PC_MAIN_LIBRARY_CORRIDOR update="<<update<<" position="
                     <<position[0]<<','<<position[1]<<','<<position[2]<<'\n';
        }
        const bool waiting=phase_==Phase::hop||phase_==Phase::exit;
        if(update%30==0)std::cout<<"PC_MAIN_LIBRARY_SAMPLE update="<<update<<" phase="<<int(phase_)
            <<" position="<<position[0]<<','<<position[1]<<','<<position[2]<<" waypoint="<<waypoint_
            <<" locked="<<locked<<'\n';
        if(waiting){
            if(update-pressedAt_>600)throw std::runtime_error("Library door interaction did not finish");
            if(phase_==Phase::exit||locked||
               std::hypot(double(position[0])-anchor_[0],double(position[2])-anchor_[2])<=15000)return 0;
            std::cout<<"PC_MAIN_LIBRARY_HOP update="<<update<<" position="<<position[0]<<','<<position[1]<<','<<position[2]<<'\n';
            phase_=Phase::gallery;
            waypoint_=0;
            commitUntil_=0;
            failed_.clear();
            visits_.clear();
        }
        if(locked)return 0;
        const bool first=phase_==Phase::approach;
        const Point door=first?Point{116736,28672}:Point{22528,43008};
        const auto& labels=session.source_view_snapshot()->labels.visible;
        if(phase_!=Phase::gallery&&player.state.local_kind[58]==hp1_native::gameplay::ValueKind::Integer&&player.state.locals[58]<=0)
            for(const auto& label:labels){
                if(label.string_id!=8)continue;
                NativeActorVmSnapshot actor;
                std::string error;
                if(!session.world()->snapshot_actor_vm(gam,label.runtime,actor,error)||
                   actor.entry.script_index!=49||actor.state.local_count<7||
                   actor.state.locals[3]!=(first?0:458752)||actor.state.locals[6]!=(first?147456:57344)||
                   std::abs(actor.state.position_q12[0]-door[0])>512||
                   std::abs(actor.state.position_q12[2]-door[1])>512)continue;
                pressedAt_=update;
                anchor_=position;
                phase_=first?Phase::hop:Phase::exit;
                std::cout<<"PC_MAIN_LIBRARY_DOOR update="<<update<<" carrier="<<(first?30:4)
                         <<" runtime="<<label.runtime<<" target="<<(actor.state.locals[3]>>12)<<'\n';
                return 1u<<4;
            }
        const auto* pad=session.world()->primary_input();
        if(!pad||!pad->pad_known)return 0;
        const auto* points=first?approach.data():phase_==Phase::gallery?gallery.data():corridor.data();
        const auto count=first?approach.size():phase_==Phase::gallery?gallery.size():corridor.size();
        const auto end=phase_==Phase::gallery?Point{87133,55500}:door;
        const auto goal=[&]{return waypoint_==count?end:points[waypoint_];};
        auto point=goal();
        if(waypoint_<count&&std::hypot(double(point[0])-position[0],double(point[1])-position[2])<1100){
            ++waypoint_;
            point=goal();
            commitUntil_=0;
            std::cout<<"PC_MAIN_LIBRARY_WAYPOINT update="<<update<<" phase="<<int(phase_)
                     <<" index="<<waypoint_<<'\n';
        }
        return steer(position,point,pad->pad.camera_yaw,update,25);
    }

    unsigned steer(const std::array<std::int32_t,3>& position,Point point,unsigned yaw,
                   std::size_t update,std::size_t commitment,bool penalize=true){
        if(update>=commitUntil_){
            if(commitUntil_&&penalize){
                auto& failures=failed_[cell(anchor_[0],anchor_[2])][direction_];
                if(std::hypot(double(anchor_[0])-position[0],double(anchor_[2])-position[2])<500)++failures;
                if(anchor_[1]-position[1]>800)failures+=6;
            }
            const double dx=double(point[0])-position[0],dz=double(point[1])-position[2];
            const double norm=std::hypot(dx,dz)+1;
            const auto here=cell(position[0],position[2]);
            double best=-1e100;
            for(unsigned i=0;i<directions.size();++i){
                const double angle=(double(yaw)+512*i)*6.283185307179586/4096.0;
                const double ux=std::sin(angle),uz=std::cos(angle);
                const auto next=cell(position[0]+ux*3500,position[2]+uz*3500);
                const double score=2*(ux*dx+uz*dz)/norm-2.5*failed_[here][i]-0.2*visits_[next];
                if(score>best){best=score;direction_=i;}
            }
            commitUntil_=update+commitment;
            anchor_=position;
            ++visits_[here];
        }
        return directions[direction_];
    }

public:
    unsigned steer_route_input(const std::array<std::int32_t,3>& position,const std::array<std::int32_t,2>& point,
                               unsigned yaw,std::size_t update){return steer(position,point,yaw,update,6);}
    void reset_route_steering(){commitUntil_=0;failed_.clear();visits_.clear();}
    bool reached_corridor() const{return phase_==Phase::corridor||phase_==Phase::exit;}
    std::optional<std::size_t> portal_update()const{return portalUpdate_;}
    std::optional<std::size_t> tower_arrival()const{return towerArrival_;}
    std::optional<std::size_t> tower_exit_press()const{return towerExitPress_;}
    std::optional<std::size_t> jinx_arrival()const{return jinxArrival_;}
    unsigned jinx_input(const NativePcSession& session,const std::filesystem::path& gam,
                        const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();
        if(jinxUpdate_==update)return jinxMask_;
        if(!jinxUpdate_){
            commitUntil_=0;
            failed_.clear();
            visits_.clear();
        }
        jinxUpdate_=update;
        jinxMask_=0;
        const auto& position=player.state.position_q12;
        if(jinxPress_){
            const auto elapsed=update-*jinxPress_;
            if(!jinxArrival_&&horizontal_distance(position,{178176,9216,30720})<1800){
                jinxArrival_=update;
                std::cout<<"PC_MAIN_JINX_PORTAL_ARRIVAL update="<<update<<" pos="
                         <<position[0]<<','<<position[1]<<','<<position[2]<<'\n';
            }
            if(!jinxArrival_&&elapsed>400)
                throw std::runtime_error("Jinx Rooms door did not move the player");
            if(!jinxArrival_&&elapsed%30==0)
                std::cout<<"PC_MAIN_JINX_AFTER_PRESS update="<<update<<" pos="
                         <<position[0]<<','<<position[1]<<','<<position[2]<<" locked="<<locked
                         <<" l58="<<player.state.locals[58]<<'\n';
            if(jinxArrival_||elapsed<=180||locked||jinxAttempts_>=2)
                return jinxMask_=!jinxArrival_&&elapsed<2?(1u<<4):0;
            jinxRetreat_=true;
            jinxPress_.reset();
        }
        const auto* world=session.world();
        NativeActorUpdateOrder order;
        std::string error;
        if(!world->snapshot_actor_update_order(order,error))
            throw std::runtime_error("Jinx Rooms check could not observe the live actors: "+error);
        for(std::size_t i=0;i<featherRecords.size();++i){
            if(featherCollected_[i])continue;
            const auto record=featherRecords[i];
            const auto matches=[record](const auto& member){return member.record_index==record;};
            const bool present=std::any_of(order.normal.begin(),order.normal.end(),matches);
            if(present&&!featherSeen_[i]){
                NativeActorVmSnapshot feather;
                if(!world->snapshot_actor_vm(gam,record,feather,error)||feather.entry.script_index!=9)
                    throw std::runtime_error("Jinx Rooms check could not observe a feather: "+error);
                featherSeen_[i]=true;
                std::cout<<"PC_MAIN_JINX_FEATHER_LIVE update="<<update<<" record="<<record<<'\n';
            }else if(!present&&featherSeen_[i]){
                featherCollected_[i]=true;
                std::cout<<"PC_MAIN_JINX_FEATHER_GONE update="<<update<<" record="<<record
                         <<" player="<<position[0]<<','<<position[1]<<','<<position[2]<<'\n';
            }
        }
        if(update%30==0)std::cout<<"PC_MAIN_JINX_PROGRESS update="<<update<<" waypoint="<<jinxWaypoint_
            <<" pos="<<position[0]<<','<<position[1]<<','<<position[2]<<" locked="<<locked<<'\n';
        const auto* pad=world->primary_input();
        if(locked||!pad||!pad->pad_known)return 0;
        if(++jinxActiveUpdates_>1600)throw std::runtime_error("Jinx Rooms feather route exceeded its navigation budget");
        const auto feathersCleared=std::all_of(featherCollected_.begin(),featherCollected_.end(),[](bool value){return value;});
        if(jinxRetreat_&&position[2]>=27850){
            jinxRetreat_=false;
            commitUntil_=0;
        }
        const Point doorApproach=jinxRetreat_?Point{145408,28200}:jinxPath.back();
        const auto approachDistance=std::hypot(double(position[0])-doorApproach[0],double(position[2])-doorApproach[1]);
        if(feathersCleared&&!jinxRetreat_&&approachDistance<900){
            for(const auto& member:order.normal){
                if(member.record_index<88)continue;
                NativeActorVmSnapshot door;
                if(!world->snapshot_actor_vm(gam,member.record_index,door,error)||door.entry.script_index!=34||
                   horizontal_distance(door.state.position_q12,{145408,5120,26624})>=512)continue;
                const auto lockKnown=door.state.local_kind[8]==hp1_native::gameplay::ValueKind::Integer;
                const auto lock=door.state.locals[8];
                if(update%30==0)std::cout<<"PC_MAIN_JINX_LIVE_DOOR update="<<update
                    <<" runtime="<<member.record_index<<" lock_known="<<lockKnown<<" lock="<<lock<<'\n';
                if(!lockKnown||lock!=0)break;
                const auto& labels=session.source_view_snapshot()->labels.visible;
                const bool usePrompt=std::any_of(labels.begin(),labels.end(),[&](const auto& label){
                    return label.runtime==member.record_index&&label.string_id==4;
                });
                if(!usePrompt)break;
                const auto& cooldown=player.state.locals[58];
                const bool ready=player.state.local_kind[58]==hp1_native::gameplay::ValueKind::Integer&&
                    cooldown<=0&&!world->actor_globals()->values[1];
                if(!ready){
                    if(update%10==0)std::cout<<"PC_MAIN_JINX_WAIT_INPUT update="<<update<<" l58="<<cooldown
                        <<" frozen="<<world->actor_globals()->values[1]<<'\n';
                    return 0;
                }
                jinxPress_=update;
                ++jinxAttempts_;
                std::cout<<"PC_MAIN_JINX_DOOR update="<<update<<" carrier=3 runtime="<<member.record_index
                         <<" lock=0 pos="<<position[0]<<','<<position[1]<<','<<position[2]<<" labels=";
                for(const auto& label:session.source_view_snapshot()->labels.visible)
                    std::cout<<'['<<label.runtime<<','<<label.string_id<<']';
                std::cout<<'\n';
                return jinxMask_=1u<<4;
            }
        }
        const auto& point=jinxPath[jinxWaypoint_];
        const auto distance=std::hypot(double(point[0])-position[0],double(point[1])-position[2]);
        constexpr std::size_t featherTakeoff=8;
        const bool takeoff=jinxWaypoint_==featherTakeoff;
        const double radius=jinxWaypoint_>=7?320:850;
        if(jinxWaypoint_+1<jinxPath.size()&&((takeoff&&position[2]<=point[1])||(!takeoff&&distance<radius))){
            if(takeoff&&!featherCollected_[2]){
                jinxJumpUntil_=update+4;
                std::cout<<"PC_MAIN_JINX_TAKEOFF update="<<update<<" pos="
                         <<position[0]<<','<<position[1]<<','<<position[2]<<'\n';
            }
            ++jinxWaypoint_;
            failed_.clear();
            visits_.clear();
            commitUntil_=0;
            if(!takeoff)return 0;
        }
        auto target=jinxWaypoint_+1==jinxPath.size()?doorApproach:jinxPath[jinxWaypoint_];
        if(jinxWaypoint_==featherTakeoff)target[1]-=360;
        if(jinxWaypoint_>=7)visits_.clear();
        jinxMask_=steer(position,target,pad->pad.camera_yaw,update,6,jinxWaypoint_<7);
        if(update<jinxJumpUntil_)jinxMask_|=1u<<5;
        return jinxMask_;
    }

    std::optional<std::size_t> block_settled()const{return blockSettled_;}
    unsigned block_input(const NativePcSession& session,const std::filesystem::path& gam,
                         const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();
        if(blockUpdate_==update)return blockMask_;
        if(!blockUpdate_){
            commitUntil_=0;
            failed_.clear();
            visits_.clear();
        }
        blockUpdate_=update;
        blockMask_=0;
        const auto* world=session.world();
        NativeActorVmSnapshot block;
        std::string error;
        if(!world->snapshot_actor_vm(gam,60,block,error)||block.entry.script_index!=24)
            throw std::runtime_error("Jinx Rooms check could not bind the moving block: "+error);
        const auto& position=player.state.position_q12;
        const auto z=block.state.position_q12[2];
        const auto charge=player.state.locals[39];
        if(!blockLastZ_||*blockLastZ_!=z){
            if(!blockLastZ_||z%1024==0)
                std::cout<<"PC_MAIN_JINX_BLOCK_POSITION update="<<update<<" z="<<z<<'\n';
            blockLastZ_=z;
            blockSettled_.reset();
        }
        if(update%30==0)
            std::cout<<"PC_MAIN_JINX_BLOCK_PROGRESS update="<<update<<" waypoint="<<blockWaypoint_
                     <<" cast="<<blockCast_<<" pos="<<position[0]<<','<<position[1]<<','<<position[2]
                     <<" block_z="<<z<<" charge="<<charge<<" locked="<<locked<<'\n';
        if(z==17408&&!blockPressedAt_&&blockReleasedAt_){
            if(!blockSettled_)blockSettled_=update;
            return 0;
        }
        if(blockPressedAt_){
            blockPeakCharge_=std::max(blockPeakCharge_,charge);
            if(update-blockPressedAt_<blockCasts[blockCast_].hold)return blockMask_=1u<<5;
            blockPressedAt_=0;
            blockReleasedAt_=update;
            ++blockCast_;
            std::cout<<"PC_MAIN_JINX_CAST_RELEASE update="<<update<<" cast="<<blockCast_
                     <<" peak_charge="<<blockPeakCharge_<<" block_z="<<z<<'\n';
            return 0;
        }
        const auto* pad=world->primary_input();
        if(locked||!pad||!pad->pad_known)return 0;
        if(++blockActiveUpdates_>2300)throw std::runtime_error("Jinx Rooms block route exceeded its navigation budget");
        if(blockReleasedAt_&&update-blockReleasedAt_<200)return 0;
        if(blockCast_>=blockCasts.size())throw std::runtime_error("Jinx Rooms block did not reach its final waypoint");
        const auto steerTo=[&](Point point){
            visits_.clear();
            return steer(position,point,pad->pad.camera_yaw,update,6,false);
        };
        const auto close=[&](Point point,double radius){
            return std::hypot(double(point[0])-position[0],double(point[1])-position[2])<radius;
        };
        if(blockWaypoint_<blockPath.size()){
            if(close(blockPath[blockWaypoint_],blockWaypoint_+1==blockPath.size()?500:950)){
                ++blockWaypoint_;
                commitUntil_=0;
                if(blockWaypoint_==blockPath.size())blockReadyAt_=update+520;
                return 0;
            }
            return blockMask_=steerTo(blockPath[blockWaypoint_]);
        }
        if(update<*blockReadyAt_)return 0;
        const auto& cast=blockCasts[blockCast_];
        if(!close(cast.point,450))return blockMask_=steerTo(cast.point);
        blockPressedAt_=update;
        blockPeakCharge_=0;
        std::cout<<"PC_MAIN_JINX_CAST_START update="<<update<<" cast="<<(blockCast_+1)
                 <<" pos="<<position[0]<<','<<position[1]<<','<<position[2]
                 <<" yaw="<<((player.state.rotation_words[1]>>12)&0xfff)<<" block_z="<<z<<'\n';
        return blockMask_=1u<<5;
    }

    std::optional<std::size_t> ledge_feathers_done()const{return ledgeFeathersDone_;}
    unsigned ledge_input(const NativePcSession& session,const std::filesystem::path& gam,
                         const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();
        if(ledgeUpdate_==update)return ledgeMask_;
        if(!ledgeUpdate_){
            commitUntil_=0;
            visits_.clear();
            failed_.clear();
        }
        ledgeUpdate_=update;
        ledgeMask_=0;
        const auto* world=session.world();
        NativeActorVmSnapshot block;
        NativeActorUpdateOrder order;
        std::string error;
        if(!world->snapshot_actor_vm(gam,60,block,error)||block.entry.script_index!=24||
           block.state.position_q12[2]!=17408||!world->snapshot_actor_update_order(order,error))
            throw std::runtime_error("Jinx Rooms ledge check lost the positioned block or actor order: "+error);
        const auto& position=player.state.position_q12;
        if(!blockTopSeen_&&position[1]>=1800&&position[2]<19500&&position[2]>15800&&
           std::abs(position[0]-199680)<1200){
            blockTopSeen_=true;
            std::cout<<"PC_MAIN_JINX_BLOCK_CLIMB update="<<update<<" pos="
                     <<position[0]<<','<<position[1]<<','<<position[2]<<'\n';
        }
        if(!ledgeArrival_&&blockTopSeen_&&position[1]>=5000&&position[0]>201000&&position[2]<17800){
            ledgeArrival_=update;
            std::cout<<"PC_MAIN_JINX_NORTH_LEDGE update="<<update<<" pos="
                     <<position[0]<<','<<position[1]<<','<<position[2]<<'\n';
        }
        for(std::size_t i=0;i<ledgeFeathers.size();++i){
            if(ledgeFeatherGone_[i])continue;
            const auto record=ledgeFeathers[i];
            const bool present=std::any_of(order.normal.begin(),order.normal.end(),[record](const auto& member){
                return member.record_index==record;
            });
            if(present&&!ledgeFeatherSeen_[i]){
                NativeActorVmSnapshot feather;
                if(!world->snapshot_actor_vm(gam,record,feather,error)||feather.entry.script_index!=9)
                    throw std::runtime_error("Jinx Rooms ledge check could not observe a feather: "+error);
                ledgeFeatherSeen_[i]=true;
                std::cout<<"PC_MAIN_JINX_LEDGE_FEATHER_LIVE update="<<update<<" record="<<record<<'\n';
            }else if(!present&&ledgeFeatherSeen_[i]){
                ledgeFeatherGone_[i]=true;
                std::cout<<"PC_MAIN_JINX_LEDGE_FEATHER_GONE update="<<update<<" record="<<record
                         <<" player="<<position[0]<<','<<position[1]<<','<<position[2]<<'\n';
            }
        }
        if(ledgeArrival_&&std::all_of(ledgeFeatherGone_.begin(),ledgeFeatherGone_.end(),[](bool gone){return gone;})){
            if(!ledgeFeathersDone_)ledgeFeathersDone_=update;
            return 0;
        }
        if(update%30==0)std::cout<<"PC_MAIN_JINX_LEDGE_PROGRESS update="<<update<<" waypoint="<<ledgeWaypoint_
            <<" pos="<<position[0]<<','<<position[1]<<','<<position[2]<<" locked="<<locked<<'\n';
        const auto* pad=world->primary_input();
        if(locked||!pad||!pad->pad_known)return 0;
        if(++ledgeActiveUpdates_>2400)throw std::runtime_error("Jinx Rooms ledge route exceeded its navigation budget");
        if(update<ledgeHoldUntil_)return 0;
        const auto& step=ledgePath[ledgeWaypoint_];
        const bool pickupStep=ledgeWaypoint_==6||ledgeWaypoint_==7;
        const bool pickupGone=ledgeWaypoint_==6?ledgeFeatherGone_[0]:ledgeFeatherGone_[1];
        const bool reached=std::hypot(double(position[0])-step.point[0],double(position[2])-step.point[1])<650;
        if(pickupStep?pickupGone:reached){
            if(ledgeWaypoint_+1<ledgePath.size()){
                ++ledgeWaypoint_;
                ledgeHoldUntil_=update+step.hold;
                commitUntil_=0;
            }
            return 0;
        }
        visits_.clear();
        if(pickupStep){
            const auto distance=std::hypot(double(position[0])-step.point[0],double(position[2])-step.point[1]);
            if(distance<180)return 0;
            commitUntil_=0;
        }
        return ledgeMask_=steer(position,step.point,pad->pad.camera_yaw,update,6,false);
    }

    std::optional<std::size_t> upper_arrival()const{return upperArrival_;}
    unsigned upper_input(const NativePcSession& session,const std::filesystem::path& gam,
                         const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();
        if(upperUpdate_==update)return upperMask_;
        if(!upperUpdate_){commitUntil_=0;visits_.clear();failed_.clear();}
        upperUpdate_=update;
        upperMask_=0;
        const auto& position=player.state.position_q12;
        if(upperPress_){
            if(!upperArrival_&&horizontal_distance(position,{47104,17417,108544})<1800){
                upperArrival_=update;
                std::cout<<"PC_MAIN_JINX_UPPER_ARRIVAL update="<<update<<" pos="
                         <<position[0]<<','<<position[1]<<','<<position[2]<<'\n';
            }
            if(!upperArrival_&&update-*upperPress_>400)
                throw std::runtime_error("Jinx upper door did not move the player");
            return upperMask_=!upperArrival_&&update-*upperPress_<2?(1u<<4):0;
        }
        if(update%30==0)std::cout<<"PC_MAIN_JINX_UPPER_PROGRESS update="<<update<<" waypoint="<<upperWaypoint_
            <<" pos="<<position[0]<<','<<position[1]<<','<<position[2]<<" locked="<<locked<<'\n';
        const auto* world=session.world();
        const auto* pad=world->primary_input();
        if(locked||!pad||!pad->pad_known)return 0;
        if(++upperActive_>1200)throw std::runtime_error("Jinx upper door route exceeded its navigation budget");
        const auto& point=upperPath[upperWaypoint_];
        if(upperWaypoint_+1==upperPath.size()){
            NativeActorUpdateOrder order;
            std::string error;
            if(!world->snapshot_actor_update_order(order,error))
                throw std::runtime_error("Jinx upper door check could not read actors: "+error);
            for(const auto& label:session.source_view_snapshot()->labels.visible){
                NativeActorVmSnapshot door;
                if(!world->snapshot_actor_vm(gam,label.runtime,door,error)||door.entry.script_index!=34||
                   horizontal_distance(door.state.position_q12,{206848,8192,34816})>512)continue;
                if(door.state.local_kind[8]!=hp1_native::gameplay::ValueKind::Integer||door.state.locals[8]!=0||
                   player.state.local_kind[58]!=hp1_native::gameplay::ValueKind::Integer||player.state.locals[58]>0||
                   world->actor_globals()->values[1])continue;
                upperPress_=update;
                std::cout<<"PC_MAIN_JINX_UPPER_DOOR update="<<update<<" carrier=53 runtime="<<label.runtime
                         <<" label="<<label.string_id<<" lock=0 pos="
                         <<position[0]<<','<<position[1]<<','<<position[2]<<'\n';
                return upperMask_=1u<<4;
            }
        }
        if(upperWaypoint_+1<upperPath.size()&&
           std::hypot(double(point[0])-position[0],double(point[1])-position[2])<500){
            ++upperWaypoint_;commitUntil_=0;visits_.clear();return 0;
        }
        visits_.clear();
        return upperMask_=steer(position,point,pad->pad.camera_yaw,update,6,false);
    }

    std::optional<std::size_t> upper_block_settled()const{return upperBlockSettled_;}
    unsigned upper_block_input(const NativePcSession& session,const std::filesystem::path& gam,
                               const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();
        if(upperBlockUpdate_==update)return upperBlockMask_;
        if(!upperBlockUpdate_){commitUntil_=0;failed_.clear();visits_.clear();}
        upperBlockUpdate_=update;
        upperBlockMask_=0;
        NativeActorVmSnapshot block;
        std::string error;
        if(!session.world()->snapshot_actor_vm(gam,8,block,error)||block.entry.script_index!=5)
            throw std::runtime_error("Upper block check could not bind actor 8: "+error);
        const auto z=block.state.position_q12[2];
        if(z!=upperBlockZ_){
            upperBlockZ_=z;
            upperBlockSettled_.reset();
            if(z%1024==0)std::cout<<"PC_MAIN_UPPER_BLOCK_POSITION update="<<update<<" z="<<z<<'\n';
        }
        if(z==100352&&!upperBlockHold_){
            if(!upperBlockSettled_)upperBlockSettled_=update;
            return 0;
        }
        if(update%30==0)std::cout<<"PC_MAIN_UPPER_BLOCK_PROGRESS update="<<update<<" step="<<upperBlockStep_
            <<" pos="<<player.state.position_q12[0]<<','<<player.state.position_q12[1]<<','<<player.state.position_q12[2]
            <<" block_z="<<z<<" charge="<<player.state.locals[39]<<" locked="<<locked<<'\n';
        if(upperBlockHold_){
            upperBlockPeak_=std::max(upperBlockPeak_,player.state.locals[39]);
            const auto& step=upperBlockPath[upperBlockStep_];
            if(update<*upperBlockHold_)return upperBlockMask_=step.spell?(1u<<5):0;
            if(step.spell){
                std::cout<<"PC_MAIN_UPPER_CAST_RELEASE update="<<update<<" peak="<<upperBlockPeak_
                         <<" block_z="<<z<<" yaw="<<((player.state.rotation_words[1]>>12)&0xfff)
                         <<" pos="<<player.state.position_q12[0]<<','<<player.state.position_q12[1]<<','<<player.state.position_q12[2]<<'\n';
                upperBlockHold_.reset();
                upperBlockWaitUntil_=update+200;
                ++upperBlockStep_;
                return 0;
            }
            upperBlockHold_.reset();
            ++upperBlockStep_;
        }
        const auto* pad=session.world()->primary_input();
        if(locked||!pad||!pad->pad_known||update<upperBlockWaitUntil_)return 0;
        if(++upperBlockActive_>1800)throw std::runtime_error("Upper block route exceeded its navigation budget");
        if(upperBlockStep_>=upperBlockPath.size())throw std::runtime_error("Upper block did not reach its endpoint");
        const auto& step=upperBlockPath[upperBlockStep_];
        const auto& pos=player.state.position_q12;
        if(std::hypot(double(pos[0])-step.point[0],double(pos[2])-step.point[1])<400){
            if(step.hold){
                if(step.spell){
                    const auto& target=block.state.position_q12;
                    const auto desired=int(std::lround(std::atan2(double(target[0])-pos[0],double(target[2])-pos[2])*4096/6.283185307179586))&4095;
                    const auto yaw=int((player.state.rotation_words[1]>>12)&4095);
                    const auto difference=((desired-yaw+2048)&4095)-2048;
                    if(std::abs(difference)>128){
                        commitUntil_=0;
                        visits_.clear();
                        return upperBlockMask_=steer(pos,{target[0],target[2]},pad->pad.camera_yaw,update,1,false);
                    }
                    std::cout<<"PC_MAIN_UPPER_CAST_START update="<<update<<" yaw="<<yaw<<" desired="<<desired
                             <<" pos="<<pos[0]<<','<<pos[1]<<','<<pos[2]<<" block_z="<<z<<'\n';
                }
                upperBlockHold_=update+step.hold;
                upperBlockPeak_=0;
                return upperBlockMask_=step.spell?(1u<<5):0;
            }
            ++upperBlockStep_;commitUntil_=0;return 0;
        }
        visits_.clear();
        return upperBlockMask_=steer(pos,step.point,pad->pad.camera_yaw,update,6,false);
    }

    std::optional<std::size_t> balcony_arrival()const{return balconyArrival_;}
    unsigned balcony_input(const NativePcSession& session,const std::filesystem::path& gam,const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();
        if(balconyUpdate_==update)return balconyMask_;
        if(!balconyUpdate_){commitUntil_=0;visits_.clear();failed_.clear();}
        balconyUpdate_=update;balconyMask_=0;
        const auto& pos=player.state.position_q12;
        if(!balconyArrival_&&pos[1]>=21500&&pos[0]<32000&&pos[2]<99000){
            balconyArrival_=update;
            std::cout<<"PC_MAIN_WEST_BALCONY_ARRIVAL update="<<update<<" pos="<<pos[0]<<','<<pos[1]<<','<<pos[2]<<'\n';
        }
        if(balconyStep_>=2&&balconyStep_<=4){
            const auto* globals=session.world()->actor_globals();
            std::cout<<"PC_MAIN_DRAWER_TARGET update="<<update
                     <<" g2="<<globals->values[2]<<" g59="<<globals->values[59]
                     <<" g33="<<globals->values[33]<<" l40="<<player.state.locals[40]<<'\n';
            if(update%10==0){
                NativeActorUpdateOrder order;
                std::string error;
                if(session.world()->snapshot_actor_update_order(order,error))
                    for(const auto& member:order.normal){
                        if(member.slot!=std::uint32_t(globals->values[59]))continue;
                        NativeActorVmSnapshot target;
                        if(session.world()->snapshot_actor_vm(gam,member.record_index,target,error))
                            std::cout<<"PC_MAIN_DRAWER_TARGET_ACTOR update="<<update<<" record="<<member.record_index
                                     <<" script="<<target.entry.script_index<<" pos="<<target.state.position_q12[0]
                                     <<','<<target.state.position_q12[1]<<','<<target.state.position_q12[2]<<'\n';
                    }
            }
        }
        if(balconyStep_>=2&&balconyStep_<=4)
            std::cout<<"PC_MAIN_DRAWER_STATE update="<<update<<" step="<<balconyStep_
                     <<" pos="<<pos[0]<<','<<pos[1]<<','<<pos[2]
                     <<" yaw="<<((player.state.rotation_words[1]>>12)&4095)
                     <<" cursor="<<player.state.cursor<<" l12="<<player.state.locals[12]
                     <<" l39="<<player.state.locals[39]<<" l58="<<player.state.locals[58]
                     <<" l18="<<player.state.locals[18]<<" wall_yaw="<<player.state.locals[102]
                     <<" probe="<<player.state.locals[103]<<','<<player.state.locals[104]<<','<<player.state.locals[105]
                     <<" camera="<<session.world()->primary_input()->pad.camera_yaw<<'\n';
        if(balconyArrival_)return 0;
        if(update%30==0)std::cout<<"PC_MAIN_WEST_BALCONY_PROGRESS update="<<update<<" step="<<balconyStep_
            <<" pos="<<pos[0]<<','<<pos[1]<<','<<pos[2]<<" locked="<<locked<<'\n';
        const auto* pad=session.world()->primary_input();
        if(locked||!pad||!pad->pad_known)return 0;
        if(++balconyActive_>1800)throw std::runtime_error("West balcony route exceeded its navigation budget");
        if(update<balconyWait_)return 0;
        const auto& step=balconyPath[balconyStep_];
        const bool close=std::hypot(double(pos[0])-step.point[0],double(pos[2])-step.point[1])<(balconyStep_==2?100:step.jump?350:1100);
        const bool heightReached=(balconyStep_!=4||pos[1]>=20000)&&
            (balconyStep_!=6||pos[1]>=21500);
        if(balconyStep_+1<balconyPath.size()&&close&&heightReached){
            if(step.jump){
                balconyJump_=update+4;
                std::cout<<"PC_MAIN_WEST_BALCONY_JUMP update="<<update<<" step="<<balconyStep_
                         <<" pos="<<pos[0]<<','<<pos[1]<<','<<pos[2]<<'\n';
            }
            balconyWait_=update+step.wait;
            ++balconyStep_;commitUntil_=0;visits_.clear();
            if(!step.jump)return 0;
        }
        visits_.clear();
        balconyMask_=steer(pos,balconyPath[balconyStep_].point,pad->pad.camera_yaw,update,3,false);
        if(update<balconyJump_)balconyMask_|=1u<<5;
        return balconyMask_;
    }

    std::optional<std::size_t> east_arrival()const{return eastArrival_;}
    unsigned east_input(const NativePcSession& session,const std::filesystem::path& gam,
                        const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();
        if(eastUpdate_==update)return eastMask_;
        if(!eastUpdate_){commitUntil_=0;visits_.clear();failed_.clear();}
        eastUpdate_=update;eastMask_=0;
        const auto& pos=player.state.position_q12;
        NativeActorVmSnapshot block;
        std::string error;
        if(!session.world()->snapshot_actor_vm(gam,8,block,error)||block.state.position_q12[2]!=100352)
            throw std::runtime_error("East balcony check lost the positioned bridge block: "+error);
        const bool grounded=player.state.local_kind[12]==hp1_native::gameplay::ValueKind::Integer&&
            (player.state.locals[12]==4096||player.state.locals[12]==8192);
        if(!bridgeArrival_&&grounded&&std::abs(pos[0]-36864)<1200&&std::abs(pos[2]-100352)<1400&&
           pos[1]>=21000&&pos[1]<=21400){
            bridgeArrival_=update;
            std::cout<<"PC_MAIN_BRIDGE_ARRIVAL update="<<update<<" pos="<<pos[0]<<','<<pos[1]<<','<<pos[2]<<'\n';
        }
        if(!eastArrival_&&bridgeArrival_&&grounded&&pos[0]>41000&&pos[1]>=21500&&pos[2]<100000){
            eastArrival_=update;
            std::cout<<"PC_MAIN_EAST_BALCONY_ARRIVAL update="<<update<<" pos="<<pos[0]<<','<<pos[1]<<','<<pos[2]<<'\n';
        }
        if(eastArrival_)return 0;
        if(update%10==0)std::cout<<"PC_MAIN_EAST_BALCONY_PROGRESS update="<<update<<" step="<<eastStep_
            <<" pos="<<pos[0]<<','<<pos[1]<<','<<pos[2]<<" state="<<player.state.locals[12]
            <<" charge="<<player.state.locals[39]<<" locked="<<locked<<'\n';
        const auto* pad=session.world()->primary_input();
        if(locked||!pad||!pad->pad_known)return 0;
        if(++eastActive_>1800)throw std::runtime_error("East balcony route exceeded its navigation budget");
        if(update<eastWait_)return 0;
        const auto& step=eastPath[eastStep_];
        const auto radius=step.jump?350:700;
        const bool near=std::hypot(double(pos[0])-step.point[0],double(pos[2])-step.point[1])<radius;
        const bool onBridge=eastStep_!=3||bridgeArrival_.has_value();
        if(eastStep_+1<eastPath.size()&&near&&onBridge){
            if(step.jump){
                eastJump_=update+4;
                std::cout<<"PC_MAIN_EAST_BALCONY_JUMP update="<<update<<" step="<<eastStep_
                         <<" pos="<<pos[0]<<','<<pos[1]<<','<<pos[2]<<'\n';
            }
            eastWait_=update+step.wait;
            ++eastStep_;commitUntil_=0;visits_.clear();
            if(!step.jump)return 0;
        }
        visits_.clear();
        eastMask_=steer(pos,eastPath[eastStep_].point,pad->pad.camera_yaw,update,3,false);
        if(update<eastJump_)eastMask_|=1u<<5;
        return eastMask_;
    }

    void observe_upper_feathers(const NativePcSession& session,const std::filesystem::path& gam){
        const auto update=session.completed_frames();
        if(featherObserveUpdate_==update)return;
        featherObserveUpdate_=update;
        NativeActorUpdateOrder order;
        std::string error;
        if(!session.world()->snapshot_actor_update_order(order,error))
            throw std::runtime_error("Upper feather check could not read live actors: "+error);
        for(std::size_t i=0;i<upperFeathers.size();++i){
            if(upperFeatherGone_[i])continue;
            const auto record=upperFeathers[i];
            const bool present=std::any_of(order.normal.begin(),order.normal.end(),[record](const auto& member){
                return member.record_index==record;
            });
            if(present&&!upperFeatherSeen_[i]){
                NativeActorVmSnapshot actor;
                if(!session.world()->snapshot_actor_vm(gam,record,actor,error)||actor.entry.script_index!=9)
                    throw std::runtime_error("Upper feather check lost its binding: "+error);
                upperFeatherSeen_[i]=true;
                std::cout<<"PC_MAIN_UPPER_FEATHER_LIVE update="<<update<<" record="<<record<<" pos="<<actor.state.position_q12[0]<<','<<actor.state.position_q12[1]<<','<<actor.state.position_q12[2]<<'\n';
            }else if(!present&&upperFeatherSeen_[i]){
                upperFeatherGone_[i]=true;
                std::cout<<"PC_MAIN_UPPER_FEATHER_GONE update="<<update<<" record="<<record<<'\n';
            }
        }
    }
    std::optional<std::size_t> books_arrival()const{return booksArrival_;}
    unsigned upper_route_input(const NativePcSession& session,const std::filesystem::path& gam,
                               const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();
        if(upperRouteUpdate_==update)return upperRouteMask_;
        if(!upperRouteUpdate_){commitUntil_=0;visits_.clear();failed_.clear();}
        upperRouteUpdate_=update;upperRouteMask_=0;
        const auto& pos=player.state.position_q12;
        if(door11Press_){
            if(!booksArrival_&&horizontal_distance(pos,{169984,17408,116736})<1800){
                booksArrival_=update;
                std::cout<<"PC_MAIN_BOOKS_ARRIVAL update="<<update<<" pos="<<pos[0]<<','<<pos[1]<<','<<pos[2]<<'\n';
            }
            if(!booksArrival_&&update-*door11Press_>500)throw std::runtime_error("Door 11 did not move the player");
            return upperRouteMask_=!booksArrival_&&update-*door11Press_<2?(1u<<4):0;
        }
        if(update%30==0)std::cout<<"PC_MAIN_UPPER_ROUTE update="<<update<<" step="<<upperRouteStep_
            <<" pos="<<pos[0]<<','<<pos[1]<<','<<pos[2]<<" locked="<<locked<<'\n';
        const auto* world=session.world();
        const auto* pad=world->primary_input();
        if(locked||!pad||!pad->pad_known)return 0;
        if(++upperRouteActive_>2400)throw std::runtime_error("Upper feather route exceeded its navigation budget");
        const bool feathersDone=std::all_of(upperFeatherGone_.begin(),upperFeatherGone_.end(),[](bool value){return value;});
        // The source's visible action label and lock/cooldown below authorize
        // an interaction. Do not add a route-only height gate above that UI.
        if(feathersDone&&pos[0]>45000&&pos[2]>102000){
            if(update%30==0){std::cout<<"PC_MAIN_DOOR11_OBSERVE update="<<update<<" y="<<pos[1]<<" l12="<<player.state.locals[12]<<" labels=";
                for(const auto& label:session.source_view_snapshot()->labels.visible)std::cout<<'['<<label.string_id<<','<<label.runtime<<']';
                std::cout<<'\n';
                NativeActorUpdateOrder observed;std::string reason;
                if(!world->snapshot_actor_update_order(observed,reason))throw std::runtime_error("Door11 observation: "+reason);
                for(const auto& member:observed.normal){NativeActorVmSnapshot door;
                    if(!world->snapshot_actor_vm(gam,member.record_index,door,reason)||door.entry.script_index!=34||
                       horizontal_distance(door.state.position_q12,{47104,22016,104448})>512)continue;
                    std::cout<<"PC_MAIN_DOOR11_VM update="<<update<<" record="<<member.record_index<<" y="<<door.state.position_q12[1]
                        <<" cursor="<<door.state.cursor<<" b4="<<door.state.field_b4<<" flags="<<door.state.flags<<" a0="<<door.state.flags_a0<<" locals=";
                    for(unsigned k:{0u,6u,8u,9u,10u,11u,12u,13u,14u})std::cout<<k<<':'<<int(door.state.local_kind[k])<<':'<<door.state.locals[k]<<',';
                    std::cout<<'\n';}}
            for(const auto& label:session.source_view_snapshot()->labels.visible){
                if(label.string_id!=4)continue;
                NativeActorVmSnapshot door;
                std::string error;
                if(!world->snapshot_actor_vm(gam,label.runtime,door,error)||door.entry.script_index!=34||
                   horizontal_distance(door.state.position_q12,{47104,22016,104448})>512||
                   door.state.local_kind[8]!=hp1_native::gameplay::ValueKind::Integer||door.state.locals[8]!=0||
                   player.state.local_kind[58]!=hp1_native::gameplay::ValueKind::Integer||player.state.locals[58]>0)continue;
                door11Press_=update;
                std::cout<<"PC_MAIN_DOOR11 update="<<update<<" runtime="<<label.runtime<<" lock=0 pos="
                         <<pos[0]<<','<<pos[1]<<','<<pos[2]<<'\n';
                return upperRouteMask_=1u<<4;
            }
        }
        if(update<upperRouteWait_)return 0;
        const auto& step=upperRoute[upperRouteStep_];
        const auto radius=step.jump?350:700;
        const bool near=std::hypot(double(pos[0])-step.point[0],double(pos[2])-step.point[1])<radius;
        const bool climbed=upperRouteStep_!=3||pos[1]>=23000;
        const bool pickup=upperRouteStep_==4||upperRouteStep_==7;
        const bool collected=upperRouteStep_==4?upperFeatherGone_[2]:upperFeatherGone_[1];
        if(upperRouteStep_+1<upperRoute.size()&&climbed&&(pickup?collected:near)){
            if(step.jump)std::cout<<"PC_MAIN_UPPER_EDGE_APPROACH update="<<update<<" step="<<upperRouteStep_<<" pos="<<pos[0]<<','<<pos[1]<<','<<pos[2]<<" l12="<<player.state.locals[12]<<" Cross_injected=0\n";
            upperRouteWait_=update+step.wait;
            ++upperRouteStep_;commitUntil_=0;visits_.clear();
            if(!step.jump)return 0;
        }
        visits_.clear();
        if(pickup&&near&&std::hypot(double(pos[0])-step.point[0],double(pos[2])-step.point[1])<150)return 0;
        upperRouteMask_=steer(pos,upperRoute[upperRouteStep_].point,pad->pad.camera_yaw,update,pickup?1:3,false);
        return upperRouteMask_;
    }

    std::optional<std::size_t> book_cleared()const{return bookCleared_;}
    unsigned book_input(const NativePcSession& session,const std::filesystem::path& gam,
                        const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();
        if(bookUpdate_==update)return bookMask_;
        if(!bookUpdate_){commitUntil_=0;visits_.clear();failed_.clear();bookWait_=update+600;}
        bookUpdate_=update;bookMask_=0;
        NativeActorUpdateOrder order;
        std::string error;
        if(!session.world()->snapshot_actor_update_order(order,error))
            throw std::runtime_error("Flying books check could not read live actors: "+error);
        const auto* progress=session.world()->gameplay_progress();
        if(!progress||!progress->ready)throw std::runtime_error("Flying books actual progress unavailable");
        for(std::size_t i=0;i<bookRecords.size();++i){
            const auto record=bookRecords[i];
            const bool present=std::any_of(order.normal.begin(),order.normal.end(),[record](const auto& member){
                return member.record_index==record;
            });
            if(present){
                NativeActorVmSnapshot actor;
                if(!session.world()->snapshot_actor_vm(gam,record,actor,error)||actor.entry.script_index!=12)
                    throw std::runtime_error("Flying books check could not bind a book: "+error);
                // Script12 entry101 reads its auto bit, and hit handler52..100
                // stores that SAME bit at83 before the death animation. Culling
                // may retain that actor: defeat and physical deletion differ.
                const auto slot=actor.state.progress_slot_c2;
                const auto& region=session.world()->actor_pools()->normal;
                if(actor.slot<region.base||!callback_bytes_known(region.bytes,region.byte_known,actor.slot-region.base+0xc2,2)||
                   callback_read(region.bytes,actor.slot-region.base+0xc2,2)!=slot||!slot)
                    throw std::runtime_error("Flying book actual auto-bit slot unavailable");
                if(bookProgressSlots_[i]&&bookProgressSlots_[i]!=slot)
                    throw std::runtime_error("Flying book auto-bit identity changed");
                bookProgressSlots_[i]=slot;
                if(!bookSeen_[i]){
                    bool initial=false;
                    if(!hp1_native::gameplay::progress_bit(*progress,slot,initial)||initial)
                        throw std::runtime_error("Flying books route needs the actual initially undefeated book");
                    bookSeen_[i]=true;
                    std::cout<<"PC_MAIN_FLYING_BOOK_LIVE update="<<update<<" record="<<record<<" progress_slot="<<slot<<'\n';
                }
            }else if(bookSeen_[i]&&!bookGone_[i]){
                bookGone_[i]=true;
                std::cout<<"PC_MAIN_FLYING_BOOK_GONE update="<<update<<" record="<<record<<'\n';
            }
            if(bookSeen_[i]){
                bool defeated=false;
                if(!hp1_native::gameplay::progress_bit(*progress,bookProgressSlots_[i],defeated))
                    throw std::runtime_error("Flying book original auto-bit unreadable");
                if(bookDefeated_[i]&&!defeated)throw std::runtime_error("Flying book defeat progress regressed");
                if(defeated&&!bookDefeated_[i]){
                    bookDefeated_[i]=true;
                    std::cout<<"PC_MAIN_FLYING_BOOK_DEFEATED update="<<update<<" record="<<record
                        <<" progress_slot="<<bookProgressSlots_[i]<<" actual_progress_bit=1 physical_present="<<present<<'\n';
                }
                if(bookGone_[i]&&!defeated)throw std::runtime_error("Flying book disappeared without source defeat progress");
            }
        }
        if(bookPressed_){
            bookCharge_=std::max(bookCharge_,player.state.locals[39]);
            if(update-*bookPressed_<45){
                unsigned aimMask=0;
                const auto* aimPad=session.world()->primary_input();
                if(!locked&&!bookDefeated_[bookGroup_]&&aimPad&&aimPad->pad_known){
                    NativeActorVmSnapshot moving;std::string why;
                    if(!session.world()->snapshot_actor_vm(gam,bookRecords[bookGroup_],moving,why)||moving.entry.script_index!=12)
                        throw std::runtime_error("Flying book live aim target unavailable: "+why);
                    const auto& at=player.state.position_q12;const auto& to=moving.state.position_q12;
                    const auto desired=int(std::lround(std::atan2(double(to[0])-at[0],double(to[2])-at[2])*4096/6.283185307179586))&4095;
                    const auto yaw=int((player.state.rotation_words[1]>>12)&4095);
                    const auto difference=std::abs(((desired-yaw+2048)&4095)-2048);
                    if(difference>96){commitUntil_=0;visits_.clear();aimMask=steer(at,{to[0],to[2]},aimPad->pad.camera_yaw,update,1,false);}
                    if(update%10==0)std::cout<<"PC_MAIN_BOOK_CHARGE_AIM update="<<update<<" record="<<bookRecords[bookGroup_]
                        <<" yaw="<<yaw<<" desired="<<desired<<" difference="<<difference<<" direction_mask="<<aimMask<<" charge="<<bookCharge_<<'\n';
                }
                return bookMask_=(1u<<5)|aimMask;
            }
            std::cout<<"PC_MAIN_BOOK_CAST_RELEASE update="<<update<<" record="<<bookRecords[bookGroup_]
                     <<" charge="<<bookCharge_<<" attempt="<<bookAttempts_<<'\n';
            bookPressed_.reset();bookWait_=update+120;return 0;
        }
        if(std::all_of(bookDefeated_.begin(),bookDefeated_.end(),[](bool value){return value;})){
            if(!bookCleared_)bookCleared_=update;
            return 0;
        }
        const auto& pos=player.state.position_q12;
        if(update%30==0)std::cout<<"PC_MAIN_BOOK_PROGRESS update="<<update<<" group="<<bookGroup_
            <<" waypoint="<<bookWaypoint_<<" pos="<<pos[0]<<','<<pos[1]<<','<<pos[2]<<" locked="<<locked<<'\n';
        const auto* pad=session.world()->primary_input();
        if(locked||!pad||!pad->pad_known||update<bookWait_)return 0;
        if(++bookActive_>2200)throw std::runtime_error("Flying book route exceeded its navigation budget");
        if(bookDefeated_[bookGroup_]){
            ++bookGroup_;bookWaypoint_=0;bookAttempts_=0;commitUntil_=0;
        }
        const auto point=bookPath[bookGroup_*2+bookWaypoint_];
        if(std::hypot(double(pos[0])-point[0],double(pos[2])-point[1])>400){
            visits_.clear();
            return bookMask_=steer(pos,point,pad->pad.camera_yaw,update,3,false);
        }
        if(!bookWaypoint_){bookWaypoint_=1;commitUntil_=0;return 0;}
        if(bookAttempts_>=3)throw std::runtime_error("Flying book original defeat bit remained clear after three charged casts");
        NativeActorVmSnapshot target;
        if(!session.world()->snapshot_actor_vm(gam,bookRecords[bookGroup_],target,error))
            throw std::runtime_error("Flying book target disappeared before cast: "+error);
        const auto& targetPos=target.state.position_q12;
        const auto desired=int(std::lround(std::atan2(double(targetPos[0])-pos[0],double(targetPos[2])-pos[2])*4096/6.283185307179586))&4095;
        const auto yaw=int((player.state.rotation_words[1]>>12)&4095);
        if(std::abs(((desired-yaw+2048)&4095)-2048)>128){
            commitUntil_=0;visits_.clear();
            return bookMask_=steer(pos,{targetPos[0],targetPos[2]},pad->pad.camera_yaw,update,1,false);
        }
        ++bookAttempts_;bookCharge_=0;bookPressed_=update;
        std::cout<<"PC_MAIN_BOOK_CAST_START update="<<update<<" record="<<bookRecords[bookGroup_]
                 <<" yaw="<<yaw<<" desired="<<desired<<'\n';
        return bookMask_=1u<<5;
    }

    std::optional<std::size_t> books_exit_arrival()const{return booksExitArrival_;}
    unsigned books_exit_input(const NativePcSession& session,const std::filesystem::path& gam,
                              const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();
        if(booksExitUpdate_==update)return booksExitMask_;
        booksExitUpdate_=update;booksExitMask_=0;
        if(!bookCleared_||!std::all_of(bookDefeated_.begin(),bookDefeated_.end(),[](bool v){return v;}))
            throw std::runtime_error("Books exit requires genuine three-book defeat progress");
        if(!booksExitStart_){booksExitStart_=update;booksExitActivation_=session.scene_activations();commitUntil_=0;visits_.clear();failed_.clear();
            std::cout<<"PC_MAIN_BOOKS_EXIT_START update="<<update<<" actual_activations="<<booksExitActivation_<<'\n';}
        const auto* entry=session.world()->entry();
        if(!entry)throw std::runtime_error("Books exit actual current scene unavailable");
        if(entry->filename!="T1L1M008.WAD"){
            if(entry->filename!="T1L1M002.WAD"||session.scene_activations()!=booksExitActivation_+1)
                throw std::runtime_error("Books secret-door original destination differs from library");
            if(!booksExitArrival_){booksExitArrival_=update;std::cout<<"PC_MAIN_BOOKS_EXIT_ARRIVAL update="<<update
                <<" scene="<<entry->filename<<" actual_activations="<<session.scene_activations()<<" pos="
                <<player.state.position_q12[0]<<','<<player.state.position_q12[1]<<','<<player.state.position_q12[2]<<'\n';}
            return 0;
        }
        if(update-*booksExitStart_>1800)throw std::runtime_error("Books exit exceeded real-update observation budget");
        if(update%30==0){
            NativeActorVmSnapshot door;std::string error;
            if(!session.world()->snapshot_actor_vm(gam,26,door,error)||door.entry.script_index!=14||door.state.local_count<12)
                throw std::runtime_error("Books secret door current script14 unavailable: "+error);
            std::cout<<"PC_MAIN_BOOKS_EXIT_PROGRESS update="<<update<<" step="<<booksExitStep_<<" pos="
                <<player.state.position_q12[0]<<','<<player.state.position_q12[1]<<','<<player.state.position_q12[2]
                <<" locked="<<locked<<" door_cursor="<<door.state.cursor<<" door_flags="<<door.state.flags
                <<" door_a0="<<door.state.flags_a0<<" target="<<door.state.locals[0]<<" sound_id="<<door.state.locals[7]
                <<" opening="<<door.state.locals[9]<<" transition_pending="<<(session.world()->scene_transition_request()!=nullptr)<<'\n';
        }
        const auto* input=session.world()->primary_input();
        if(locked||!input||!input->pad_known||session.world()->scene_transition_request())return 0;
        if(++booksExitActive_>1200)throw std::runtime_error("Books exit navigation budget exhausted");
        constexpr std::array<Point,3> path{{{170000,90000},{170000,86000},{170000,83968}}};
        const auto& pos=player.state.position_q12;
        if(booksExitStep_<path.size()&&std::hypot(double(pos[0])-path[booksExitStep_][0],double(pos[2])-path[booksExitStep_][1])<450){
            ++booksExitStep_;commitUntil_=0;visits_.clear();}
        if(booksExitStep_==path.size())return 0;
        return booksExitMask_=steer(pos,path[booksExitStep_],input->pad.camera_yaw,update,3,false);
    }

    unsigned tower_input(const NativePcSession& session,const std::filesystem::path& gam,
                         const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();
        if(towerUpdate_==update)return towerMask_;
        const bool initial=!towerUpdate_;
        towerUpdate_=update;
        towerMask_=0;
        const auto* world=session.world();
        std::string error;
        if(initial){
            NativeActorVmSnapshot collector;
            if(!world->snapshot_actor_vm(gam,76,collector,error)||collector.entry.script_index!=15)
                throw std::runtime_error("Library tower check could not observe collector 76: "+error);
            towerCollectorPosition_=collector.state.position_q12;
            commitUntil_=0;
            failed_.clear();
            visits_.clear();
        }
        NativeActorUpdateOrder order;
        if(!world->snapshot_actor_update_order(order,error))
            throw std::runtime_error("Library tower check could not observe the live actors: "+error);
        const auto accepted=observe_items(session,gam,order,towerRecords,towerItems_,towerCollectorPosition_,initial,"TOWER_ITEM");
        const auto& position=player.state.position_q12;
        if(update%30==0)std::cout<<"PC_MAIN_LIBRARY_TOWER_PROGRESS update="<<update
            <<" waypoint="<<towerWaypoint_<<" pos="<<position[0]<<','<<position[1]<<','<<position[2]
            <<" locked="<<locked<<" count="<<accepted<<'\n';
        if(towerExitPress_){
            const auto elapsed=update-*towerExitPress_;
            if(elapsed>600)throw std::runtime_error("Library tower exit did not activate the next scene");
            if(elapsed<=180||locked||towerExitAttempts_>=2)return 0;
            towerExitPress_.reset();
        }
        const auto* pad=world->primary_input();
        if(locked||!pad||!pad->pad_known)return 0;
        if(++towerActiveUpdates_>3500)throw std::runtime_error("Library tower route exceeded its navigation budget");
        const auto close=[&](std::size_t index,double radius){
            const auto& point=towerPath[index].point;
            return std::hypot(double(point[0])-position[0],double(point[1])-position[2])<radius;
        };
        if(towerWaypoint_+1==towerPath.size()&&close(towerWaypoint_,450)&&accepted==towerItems_.size()&&
           position[1]>15500&&player.state.local_kind[58]==hp1_native::gameplay::ValueKind::Integer&&
           player.state.locals[58]<=0){
            towerExitPress_=update;
            ++towerExitAttempts_;
            std::cout<<"PC_MAIN_LIBRARY_TOWER_EXIT update="<<update<<" carrier=27 attempt="<<towerExitAttempts_
                     <<" pos="<<position[0]<<','<<position[1]<<','<<position[2]<<" labels=";
            for(const auto& label:session.source_view_snapshot()->labels.visible)
                std::cout<<'['<<label.runtime<<','<<label.string_id<<']';
            std::cout<<'\n';
            towerMask_=1u<<4;
            return towerMask_;
        }
        if(towerWaypoint_+1==towerPath.size()&&close(towerWaypoint_,450))return 0;
        const auto& step=towerPath[towerWaypoint_];
        const bool plain=step.kind==StepKind::walk||step.kind==StepKind::jump;
        const bool takeoff=step.kind==StepKind::takeoff||step.kind==StepKind::preciseJump;
        if(towerWaypoint_+1<towerPath.size()){
            const auto& next=towerPath[towerWaypoint_+1];
            const auto& point=step.point;
            const bool crossed=takeoff&&
                (double(position[0])-point[0])*(next.point[0]-point[0])+
                (double(position[2])-point[1])*(next.point[1]-point[1])>=0;
            const bool lookAhead=plain&&next.kind!=StepKind::takeoff&&next.kind!=StepKind::preciseJump&&
                close(towerWaypoint_+1,1100);
            if(close(towerWaypoint_,takeoff?350:1100)||lookAhead||crossed){
                if(takeoff){
                    towerJumpUntil_=update+4;
                    std::cout<<"PC_MAIN_LIBRARY_TOWER_TAKEOFF update="<<update<<" waypoint="<<towerWaypoint_
                             <<" pos="<<position[0]<<','<<position[1]<<','<<position[2]<<'\n';
                }
                ++towerWaypoint_;
                commitUntil_=0;
                if(next.kind==StepKind::precise||next.kind==StepKind::preciseJump){
                    failed_.clear();
                    visits_.clear();
                }
                towerMask_=update<towerJumpUntil_?(1u<<5):0;
                return towerMask_;
            }
        }
        towerMask_=steer(position,step.point,pad->pad.camera_yaw,update,
                         step.kind==StepKind::walk?25:6,step.kind==StepKind::walk);
        if((step.kind==StepKind::jump&&session.scene_completed_frames()%40<4)||update<towerJumpUntil_)
            towerMask_|=1u<<5;
        return towerMask_;
    }

    unsigned item_input(const NativePcSession& session,const std::filesystem::path& gam,
                        const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();
        if(itemUpdate_==update)return itemMask_;
        const auto* world=session.world();
        NativeActorUpdateOrder order;
        std::string error;
        if(!world->snapshot_actor_update_order(order,error))
            throw std::runtime_error("Library item check could not observe the live actors: "+error);
        const bool initial=!itemUpdate_;
        itemUpdate_=update;
        itemMask_=0;
        if(initial){
            NativeActorVmSnapshot collector;
            if(!world->snapshot_actor_vm(gam,75,collector,error)||collector.entry.script_index!=15)
                throw std::runtime_error("Library item check could not observe the collector: "+error);
            collectorPosition_=collector.state.position_q12;
            commitUntil_=0;
            failed_.clear();
            visits_.clear();
        }
        const auto accepted=observe_items(session,gam,order,itemRecords,items_,collectorPosition_,initial,"ITEM");
        const auto& position=player.state.position_q12;
        const bool allCollected=accepted==items_.size();
        if(towerDoorPress_){
            if(!towerArrival_&&horizontal_distance(position,std::array<int,3>{18432,4096,83968})<3200){
                towerArrival_=update;
                std::cout<<"PC_MAIN_LIBRARY_TOWER_ARRIVAL update="<<update<<" pos="
                         <<position[0]<<','<<position[1]<<','<<position[2]<<'\n';
            }
            if(!towerArrival_&&update-*towerDoorPress_>180&&!locked&&towerAttempts_<2)
                towerDoorPress_.reset();
            else if(!towerArrival_&&update-*towerDoorPress_>600)
                throw std::runtime_error("Library tower door interaction did not move the player");
            if(towerDoorPress_)return 0;
        }
        if(!itemSample_||update-*itemSample_>=30){
            itemSample_=update;
            std::cout<<"PC_MAIN_LIBRARY_ITEMS update="<<update<<" waypoint="<<itemWaypoint_
                <<" pos="<<position[0]<<','<<position[1]<<','<<position[2]<<" locked="<<locked
                <<" count="<<accepted<<" cursor="<<player.state.cursor<<" wait="<<player.state.wait
                <<" l12="<<player.state.locals[12]<<" l58="<<player.state.locals[58]<<" l63="<<player.state.locals[63];
            if(const auto* globals=world->actor_globals())std::cout<<" g4="<<globals->values[4]<<" g12="<<globals->values[12]<<" frame_owner="<<globals->script_frame_counter;
            std::cout<<" dialogue="<<unsigned(world->dialogue_window()->active)<<'\n';
            for(const unsigned record:{75u,23u}){
                NativeActorVmSnapshot actor;
                if(world->snapshot_actor_vm(gam,record,actor,error)){
                    std::cout<<"PC_MAIN_LIBRARY_ITEM_VM update="<<update<<" record="<<record<<" cursor="<<actor.state.cursor
                        <<" wait="<<actor.state.wait<<" flags="<<actor.state.flags<<" flags_a0="<<actor.state.flags_a0;
                    const auto printField=[&](unsigned field){
                        const auto* pools=world->actor_pools();
                        if(!pools||actor.special){std::cout<<"unknown";return;}
                        const auto& region=pools->normal;
                        if(actor.slot<region.base||region.bytes.size()!=region.byte_known.size()||std::uint64_t(actor.slot-region.base)+field+4>region.bytes.size()){std::cout<<"unknown";return;}
                        const auto at=std::size_t(actor.slot-region.base)+field;std::uint32_t value=0;
                        for(unsigned b=0;b<4;++b){if(region.byte_known[at+b]!=1){std::cout<<"unknown";return;}value|=std::uint32_t(region.bytes[at+b])<<(8*b);}
                        std::cout<<value;
                    };
                    std::cout<<" b8=";printField(0xb8);std::cout<<" bc=";printField(0xbc);std::cout<<" locals_kind_value=";
                    for(unsigned i=0;i<12&&i<actor.state.local_count;++i)std::cout<<unsigned(actor.state.local_kind[i])<<':'<<actor.state.locals[i]<<',';
                    std::cout<<'\n';
                }
            }
        }
        const auto* pad=world->primary_input();
        if(locked||!pad||!pad->pad_known)return 0;
        if(++itemActiveUpdates_>2400)throw std::runtime_error("Library item route exceeded its navigation budget at waypoint="+std::to_string(itemWaypoint_)+" count="+std::to_string(accepted)+" pos="+std::to_string(position[0])+","+std::to_string(position[1])+","+std::to_string(position[2]));
        const auto close=[&](std::size_t index,double radius){
            const auto& point=itemPath[index].point;
            return std::hypot(double(point[0])-position[0],double(point[1])-position[2])<radius;
        };
        const auto& doorLabels=session.source_view_snapshot()->labels.visible;
        const bool towerPrompt=std::any_of(doorLabels.begin(),doorLabels.end(),[](const auto& label){
            return label.runtime==88&&label.string_id==1;
        });
        if(towerPrompt&&allCollected&&itemWaypoint_+1==itemPath.size()&&close(itemWaypoint_,900)&&
           player.state.local_kind[58]==hp1_native::gameplay::ValueKind::Integer&&player.state.locals[58]<=0){
            towerDoorPress_=update;
            ++towerAttempts_;
            std::cout<<"PC_MAIN_LIBRARY_TOWER_DOOR update="<<update<<" carrier=20 attempt="<<towerAttempts_
                     <<" pos="<<position[0]<<','<<position[1]<<','<<position[2]<<" labels=";
            for(const auto& label:session.source_view_snapshot()->labels.visible)
                std::cout<<'['<<label.runtime<<','<<label.string_id<<']';
            std::cout<<" nearby=";
            for(const auto& member:order.normal){
                NativeActorVmSnapshot actor;
                if(world->snapshot_actor_vm(gam,member.record_index,actor,error)&&
                   horizontal_distance(actor.state.position_q12,std::array<int,3>{92160,8192,43008})<2000)
                    std::cout<<'['<<member.record_index<<','<<actor.entry.script_index<<']';
            }
            std::cout<<'\n';
            itemMask_=1u<<4;
            return itemMask_;
        }
        if(itemWaypoint_+1<itemPath.size()){
            const auto& step=itemPath[itemWaypoint_];
            const auto& next=itemPath[itemWaypoint_+1];
            const bool plain=step.kind==StepKind::walk||step.kind==StepKind::jump;
            const bool takeoff=step.kind==StepKind::takeoff;
            const bool crossed=takeoff&&
                (double(position[0])-step.point[0])*(next.point[0]-step.point[0])+
                (double(position[2])-step.point[1])*(next.point[1]-step.point[1])>=0;
            const bool arrived=(!takeoff&&close(itemWaypoint_,plain?1100:300))||
                (plain&&next.kind!=StepKind::takeoff&&close(itemWaypoint_+1,1100))||crossed;
            // This turn is also the approach to record 23. Wait for its delivery.
            const bool landed=step.kind==StepKind::landing&&close(itemWaypoint_,180)&&
                position[1]==9608&&position[2]>=42320&&
                player.state.local_kind[12]==hp1_native::gameplay::ValueKind::Integer&&
                (player.state.locals[12]==4096||player.state.locals[12]==8192);
            const bool advance=step.kind==StepKind::collect?items_[2].accepted:
                step.kind==StepKind::landing?landed:arrived;
            if(advance){
                if(landed)std::cout<<"PC_MAIN_GALLERY_LANDED update="<<update<<" pos="
                    <<position[0]<<','<<position[1]<<','<<position[2]<<'\n';
                if(takeoff){
                    takeoffUntil_=update+4;
                    if(step.point[1]!=next.point[1])
                        std::cout<<"PC_MAIN_LIBRARY_SHELF_JUMP update="<<update<<" pos="
                                 <<position[0]<<','<<position[1]<<','<<position[2]<<'\n';
                    else std::cout<<"PC_MAIN_LIBRARY_LEDGE_JUMP update="<<update<<" x="<<position[0]<<'\n';
                }
                ++itemWaypoint_;
                commitUntil_=0;
            }
        }
        const auto& step=itemPath[itemWaypoint_];
        auto heading=step.point;
        if(step.kind==StepKind::takeoff){
            const auto& next=itemPath[itemWaypoint_+1].point;
            if(next[1]==step.point[1])heading[0]+=512;
            else heading[1]+=next[1]>step.point[1]?512:-512;
        }
        if(allCollected&&itemWaypoint_+1==itemPath.size()&&close(itemWaypoint_,650))
            heading=Point{92160,43008};
        if(step.kind==StepKind::landing){
            visits_.clear();failed_.clear();commitUntil_=0;
            if(std::hypot(double(position[0])-heading[0],double(position[2])-heading[1])<120)return 0;
        }
        if(step.kind==StepKind::collect){
            visits_.clear();
            itemMask_=steer(position,heading,pad->pad.camera_yaw,update,3,false);
            return itemMask_;
        }
        const bool gapRun=position[0]>81500&&position[0]<90700&&position[2]>41000&&position[2]<44500;
        if(gapRun){visits_.clear();failed_.clear();}
        itemMask_=steer(position,heading,pad->pad.camera_yaw,update,gapRun?1:step.kind==StepKind::walk?25:6,itemWaypoint_<9);
        const bool periodicJump=step.kind==StepKind::jump||step.kind==StepKind::preciseJump;
        if((periodicJump&&update%40<4)||update<takeoffUntil_)itemMask_|=1u<<5;
        if(position[0]>84000&&position[0]<91500&&position[2]>41000&&position[2]<45000){
            std::cout<<"PC_MAIN_GALLERY_JUMP_TRACE update="<<update<<" waypoint="<<itemWaypoint_
                     <<" pos="<<position[0]<<','<<position[1]<<','<<position[2]
                     <<" camera="<<pad->pad.camera_yaw<<" mask="<<itemMask_
                     <<" yaw="<<((player.state.rotation_words[1]>>12)&0xfff)
                     <<" l58="<<player.state.locals[58]<<" l12="<<player.state.locals[12]<<'\n';
        }
        return itemMask_;
    }
    unsigned room_input(const NativePcSession& session,const std::filesystem::path& gam,
                        const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();
        if(roomUpdate_==update)return roomMask_;
        roomUpdate_=update;
        roomMask_=0;
        if(!roomStart_){
            NativeActorVmSnapshot source,destination;
            std::string error;
            const auto* world=session.world();
            if(!world->snapshot_actor_vm(gam,73,source,error)||!world->snapshot_actor_vm(gam,74,destination,error)||
               source.entry.script_index!=8||destination.entry.script_index!=8)
                throw std::runtime_error("Library portal check could not bind the two live endpoints: "+error);
            portalSource_={source.state.position_q12[0],source.state.position_q12[2]};
            portalDestination_={destination.state.position_q12[0],destination.state.position_q12[2]};
            roomStart_=update;
            commitUntil_=0;
            failed_.clear();
            visits_.clear();
        }
        if(portalUpdate_)return 0;
        const auto& position=player.state.position_q12;
        const auto distance=[](const auto& p,Point point){
            return std::hypot(double(point[0])-p[0],double(point[1])-p[2]);
        };
        if(previousRoomPosition_&&jumpIssued_&&deskHeightSeen_&&distance(*previousRoomPosition_,portalSource_)<2300&&
           distance(position,portalDestination_)<2400){
            portalUpdate_=update;
            const auto& from=*previousRoomPosition_;
            std::cout<<"PC_MAIN_LIBRARY_PORTAL update="<<update<<" source=73 destination=74 from="
                     <<from[0]<<','<<from[1]<<','<<from[2]<<" to="
                     <<position[0]<<','<<position[1]<<','<<position[2]<<'\n';
            return 0;
        }
        previousRoomPosition_=position;
        if(jumpIssued_&&!deskHeightSeen_&&position[1]-jumpBaseHeight_>=1000&&position[0]>32768&&position[0]<43008){
            deskHeightSeen_=true;
            std::cout<<"PC_MAIN_LIBRARY_DESK update="<<update<<" height="<<position[1]<<" base="<<jumpBaseHeight_<<'\n';
        }
        if(update%30==0)std::cout<<"PC_MAIN_LIBRARY_ROOM update="<<update<<" waypoint="<<roomWaypoint_
            <<" pos="<<position[0]<<','<<position[1]<<','<<position[2]<<" locked="<<locked
            <<" active="<<roomActiveUpdates_<<'\n';
        const auto* pad=session.world()->primary_input();
        if(locked||!pad||!pad->pad_known)return 0;
        if(++roomActiveUpdates_>1200)throw std::runtime_error("Library desk approach exceeded its controllable navigation budget");
        if(roomWaypoint_+1<roomPath.size()&&distance(position,roomPath[roomWaypoint_])<1100){
            ++roomWaypoint_;
            commitUntil_=0;
        }
        const bool jumpSection=roomWaypoint_==2||(roomWaypoint_==3&&!deskHeightSeen_&&position[0]<39300);
        roomMask_=steer(position,roomPath[roomWaypoint_],pad->pad.camera_yaw,update,jumpSection?6:25);
        if(jumpSection&&update%40<4){
            if(!jumpIssued_){
                jumpBaseHeight_=position[1];
                std::cout<<"PC_MAIN_LIBRARY_JUMP update="<<update<<'\n';
            }
            jumpIssued_=true;
            roomMask_|=1u<<5;
        }
        return roomMask_;
    }
    unsigned input(const NativePcSession& session,const std::filesystem::path& gam,
                   const NativeActorVmSnapshot& player,bool locked){
        const auto update=session.completed_frames();
        if(lastUpdate_!=update){
            lastUpdate_=update;
            mask_=advance(session,gam,player,locked,update);
        }
        return mask_;
    }
};

} // namespace hp1native
