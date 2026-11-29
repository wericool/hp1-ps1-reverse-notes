#pragma once
namespace hp1native {
class OwnedFrontEndHeap;
// Comparison only; does not reveal or mint a heap identity.
bool shares_front_end_heap_identity(const OwnedFrontEndHeap&,const OwnedFrontEndHeap&) noexcept;
}
