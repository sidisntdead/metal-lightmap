#include "MetalLightmapper.h"

#include <iostream>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../stb_image_write.h"

bool MetalLightmapper::init(){
    return createDevice()
    &&createCommandQueue()
    &&createShaderLibrary()
    &&m_shadowPass.init(m_device, m_library, 1024)
    &&createDebugUVPipeline()
    &&createDirectLightPipeline()
    &&createLightmapTexture(m_lightmapSize);
}

bool MetalLightmapper::createDevice(){
    m_device = MTLCreateSystemDefaultDevice();
    
    if(!m_device){
        std::cerr<<"Metal is not supported.\n";
        return false;
    }
    std::cout<<"Using Metal device: "<<[[m_device name] UTF8String]<<std::endl;
    return true;
}

bool MetalLightmapper::createCommandQueue(){
    m_commandQueue = [m_device newCommandQueue];
    
    if(!m_commandQueue){
        std::cerr<<"Failed to create Metal command queue.\n";
        return false;
    }
    return true;
}

bool MetalLightmapper::createShaderLibrary(){
    m_library = [m_device newDefaultLibrary];
    if(!m_library){
        std::cerr << "Failed to load default Metal library.\n";
        return false;
    }
    return true;
}

bool MetalLightmapper::createDebugUVPipeline(){
    NSError* error = nil;
    id<MTLFunction> vertexFunction = [m_library newFunctionWithName:@"lightmapVertex"];
    id<MTLFunction> fragmentFunction = [m_library newFunctionWithName:@"lightmapFragment"];
    
    if(!vertexFunction||!fragmentFunction){
        std::cerr<<"Failed to load debug UV shader functions.\n";
        return false;
    }
    MTLRenderPipelineDescriptor* desc = [[MTLRenderPipelineDescriptor alloc] init];
    desc.vertexFunction = vertexFunction;
    desc.fragmentFunction = fragmentFunction;
    desc.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA8Unorm;
    
    m_debugUVPipeline = [m_device newRenderPipelineStateWithDescriptor:desc error:&error];
    if(!m_debugUVPipeline){
        std::cerr<<"Failed to create debug UV pipeline: "<<[[error localizedDescription]UTF8String];
        return false;
    }
    return true;
}

bool MetalLightmapper::createLightmapTexture(int size){
    MTLTextureDescriptor* desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:size height:size mipmapped:NO];
    
    desc.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
    m_lightmapTexture = [m_device newTextureWithDescriptor:desc];
    if(!m_lightmapTexture){
        std::cerr<<"Failed to create lightmap texture.\n";
        return false;
    }
    return true;
}

bool MetalLightmapper::loadBSP(const BSP &bsp){
    m_gpuMeshes = uploadBSPMeshes(m_device, bsp.getMeshes());
    
    return createLightBuffer(bsp.getPointLights());
}

bool MetalLightmapper::renderDebugLightmapUV(const std::string& outputPath){
    id<MTLCommandBuffer> commandBuffer = [m_commandQueue commandBuffer];
    
    MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
    
    pass.colorAttachments[0].texture = m_lightmapTexture;
    pass.colorAttachments[0].loadAction = MTLLoadActionClear;
    pass.colorAttachments[0].storeAction = MTLStoreActionStore;
    pass.colorAttachments[0].clearColor = MTLClearColorMake(0.2,0.3,0.3,1.0);
    
    id<MTLRenderCommandEncoder> encoder = [commandBuffer renderCommandEncoderWithDescriptor:pass];
    
    [encoder setRenderPipelineState:m_debugUVPipeline];
    [encoder setCullMode:MTLCullModeNone];
    
    for(const BSPMeshGPU& mesh : m_gpuMeshes){
        if(mesh.lightmapID!=0){
            continue;
        }
        
        [encoder setVertexBuffer:mesh.vertexBuffer offset:0 atIndex:0];
        
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:mesh.indexCount indexType:MTLIndexTypeUInt32 indexBuffer:mesh.indexBuffer indexBufferOffset:0];
    }
    
    [encoder endEncoding];
    
    [commandBuffer commit];
    [commandBuffer waitUntilCompleted];
    
    if(commandBuffer.error){
        std::cerr<<"AH SHIT WE GOT A METAL ERROR: "<< [[[commandBuffer.error localizedDescription] description] UTF8String]<<"\n";
        return false;
    }
    
    return exportTexturePNG(m_lightmapTexture, outputPath);
}

bool MetalLightmapper::exportTexturePNG(id<MTLTexture> texture, const std::string& path){
    const int width = static_cast<int>(texture.width);
    const int height = static_cast<int>(texture.height);
    const int bytesPerPixel = 4;
    const int bytesPerRow = width*bytesPerPixel;
    
    std::vector<unsigned char> pixels(width*height*bytesPerPixel);
    
    MTLRegion region = {{0,0,0},{(NSUInteger)width,(NSUInteger)height,1}};
    
    [texture getBytes:pixels.data() bytesPerRow:bytesPerRow fromRegion:region mipmapLevel:0];
    std::cout<<"Did we get here?"<<std::endl;
    int result = stbi_write_png(path.c_str(),width,height,4,pixels.data(),bytesPerRow);
    std::cout<<result<<std::endl;
    return result !=0;
}

bool MetalLightmapper::createLightBuffer(const std::vector<pointLight>& lights){
    std::vector<GPULight> gpuLights;
    gpuLights.reserve(lights.size());
    
    for(const pointLight& light : lights){
        GPULight gpuLight{};
        
        gpuLight.position = {light.position.x,
            light.position.y,
            light.position.z};
        gpuLight.radius = light.distance;
        
        gpuLight.color = {
          light.color.x,light.color.y,light.color.z
        };
        gpuLight.intensity = 1.0f;
        
        gpuLights.push_back(gpuLight);
    }
    
    if(gpuLights.empty()){
        std::cerr<<"No lights to upload.\n";
        return false;
    }
    
    m_lightBuffer = [m_device newBufferWithBytes:gpuLights.data() length:gpuLights.size() * sizeof(GPULight) options:MTLResourceStorageModeShared];
    
    BakeParams params{};
    params.lightCount = static_cast<uint32_t>(gpuLights.size());
    
    m_bakeParamsBuffer = [m_device newBufferWithBytes:&params length:sizeof(BakeParams) options:MTLResourceStorageModeShared];
    
    return m_lightBuffer && m_bakeParamsBuffer;
}

bool MetalLightmapper::createDirectLightPipeline(){
    NSError* error = nil;
    
    id<MTLFunction> vertexFunction = [m_library newFunctionWithName:@"directLightVertex"];
    id<MTLFunction> fragmentFunction = [m_library newFunctionWithName:@"directLightFragment"];
    
    if(!vertexFunction||!fragmentFunction){
        std::cerr<<"Failed to load debug UV shader functions.\n";
        return false;
    }
    
    MTLRenderPipelineDescriptor* desc = [[MTLRenderPipelineDescriptor alloc] init];
    
    desc.vertexFunction = vertexFunction;
    desc.fragmentFunction = fragmentFunction;
    desc.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA8Unorm;
    
    m_directLightPipeline = [m_device newRenderPipelineStateWithDescriptor:desc error:&error];
    
    if(!m_directLightPipeline){
        std::cerr << "Failed to create direct light pipeline: "<<
        [[error localizedDescription] UTF8String]<<std::endl;
        return false;
    }
    
    return true;
}

bool MetalLightmapper::renderDirectLightmap(const std::string &outputPath){
    id<MTLCommandBuffer> commandBuffer = [m_commandQueue commandBuffer];
    
    MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
    
    pass.colorAttachments[0].texture = m_lightmapTexture;
    pass.colorAttachments[0].loadAction = MTLLoadActionClear;
    pass.colorAttachments[0].storeAction = MTLStoreActionStore;
    pass.colorAttachments[0].clearColor = MTLClearColorMake(0.0, 0.0, 0.0, 1.0);
    
    id<MTLRenderCommandEncoder> encoder = [commandBuffer renderCommandEncoderWithDescriptor:pass];
    [encoder setRenderPipelineState:m_directLightPipeline];
    [encoder setCullMode:MTLCullModeNone];
    
    [encoder setFragmentBuffer:m_lightBuffer offset:0 atIndex:0];
    [encoder setFragmentBuffer:m_bakeParamsBuffer offset:0 atIndex:1];
    
    for(const BSPMeshGPU& mesh : m_gpuMeshes){
        if(mesh.lightmapID != 0){
            continue;
        }
        
        [encoder setVertexBuffer:mesh.vertexBuffer offset:0 atIndex:0];
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:mesh.indexCount indexType:MTLIndexTypeUInt32 indexBuffer:mesh.indexBuffer indexBufferOffset:0];
    }
    [encoder endEncoding];
    
    [commandBuffer commit];
    [commandBuffer waitUntilCompleted];
    
    if(commandBuffer.error){
        std::cerr<<"AH SHIT WE GOT A METAL ERROR: "<< [[[commandBuffer.error localizedDescription] description] UTF8String]<<"\n";
        return false;
    }
    return exportTexturePNG(m_lightmapTexture, outputPath);
}
