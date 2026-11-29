#pragma once
#include "static_actor_prefix.h"
#include "recovered_gameplay.h"
#include <memory>
#include <vector>
namespace hp1native {
// Copy-on-write script words. Actor snapshots are copied whole for every
// transactional quantum; sharing the (immutable between ASL script stores)
// word image keeps those copies O(actors) instead of O(actors*script size).
// Value semantics are unchanged: any mutable access detaches a private copy.
class NativeScriptWords {
public:
    NativeScriptWords():words_(empty_words()){}
    NativeScriptWords(const std::vector<std::uint32_t>& w):words_(std::make_shared<std::vector<std::uint32_t>>(w)){}
    NativeScriptWords& operator=(const std::vector<std::uint32_t>& w){words_=std::make_shared<std::vector<std::uint32_t>>(w);return *this;}
    std::size_t size()const noexcept{return words_->size();}
    bool empty()const noexcept{return words_->empty();}
    const std::uint32_t* data()const noexcept{return words_->data();}
    const std::uint32_t& operator[](std::size_t i)const noexcept{return (*words_)[i];}
    std::uint32_t& operator[](std::size_t i){return detach()[i];}
    std::vector<std::uint32_t>::const_iterator begin()const noexcept{return words_->begin();}
    std::vector<std::uint32_t>::const_iterator end()const noexcept{return words_->end();}
    const std::vector<std::uint32_t>& words()const noexcept{return *words_;}
    operator const std::vector<std::uint32_t>&()const noexcept{return *words_;}
    friend bool operator==(const NativeScriptWords& a,const NativeScriptWords& b){return a.words_==b.words_||*a.words_==*b.words_;}
    friend bool operator!=(const NativeScriptWords& a,const NativeScriptWords& b){return !(a==b);}
    friend bool operator==(const NativeScriptWords& a,const std::vector<std::uint32_t>& b){return *a.words_==b;}
    friend bool operator!=(const NativeScriptWords& a,const std::vector<std::uint32_t>& b){return !(*a.words_==b);}
    friend bool operator==(const std::vector<std::uint32_t>& a,const NativeScriptWords& b){return a==*b.words_;}
    friend bool operator!=(const std::vector<std::uint32_t>& a,const NativeScriptWords& b){return !(a==*b.words_);}
private:
    static const std::shared_ptr<std::vector<std::uint32_t>>& empty_words(){static const auto e=std::make_shared<std::vector<std::uint32_t>>();return e;}
    std::vector<std::uint32_t>& detach(){
        if(words_.use_count()!=1)words_=std::make_shared<std::vector<std::uint32_t>>(*words_);
        return *words_;
    }
    std::shared_ptr<std::vector<std::uint32_t>> words_;
};
// Current typed view of the same actor allocation. Constructor snapshots start
// at revision0; the owning context persists tags and advances commit revisions.
struct NativeActorVmSnapshot {
    bool known=false;
    std::uint32_t record_index=0,slot=0;
    std::uint64_t generation=0,revision=0; // 0 is the constructor snapshot; every commit advances it.
    ActorScriptEntry entry;
    hp1_native::gameplay::ActorState state;
    NativeScriptWords script_words;
    bool special=false; // Same persistent state vector; normal-only fields unavailable for Special200.
};
bool snapshot_constructed_actor_vm(const WordArenaProfile&,const CastleHubLevelRecords&,
    std::uint32_t,const OwnedActorPoolBootstrap&,const OwnedWordArena&,
    const StaticActorPrefixSnapshot&,NativeActorVmSnapshot&,std::string&);
}
