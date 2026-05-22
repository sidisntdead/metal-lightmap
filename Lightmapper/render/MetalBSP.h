#pragma once
#import <Metal/Metal.h>
#include "../world/BSP.h"
#include "MetalTypes.h"

struct BSPMeshGPU {
    id<MTLBuffer> vertexBuffer;
    id<MTLBuffer> indexBuffer;
    uint32_t indexCount;
    int materialID;
    int lightmapID;
};

std::vector<BSPMeshGPU> uploadBSPMeshes(
    id<MTLDevice> device,
    const std::vector<BSPMeshCPU>& meshes
);
