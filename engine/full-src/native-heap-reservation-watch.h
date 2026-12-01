#pragma once
#include "front_end_heap.h"
namespace hp1native {
struct NativeHeapReservationSnapshot {
    bool known=false,bounded=false;
    std::uint32_t lower=0,upper=0,initial_frontier=0,peak_frontier=0;
    std::uint64_t generation=0,calls=0,allocations=0,rewinds=0;
};
// Native lifetime metadata only. Source heap words/epochs are unchanged.
// Identity-filtered observations include temporary transactional copies, even
// if a later transaction refuses. This can only conservatively enlarge peak.
// A reservation bounds possible payload writes; it never invents their bytes.
class NativeHeapReservationWatch {
    OwnedFrontEndHeap witness_;
    NativeHeapReservationSnapshot state_;
    NativeHeapReservationWatch* next_=nullptr;
    bool active_=false;
    friend struct FrontEndHeapAccess;
public:
    NativeHeapReservationWatch()=default;
    ~NativeHeapReservationWatch();
    NativeHeapReservationWatch(const NativeHeapReservationWatch&)=delete;
    NativeHeapReservationWatch& operator=(const NativeHeapReservationWatch&)=delete;
    bool begin(const OwnedFrontEndHeap&,std::string&);
    void stop();
    NativeHeapReservationSnapshot snapshot()const;
    bool untouched_above_reservations(const OwnedFrontEndHeap&,std::uint32_t address,unsigned bytes)const;
};
}
