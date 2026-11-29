#pragma once
#include <cstdlib>
#include <cstring>
namespace hp1native {
// Windows runtime configuration. Research entry points retain their explicit
// switches; the player entry point selects the same restored audio path once.
// This does not alter original PS1 globals, counters, clocks or source data.
inline bool native_source_audio_player_default=false;
inline void configure_native_source_audio_player(bool enabled) noexcept {
    native_source_audio_player_default=enabled;
}
inline bool native_source_audio_enabled() noexcept {
    return native_source_audio_player_default||std::getenv("HP1_SOURCE_AUDIO_LIVE_MAIN")!=nullptr;
}
inline bool native_source_front_audio_enabled() noexcept {
    return native_source_audio_player_default||std::getenv("HP1_SOURCE_AUDIO_FRONT_MAIN")!=nullptr;
}
inline bool native_source_menu_bank_enabled() noexcept {
    const auto* value=std::getenv("HP1_SOURCE_AUDIO_MENU_BANK");
    return native_source_audio_player_default||(value&&std::strcmp(value,"1")==0);
}
}
