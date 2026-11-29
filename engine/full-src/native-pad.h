#pragma once
#include "native-distance12c.h"
#include "source_angles.h"
#include <cstdint>
namespace hp1native {
// Windows replacement for the PSY-Q pad receive buffer (original entry +6 = 16 button bits ACTIVE LOW, +8/+9 right stick x/y,
// +0xA/+0xB left stick x/y, bytes 0..255, centre 128). type: PSY-Q ids 4 = digital, 7 = analog (DualShock); 0 = not connected.
// Platform input (keyboard/gamepad) fills it; nothing here is recovered game state.
struct NativeRawPad {
    std::uint8_t type=0;
    std::uint16_t buttons=0xFFFF;
    std::uint8_t right_x=128,right_y=128,left_x=128,left_y=128;
};
// gp+0x254.. stick calibration after the 0x12E44 range check fails (its reset branch): centre 128, max 255, min 0 for both sticks.
// Live recalibration (the original tracks the extremes it sees) is not ported; Windows axes are normalised to this range.
struct NativePadCalibration {
    std::int32_t centre_x=128,centre_y=128,max_x=255,max_y=255,min_x=0,min_y=0;
};
struct NativePadContext {
    std::uint16_t camera_yaw=0;   // 0x7898E: camera actor yaw >> 12 (written by the 0x240D4 listener function)
    bool root_present=false;      // *0x78A1C != NULL
    std::int32_t root_yaw_word=0; // root actor +0x28
    bool root_yaw_known=true;    // explicit caller observation; needed only when source enters relative-direction branch
    std::int16_t previous_angle=0; // actual previous17E0 half; disconnected poll/12D74 does not write it
    NativePadCalibration calibration;
};
// Original gp+0x1794.. words produced by the pad poll 0x131CC..0x13A1C for port 0 (playback of recorded input, gp+0x1838, is NOT ported).
struct NativePadWords {
    bool connected=false;
    std::uint32_t held=0;          // gp+0x1818 (0x78E10)
    std::uint32_t direction=0;     // gp+0x1798
    std::int32_t axis_x=0,axis_y=0;// gp+0x17FC / gp+0x17F8 (Q6 scaled, 0 when the stick is inside the dead zone)
    std::uint32_t magnitude=0;     // gp+0x17B8 (0x78DB0)
    std::int32_t angle=0;          // gp+0x17E0 (0x78DD8)
    std::uint32_t kind=0;          // gp+0x17EC (0 none, 2 digital, 3 analog)
    std::uint16_t camera_yaw=0;    // gp+0x1794 (0x78D8C)
};
inline bool native_pad_poll(const NativeDistance12CProfile& sqrt_profile,const SourceAngleTable& angles,const NativeRawPad& pad,
    const NativePadContext& context,NativePadWords& out,std::string& error){
    error.clear();NativePadWords words;words.camera_yaw=context.camera_yaw;words.angle=context.previous_angle;
    if(pad.type==0){out=words;return true;} // source clears axes/magnitude/held, retains previous17E0
    if(pad.type!=4&&pad.type!=7){error="Unsupported native platform pad type";return false;}
    const bool analog=pad.type==7;words.connected=true;words.kind=analog?3u:2u;
    const auto& cal=context.calibration;
    if(cal.min_x<0||cal.min_y<0||cal.max_x>255||cal.max_y>255||std::int64_t(cal.centre_x)-cal.min_x<32||std::int64_t(cal.centre_y)-cal.min_y<32||
       std::int64_t(cal.max_x)-cal.centre_x<32||std::int64_t(cal.max_y)-cal.centre_y<32){error="Pad calibration must be a valid normalized source range";return false;}
    // 0x12EEC..0x12FB8 thresholds from the calibration.
    const std::int32_t thrLeftX=((cal.centre_x-cal.min_x)>>1)+cal.min_x,thrRightX=((cal.max_x-cal.centre_x)>>1)+cal.centre_x;
    const std::int32_t thrUpY=((cal.centre_y-cal.min_y)>>1)+cal.min_y,thrDownY=((cal.max_y-cal.centre_y)>>1)+cal.centre_y;
    std::uint32_t smallest=std::uint32_t(cal.centre_x-cal.min_x);
    for(const auto candidate:{std::uint32_t(cal.max_x-cal.centre_x),std::uint32_t(cal.centre_y-cal.min_y),std::uint32_t(cal.max_y-cal.centre_y)})if(candidate<smallest)smallest=candidate;
    const std::uint32_t thresholdA=(smallest*3u)>>3;                                              // gp+0x179C
    const std::uint32_t thresholdB=std::uint32_t(((std::uint64_t(smallest)*2ull)*0xAAAAAAABull)>>32)>>1; // gp+0x17A0
    const std::uint32_t raw=~std::uint32_t(pad.buttons)&0xffffu;
    std::uint32_t held=raw&9u; // mask 0x7F: bits 1 and 8
    std::int32_t axisX=0,axisY=0;std::uint32_t magnitude=0;std::int32_t angle=0;
    const auto atan=[&](std::int32_t x,std::int32_t y,std::int32_t& value){return source_atan2(angles,x,y,value);};
    if(magnitude<thresholdA){
        if(raw&0x10u)axisY=0x1FC0;
        if(raw&0x40u)axisY=-0x2000;
        if(raw&0x80u)axisX=0x1FC0;
        if(raw&0x20u)axisX=-0x2000;
        held|=raw&0xF0u;
        if(!atan(axisX,axisY,angle)){error="Pad direction angle table unavailable";return false;}
        if(raw&0xF0u){magnitude=0xB5;words.kind=2;} //13620/13628 also on an analog pad using the D-pad
        if(analog&&magnitude<thresholdA){
            const std::int32_t x=pad.left_x,y=pad.left_y;
            if(x<thrLeftX)held|=0x80u;
            if(thrRightX<x)held|=0x20u;
            if(y<thrUpY)held|=0x10u;
            if(thrDownY<y)held|=0x40u;
            axisX=cal.centre_x-x;axisY=cal.centre_y-y;
            if(axisX>=0x80)axisX=0x7F;
            if(axisX<-0x80)axisX=-0x80;
            if(axisY>=0x80)axisY=0x7F;
            if(axisY<-0x80)axisY=-0x80;
            axisX*=64;axisY*=64;
            std::int32_t root=0;
            if(!native_sqrt_q12_word(sqrt_profile,std::uint32_t(axisX*axisX+axisY*axisY),root)){error="Pad magnitude square root unavailable";return false;}
            magnitude=std::uint32_t(root)>>12;
            if(!atan(axisX,axisY,angle)){error="Pad stick angle table unavailable";return false;}
        }
    }
    held|=raw&0x8000u;held|=raw&0x4000u;held|=raw&0xC00u;held|=raw&0x2000u;held|=raw&0x1300u;
    if(thresholdB<magnitude&&context.root_present){
        if(!context.root_yaw_known){error="Pad root yaw bits12..23 unavailable";return false;}
        const auto rootYaw=context.root_yaw_word>>12; // arithmetic shift
        std::int32_t t=std::int32_t(((std::uint32_t(context.camera_yaw)+std::uint32_t(angle))&0xFFFu))-rootYaw;
        t=std::int32_t(std::uint32_t(t)<<20)>>20;
        if(((std::uint32_t(t)+0x1FFu)&0xFFFFu)<0x3FFu)held|=0x10000u;
        if(t>=-0x67F&&t<-0x180)held|=0x80000u;
        if(((std::uint32_t(t)-0x181u)&0xFFFFu)<0x4FFu)held|=0x40000u;
        if(((std::uint32_t(t)+0x600u)&0xFFFFu)>=0xC01u)held|=0x20000u;
    }
    std::uint32_t direction=raw;
    if(analog){
        if(std::int32_t(pad.left_x)<thrLeftX)direction|=0x80u;
        if(thrRightX<std::int32_t(pad.left_x))direction|=0x20u;
        if(std::int32_t(pad.left_y)<thrUpY)direction|=0x10u;
        if(thrDownY<std::int32_t(pad.left_y))direction|=0x40u;
    }
    words.held=held;words.direction=direction;words.axis_x=axisX;words.axis_y=axisY;words.magnitude=magnitude;words.angle=angle;
    out=words;return true;
}
}
