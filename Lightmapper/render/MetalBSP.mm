#include "MetalBSP.h"
std::vector<BSPMeshGPU> uploadBSPMeshes(
    id<MTLDevice> device,
    const std::vector<BSPMeshCPU>& meshes
){
    std::vector<BSPMeshGPU> result;
    for(const BSPMeshCPU& mesh : meshes){
        BSPMeshGPU gpu{};
        
        gpu.vertexBuffer =
            [device newBufferWithBytes:mesh.vertices.data()
            length:mesh.vertices.size()*sizeof(gpuVertex)
            options:MTLResourceStorageModeShared];
        gpu.indexBuffer =
        [device newBufferWithBytes:mesh.indices.data()
            length:mesh.indices.size()*sizeof(uint32_t)
            options:MTLResourceStorageModeShared];
        
        gpu.indexCount = static_cast<uint32_t>(mesh.indices.size());
        gpu.materialID = mesh.materialID;
        gpu.lightmapID = mesh.lightmapID;
        
        result.push_back(gpu);
    }
    return result;
}
