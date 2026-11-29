#include "door_program_site.h"
#include "actor4_door_startup.h"
#include <cstring>
namespace hp1native { namespace {
// ---------------------------------------------------------------------------
// The SHARED door child program, measured over all 21 Door-carrying maps:
// 5870 of its 5888 bytes are identical in every one of them (the 18 that differ
// are the map's own operands).  These are the windows the six door_* modules
// read; they are pinned EXACTLY, and a map whose own child program does not
// carry them refuses BY NAME instead of being driven with invented bytes.
// Extracted with analysis/native/door-family-r71/gen_child_table.cpp from a
// map's own child record, never from a host address.
// ---------------------------------------------------------------------------
inline constexpr std::uint32_t door_child_head_words[64]={
0x00000020u,0x0000F000u,0xFFFFFFDEu,0x00000004u,0x00000000u,0xFFFFFFDFu,0x00000008u,0x0000A000u,
0xFFFFFE1Cu,0x00000008u,0x004B0000u,0xFFFFFE33u,0x00000008u,0x004B1000u,0xFFFFFE32u,0x00000008u,
0x004BA000u,0xFFFFFE31u,0x00000008u,0x00002000u,0xFFFFFE35u,0x00000008u,0x004BB000u,0xFFFFFE40u,
0x00000008u,0x004BC000u,0xFFFFFE44u,0x00000008u,0x00001000u,0xFFFFFE47u,0x00000040u,0x00003000u,
0xFFFFFFA6u,0x00000040u,0x00004000u,0xFFFFFFB1u,0x00000040u,0x00001000u,0xFFFFFAACu,0x00000040u,
0x00002000u,0xFFFFFAC0u,0x4F525245u,0x4E203A52u,0x6F64206Fu,0x6120726Fu,0x65642074u,0x6E697473u,
0x6F697461u,0x5057206Eu,0x43200021u,0x6E696D6Fu,0x68742067u,0x67756F72u,0x6F642068u,0x4500726Fu,
0x524F5252u,0x6F44203Au,0x6E20726Fu,0x65626D75u,0x20002072u,0x64657375u,0x726F6D20u,0x68742065u,
};
inline constexpr std::uint32_t door_child_site_words[12][2]={
{0x1010,0x000000C0u}, // 1010
{0x1014,0x00300007u}, // 1014
{0x1030,0x000000C0u}, // 1030
{0x1050,0x000000C0u}, // 1050
{0x1590,0x000000CFu}, // 1590
{0x168C,0xFB3D0011u}, // 168C
{0x1694,0x00000137u}, // 1694
{0x169C,0x00000170u}, // 169C
{0x16A0,0x00000044u}, // 16A0
{0x16A8,0x00000044u}, // 16A8
{0x16F0,0xFEDA0011u}, // 16F0
{0x16F8,0xFFFD002Bu}, // 16F8
};
inline constexpr std::uint32_t door_child_trigger_words[14][3]={
{0xCu,0xFFFFFA85u,0x00000000u},
{0xCu,0xFFFFFA85u,0x00000001u},
{0xCu,0xFFFFFA85u,0x00000002u},
{0xCu,0xFFFFFA85u,0x00000003u},
{0xCu,0xFFFFFA85u,0x00000004u},
{0xCu,0xFFFFFA85u,0x00000005u},
{0xCu,0xFFFFFA85u,0x00000006u},
{0xCu,0xFFFFFA85u,0x00000007u},
{0xCu,0xFFFFFA85u,0x00000008u},
{0xCu,0xFFFFFA85u,0x00000009u},
{0xCu,0xFFFFFA85u,0x0000000Au},
{0xCu,0xFFFFFA85u,0x0000000Bu},
{0xCu,0xFFFFFA85u,0x0000000Cu},
{0xCu,0xFFFFFA85u,0x0000000Du},
};
std::uint32_t rd32(const std::uint8_t* p) {
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|
        (std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
bool words_at(const std::vector<std::uint8_t>& dpsx,std::uint64_t base,
    std::uint32_t byte_offset,const std::uint32_t* words,std::size_t count) {
    if(base>dpsx.size())return false;
    if(std::uint64_t(byte_offset)+count*4>dpsx.size()-base)return false;
    for(std::size_t i=0;i<count;++i)
        if(rd32(dpsx.data()+base+byte_offset+4*i)!=words[i])return false;
    return true;
}
bool child_shape(const CastleHubLevelRecords& l,std::uint32_t child_script,
    std::uint32_t payload,std::uint32_t payload_size) {
    if(child_script>=l.scripts.size())return false;
    const auto& script=l.scripts[child_script];
    if(script.payload.offset!=payload||script.payload.size!=payload_size||
        payload>l.dpsx.size()||payload_size>l.dpsx.size()-payload||
        payload_size%4||script.words.size()!=payload_size/4)return false;
    for(std::size_t i=0;i<script.words.size();++i)
        if(script.words[i]!=rd32(l.dpsx.data()+payload+i*4))return false;
    // Every pinned window must belong to this record, not a neighbouring script.
    if(payload_size<sizeof(door_child_head_words))return false;
    for(const auto& s:door_child_site_words)
        if(std::uint64_t(s[0])+4>payload_size)return false;
    if(std::uint64_t(DoorProgramSite::child_trigger_table_byte)+
        DoorProgramSite::child_trigger_count*12>payload_size)return false;
    // The entire startup/first-yield instruction span is common code, not
    // per-map data: all 21 Door banks carry the same [1590,1700) bytes.
    // Pin the branch instructions as well as their endpoints before executing
    // the bounded native translation (door_startup_span_pins.json).
    constexpr std::uint32_t startup_begin=0x1590,startup_end=0x1700;
    if(payload_size<startup_end)return false;
    std::uint64_t startup_hash=14695981039346656037ULL;
    for(std::uint32_t i=startup_begin;i<startup_end;++i)
        startup_hash=(startup_hash^l.dpsx[payload+i])*1099511628211ULL;
    if(startup_hash!=0x00DCED7BA7AA1EFCULL)return false;
    if(!words_at(l.dpsx,payload,0,door_child_head_words,
            sizeof(door_child_head_words)/sizeof(door_child_head_words[0])))return false;
    for(const auto& s:door_child_site_words)
        if(!words_at(l.dpsx,payload,s[0],&s[1],1))return false;
    for(std::size_t i=0;i<14;++i)
        if(!words_at(l.dpsx,payload,
            DoorProgramSite::child_trigger_table_byte+std::uint32_t(i)*12,
            door_child_trigger_words[i],3))return false;
    return true;
}
} // namespace
const char* door_program_site_status_name(DoorProgramSiteStatus s) {
    switch(s) {
    case DoorProgramSiteStatus::Present:return "Door program site present";
    case DoorProgramSiteStatus::BankAbsent:return "Door bank absent from this map";
    case DoorProgramSiteStatus::BankAmbiguous:return "Door bank ambiguous in this map";
    case DoorProgramSiteStatus::BankShapeDiffers:return "Door bank program shape differs";
    case DoorProgramSiteStatus::BankOperandAbsent:return "Door bank operand is typed absent";
    case DoorProgramSiteStatus::CarrierShapeDiffers:return "Door carrier record shape differs";
    case DoorProgramSiteStatus::ChildEntryUnresolved:return "Door child entry unresolved";
    case DoorProgramSiteStatus::ChildProgramShapeDiffers:return "Door child program shape differs";
    }
    return "Door program site unavailable";
}
DoorProgramSiteStatus discover_door_program_site(const CastleHubLevelRecords& l,
    DoorProgramSite& out,std::string& reason) {
    reason.clear();
    Actor4DoorBankSite bank;std::string bank_reason;
    const auto status=resolve_actor4_door_bank(l,bank,bank_reason);
    if(status!=Actor4DoorBankStatus::Present) {
        switch(status) {
        case Actor4DoorBankStatus::BankAbsent:
            reason=door_program_site_status_name(DoorProgramSiteStatus::BankAbsent);
            return DoorProgramSiteStatus::BankAbsent;
        case Actor4DoorBankStatus::BankAmbiguous:
            reason=door_program_site_status_name(DoorProgramSiteStatus::BankAmbiguous);
            return DoorProgramSiteStatus::BankAmbiguous;
        default:
            reason=bank_reason.empty()?door_program_site_status_name(
                DoorProgramSiteStatus::BankShapeDiffers):bank_reason;
            return DoorProgramSiteStatus::BankShapeDiffers;
        }
    }
    // The three resource operands and the child-entry operand are 0xB1 DPSX ids
    // the map's own bytes carry.  A zero operand is a TYPED ABSENCE (r57d: 0xB1
    // has no zero branch, so 0 is base+0, which names no record in any of the 59
    // maps); it is named, never substituted.
    for(std::size_t i=0;i<bank.resource_dpsx.size();++i)
        if(bank.resource_dpsx[i]==0) {
            reason=door_program_site_status_name(DoorProgramSiteStatus::BankOperandAbsent);
            return DoorProgramSiteStatus::BankOperandAbsent;
        }
    if(bank.child_entry_dpsx==0) {
        reason=door_program_site_status_name(DoorProgramSiteStatus::BankOperandAbsent);
        return DoorProgramSiteStatus::BankOperandAbsent;
    }
    if(bank.carrier_count==0||bank.carrier_actor>=l.actors.size()) {
        reason=door_program_site_status_name(DoorProgramSiteStatus::CarrierShapeDiffers);
        return DoorProgramSiteStatus::CarrierShapeDiffers;
    }
    if(bank.child_script>=l.scripts.size()) {
        reason=door_program_site_status_name(DoorProgramSiteStatus::ChildEntryUnresolved);
        return DoorProgramSiteStatus::ChildEntryUnresolved;
    }
    // The child record's own payload offset plus the shared program's entry byte
    // MUST be the dpsx offset the bank's operand named.  That is the one relation
    // tying bank to child, and it holds in all 21 maps.
    if(bank.child_word!=DoorProgramSite::child_entry_byte/4||
        bank.child_script>=l.scripts.size()||
        l.scripts[bank.child_script].payload.offset+DoorProgramSite::child_entry_byte!=bank.child_entry_dpsx) {
        reason=door_program_site_status_name(DoorProgramSiteStatus::ChildEntryUnresolved);
        return DoorProgramSiteStatus::ChildEntryUnresolved;
    }
    const auto& child=l.scripts[bank.child_script];
    if(!child_shape(l,bank.child_script,child.payload.offset,child.payload.size)) {
        reason=door_program_site_status_name(DoorProgramSiteStatus::ChildProgramShapeDiffers);
        return DoorProgramSiteStatus::ChildProgramShapeDiffers;
    }
    DoorProgramSite site;
    site.bank_script=bank.bank_script;
    site.bank_payload=bank.bank_payload;
    site.carrier_actor=bank.carrier_actor;
    site.carrier_count=bank.carrier_count;
    site.carrier_parameters=bank.carrier_parameters;
    site.resource_dpsx=bank.resource_dpsx;
    site.child_entry_dpsx=bank.child_entry_dpsx;
    site.child_script=bank.child_script;
    site.child_word=bank.child_word;
    site.child_payload=child.payload.offset;
    site.child_payload_size=child.payload.size;
    out=site;
    return DoorProgramSiteStatus::Present;
}
bool door_child_program_shape_matches(const CastleHubLevelRecords& l,
    const DoorProgramSite& site,std::string& reason) {
    reason.clear();
    if(site.child_script>=l.scripts.size()) {
        reason=door_program_site_status_name(DoorProgramSiteStatus::ChildEntryUnresolved);
        return false;
    }
    if(!child_shape(l,site.child_script,site.child_payload,site.child_payload_size)) {
        reason=door_program_site_status_name(DoorProgramSiteStatus::ChildProgramShapeDiffers);
        return false;
    }
    return true;
}
// ---------------------------------------------------------------------------
// r72: the ORIGINAL ASL 0x0C register_trigger handler (EURO1.GAM 0x3B8B4),
// applied to the MAP'S OWN child record.  The three constants this function
// compares against are the original's own encoding, not a map's data:
//   0x0C      the register_trigger opcode (dispatch 0x6B82C -> 0x3B8B4; also
//             recovered_gameplay.cpp's operation table entry {0x0C,2,0x3B8B4}),
//   0x40/0x10/8 the three type cases the handler itself singles out at
//             0x3B958/0x3B988/0x3B9F4,
//   16 and 4  the handler's own \$s0 = slot<<4 (actor+0xA8, 16-byte slots) and
//             word->byte shifts (sll 2 at 0x3B8E8/0x3B924).
// Everything else -- the operand words, the record triple, the displacement and
// the child payload base -- is read from THIS map's bytes.
bool derive_door_child_triggers(const CastleHubLevelRecords& l,
    const DoorProgramSite& site,
    std::array<DoorChildTrigger, DoorProgramSite::child_trigger_count>& out,
    std::string& reason) {
    reason.clear();
    if(site.child_script>=l.scripts.size()) {
        reason="Door child trigger script unresolved";
        return false;
    }
    if(!child_shape(l,site.child_script,site.child_payload,site.child_payload_size)) {
        reason="Door child trigger script ownership/shape differs";
        return false;
    }
    if(site.child_payload>l.dpsx.size()||
        site.child_payload_size>l.dpsx.size()-site.child_payload||
        site.child_payload_size<DoorProgramSite::child_trigger_table_byte+
            DoorProgramSite::child_trigger_count*12) {
        reason="Door child trigger record is truncated";
        return false;
    }
    const auto* base=l.dpsx.data()+site.child_payload;
    const std::uint64_t words=site.child_payload_size/4;
    const auto word=[&](std::int64_t wi) {
        const auto* q=base+wi*4;
        return std::uint32_t(q[0])|(std::uint32_t(q[1])<<8)|
            (std::uint32_t(q[2])<<16)|(std::uint32_t(q[3])<<24);
    };
    const auto in_range=[&](std::int64_t wi) {
        return wi>=0&&static_cast<std::uint64_t>(wi)+3<=words;
    };
    std::array<DoorChildTrigger,DoorProgramSite::child_trigger_count> next{};
    for(std::uint32_t slot=0;slot<DoorProgramSite::child_trigger_count;++slot) {
        const std::uint32_t create_word=
            DoorProgramSite::child_trigger_table_byte/4+slot*3;
        if(word(create_word)!=0x0Cu) {
            reason="Door child trigger record is not the 0x0C register-trigger word";
            return false;
        }
        const std::int32_t operand1=static_cast<std::int32_t>(word(create_word+1));
        const std::uint32_t operand2=word(create_word+2);
        if(operand2!=slot) {
            reason="Door child trigger record names a different slot than its own";
            return false;
        }
        // 0x3B8EC uses v0, the SECOND operand address (P+2).
        // The stored pc has advanced to P+3, but v0 has not.
        const std::int64_t table_base=static_cast<std::int64_t>(create_word)+2;
        const std::int64_t record=table_base+operand1;
        if(!in_range(record)) {
            reason="Door child trigger record target is outside the child record";
            return false;
        }
        DoorChildTrigger t;
        t.slot=slot;
        t.create_word=create_word;
        t.type=word(record);
        t.value=word(record+1);
        t.displacement=static_cast<std::int32_t>(word(record+2));
        // 0x3B91C..0x3B930: slot[2] = pc + record[2]*4 - 4 == table_base +
        // record[2]*4 (the -4 cancels the second operand's own advance).
        const std::int64_t callback_word=table_base+t.displacement;
        if(callback_word<0||
            static_cast<std::uint64_t>(callback_word)>=
                static_cast<std::uint64_t>(site.child_payload_size)/4) {
            reason="Door child trigger callback is outside the child record";
            return false;
        }
        t.callback_word=static_cast<std::uint32_t>(callback_word);
        t.callback_byte=t.callback_word*4;
        t.callback_dpsx=site.child_payload+t.callback_byte;
        // 0x3B94C..0x3B9E4 and 0x3B9E8..0x3BA14, in the handler's own order:
        // slot[3] = record[1] first, then the type cases rewrite slot[1].
        t.argument=t.value;
        t.pending=t.value;
        if(t.type==0x40u)t.argument=(t.value-1u)>>12;
        else if(t.type==8u)t.pending=0;
        else if(t.type==0x10u) {
            // 0x3B998..0x3B9E4 draws random()%90+2.  The port must not invent a
            // draw for a map whose program this port has not run, so a 0x10
            // record refuses BY NAME.  (No Door-carrying map has one: all 21
            // carry exactly the same 14-type table, measured.)
            reason="Door child trigger type needs the original runtime random draw";
            return false;
        }
        next[slot]=t;
    }
    out=next;
    return true;
}
} // namespace hp1native
