#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <xinput.h>
#include <array>
#include <cstring>
#include <utility>
#include "native-pad.h"
#include "user_preferences.h"
namespace hp1native {
// Host input policy, not recovered PSY-Q code. Keyboard data comes only from
// the game's existing window-proc key array. Never polls global keyboard state.
struct NativeWindowsPadBindings {
    int up='W',down='S',left='A',right='D';
    int cross=VK_SPACE,circle='C',square='X',triangle='E';
    int l1='Q',l2='Z',r1='R',r2='F',start=VK_RETURN,select=VK_TAB;
    int walk=VK_SHIFT;
    void movement(const UserPreferences& p){up=p.move_forward;down=p.move_back;left=p.move_left;right=p.move_right;}
};
struct NativeWindowsGamepad {
    bool connected=false;
    std::uint16_t buttons=0; // XINPUT_GAMEPAD_* active-high
    std::uint8_t left_trigger=0,right_trigger=0;
    std::int16_t left_x=0,left_y=0,right_x=0,right_y=0;
};
// Re-arm only after this controller reports a neutral sample. Keep its
// connection visible to the caller while suppressing actions from the old focus.
class NativeWindowsPadFocusGate {
    unsigned port_=XUSER_MAX_COUNT;
    bool armed_=false;
public:
    void reset() noexcept {
        port_=XUSER_MAX_COUNT;
        armed_=false;
    }

    NativeWindowsGamepad filter(const NativeWindowsGamepad& pad,unsigned port) noexcept {
        if(!pad.connected||port>=XUSER_MAX_COUNT){
            reset();
            return {};
        }
        if(port_!=port){
            port_=port;
            armed_=false;
        }
        if(armed_)return pad;
        const auto centered=[](std::int16_t axis,int deadzone) {
            return axis>=-deadzone&&axis<=deadzone;
        };
        armed_=!pad.buttons&&pad.left_trigger<=XINPUT_GAMEPAD_TRIGGER_THRESHOLD&&
               pad.right_trigger<=XINPUT_GAMEPAD_TRIGGER_THRESHOLD&&
               centered(pad.left_x,XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)&&
               centered(pad.left_y,XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)&&
               centered(pad.right_x,XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE)&&
               centered(pad.right_y,XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
        NativeWindowsGamepad neutral;
        neutral.connected=true;
        return neutral;
    }
};
inline std::uint8_t native_windows_stick_byte(std::int16_t axis,bool invert=false)noexcept{
    const auto v=std::int32_t(axis);
    if(!invert)return std::uint8_t(v>=0?128+(v*127+16383)/32767:128-((-v*128+16384)/32768));
    return std::uint8_t(v>=0?128-(v*128+16383)/32767:128+((-v*127+16384)/32768));
}
inline NativeRawPad native_windows_raw_pad(const std::array<bool,256>& keys,const NativeWindowsGamepad& gamepad,
    const NativeWindowsPadBindings& binding,bool gameplay_active,bool keyboard_enabled=true)noexcept{
    NativeRawPad out;out.type=keyboard_enabled?4:0;
    if(!gameplay_active)return out; // host menu/focus gate suppresses BOTH input devices
    std::uint16_t pressed=0;
    const auto key=[&](int k){return keyboard_enabled&&k>=0&&k<256&&keys[std::size_t(k)];};
    const bool walk=key(binding.walk);
    const std::pair<int,std::uint16_t> keyboard[]={
        {binding.up,0x10},{binding.down,0x40},{binding.left,0x80},{binding.right,0x20},
        {binding.cross,0x4000},{binding.circle,0x2000},{binding.square,0x8000},{binding.triangle,0x1000},
        {binding.l1,0x400},{binding.l2,0x100},{binding.r1,0x800},{binding.r2,0x200},{binding.start,8},{binding.select,1}};
    for(const auto& k:keyboard)if(key(k.first)&&(!walk||!(k.second&0xf0u)))pressed|=k.second;
    if(gamepad.connected){
        out.type=7;
        const std::pair<std::uint16_t,std::uint16_t> buttons[]={
            {XINPUT_GAMEPAD_DPAD_UP,0x10},{XINPUT_GAMEPAD_DPAD_DOWN,0x40},{XINPUT_GAMEPAD_DPAD_LEFT,0x80},{XINPUT_GAMEPAD_DPAD_RIGHT,0x20},
            {XINPUT_GAMEPAD_A,0x4000},{XINPUT_GAMEPAD_B,0x2000},{XINPUT_GAMEPAD_X,0x8000},{XINPUT_GAMEPAD_Y,0x1000},
            {XINPUT_GAMEPAD_LEFT_SHOULDER,0x400},{XINPUT_GAMEPAD_RIGHT_SHOULDER,0x800},
            {XINPUT_GAMEPAD_START,8},{XINPUT_GAMEPAD_BACK,1},{XINPUT_GAMEPAD_LEFT_THUMB,2},{XINPUT_GAMEPAD_RIGHT_THUMB,4}};
        for(const auto& b:buttons)if(gamepad.buttons&b.first)pressed|=b.second;
        if(gamepad.left_trigger>XINPUT_GAMEPAD_TRIGGER_THRESHOLD)pressed|=0x100;
        if(gamepad.right_trigger>XINPUT_GAMEPAD_TRIGGER_THRESHOLD)pressed|=0x200;
        out.left_x=native_windows_stick_byte(gamepad.left_x);out.left_y=native_windows_stick_byte(gamepad.left_y,true);
        out.right_x=native_windows_stick_byte(gamepad.right_x);out.right_y=native_windows_stick_byte(gamepad.right_y,true);
    }
    if(walk){
        const int dx=int(key(binding.right))-int(key(binding.left)),dy=int(key(binding.down))-int(key(binding.up));
        if(dx||dy){
            // A partial DualShock stick, fed through the original pad poll.
            // Normalise diagonals so the walk speed is direction-independent.
            const int extent=dx&&dy?70:99;
            out.type=7;out.left_x=std::uint8_t(128+dx*extent);out.left_y=std::uint8_t(128+dy*extent);
        }
    }
    out.buttons=std::uint16_t(~pressed);return out;
}
// Remember only the last motor command accepted by Windows. Releasing a
// previous owner is ordered before claiming a different port.
class NativeWindowsRumble {
    unsigned port_=XUSER_MAX_COUNT;
    std::array<std::uint16_t,2> motors_{};

public:
    template<class Send>
    DWORD apply(unsigned port,std::array<std::uint16_t,2> motors,Send&& send) {
        if(port>=XUSER_MAX_COUNT||motors==std::array<std::uint16_t,2>{})port=XUSER_MAX_COUNT;
        if(port_!=XUSER_MAX_COUNT&&port_!=port){
            const DWORD stopped=send(port_,0,0);
            if(stopped!=ERROR_SUCCESS&&stopped!=ERROR_DEVICE_NOT_CONNECTED)return stopped;
            port_=XUSER_MAX_COUNT;
            motors_={};
        }
        if(port==XUSER_MAX_COUNT||(port_==port&&motors_==motors))return ERROR_SUCCESS;
        const DWORD result=send(port,motors[0],motors[1]);
        if(result==ERROR_SUCCESS){
            port_=port;
            motors_=motors;
        }else if(result==ERROR_DEVICE_NOT_CONNECTED){
            port_=XUSER_MAX_COUNT;
            motors_={};
        }
        return result;
    }
};
class NativeWindowsXInput {
    using GetState=DWORD(WINAPI*)(DWORD,XINPUT_STATE*);
    using SetState=DWORD(WINAPI*)(DWORD,XINPUT_VIBRATION*);
    HMODULE module_=nullptr;GetState get_state_=nullptr;SetState set_state_=nullptr;
public:
    NativeWindowsXInput()noexcept{
        module_=LoadLibraryExW(L"xinput1_4.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(module_){const auto symbol=GetProcAddress(module_,"XInputGetState");static_assert(sizeof(symbol)==sizeof(get_state_));std::memcpy(&get_state_,&symbol,sizeof(symbol));}
        if(module_){const auto symbol=GetProcAddress(module_,"XInputSetState");static_assert(sizeof(symbol)==sizeof(set_state_));std::memcpy(&set_state_,&symbol,sizeof(symbol));}
    }
    // Native PC rumble for the original motor value (78DF8, 0..0xFF): left = low-frequency, right = high-frequency motor.
    DWORD vibrate(unsigned index,std::uint16_t left,std::uint16_t right)const noexcept{
        if(index>=XUSER_MAX_COUNT)return ERROR_BAD_ARGUMENTS;
        if(!set_state_)return ERROR_MOD_NOT_FOUND;
        XINPUT_VIBRATION value{left,right};return set_state_(index,&value);
    }
    ~NativeWindowsXInput(){if(module_)FreeLibrary(module_);}
    NativeWindowsXInput(const NativeWindowsXInput&)=delete;
    NativeWindowsXInput& operator=(const NativeWindowsXInput&)=delete;
    bool available()const noexcept{return get_state_!=nullptr;}
    // Disconnection/unavailable DLL is a real platform observation, never a
    // connected neutral controller. Caller may still use the virtual keyboard.
    DWORD read(unsigned index,NativeWindowsGamepad& out)const noexcept{
        if(index>=XUSER_MAX_COUNT)return ERROR_BAD_ARGUMENTS;
        NativeWindowsGamepad next;
        if(!get_state_){out=next;return ERROR_MOD_NOT_FOUND;}
        XINPUT_STATE raw{};const auto status=get_state_(index,&raw);
        if(status==ERROR_SUCCESS){const auto& p=raw.Gamepad;next={true,p.wButtons,p.bLeftTrigger,p.bRightTrigger,p.sThumbLX,p.sThumbLY,p.sThumbRX,p.sThumbRY};}
        out=next;return status;
    }
};
}
