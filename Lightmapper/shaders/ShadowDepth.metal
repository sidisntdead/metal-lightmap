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

struct ShadowUniforms {
    float4x4 viewProj;
};

struct ShadowOut {
    float4 position [[position]];
};

vertex ShadowOut shadowVertex(const device GPUVertex* vertices [[buffer(0)]],constant ShadowUniforms& uniforms [[buffer(1)]],uint vid [[vertex_id]]){
    GPUVertex v = vertices[vid];
    
    ShadowOut out;
    out.position = uniforms.viewProj * float4(float3(v.position),1.0);
    return out;
}
