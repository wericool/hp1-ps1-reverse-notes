#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <array>
#include "native_menu.h"
#include "native_menu_view.h"
#include "user_preferences.h"
namespace hp1native {
struct NativeWindowInputState {
    bool stop=false,focused=false;
    bool gamepad_rearm_requested=true;
    bool toggle_fullscreen=false;   // r607 item 91: Alt+Enter (the PC's windowed <-> borderless switch, never the game's Start)
    std::array<bool,256> keys{};
    // A Windows tap may begin and end between two original 30 Hz pad polls.
    // Retain its down edge until one game poll; held keys remain level-triggered.
    std::array<bool,256> pending_keys{};
    void clear_keys() noexcept {keys.fill(false);pending_keys.fill(false);}
    std::array<bool,256> consume_keys() noexcept {
        auto sampled=keys;
        for(std::size_t i=0;i<sampled.size();++i)sampled[i]=sampled[i]||pending_keys[i];
        pending_keys.fill(false);return sampled;
    }
    NativeMenu* menu=nullptr;NativeMenuView* view=nullptr;UserPreferences* preferences=nullptr;
};
inline LRESULT CALLBACK native_window_input_proc(HWND window,UINT message,WPARAM w,LPARAM l){
    auto* state=reinterpret_cast<NativeWindowInputState*>(GetWindowLongPtrW(window,GWLP_USERDATA));
    if(message==WM_NCCREATE){state=static_cast<NativeWindowInputState*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(state));}
    if(!state)return DefWindowProcW(window,message,w,l);
    switch(message){
    case WM_CLOSE:state->stop=true;return 0;
    case WM_DESTROY:state->stop=true;PostQuitMessage(0);return 0;
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
        state->focused=message==WM_SETFOCUS;
        state->clear_keys();
        state->toggle_fullscreen=false;
        state->gamepad_rearm_requested=true;
        return 0;
    case WM_CANCELMODE:
        state->clear_keys();
        state->toggle_fullscreen=false;
        state->gamepad_rearm_requested=true;
        return DefWindowProcW(window,message,w,l);
    case WM_KEYDOWN:case WM_SYSKEYDOWN:
        if(message==WM_SYSKEYDOWN&&w==VK_F4)return DefWindowProcW(window,message,w,l);
        if(message==WM_SYSKEYDOWN&&w==VK_RETURN&&(l&(1ll<<29))){
            if(state->focused&&!(l&(1ll<<30)))state->toggle_fullscreen=true;
            return 0;
        }
        if(state->menu->active()){if(!(l&(1ll<<30)))state->menu->key(int(w));state->clear_keys();return 0;}
        // After a focus or cancellation reset, a queued repeat must not
        // reintroduce a hold from the previous focus interval.
        if(!state->focused||(l&(1ll<<30)))return 0;
        if(w==WPARAM(state->preferences->pause)){state->menu->open_pause(*state->preferences);state->clear_keys();return 0;}
        if(w<256){state->keys[w]=true;state->pending_keys[w]=true;}return 0;
    case WM_KEYUP:case WM_SYSKEYUP:if(w<256)state->keys[w]=false;return 0;
    case WM_MOUSEMOVE:case WM_LBUTTONDOWN:
        if(state->menu->active()){const auto row=state->view->hit_test(short(LOWORD(l)),short(HIWORD(l)));if(message==WM_LBUTTONDOWN)state->menu->activate(row);else state->menu->hover(row);return 0;}
        break;
    default:break;
    }
    return DefWindowProcW(window,message,w,l);
}

// A minimized window can still expose a nonempty client rectangle.
inline bool native_window_client_surface(HWND window,bool minimized,RECT& client) noexcept {
    client={};
    if(minimized||!GetClientRect(window,&client))return false;
    return client.right>0&&client.bottom>0;
}

// Ordinary Win32 host gate shared by Main and window integration checks.
// Neutral headless smoke has its own explicit bypass at its caller.
inline bool native_window_gameplay_ready(const NativeWindowInputState& input,bool session,bool blocked,bool minimized)noexcept{
    return !input.stop&&session&&!blocked&&input.focused&&input.menu&&!input.menu->active()&&!minimized;
}
// The title smoke uses its own hidden window and intentionally drives the
// front end without desktop focus. The visible front end uses the host gate.
inline bool native_window_front_end_ready(const NativeWindowInputState& input,bool session,
    bool surface_ready,bool minimized,bool title_smoke)noexcept{
    if(!surface_ready)return false;
    if(title_smoke)return !input.stop&&session&&input.menu&&!input.menu->active()&&!minimized;
    return native_window_gameplay_ready(input,session,false,minimized);
}
} // namespace hp1native
