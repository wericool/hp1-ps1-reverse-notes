#pragma once
#include "native-hud-frame.h"
#include "native_cold_scene.h"
#include "native-graphics-packet-frame.h"
#include "scene_shared_store.h"
namespace hp1native {
struct NativeHudWorldCall {bool mode_known=false,control_known=false;std::uint32_t mode=0,control=0;};
// Read-only binding of actual owners to the pure2E520 planner. The caller must
// still admit its real CPU phase and commit all returned owners together.
inline bool snapshot_native_hud_world_input(const NativeColdSceneContext& world,const ProcessFrameBudgetSnapshot& process,
    const NativeGraphicsPacketFrame& frame,const NativeHudWorldCall& call,const FinuRegion& history,const FinuRegion& widget,
    NativeHudFrameInput& out,std::string& error){
    try{const auto* globals=world.actor_globals();const auto* level=world.actor_level_context();const auto* scene=world.scene();const auto* shared=world.scene_shared_words();const auto* hud=world.source_hud_state();const auto* font=world.source_font();const auto* pools=world.actor_pools();const auto* dialogue=world.dialogue_window();
        if(!process.initialized||!process.process_id||process.step_open||process.loop_open||!globals||!level||!level->ready||!scene||!pools||!hud||hud->process!=process.process_id||hud->generation!=pools->generation||!shared||shared->generation!=pools->generation||!font||!dialogue||!frame.prepared()||!call.mode_known||!call.control_known)throw std::runtime_error("HUD world input needs same closed process/current booted world and actual mode/control");
        NativeGraphicsFrameScene actual;if(!world.snapshot_source_frame_scene(actual,error))return false;if(actual.owner!=frame.scene().owner||actual.heap_generation!=frame.scene().heap_generation)throw std::runtime_error("HUD world input packet scene differs");
        NativeHudFrameInput next;next.progress=world.progress();next.common=world.game_strings();next.history=history;next.sprites.widget=widget;next.sprites.controls=hud->controls;
        const auto add=[&](unsigned at,unsigned value,bool known,unsigned width=4){FinuRegion r;r.coordinate=at;r.bytes.resize(width);r.known.assign(width,known?1:0);for(unsigned j=0;j<width;++j)r.bytes[j]=std::uint8_t(value>>(8*j));next.shared.push_back(std::move(r));};
        add(0x775f8,call.mode,true);add(0x77610,call.control,true);add(0x789ac,std::uint32_t(globals->script_frame_counter),true);add(0x789b0,world.letterbox_789b0(),true);add(0x7c0e8,std::uint8_t(dialogue->active),true,1);add(0x7b584,process.word_7b584,process.word_7b584_known);add(0x7c874,shared->raw_7c874,shared->e3_known);
        // Source3E8AC's actual256-word zero/reset and ASL writes share Globals.
        // Global0 is7C8C8, so7CA14 is slot83, not a detached runtime array.
        for(unsigned at=0x7ca14;at<=0x7cb38;at+=4){const auto slot=(at-0x7c8c8)/4;const bool integer=globals->value_kind[slot]==hp1_native::gameplay::ValueKind::Integer;add(at,std::uint32_t(globals->values[slot]),integer);}
        for(unsigned j=0;j<scene_texture_relative_coordinates.size();++j)add(scene_texture_relative_coordinates[j],shared->texture_relative_words[j],shared->texture_relative_known[j]);
        if(!world.snapshot_source_hud_descriptors(next.sprites.descriptors,next.sprites.descriptor_selector,error)){return false;}next.sprites.descriptor_selector_known=true;
        const auto& order=frame.begin().after;const auto index=order.index;if(index>1)throw std::runtime_error("HUD world input ordering index differs");const auto& buffer=frame.storage().buffers[index];next.sprites.index=index;next.sprites.frame_known=true;next.sprites.cursor=order.packet_cursors[index];next.sprites.head=order.tables[index].words[0];next.sprites.table_coordinate=order.current_table;next.sprites.packet.coordinate=buffer.base;next.sprites.packet.bytes=buffer.bytes;next.sprites.packet.known=buffer.known;
        next.font.font=font;next.font.font_x=unsigned(font->cache_palette.snapshot().source_x)+16;next.font.font_y=unsigned(font->cache_palette.snapshot().source_y)-65;next.font.coordinates_known=next.font.frame_known=true;next.font.index=index;next.font.cursor=next.sprites.cursor;next.font.head=next.sprites.head;next.font.table_coordinate=next.sprites.table_coordinate;next.font.buffer_base=buffer.base;next.font.buffer_bytes=unsigned(buffer.bytes.size());out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD world input: ")+ex.what();return false;}
}
struct NativeHudProcessPlan {NativeHudFramePlan frame;OwnedProcessFrameBudget process;};
inline bool plan_native_hud_process_frame(const NativeHudFrameProfile& profile,const NativeHudStateSnapshot& state,
    const hp1_native::gameplay::Globals::HudPanel& panel,const NativeHudFrameInput& source,const OwnedProcessFrameBudget& process,
    NativeHudProcessPlan& out,std::string& error){
    const auto& old=process.snapshot();if(!old.initialized||!old.process_id||old.process_id!=state.process||old.step_open||old.loop_open||!source.random.values.empty()||!source.random.known.empty()||source.random.next15){error="HUD process plan needs same closed process and its sole RNG producer";return false;}
    try{NativeHudProcessPlan next;next.process=process;auto input=source;input.random.user=&next.process;input.random.next15=[](void* user,std::uint32_t& value){auto& owner=*static_cast<OwnedProcessFrameBudget*>(user);return next_process_native_random(owner.snapshot().process_id,owner,value);};
        if(!plan_native_hud_frame(profile,state,panel,input,next.frame,error))return false;
        if(next.process.snapshot().native_random.draws-old.native_random.draws!=next.frame.random_consumed){error="HUD process draw receipt differs";return false;}out=std::move(next);error.clear();return true;
    }catch(const std::exception& ex){error=std::string("HUD process plan: ")+ex.what();return false;}
}
}
