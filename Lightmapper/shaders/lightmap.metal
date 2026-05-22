#include <metal_stdlib>
using namespace metal;

struct GPUVertex {
    packed_float3 position;
    packed_float2 texcoord;
    packed_float2 lightmapCoord;
    packed_float3 normal;
    packed_float3 tangent;
    packed_float3 bitangent;
};

struct VertexOut {
    float4 position [[position]];
    float2 lightmapUV;
};

vertex VertexOut lightmapVertex(const device GPUVertex* vertices[[buffer(0)]], uint vid [[vertex_id]]){
    GPUVertex v = vertices[vid];
    
    VertexOut out;
    
    float2 uv = v.lightmapCoord;
    uv = uv*2.0-1.0;
    
    out.position = float4(uv.x,uv.y,0.0,1.0);
    out.lightmapUV = v.lightmapCoord;
    
    return out;
}

fragment float4 lightmapFragment(VertexOut in [[stage_in]]){
    return float4(in.lightmapUV.x,in.lightmapUV.y,0.0,1.0);
}
