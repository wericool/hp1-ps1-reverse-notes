#pragma once
#include <algorithm>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace hp1native {
// Stage the only new evidence item before publishing world changes. The full
// immutable history is retained, without copying it for every actor quantum.
// After this returns, append the staged value by noexcept move without any
// intervening history append: capacity for that publication is already owned.
template<class T>
T stage_history_append(std::vector<T>& history,const T& value){
    static_assert(std::is_nothrow_move_constructible<T>::value,
                  "History publication must not allocate or throw");
    T staged(value); // A failed evidence copy leaves the live history unchanged.
    if(history.size()==history.capacity()){
        if(history.size()==history.max_size())throw std::length_error("Actor evidence history full");
        const auto growth=std::min(std::max(history.size(),std::size_t(1)),history.max_size()-history.size());
        history.reserve(history.size()+growth);
    }
    return staged;
}
}
