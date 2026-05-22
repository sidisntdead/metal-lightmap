#pragma once
#include <glm/glm.hpp>

struct gpuVertex{
    glm::vec3 vPosition;
    glm::vec2 vTetxtureCoord;
    glm::vec2 vLightmapCoord;
    glm::vec3 vNormal;
    glm::vec3 tangents;
    glm::vec3 bitangents;
};

struct GPUFloat3 {
    float x, y, z;
};

struct GPULight {
    GPUFloat3 position;
    GPUFloat3 color;
    float radius;
    float intensity;
};

struct BakeParams {
    uint32_t lightCount;
    float padding0;
    float padding1;
    float padding2;
};

struct BSPMeshCPU {
    std::vector<gpuVertex> vertices;
    std::vector<uint32_t> indices;
    int materialID;
    int lightmapID;
};

struct pointLight{
    glm::vec3 position;
    glm::vec3 color;
    float distance;
    bool linear;
};
