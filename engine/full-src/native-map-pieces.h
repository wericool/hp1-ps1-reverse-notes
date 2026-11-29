#pragma once
#include "level_records.h"
#include "terrain_collision.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>
namespace hp1native {
// ASL 0x10F (source 0x3F2B8): per-map "other piece records" (map+0x50, other_piece_records of 24 bytes each) bind a map cell (+0 = cell X,
// +8 = cell Z) to a slot of the piece-model-index array (+0x14, byte offset) and the model index to put there (+0xC); +4 is the piece level
// (Y>>12) of the pieces whose entry in the piece table map+0x54 is exchanged with the record's alternate entry [pieces + record].
// The original loader (0x18C78 for records, 0x18E64..0x18EA4 for the table) lays them out right after the actors (flags 0x800000 skips the
// 64-byte-per-piece block, 0x200000 clear skips the list section), followed by [count][count*32] and the (pieces+records)*4 table when
// dpsx_flags has 0x8000 and 0x10000000 (otherwise pieces*4). Any other flag combination refuses: nothing is guessed.
struct NativeMapPieceRecord{std::uint32_t cell_x=0,level=0,cell_z=0,new_model=0,field10=0,pointer_offset=0;};
struct NativeMapPieceData{
    bool ready=false;std::uint32_t columns=0,rows=0,pieces=0,dpsx_flags=0;
    std::vector<NativeMapPieceRecord> records;
    std::vector<std::uint32_t> grid;                    // raw byte offsets into links, 0xFFFFFFFF = empty
    std::vector<std::array<std::uint32_t,2>> links;     // [piece index][next byte offset or 0xFFFFFFFF]
    std::vector<std::int32_t> piece_levels;             // piece position word +0xC (Y q12)
    bool table_present=false;
};
struct NativeMapPieceState{
    std::vector<std::uint32_t> models;  // piece_model_indices (map+0x4C), pending original values
    std::vector<std::uint32_t> table;   // map+0x54, pieces + records entries
    std::vector<std::uint32_t> table_origin; // r607 item 184: which loaded entry each table slot holds now (identity at load; swapped with table)
    std::uint64_t swaps=0,stores=0;
};
inline bool build_native_map_piece_state(const CastleHubLevelRecords& level,NativeMapPieceData& data,NativeMapPieceState& state,std::string& error){
    const auto fail=[&](const char* why){error=why;return false;};
    const auto& b=level.dpsx;
    const auto u32=[&](std::size_t at,std::uint32_t& out){if(at>b.size()||b.size()-at<4)return false;out=std::uint32_t(b[at])|(std::uint32_t(b[at+1])<<8)|(std::uint32_t(b[at+2])<<16)|(std::uint32_t(b[at+3])<<24);return true;};
    NativeMapPieceData next;NativeMapPieceState st;
    next.columns=level.map_columns;next.rows=level.map_rows;next.pieces=level.pieces;next.dpsx_flags=level.dpsx_flags;
    if(level.actors.empty()||!next.pieces||!next.columns||!next.rows)return fail("Map piece data needs the parsed map");
    const auto flags=level.dpsx_flags;
    if(!(flags&0x800000u)||(flags&0x200000u)||!(flags&0x1000u))return fail("Map piece layout flags not recovered (0x800000/0x200000/0x1000)");
    // grid, links, positions (same offsets as the structural parser)
    std::size_t p=level.map_offset+152;
    const auto cells=std::size_t(level.map_columns)*level.map_rows;
    next.grid.resize(cells);for(std::size_t i=0;i<cells;++i){if(!u32(p+4*i,next.grid[i]))return fail("Map grid truncated");}
    p+=cells*4;
    next.links.resize(next.pieces);for(std::size_t i=0;i<next.pieces;++i){if(!u32(p+8*i,next.links[i][0])||!u32(p+8*i+4,next.links[i][1]))return fail("Map links truncated");}
    p+=std::size_t(next.pieces)*8+256;
    std::uint32_t zones=0;if(!u32(p,zones))return fail("Map zone count truncated");
    p+=4+4*std::size_t(zones);
    if(p+4>b.size())return fail("Map section truncated");
    if(b[p]=='f'&&b[p+1]=='v'&&b[p+2]=='w'&&b[p+3]==0)p+=4+cells*2;
    next.piece_levels.resize(next.pieces);
    for(std::size_t i=0;i<next.pieces;++i){std::uint32_t v=0;if(!u32(p+24*i+0xc,v))return fail("Map piece positions truncated");next.piece_levels[i]=std::int32_t(v);}
    p+=std::size_t(next.pieces)*24;
    st.models.resize(next.pieces);for(std::size_t i=0;i<next.pieces;++i){if(!u32(p+4*i,st.models[i]))return fail("Map piece model indices truncated");}
    // after the actors: records, [count][count*32], table
    std::size_t q=level.actors.back().offset+64;
    const auto others=std::size_t(level.other_piece_records);
    if(flags&0x10000u){
        for(std::size_t r=0;r<others;++r){NativeMapPieceRecord rec;std::uint32_t f[6]{};for(unsigned k=0;k<6;++k)if(!u32(q+24*r+4*k,f[k]))return fail("Map piece records truncated");
            rec.cell_x=f[0];rec.level=f[1];rec.cell_z=f[2];rec.new_model=f[3];rec.field10=f[4];rec.pointer_offset=f[5];
            if((rec.pointer_offset&3)||rec.pointer_offset/4>=next.pieces)return fail("Map piece record pointer outside piece model indices");
            next.records.push_back(rec);}
        q+=24*others;
    }else if(others){return fail("Map piece records present without the 0x10000 layout flag");}
    std::uint32_t listed=0;if(!u32(q,listed))return fail("Map list count truncated");
    q+=4+32*std::size_t(listed);
    if(flags&0x8000u){
        const auto entries=std::size_t(next.pieces)+((flags&0x10000000u)?others:0);
        st.table.resize(entries);for(std::size_t i=0;i<entries;++i){if(!u32(q+4*i,st.table[i]))return fail("Map piece table truncated");}
        next.table_present=true;
        st.table_origin.resize(entries);for(std::size_t i=0;i<entries;++i)st.table_origin[i]=std::uint32_t(i);
    }
    next.ready=true;data=std::move(next);state=std::move(st);error.clear();return true;
}
// Exact 0x3F2B8 (0x10F, record value +0xC) / 0x3F134 (0x10E, record value +0x10) loop for the actor's cell (x>>12, z>>12).
// Returns false (state untouched) for anything the original would read outside the map.
inline bool apply_native_map_piece_swap(const NativeMapPieceData& data,NativeMapPieceState& state,std::int32_t x,std::int32_t z,std::string& error,bool use_field10=false){
    const auto fail=[&](const char* why){error=why;return false;};
    if(!data.ready||state.models.size()!=data.pieces)return fail("Map piece state unavailable");
    const auto sra12=[](std::int32_t v){return v>=0?std::int32_t(std::uint32_t(v)>>12):~std::int32_t(~std::uint32_t(v)>>12);};
    const auto cx=std::uint32_t(sra12(x)),cz=std::uint32_t(sra12(z));
    auto next=state;
    for(std::size_t r=0;r<data.records.size();++r){
        const auto& rec=data.records[r];
        if(rec.cell_x!=cx||rec.cell_z!=cz)continue;
        const auto slot=rec.pointer_offset/4;
        if(slot>=next.models.size())return fail("Map piece record slot outside the model index array");
        const auto wanted=use_field10?rec.field10:rec.new_model;
        if(next.models[slot]!=wanted&&(data.dpsx_flags&0x10000000u)){
            if(cx>=data.columns||cz>=data.rows)return fail("Map piece swap cell outside the grid");
            auto link=data.grid[std::size_t(data.columns)*cz+cx];
            for(unsigned guard=0;link!=0xffffffffu;++guard){
                if(guard>data.pieces||(link&7)||link/8>=data.pieces)return fail("Map piece cell list is malformed");
                const auto& node=data.links[link/8];
                if(node[0]>=data.pieces)return fail("Map piece list node outside the piece table");
                if(sra12(data.piece_levels[node[0]])==std::int32_t(rec.level)&&data.table_present){
                    const auto other=std::size_t(data.pieces)+r;
                    if(other>=next.table.size()||node[0]>=next.table.size())return fail("Map piece swap table entry outside the table");
                    std::swap(next.table[node[0]],next.table[other]);++next.swaps;
                    if(next.table_origin.size()==next.table.size())std::swap(next.table_origin[node[0]],next.table_origin[other]); // item 184
                }
                link=node[1];
            }
        }
        next.models[slot]=wanted;++next.stores;
    }
    state=std::move(next);error.clear();return true;
}
// r607 item 114: the original collision walks read the piece model of every map piece from the SAME piece-model-index array
// (map+0x4C) that 0x10F / 0x10E store into, so a swap changes the collision at once. TerrainCollision copies that array at
// scene load (TerrainCollisionPiece::model); this re-applies the live array after an ASL swap. With apply=false it only checks
// (arrays of equal size, every stored index names a collision model); a refusal leaves the terrain untouched.
inline bool sync_native_terrain_piece_models(const NativeMapPieceState& state,TerrainCollision& terrain,std::string& error,bool apply=true){
    if(state.models.size()!=terrain.pieces.size()){error="Map piece model array differs from the terrain pieces";return false;}
    for(const auto model:state.models)if(model>=terrain.models.size()){error="Map piece model index names no collision model";return false;}
    if(apply)for(std::size_t i=0;i<state.models.size();++i)terrain.pieces[i].model=state.models[i];
    error.clear();return true;
}
}
