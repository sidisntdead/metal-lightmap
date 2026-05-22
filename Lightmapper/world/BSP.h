#define GLM_FORCE_RADIANS
#include <vector>
#include <glm/gtc/matrix_transform.hpp>
#include <cstring>
#include "../render/MetalTypes.h"

#define FACE_POLYGON    1
#define FACE_PATCH        2
#define    FACE_MESH        3
#define FACE_BBOARD        4

#define TYPE_RAY        0
#define TYPE_SPHERE        1
#define TYPE_BOX        2

const float kEpsilon = 1.3125f;

const float kGravity = 9.8f;
const float kJumpAcceleration = 4;

class Material;

using BSPEntity = std::unordered_map<std::string,std::string>;

struct tVector3i {
    int x,y,z;
};

struct tBSPHeader {
    char strID[4];
    int version;
};

struct tBSPLump{
    int offset;
    int length;
};

struct tBSPVertex{
    glm::vec3 vPosition;
    glm::vec2 vTetxtureCoord;
    glm::vec2 vLightmapCoord;
    glm::vec3 vNormal;
    char color[4];
};

struct tBSPFace{
    int materialID;
    int effect;
    int type;
    int startVertIndex;
    int numOfVerts;
    int startIndex;
    int numOfIndices;
    int lightmapID;
    int lMapCorner[2];
    int lMapSize2[2];
    glm::vec3 lMapPos;
    glm::vec3 lMapVecs[2];
    glm::vec3 vNormal;
    int size[2];
};

struct tBSPTexture{
    char strName[64];
    int flags;
    int textureType;
};

struct tBSPLightmap{
    char imageBits[128][128][3];
};

struct tBSPNode{
    int plane;
    int front;
    int back;
    tVector3i min;
    tVector3i max;
};

struct tBSPLeaf{
    int cluster;
    int area;
    tVector3i min;
    tVector3i max;
    int leafface;
    int numOfLeafFaces;
    int leafBrush;
    int numOfLeafBrushes;
};

struct tBSPPlane{
    glm::vec3 vNormal;
    float dist;
};

struct tBSPVisData{
    int numOfClusters;
    int charsPerCluster;
    char *pBitsets;
};

struct tBSPBrush{
    int brushSide;
    int numOfBrushSides;
    int materialID;
};

struct tBSPBrushSide{
    int plane;
    int textureID;
};

enum eLumps{
    kEntities=0,
    kMaterials,
    kPlanes,
    kNodes,
    kLeafs,
    kLeafFaces,
    kLeafBrushes,
    kModel,
    kBrushes,
    kBrushSides,
    kVertices,
    kIndices,
    kShaders,
    kFaces,
    kLightmaps,
    kLightVolumes,
    kVisData,
    kMaxLumps
};

class CBitset{
public:
    CBitset() : m_bits(0),m_size(0){}

    ~CBitset(){
        if(m_bits){
            delete m_bits;
            m_bits=NULL;
        }
    }

    void resize(int count){
        m_size = count/32+1;
        if(m_bits){
            delete m_bits;
            m_bits=0;
        }

        m_bits = new unsigned int[m_size];
        clearAll();
    }

    void set(int i){
        m_bits[i>>5] |=(1<<(i&31));
    }

    int on(int i){
        return m_bits[i>>5]&(1<<(i&31));
    }

    void clear(int i){
        m_bits[i>>5]&= ~(1<<(i&31));
    }

    void clearAll(){
        memset(m_bits,0,sizeof(unsigned int) * m_size);
    }

private:
    unsigned int *m_bits;
    int m_size;
};

class BSP {
public:
    BSP();
    ~BSP();

    bool loadBSP(std::string filename);

    void renderLevel();

    bool isGrounded(){
        return m_bGrounded;
    }

    glm::vec3 getCollisionNormal(){
        return m_vCollisionNormal;
    }

    bool Collided(){
        return m_bCollided;
    }

    void showIndex();

    int getFaceCount();

    void destroy();

    int findLeaf(const glm::vec3 &vPos);

    int m_numOfLightmaps;

    void testFaces();
    
    std::string readEntitiesFromBSP(FILE* fp, const tBSPLump& entityLump);

    std::vector<pointLight> pointLights;
    
    std::vector<pointLight> loadLightsFromBSP(const std::string& entityString);
    
    BSPMeshCPU buildFaceMesh(int indexFace);
    void buildMeshes();
    const std::vector<BSPMeshCPU>& getMeshes() const;
    const std::vector<pointLight>& getPointLights() const;
    void printLightmapUVs() const;
private:

    void createLightmapTexture(unsigned int &texture, char *pImageBits, int width, int height);

    int isClusterVisible(int current, int test);

    void findTextureExtension(char *strFilename);

    void renderFace(int faceIndex);

    int m_numOfVerts;
    int m_numOfFaces;
    int m_numOfIndices;
    int m_numOfMaterials;
    int m_numOfNodes;
    int m_numOfLeafs;
    int m_numOfLeafFaces;
    int m_numOfPlanes;
    int m_numOfBrushes;
    int m_numOfBrushSides;
    int m_numOfLeafBrushes;

    int m_traceType;
    float m_traceRatio;
    float m_traceRadius;

    bool m_bCollided;

    bool m_bGrounded;
    bool m_bTryStep;

    glm::vec3 m_vTraceMins;
    glm::vec3 m_vTraceMaxs;
    glm::vec3 m_vExtents;
    glm::vec3 m_vCollisionNormal;

    int *m_pIndices;
    tBSPVertex *m_pVerts;
    tBSPFace *m_pFaces;
    tBSPNode *m_pNodes;
    tBSPLeaf *m_pLeafs;
    tBSPPlane *m_pPlanes;
    int *m_pLeafFaces;
    tBSPVisData m_clusters;
    tBSPTexture *m_pMaterials;
    tBSPBrush *m_pBrushes;
    tBSPBrushSide *m_pBrushSides;
    int *m_pLeafBrushes;

    unsigned int m_textures[1000];
    unsigned int m_lightmaps[1000];

    CBitset m_FacesDrawn;

    std::vector<BSPMeshCPU> m_faces;
    
    std::vector<BSPEntity> parseBSPEntities(const std::string& text);
};
