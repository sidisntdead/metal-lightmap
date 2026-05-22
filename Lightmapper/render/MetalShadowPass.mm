#include "MetalShadowPass.h"
#include <iostream>

bool MetalShadowPass::init(id<MTLDevice> device, id<MTLLibrary> library, int resolution){
    m_resolution = resolution;
    m_lightCount = 1;
    return createShadowTexture(device, m_lightCount)&&createShadowPipeline(device, library);
}

bool MetalShadowPass::createShadowTexture(id<MTLDevice> device, int lightCount){
    MTLTextureDescriptor* desc = [MTLTextureDescriptor textureCubeDescriptorWithPixelFormat:MTLPixelFormatDepth32Float size:m_resolution mipmapped:NO];
    desc.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
    
    m_shadowCubemapArray = [device newTextureWithDescriptor:desc];
    if(!m_shadowCubemapArray){
        std::cerr<<"Couldn't create shadow cubemap tex\n";
        return false;
    }
    return true;
}

bool MetalShadowPass::createShadowPipeline(id<MTLDevice> device, id<MTLLibrary> library){
    NSError* error = nil;
    
    id<MTLFunction> vertexFunction = [library newFunctionWithName:@"shadowVertex"];
    
    MTLRenderPipelineDescriptor* desc = [[MTLRenderPipelineDescriptor alloc]init];
    desc.vertexFunction = vertexFunction;
    desc.fragmentFunction = nil;
    desc.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
    
    m_shadowPipeline = [device newRenderPipelineStateWithDescriptor:desc error:&error];
    if(!m_shadowPipeline){
        std::cerr<<"Failed to create shadow pipeline: "<<[[error localizedDescription]UTF8String]<<"\n";
        return false;
    }
    return true;
}

id<MTLTexture> MetalShadowPass::getShadowCubemapArray() const {
    return m_shadowCubemapArray;
}
