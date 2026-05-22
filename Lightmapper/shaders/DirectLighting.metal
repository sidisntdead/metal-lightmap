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

struct GPULight {
    packed_float3 position;
    packed_float3 color;
    float radius;
    float intensity;
};

struct BakeParams {
    uint lightCount;
    float padding0;
    float padding1;
    float padding2;
};

struct DirectLightOut {
    float4 position [[position]];
    float3 worldPos;
    float3 normal;
    float2 lightmapUV;
};

vertex DirectLightOut directLightVertex(const device GPUVertex* vertices [[buffer(0)]], uint vid [[vertex_id]]){
    GPUVertex v = vertices[vid];
    
    float2 uv = float2(v.lightmapCoord);
    float2 clip = uv*2.0-1.0;
    
    DirectLightOut out;
    out.position = float4(clip.x,clip.y,0,1);
    out.worldPos = float3(v.position);
    out.normal = normalize(float3(v.normal));
    out.lightmapUV = uv;
    
    return out;
}

fragment float4 directLightFragment(DirectLightOut in [[stage_in]], constant GPULight* lights [[buffer(0)]], constant BakeParams& params [[buffer(1)]]){
    float3 N = normalize(in.normal);
    float3 P = in.worldPos;
    
    float3 result = float3(0);
    
    for(uint i = 0; i < params.lightCount;i++){
        GPULight light = lights[i];
        float3 toLight = light.position-P;
        float dist = length(toLight);
        
        if(dist>=light.radius){
            continue;
        }
        
        float3 L = toLight / max(dist,0.0001);
        
        float ndotl = max(dot(N,L),0.0);
        
        float atten = 1.0 - dist / light.radius;
        atten *= atten;
        
        result += light.color * light.intensity * ndotl * atten;
    }
    
    result = result / (result+float3(1.0));
    
    return float4(result,1.0);
}
