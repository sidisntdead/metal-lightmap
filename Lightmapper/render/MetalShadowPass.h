#include <vector>
#include "MetalBSP.h"

class MetalShadowPass {
public:
    bool init(id<MTLDevice> device, id<MTLLibrary> library, int resolution);
    bool renderShadowMaps(id<MTLCommandQueue> queue, const std::vector<BSPMeshGPU>& meshes, const std::vector<pointLight>& lights);
    
    id<MTLTexture> getShadowCubemapArray() const;
private:
    id<MTLRenderPipelineState> m_shadowPipeline = nil;
    id<MTLTexture> m_shadowCubemapArray = nil;
    id<MTLBuffer> m_shadowUniformBuffer = nil;
    
    bool createShadowTexture(id<MTLDevice> device, int lightCount);
    bool createShadowPipeline(id<MTLDevice> device, id<MTLLibrary> library);
    bool createDepthState(id<MTLDevice> device);
    
    int m_lightCount = 1;
    
    int m_resolution = 1024;
    
    id<MTLDepthStencilState> m_depthState = nil;
};
