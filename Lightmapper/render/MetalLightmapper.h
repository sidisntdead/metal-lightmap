#import <Metal/Metal.h>
#import <string>
#import <vector>
#include "MetalTypes.h"
#include "MetalShadowPass.h"

class MetalLightmapper {
public:
    bool init();
    bool loadBSP(const BSP& bsp);
    
    bool renderDebugLightmapUV(const std::string& outputPath);
    bool createLightBuffer(const std::vector<pointLight>& lights);
    
    bool renderDirectLightmap(const std::string& outputPath);
    bool createDirectLightPipeline();
    
private:
    bool createDevice();
    bool createCommandQueue();
    bool createShaderLibrary();
    bool createDebugUVPipeline();
    bool createLightmapTexture(int size);
    bool exportTexturePNG(id<MTLTexture> texture, const std::string& outputPath);
    
    id<MTLDevice> m_device = nil;
    id<MTLCommandQueue> m_commandQueue = nil;
    id<MTLLibrary> m_library = nil;
    
    id<MTLRenderPipelineState> m_debugUVPipeline = nil;
    
    id<MTLTexture> m_lightmapTexture = nil;
    std::vector<BSPMeshGPU> m_gpuMeshes;
    int m_lightmapSize = 1024;
    
    id<MTLBuffer> m_lightBuffer = nil;
    id<MTLBuffer> m_bakeParamsBuffer = nil;
    
    id<MTLRenderPipelineState> m_directLightPipeline = nil;
    
    MetalShadowPass m_shadowPass;
};
