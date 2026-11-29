#pragma once
namespace hp1native {
inline constexpr char native_graphics_display_shader[]=R"HLSL(
cbuffer ScanoutParameters : register(b0) {
    uint4 source_region;
    uint4 source_surface;
    uint4 display_timing;
    uint4 display_mode;
};
Texture2D<float4> source_image : register(t0);
float4 scanout_vertex(uint id : SV_VertexID) : SV_POSITION {
    float2 p=float2((id<<1)&2,id&2);
    return float4(p*float2(2,-2)+float2(-1,1),0,1);
}
float4 scanout_pixel(float4 position : SV_POSITION) : SV_TARGET {
    if(source_surface.z==0) return float4(0,0,0,1);
    uint2 pixel=source_region.xy+uint2(position.xy);
    return float4(source_image.Load(int3(pixel,0)).rgb,1);
}
)HLSL";
inline constexpr char native_graphics_window_shader[]=R"HLSL(
cbuffer WindowViewport : register(b0) { float4 viewport; };
Texture2D<float4> completed_scanout : register(t0);
float4 window_vertex(uint id : SV_VertexID) : SV_POSITION {
    float2 p=float2((id<<1)&2,id&2);
    return float4(p*float2(2,-2)+float2(-1,1),0,1);
}
float4 window_pixel(float4 position : SV_POSITION) : SV_TARGET {
    uint2 pixel=min(uint2((position.xy-viewport.xy)*float2(512,256)/viewport.zw),uint2(511,255));
    return float4(completed_scanout.Load(int3(pixel,0)).rgb,1);
}
)HLSL";
}
