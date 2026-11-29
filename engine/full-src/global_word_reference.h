#pragma once
#include "recovered_gameplay.h"
#include <vector>
#include <cstring>
#include <limits>
namespace hp1native {
inline constexpr std::uint32_t global_word_reference_origin=0x0a;
struct GlobalWordReferenceBank {
    std::uint64_t world_generation=0;
    std::vector<std::uint32_t> indices; // Immutable interned references, no guest pointer authority.
};
struct GlobalWordReferenceResolver {
    const GlobalWordReferenceBank* bank=nullptr;
    std::uint64_t world_generation=0;
    bool index(std::int32_t token,std::uint32_t origin,std::uint32_t& out)const noexcept {
        if(!bank||!world_generation||bank->world_generation!=world_generation||
           origin!=global_word_reference_origin||token<=0||std::size_t(token)>bank->indices.size())return false;
        const auto i=bank->indices[std::size_t(token)-1];
        if(i>=hp1_native::gameplay::global_count)return false;
        out=i;return true;
    }
    static bool encode(void* user,std::int32_t token,std::uint32_t origin,std::uint32_t& raw)noexcept {
        if(!user)return false;
        std::uint32_t i=0;
        if(!static_cast<GlobalWordReferenceResolver*>(user)->index(token,origin,i))return false;
        raw=0x7c8c8u+4*i; // Persisted diagnostic only, never dereferenced by native code.
        return true;
    }
};
struct QuantumGlobalWords {
    GlobalWordReferenceBank* bank=nullptr;
    hp1_native::gameplay::Globals* globals=nullptr;
    std::uint64_t world_generation=0;
    bool ready(const hp1_native::gameplay::Globals& candidate)const noexcept {
        return bank&&globals==&candidate&&world_generation&&bank->world_generation==world_generation;
    }
    static bool reference(void* user,hp1_native::gameplay::Globals& globals,std::uint32_t index,
                          std::int32_t& token,std::uint32_t& origin) {
        if(!user)return false;
        auto& self=*static_cast<QuantumGlobalWords*>(user);
        // Original signed16 address arithmetic is unchecked; 256-word bounds are native policy.
        if(!self.ready(globals)||index>=hp1_native::gameplay::global_count)return false;
        for(std::size_t i=0;i<self.bank->indices.size();++i)if(self.bank->indices[i]==index){
            token=std::int32_t(i+1);origin=global_word_reference_origin;return true;
        }
        if(self.bank->indices.size()>=std::size_t(std::numeric_limits<std::int32_t>::max()))return false;
        self.bank->indices.push_back(index);token=std::int32_t(self.bank->indices.size());origin=global_word_reference_origin;return true;
    }
    // Original 40E0C/40E44 operate on raw 32-bit words. This service only
    // admits an issued current-world global capability backed by an integer.
    // `globals` is the caller's staged common owner, never a private copy.
    static bool add_raw(void* user,hp1_native::gameplay::Globals& globals,std::int32_t token,std::uint32_t origin,std::uint32_t amount)noexcept {
        if(!user){return false;}auto& self=*static_cast<QuantumGlobalWords*>(user);
        if(!self.ready(globals)){return false;}
        GlobalWordReferenceResolver resolver{self.bank,self.world_generation};std::uint32_t index=0;
        if(!resolver.index(token,origin,index)||globals.value_kind[index]!=hp1_native::gameplay::ValueKind::Integer){return false;}
        const auto bits=std::uint32_t(globals.values[index])+amount;
        std::memcpy(&globals.values[index],&bits,4);globals.value_origin[index]=0;return true;
    }
    // r607 item 177: 1C5 (0x40E7C) on a global word: lw; mult factor; (lo>>12)|(hi<<20); sw (signed Q12 product, raw word).
    static bool multiply_q12(void* user,hp1_native::gameplay::Globals& globals,std::int32_t token,std::uint32_t origin,std::int32_t factor)noexcept {
        if(!user){return false;}auto& self=*static_cast<QuantumGlobalWords*>(user);
        if(!self.ready(globals)){return false;}
        GlobalWordReferenceResolver resolver{self.bank,self.world_generation};std::uint32_t index=0;
        if(!resolver.index(token,origin,index)||globals.value_kind[index]!=hp1_native::gameplay::ValueKind::Integer){return false;}
        const auto product=std::uint64_t(std::int64_t(globals.values[index])*std::int64_t(factor));
        const auto bits=std::uint32_t(product>>12);
        std::memcpy(&globals.values[index],&bits,4);globals.value_origin[index]=0;return true;
    }
    static bool increment_q12(void* user,hp1_native::gameplay::Globals& globals,std::int32_t token,std::uint32_t origin)noexcept {
        if(!user){return false;}auto& self=*static_cast<QuantumGlobalWords*>(user);
        if(!self.ready(globals)){return false;}
        GlobalWordReferenceResolver resolver{self.bank,self.world_generation};std::uint32_t index=0;
        if(!resolver.index(token,origin,index)||globals.value_kind[index]!=hp1_native::gameplay::ValueKind::Integer){return false;}
        const auto bits=std::uint32_t(globals.values[index])+4096u;
        std::memcpy(&globals.values[index],&bits,sizeof(bits));globals.value_origin[index]=0;return true;
    }
    static bool subtract_q12(void* user,hp1_native::gameplay::Globals& globals,std::int32_t token,std::uint32_t origin)noexcept {
        if(!user)return false;
        auto& self=*static_cast<QuantumGlobalWords*>(user);
        if(!self.ready(globals))return false;
        GlobalWordReferenceResolver resolver{self.bank,self.world_generation};std::uint32_t index=0;
        if(!resolver.index(token,origin,index)||globals.value_kind[index]!=hp1_native::gameplay::ValueKind::Integer)return false;
        const auto bits=std::uint32_t(globals.values[index])-4096u;
        std::memcpy(&globals.values[index],&bits,4);globals.value_origin[index]=0;return true;
    }
    static bool or_word(void* user,hp1_native::gameplay::Globals& globals,std::int32_t token,
                        std::uint32_t origin,std::uint32_t mask)noexcept {
        if(!user)return false;
        auto& self=*static_cast<QuantumGlobalWords*>(user);
        if(!self.ready(globals))return false;
        GlobalWordReferenceResolver resolver{self.bank,self.world_generation};std::uint32_t index=0;
        if(!resolver.index(token,origin,index)||globals.value_kind[index]!=hp1_native::gameplay::ValueKind::Integer)return false;
        // OR on a typed reference representation is not a meaningful native integer word.
        const auto bits=std::uint32_t(globals.values[index])|mask;
        std::memcpy(&globals.values[index],&bits,sizeof(bits));globals.value_origin[index]=0;
        return true;
    }
    static bool and_word(void* user,hp1_native::gameplay::Globals& globals,std::int32_t token,std::uint32_t origin,std::uint32_t mask)noexcept {
        if(!user)return false;
        auto& self=*static_cast<QuantumGlobalWords*>(user);if(!self.ready(globals))return false;
        GlobalWordReferenceResolver resolver{self.bank,self.world_generation};std::uint32_t index=0;
        if(!resolver.index(token,origin,index)||globals.value_kind[index]!=hp1_native::gameplay::ValueKind::Integer)return false;
        const auto bits=std::uint32_t(globals.values[index])&mask;
        std::memcpy(&globals.values[index],&bits,4);globals.value_origin[index]=0;return true;
    }

};
}
