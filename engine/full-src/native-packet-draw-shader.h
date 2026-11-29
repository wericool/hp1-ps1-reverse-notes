#pragma once
namespace hp1native {
inline constexpr char native_packet_draw_shader[]=R"HLSL(
cbuffer Params:register(b0){uint4 mode;uint4 surface;};
Texture2D<uint> words:register(t0);Texture2D<uint> known:register(t1);
Texture2D<float4> background:register(t2);Texture2D<uint> background_known:register(t3);
Texture2D<uint> reflection_words:register(t4);Texture2D<uint> reflection_palette:register(t5);
Texture2D<float4> framebuffer_image:register(t6);
RWByteAddressBuffer faults:register(u2);
struct V{float2 xy:POSITION;float2 uv:TEXCOORD0;float3 rgb:COLOR0;};
struct P{float4 pos:SV_POSITION;noperspective float2 uv:TEXCOORD0;noperspective float3 rgb:COLOR0;};
P vertex_main(V v){P p;p.pos=float4(v.xy*float2(2.0/1024.0,-2.0/512.0)+float2(-1,1),0,1);p.uv=v.uv;p.rgb=v.rgb;return p;}
void fail(uint bit){uint old;faults.InterlockedOr(0,bit,old);}
uint asset_word(uint x,uint y,uint mask,inout bool uncertain){if(x>=256||y>=surface.z){fail(1);return 0;}if((known.Load(int3(x,y,0))&mask)!=mask){if((mode.z&128)!=0){uncertain=true;uint old;faults.InterlockedOr(4,1,old);}else fail(2);return 0;}return words.Load(int3(x,y,0));}
struct Result{float4 colour:SV_TARGET0;uint known_pixel:SV_TARGET1;};
Result pixel_main(P p){
    uint2 position=uint2(p.pos.xy);bool textured=(mode.z&1)!=0,raw=(mode.z&2)!=0,semi=(mode.z&4)!=0;
    uint texel=0;bool stp=false,uncertain=false;float3 shade=floor(p.rgb+0.0001);float3 rgb=shade;
    if(textured){int2 coord=int2(floor(p.uv+0.0001));uint2 uv=uint2(coord)&255;
        uint2 mask=uint2(mode.y&31,(mode.y>>5)&31)*8;uint2 off=uint2((mode.y>>10)&31,(mode.y>>15)&31)*8;uv=(uv&(~mask))|(off&mask);
        uint ratio=(mode.x&256)?4:((mode.x&128)?2:1);uint px=uv.x+(256/ratio)*(mode.x&3);uint py=uv.y+256*(((mode.x&4)>>1)+((mode.x&16)>>4));
        if((mode.z&64)!=0){
            uint2 source=uv+uint2((mode.x&15)*64,((mode.x>>4)&1)*256);
            if(source.x>=512||source.y>=512){fail(16);discard;}
            uint ownership=background_known.Load(int3(source,0));if((ownership&1)==0){fail(16);discard;}
            uint3 colour=uint3(round(framebuffer_image.Load(int3(source,0)).rgb*255))>>3;
            texel=colour.r|(colour.g<<5)|(colour.b<<10)|((ownership&2)!=0?32768:0);
        }
        else if((mode.z&16)!=0){if(any(uv>=64)){fail(8);discard;}uint packed=reflection_words.Load(int3(uv.x/4,uv.y,0));uint index=(packed>>(4*(uv.x&3)))&15;texel=reflection_palette.Load(int3(index,0,0));}
        else if(ratio==4){texel=asset_word(px,py,3,uncertain);}else{uint shift=ratio==2?8*(px&1):4*(px&3);uint required=1u<<(ratio==2?(px&1):((px>>1)&1));uint packed=asset_word(ratio==2?px/2:px/4,py,required,uncertain);uint index=(packed>>shift)&(ratio==2?255:15);uint at=((mode.w&0xffc0)<<2)+((mode.w&15)<<4)+index;
            // Scene descriptors already carry packed-row palette coordinates.
            // FINU19780/5D218 emits physical CLUTs; its owned route folds bit4.
            if((mode.z&32)!=0)at+=(mode.w&16)<<13;
            texel=asset_word(at%256,at/256,3,uncertain);}
        // Only provenance-qualified opaque book GT4s may defer uncertainty.
        // This is NOT a known black texel: later opaque overdraw must resolve
        // every affected visible pixel or the private candidate is refused.
        if(uncertain){Result unknown;unknown.colour=float4(0,0,0,1);unknown.known_pixel=0;return unknown;}
        if(texel==0)discard;stp=(texel&32768)!=0;float3 channels=float3(texel&31,(texel>>5)&31,(texel>>10)&31);rgb=raw?channels*8:floor(channels*8*shade/128);
    }
    if((mode.z&8)!=0){const int d[16]={-4,0,-3,1,2,-2,3,-1,-3,1,-4,0,3,-1,2,-2};rgb+=d[(position.y&3)*4+(position.x&3)];}
    int3 f=int3(clamp(rgb,0,255))>>3;
    if(semi&&(!textured||stp)){if(background_known.Load(int3(position,0))==0){fail(4);discard;}int3 b=int3(round(background.Load(int3(position,0)).rgb*31));uint abr=(mode.x>>5)&3;
        if(abr==0)f=(b>>1)+(f>>1);else if(abr==1)f=b+f;else if(abr==2)f=b-f;else f=b+(f>>2);f=clamp(f,0,31);}
    // R8 ownership plane:bit0=known,bit1=actual framebuffer bit15. E6 mask
    // modes remain explicitly unsupported;texture STP still survives writes.
    Result outp;outp.colour=float4(float3((f*527+23)>>6)/255,1);outp.known_pixel=1|(stp?2:0);return outp;
}
)HLSL";
}
