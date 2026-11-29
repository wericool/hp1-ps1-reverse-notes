#pragma once
#include "native-pc-session.h"
#include "native-packet-storage.h"
#include <fstream>
#include <set>
namespace hp1native {
// Read-only native data export on a real render refusal. No RAM restore path,
// guessed GPU mode, ignored particles or game/progression writes.
inline bool export_native_render_failure(const NativePcSession& session,const std::filesystem::path& path,
                                        const std::string& reason,std::string& error,const std::filesystem::path& gam={}){
    try{
        const auto* world=session.world();const auto* view=session.source_view_snapshot();
        if(!world||!world->entry()||!view||!view->known||!world->scene()||!world->actor_pools()||!world->particle_boot()){
            error="Render refusal current world/view unavailable";return false;
        }
        if(std::filesystem::exists(path)||!std::filesystem::create_directories(path)){
            error="Render refusal export requires a NEW directory";return false;
        }
        const auto binary=[&](const char* name,const auto& bytes){std::ofstream f(path/name,std::ios::binary);
            f.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
            if(!f)throw std::runtime_error("Render refusal binary write failed");};
        const auto mask=[](const auto& bits){std::vector<std::uint8_t> out(bits.size());for(std::size_t i=0;i<out.size();++i)out[i]=bits[i]?1:0;return out;};
        const auto* scene=world->scene();const auto* pools=world->actor_pools();const auto* particles=world->particle_boot();
        binary("scene.bin",scene->bytes);binary("scene.known",scene->known_bytes);
        binary("cell-stamps.bin",scene->map.aux_bytes);binary("cell-stamps.known",scene->map.aux_known);
        if(const auto* trop=world->trop()){binary("trop.bin",trop->bytes);binary("trop.known",trop->known_bytes);}
        if(const auto* tail=world->scene_tail_pool()){binary("tail-pool.bin",tail->bytes);binary("tail-pool.known",tail->known_bytes);}
        if(const auto* cells=world->cells()){binary("cell-zones.bin",cells->bytes);binary("cell-zones.known",cells->known_bytes);}
        binary("normal.bin",pools->normal.bytes);binary("normal.known",pools->normal.byte_known);
        binary("special.bin",pools->special.bytes);binary("special.known",pools->special.byte_known);
        {std::ofstream f(path/"actor-list-low-page.txt");f<<"source_pc=0x3E4A0 address=0x10 known="<<pools->null_successor_backlink_10_known<<" value="<<pools->null_successor_backlink_10<<'\n';}
        {std::ofstream f(path/"actor-shared-words.txt");for(const auto& row:pools->shared_words)f<<row[0]<<' '<<row[1]<<'\n';
            if(!f)throw std::runtime_error("Render actor shared words export failed");}
        if(const auto* arena=world->actor_arena()){binary("arena.bin",arena->bytes);binary("arena.known",arena->byte_known);}
        if(const auto* globals=world->actor_globals()){std::ofstream g(path/"typed-globals.txt");for(std::size_t i=0;i<globals->values.size();++i)g<<i<<' '<<globals->values[i]<<' '<<unsigned(globals->value_kind[i])<<' '<<globals->value_origin[i]<<'\n';if(!g)throw std::runtime_error("Render globals export failed");}
        if(const auto* lights=world->scene_light_log()){std::ofstream f(path/"map-light-log.txt");for(const auto& x:*lights)f<<x.first<<' '<<x.second<<'\n';if(!f)throw std::runtime_error("Render map light export failed");}
        binary("view.bin",view->view);binary("view.known",view->view_known);
        binary("basis.bin",view->basis);binary("basis.known",view->basis_known);
        binary("rotated.bin",view->rotated);binary("rotated.known",view->rotated_known);
        binary("points.bin",view->points);binary("points.known",view->points_known);
        binary("view-queue.bin",view->queue);binary("view-queue.known",view->queue_known);
        std::vector<std::uint8_t> records,known;
        for(const auto& record:particles->records){records.insert(records.end(),record.bytes.begin(),record.bytes.end());const auto k=mask(record.known);known.insert(known.end(),k.begin(),k.end());}
        binary("particles.bin",records);binary("particles.known",known);records.clear();known.clear();
        for(const auto& record:particles->counters){records.insert(records.end(),record.bytes.begin(),record.bytes.end());const auto k=mask(record.known);known.insert(known.end(),k.begin(),k.end());}
        binary("counters.bin",records);binary("counters.known",known);
        if(const auto* p=world->progress()){binary("progress.bin",p->primary);binary("progress.known",mask(p->primary_known));}
        // Current canonical source audio owners, for real gameplay waits as
        // well as render refusals. Read-only; no completion or flags injected.
        if(const auto* audio=world->audio();audio&&audio->known){
            std::ofstream state(path/"audio-owners.txt");
            const auto region=[&](const std::string& name,const AudioEngineRegion& r){
                state<<name<<' '<<r.coordinate<<' '<<r.bytes.size()<<'\n';
                binary((name+".bin").c_str(),r.bytes);binary((name+".known").c_str(),r.known);
            };
            region("audio-engine",audio->tail.engine);region("audio-services",audio->services.records);region("audio-physical",audio->kind1_voice.physical_records);
            for(unsigned i=0;i<3;++i){const auto& m=i==0?audio->first_manager:i==1?audio->second_manager:audio->third_manager;const auto name=std::string("audio-manager")+std::to_string(i);
                region(name,m.manager);region(name+"-logical",m.logical_records);region(name+"-commands",m.commands);region(name+"-auxiliary",m.auxiliary);
            }
            for(unsigned i=0;i<audio->services.buffers.size();++i)region(std::string("audio-service-buffer")+std::to_string(i),audio->services.buffers[i]);
            region("audio-bank-table",audio->headers.table);for(unsigned i=0;i<audio->headers.headers.size();++i)region(std::string("audio-bank-header")+std::to_string(i),audio->headers.headers[i]);
            NativeSourceAudioRuntimeSnapshot runtime;std::string why;
            if(world->source_audio_runtime_snapshot(runtime,why))state<<"runtime "<<runtime.active<<' '<<runtime.engine_aliases_coherent<<' '<<runtime.published_frames<<' '<<runtime.tick<<' '<<runtime.irq_counter<<' '<<runtime.irq_position<<' '<<runtime.disc_read_active<<'\n';
            else state<<"runtime_unavailable "<<why<<'\n';
            NativeSourceAudioOutputSnapshot output;
            if(world->source_audio_output_snapshot(output,why)){
                state<<"output "<<output.voices.size()<<' '<<output.release_tails.size()<<' '<<output.frame_sequence<<'\n';
                std::ofstream voices(path/"audio-output.csv");voices<<"logical,stream,clock,service,physical,native_voice,state,looping,samples,pcm_frames,ended,consumed,envelope_phase,envelope_level,envelope_frames,asset_bytes,ready_bytes,copied_frames,channels,channel\n";
                for(const auto& v:output.voices){const auto& q=v.prepared;voices<<v.logical_member<<','<<v.stream<<','<<v.clock<<','<<v.stream_service<<','<<q.physical_index<<','<<q.native_voice.value<<','<<unsigned(q.native.state)<<','<<q.native.looping<<','<<q.native.samples_played<<','<<q.pcm_frames<<','<<q.native.stream_ended<<','<<q.native.buffer_consumed<<','<<unsigned(q.processing.envelope_phase)<<','<<q.processing.envelope_level<<','<<q.processing.envelope_frames<<','<<v.encoded_asset_bytes<<','<<v.ready_sample_bytes<<','<<v.copied_prefix_frames<<','<<v.stream_channels<<','<<v.stream_channel<<'\n';}
                if(!voices)throw std::runtime_error("Source audio output capture failed");
            }else state<<"output_unavailable "<<why<<'\n';
            if(!state)throw std::runtime_error("Source audio owners capture failed");
        }
        std::ofstream meta(path/"state.txt");
        meta<<"reason "<<reason<<"\nscene "<<world->entry()->filename<<"\nscene_base "<<scene->base<<"\nmap_header "<<scene->map.header
            <<"\ncell_stamps "<<scene->map.aux_coordinate<<' '<<scene->map.aux_bytes.size()
            <<"\nupdates "<<session.completed_frames()<<"\nscene_updates "<<session.scene_completed_frames()<<"\nactivations "<<session.scene_activations()
            <<"\nnormal "<<pools->normal.base<<' '<<pools->normal.stride<<' '<<pools->normal.count
            <<"\nspecial "<<pools->special.base<<' '<<pools->special.stride<<' '<<pools->special.count
            <<"\nparticles "<<particles->allocation_base<<' '<<particles->records.size()<<' '<<particles->active_head<<' '<<particles->free_head
            <<"\nprocess "<<view->process_id<<"\nview_sequence "<<view->sequence<<"\nview_renders "<<view->renders
            <<"\nprojection "<<view->projection.h_focal<<' '<<view->projection.width<<' '<<view->projection.height
            <<"\neye "<<view->eye[0]<<' '<<view->eye[1]<<' '<<view->eye[2]<<"\nsource_fields_forced 0\nsource_GPU_order_not_exported 1\n";
        meta<<"view_words "<<unsigned(view->tag)<<' '<<view->word_77610<<' '<<view->word_78a08<<' '<<view->word_7c6ec<<'\n';
        if(const auto* storage=world->source_packet_storage()){
            meta<<"packet_storage "<<storage->heap_generation<<' '<<storage->allocation_sequence<<' '<<storage->emitted_packets<<'\n';
            for(unsigned i=0;i<2;++i){const auto& b=storage->buffers[i];const auto stem="packet-buffer-"+std::to_string(i);
                binary((stem+".bin").c_str(),b.bytes);binary((stem+".known").c_str(),b.known);
                meta<<"packet_buffer "<<i<<' '<<b.base<<' '<<b.bytes.size()<<' '
                    <<std::count(b.known.begin(),b.known.end(),std::uint8_t(1))<<'\n';
            }
        }
        if(const auto* arena=world->actor_arena())meta<<"arena "<<arena->base<<' '<<arena->words<<'\n';
        if(const auto* cells=world->cells())meta<<"cell_zones "<<cells->coordinate<<' '<<cells->bytes.size()<<' '<<cells->map_header<<' '<<cells->known<<' '<<cells->map_allocated<<'\n';
        if(const auto* trop=world->trop())meta<<"trop "<<trop->base<<' '<<trop->declared_bytes<<' '<<trop->known<<' '<<trop->handler_returned<<'\n';
        if(const auto* tail=world->scene_tail_pool())meta<<"tail_pool "<<tail->coordinate<<' '<<tail->count<<' '<<tail->bytes.size()<<' '<<tail->known<<'\n';
        if(const auto* frame=world->actor_frame_prefix()){std::ofstream f(path/"actor-lights.txt");for(const auto& l:frame->actor_lights)f<<l.position[0]<<' '<<l.position[1]<<' '<<l.position[2]<<' '<<l.radius_raw<<' '<<l.owner<<' '<<unsigned(l.active)<<' '<<unsigned(l.count)<<' '<<unsigned(l.mode[0])<<' '<<unsigned(l.mode[1])<<' '<<unsigned(l.mode[2])<<'\n';}
        if(const auto* v=world->source_visibility()){
            binary("visibility-records.bin",v->records.bytes);binary("visibility-records.known",v->records.known);
            binary("visibility-vectors.bin",v->vectors.bytes);binary("visibility-vectors.known",v->vectors.known);
            binary("visibility-reciprocal.bin",v->reciprocal.bytes);binary("visibility-reciprocal.known",v->reciprocal.known);
            meta<<"visibility "<<v->stamp<<' '<<v->mode<<' '<<v->far_clip<<' '<<v->range<<' '<<v->records.coordinate<<' '<<v->vectors.coordinate<<' '<<v->reciprocal.coordinate<<'\n';
            meta<<"visibility_camera_present "<<v->camera_present<<'\n';
            meta<<"visibility_candidates "<<v->candidates<<'\n';
        }
        if(const auto* overlay=world->frame_texture_resources()){
            std::vector<std::uint8_t> descriptors;for(const auto& row:overlay->descriptors)descriptors.insert(descriptors.end(),row.begin(),row.end());
            binary("texture-descriptors.bin",descriptors);meta<<"texture_descriptors "<<overlay->descriptors.size()<<'\n';
            std::ofstream faces(path/"face-textures.txt");for(std::size_t i=0;i<overlay->face_textures.size();++i){faces<<i;for(auto id:overlay->face_textures[i])faces<<' '<<id;faces<<'\n';}if(!faces)throw std::runtime_error("Render face texture export failed");
        }
        if(!meta)throw std::runtime_error("Render refusal metadata write failed");
        if(!gam.empty()){
            NativeActorUpdateOrder order;
            if(!world->snapshot_actor_update_order(order,error))return false;
            std::set<std::uint32_t> ids,scripts;
            for(const auto* list:{&order.normal,&order.special,&order.hosted})for(const auto& m:*list)ids.insert(m.record_index);
            std::ofstream actors(path/"actors.jsonl");
            for(const auto id:ids){NativeActorVmSnapshot a;
                if(!world->snapshot_actor_vm(gam,id,a,error))return false;
                actors<<"{\"record\":"<<id<<",\"slot\":"<<a.slot<<",\"script\":"<<a.entry.script_index<<",\"entry_word\":"<<a.entry.word_offset<<",\"cursor\":"<<a.state.cursor<<",\"auto_progress_slot\":"<<a.state.progress_slot_c2
                    <<",\"flags\":"<<a.state.flags<<",\"flags_a0\":"<<a.state.flags_a0<<",\"position\":["
                    <<a.state.position_q12[0]<<','<<a.state.position_q12[1]<<','<<a.state.position_q12[2]<<"],\"locals\":[";
                for(std::size_t i=0;i<a.state.local_count;++i){if(i)actors<<',';actors<<'['<<a.state.locals[i]<<','<<unsigned(a.state.local_kind[i])<<','<<a.state.local_script[i]<<']';}
                actors<<"],\"stack\":[";
                for(std::size_t i=0;i<a.state.stack_size;++i){if(i)actors<<',';actors<<'['<<a.state.stack[i]<<','<<unsigned(a.state.stack_kind[i])<<','<<a.state.stack_script[i]<<']';}
                actors<<"]}\n";
                if(scripts.insert(a.entry.script_index).second){std::ofstream f(path/("script-"+std::to_string(a.entry.script_index)+".words"),std::ios::binary);
                    for(auto w:a.script_words.words())f.write(reinterpret_cast<const char*>(&w),4);
                    if(!f)throw std::runtime_error("Current actor script export failed");}
            }
            if(!actors)throw std::runtime_error("Current actors export failed");
        }
        error.clear();return true;
    }catch(const std::exception& e){error=e.what();return false;}
}
}
