#include "particle_templates.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>
#include <limits>

namespace hp1native {
struct ParticleTemplateAccess {
    static bool ready(const ParticleTemplateSourceProfile& p) { return p.ready_; }
};
namespace {
using O = ParticleTemplateOperation;
constexpr std::uint32_t base = 0x6B980, stride = 84;
bool fail(std::string& e, const char* message) { e = message; return false; }
template<std::size_t N> std::uint32_t get(const std::array<std::uint8_t,N>& b,
    unsigned offset, unsigned n = 4) {
    std::uint32_t value = 0;
    for (unsigned i = 0; i < n; ++i) { value |= std::uint32_t(b[offset+i]) << (8*i); }
    return value;
}
template<std::size_t N> void put(std::array<std::uint8_t,N>& b, unsigned offset,
    std::uint32_t value, unsigned n = 4) {
    for (unsigned i = 0; i < n; ++i) { b[offset+i] = std::uint8_t(value >> (8*i)); }
}
std::int32_t signed16(std::uint32_t v) {
    return (v & 0x8000) ? std::int32_t(v & 65535)-65536 : std::int32_t(v & 65535);
}
int slot(std::uint32_t address) {
    if (address < base || (address-base)%stride || (address-base)/stride >= 48) { return -1; }
    return int((address-base)/stride);
}
void record_put(ParticleTemplateRecord& record, unsigned offset, std::uint32_t v, unsigned n = 4) {
    put(record.bytes, offset, v, n);
    for (unsigned i = 0; i < n; ++i) { record.known.set(offset+i); }
}
void previous(ParticleTemplateSnapshot& s, std::uint32_t address, std::uint32_t value) {
    if (!address) { s.null_link_known = true; s.null_link_word4 = value; }
    else { record_put(s.records[std::size_t(slot(address))], 4, value); }
}
ParticleTemplateHandle handle(const ParticleTemplateSnapshot& s, int i) {
    if (i < 0) { return {}; }
    return {true, s.generation, s.records[std::size_t(i)].allocation_generation, std::uint32_t(i)};
}
bool valid(const ParticleTemplateSnapshot& s, const ParticleTemplateHandle& h) {
    return h.present && h.pool_generation == s.generation && h.slot < 48 &&
        s.records[h.slot].live && h.allocation_generation &&
        h.allocation_generation == s.records[h.slot].allocation_generation;
}
unsigned arity(O o) {
    switch (o) {
    case O::PrimaryVector: case O::PrimaryVectorRange:
    case O::Vector: case O::VectorRange: case O::ColorOffset: case O::Color:
    case O::ColorRange: case O::ColorDelta: return 3;
    case O::Texture: case O::Scale: case O::ScaleRange: case O::Scalar3A:
    case O::Lifetime: case O::LifetimeRange: case O::SignedScalar:
    case O::SignedScalarRange: case O::Count: case O::CountRange:
    case O::FlagsSet: case O::FlagsClear: case O::Half3E: case O::Spread34: case O::Spread34Range: return 1;
    case O::ResetPool: case O::ResetBuilder: case O::ClearTextures:
    case O::CopyTemplate: case O::Release: case O::Normalize:
    case O::Intern: case O::AllocateUnique: return 0;
    }
    return 99;
}
void normalize(std::array<std::uint8_t,68>& b) {
    auto flags = get(b,64);
    if (!(flags & 0x20007)) { flags |= 0x4000; }
    if (!(flags & 0x01700000)) { flags |= 0x00200000; }
    if (flags & 0x10000) { flags &= ~0x1000u; }
    put(b,64,flags);
}
void range(std::array<std::uint8_t,68>& b, unsigned at, unsigned delta,
    unsigned n, std::uint32_t value, bool sign) {
    const auto mask = n == 1 ? 255u : 65535u;
    const auto old = get(b,at,n);
    const bool below = sign ? signed16(value) < signed16(old) : (value & mask) < old;
    put(b,delta,below ? old-value : value-old,n);
    if (below) { put(b,at,value,n); }
}
} // namespace
bool prepare_particle_template_source(const std::filesystem::path& path,
    ParticleTemplateSourceProfile& out, std::string& error) {
    error.clear();
    std::ifstream file(path,std::ios::binary);
    if (!file) { return fail(error,"Original particle template executable unavailable"); }
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
    std::uint64_t h = 14695981039346656037ULL;
    for (auto b : bytes) { h = (h ^ b) * 1099511628211ULL; }
    if (bytes.size() != 0x69800 || h != 0x01AC5FBD8197D1C9ULL) {
        return fail(error,"Original Europe particle template source differs");
    }
    ParticleTemplateSourceProfile next; next.ready_ = true; out = next; return true;
}
void invalidate_particle_templates(OwnedParticleTemplates& pool) noexcept {
    auto& s = pool.state_;
    s.pool_known = s.builder_known = s.null_link_known = false;
    for (auto& record : s.records) { record.known.reset(); }
}
bool apply_particle_template_operation(const ParticleTemplateSourceProfile& profile,
    const ParticleTemplateCall& c, const std::vector<std::uint32_t>& args,
    const ParticleTemplateHandle& in, OwnedParticleTemplates& pool,
    ParticleTemplateResult& output, std::string& error) {
    error.clear();
    if (!ParticleTemplateAccess::ready(profile) || !c.observed || !c.admitted ||
        !c.sequence || c.sequence <= pool.state_.last_sequence ||
        c.source_address != std::uint32_t(c.operation) || arity(c.operation) == 99 || args.size() != arity(c.operation)) {
        return fail(error,"Particle template source/call/order/argument mismatch");
    }
    if (c.operation != O::ResetPool && (!c.owner_observed || c.owner.actor_id < 0 ||
        !c.owner.lifetime || !c.owner.source_identity)) {
        return fail(error,"Particle template actual current owner unavailable");
    }
    const bool needsPool=c.operation==O::CopyTemplate||c.operation==O::Release||c.operation==O::Intern||c.operation==O::AllocateUnique;
    if (needsPool && !pool.state_.pool_known) {
        return fail(error,"Particle template pool reset is unobserved");
    }
    if (c.operation != O::ResetPool && c.operation != O::ResetBuilder &&
        c.operation != O::CopyTemplate && c.operation != O::Release && !pool.state_.builder_known) {
        return fail(error,"Particle template shared builder bytes unknown");
    }
    if ((c.operation == O::CopyTemplate || c.operation == O::Release) && !valid(pool.state_,in)) {
        return fail(error,"Particle template handle is NULL/stale/not live");
    }
    auto s = pool.state_; ParticleTemplateResult result; result.sequence = c.sequence;
    auto& b = s.builder;
    const auto v = args.empty() ? 0u : args[0];
    switch (c.operation) {
    case O::ResetPool:
        if (s.generation == std::numeric_limits<std::uint64_t>::max()) {
            return fail(error,"Particle template generation overflow");
        }
        ++s.generation; s.pool_known = true; s.live_head = s.free_head = 0;
        for (unsigned i = 0; i < 48; ++i) {
            const auto address = base+i*stride;
            if (s.free_head) { previous(s,s.free_head,address); }
            auto& rec = s.records[i];
            record_put(rec,0,s.free_head); record_put(rec,4,0); record_put(rec,12,0,2);
            rec.live = false; rec.owner = {}; rec.allocation_generation = 0;
            s.free_head = address;
        }
        // Actual reset does not clear builder, owners, padding or payload bytes.
        break;
    case O::ResetBuilder:
        b.fill(0); b[35] = b[36] = b[37] = 128;
        put(b,46,4096,2); b[44] = 15; s.builder_known = true; break;
    case O::ClearTextures: put(b,64,get(b,64)&~7u); break;
    case O::Half3E: put(b,62,v,2); break;
    case O::Spread34: b[53]=0; b[52]=std::uint8_t(v>>12); break;
    case O::Spread34Range: {
        const unsigned start=b[52];const std::uint32_t value=v>>12;
        if ((value&0xffu)<start) { b[53]=std::uint8_t(start-value); b[52]=std::uint8_t(value); }
        else { b[53]=std::uint8_t(value-start); }
        break;
    }
    case O::CopyTemplate:
        std::copy_n(s.records[in.slot].bytes.begin()+16,68,b.begin());
        s.builder_known = true; break;
    case O::Release: {
        auto& rec = s.records[in.slot]; const auto address = base+in.slot*stride;
        if (c.clear_matching_owner && get(rec.bytes,8) == c.owner.source_identity) { record_put(rec,8,0); rec.owner = {}; }
        const auto count = std::uint16_t(get(rec.bytes,12,2)-1);
        record_put(rec,12,count,2); result.handle = in;
        if (count) { result.outcome = ParticleTemplateOutcome::Retained; break; }
        const auto next = get(rec.bytes,0), prev = get(rec.bytes,4);
        if (prev) { record_put(s.records[std::size_t(slot(prev))],0,next); }
        else { s.live_head = next; }
        if (next) { previous(s,next,prev); }
        record_put(rec,4,0); record_put(rec,0,s.free_head);
        previous(s,s.free_head,address); s.free_head = address;
        rec.live = false; result.outcome = ParticleTemplateOutcome::Released; break;
    }
    case O::Texture: {
        const auto flags = get(b,64), i = flags & 7;
        put(b,2*i,v,2); if (i < 7) { put(b,64,flags+1); } break;
    }
    case O::PrimaryVector:
        for (unsigned i = 0; i < 3; ++i) { put(b,8+2*i,args[i],2); put(b,14+2*i,0,2); }
        put(b,64,get(b,64)&~0x80000000u); break;
    case O::PrimaryVectorRange:
        for (unsigned i = 0; i < 3; ++i) { range(b,8+2*i,14+2*i,2,args[i],true); }
        put(b,64,get(b,14,2)||get(b,16,4) ? get(b,64)|0x80000000u : get(b,64)&~0x80000000u); break;
    case O::Vector:
        for (unsigned i = 0; i < 3; ++i) { put(b,20+2*i,args[i],2); put(b,26+2*i,0,2); }
        put(b,64,get(b,64)&~0x40000000u); break;
    case O::VectorRange:
        for (unsigned i = 0; i < 3; ++i) { range(b,20+2*i,26+2*i,2,args[i],true); }
        put(b,64,get(b,26,2)||get(b,28,4) ? get(b,64)|0x40000000u : get(b,64)&~0x40000000u); break;
    case O::ColorOffset:
        for (unsigned i = 0; i < 3; ++i) { b[32+i] = std::uint8_t(args[i]); }
        put(b,64,(get(b,32)&0xffffff) ? get(b,64)|0x08000000u : get(b,64)&~0x08000000u); break;
    case O::Color:
        for (unsigned i = 0; i < 3; ++i) { b[35+i] = std::uint8_t(args[i]); b[38+i] = 0; }
        put(b,64,get(b,64)&~0x20000000u); break;
    case O::ColorRange:
        for (unsigned i = 0; i < 3; ++i) { range(b,35+i,38+i,1,args[i],false); }
        put(b,64,(get(b,36)&0xffff0000)||b[40] ? get(b,64)|0x20000000u : get(b,64)&~0x20000000u); break;
    case O::ColorDelta:
        for (unsigned i = 0; i < 3; ++i) { b[41+i] = std::uint8_t(args[i]); }
        put(b,64,(get(b,40)&0xffffff00u) ? get(b,64)|0x04000000u : get(b,64)&~0x04000000u); break;
    case O::Scale: put(b,46,v,2); put(b,48,0,2); break;
    case O::ScaleRange: range(b,46,48,2,v,false); break;
    case O::Scalar3A: put(b,50,v,2); break;
    case O::Lifetime: put(b,54,v,2); put(b,56,0,2); break;
    case O::LifetimeRange: range(b,54,56,2,v,false); break;
    case O::SignedScalar: put(b,58,v,2); put(b,60,0,2); break;
    case O::SignedScalarRange: range(b,58,60,2,v,true); break;
    case O::Count: b[44] = std::uint8_t(v); b[45] = 0; break;
    case O::CountRange: range(b,44,45,1,v,false); break;
    case O::FlagsSet: put(b,64,get(b,64)|v); break;
    case O::FlagsClear: put(b,64,get(b,64)&~v); break;
    case O::Normalize: normalize(b); break;
    case O::Intern: case O::AllocateUnique: {
        normalize(b);
        if (c.operation == O::Intern) {
            for (auto at = s.live_head; at; at = get(s.records[std::size_t(slot(at))].bytes,0)) {
                const auto i = slot(at); auto& rec = s.records[std::size_t(i)];
                if (std::equal(b.begin(),b.end(),rec.bytes.begin()+16)) {
                    record_put(rec,12,get(rec.bytes,12,2)+1,2);
                    result.outcome = ParticleTemplateOutcome::Reused; result.handle = handle(s,i);
                    s.last_sequence = c.sequence; pool.state_ = s; output = result; return true;
                }
            }
        }
        if (!s.free_head) {
            result.outcome = s.live_head ? ParticleTemplateOutcome::ExhaustedExisting : ParticleTemplateOutcome::ExhaustedNull;
            result.handle = handle(s,slot(s.live_head)); break;
        }
        const auto i = slot(s.free_head); auto& rec = s.records[std::size_t(i)];
        if (rec.allocation_generation == std::numeric_limits<std::uint64_t>::max()) {
            return fail(error,"Particle template allocation generation overflow");
        }
        const auto address = s.free_head, next = get(rec.bytes,0), old_head = s.live_head;
        std::copy(b.begin(),b.end(),rec.bytes.begin()+16);
        for (unsigned j = 16; j < 84; ++j) { rec.known.set(j); }
        record_put(rec,8,c.owner.source_identity); record_put(rec,12,1,2);
        s.live_head = address; s.free_head = next; previous(s,next,0);
        record_put(rec,0,old_head); previous(s,old_head,address);
        rec.live = true; rec.owner = c.owner; ++rec.allocation_generation;
        result.outcome = ParticleTemplateOutcome::Allocated; result.handle = handle(s,i); break;
    }
    }
    s.last_sequence = c.sequence; pool.state_ = s; output = result; return true;
}
} // namespace hp1native
