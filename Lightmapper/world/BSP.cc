#include "BSP.h"
#include <fstream>
#include <iostream>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/norm.hpp>
#include "../util/stringParser.h"

const float kMaxStepHeight = 22.0f;

extern int g_VisibleFaces;

extern bool g_bLightmaps;

extern bool g_bTextures;

BSP::BSP(){
    m_numOfVerts = 0;
    m_numOfFaces = 0;
    m_numOfIndices=0;
    m_numOfMaterials=0;
    m_numOfLightmaps=0;
    m_numOfNodes=0;
    m_numOfLeafs=0;
    m_numOfLeafFaces=0;
    m_numOfPlanes=0;
    m_numOfBrushes=0;
    m_numOfBrushSides=0;
    m_numOfLeafBrushes=0;

    m_traceRatio=0;
    m_traceType=0;
    m_traceRadius=0;

    m_bCollided=false;

    m_bGrounded = false;
    m_bTryStep = false;

    m_vTraceMins = glm::vec3(0);
    m_vTraceMaxs = glm::vec3(0);
    m_vExtents=glm::vec3(0);

    m_vCollisionNormal = glm::vec3(0);

    m_pVerts=NULL;
    m_pFaces=NULL;
    m_pIndices=NULL;
    m_pNodes=NULL;
    m_pLeafs=NULL;
    m_pPlanes=NULL;
    m_pLeafFaces=NULL;

    memset(&m_clusters,0,sizeof(tBSPVisData));

    m_pBrushes = NULL;
    m_pBrushSides=NULL;
    m_pMaterials=NULL;
    m_pLeafBrushes=NULL;
}

void BSP::createLightmapTexture(unsigned int &texture, char *pImageBits, int width, int height){

}

void BSP::testFaces(){
    int a=0;
    for(int j=0;j<m_numOfFaces;j++){
        tBSPFace face = m_pFaces[j];
        std::cout<<"Face "<<a<<std::endl;
        for(int i=0;i<face.numOfVerts;i++){
            tBSPVertex vert = m_pVerts[face.startVertIndex+i];
            std::cout<<"Positions ["<<vert.vPosition.x<<", "<<vert.vPosition.y<<", "<<vert.vPosition.z<<"]"<<std::endl;
            std::cout<<"Normals ["<<vert.vNormal.x<<", "<<vert.vNormal.y<<", "<<vert.vNormal.z<<"]"<<std::endl;
            std::cout<<"Lightmap UVs ["<<vert.vLightmapCoord.x<<", "<<vert.vLightmapCoord.y<<"]"<<std::endl;
        }
        a++;
    }
}

bool BSP::loadBSP(std::string filename){
    FILE *fp = NULL;
    int i=0;
    std::string path = filename;
    if((fp = fopen(path.c_str(),"rb"))==NULL){
        std::cerr<<"Couldn't find map file.\n";
        return false;
    }
    tBSPHeader header = {0};
    tBSPLump lumps[kMaxLumps]={0};

    fread(&header, sizeof(tBSPHeader), 1, fp);
    fread(&lumps,sizeof(tBSPLump),kMaxLumps,fp);
    
    std::string entities = readEntitiesFromBSP(fp, lumps[kEntities]);
    std::cout<<entities<<std::endl;


    m_numOfVerts = lumps[kVertices].length/sizeof(tBSPVertex);
    m_pVerts = new tBSPVertex[m_numOfVerts];

    m_numOfFaces = lumps[kFaces].length/sizeof(tBSPFace);
    m_pFaces = new tBSPFace[m_numOfFaces];

    m_numOfIndices = lumps[kIndices].length/sizeof(int);
    m_pIndices = new int[m_numOfIndices];

    m_numOfMaterials = lumps[kMaterials].length / sizeof(tBSPTexture);
    m_pMaterials = new tBSPTexture[m_numOfMaterials];

    m_numOfLightmaps = lumps[kLightmaps].length/sizeof(tBSPLightmap);
    tBSPLightmap *pLightmaps = new tBSPLightmap[m_numOfLightmaps];
    std::cout<<m_numOfLightmaps<<" lightmaps in BSP"<<std::endl;

    fseek(fp, lumps[kVertices].offset,SEEK_SET);
    for(i=0;i<m_numOfVerts;i++){
        fread(&m_pVerts[i],1,sizeof(tBSPVertex),fp);
        float temp = m_pVerts[i].vPosition.y;
        m_pVerts[i].vPosition.y = m_pVerts[i].vPosition.z;
        m_pVerts[i].vPosition.z = -temp;
        temp = m_pVerts[i].vNormal.y;
        m_pVerts[i].vNormal.y = m_pVerts[i].vNormal.z;
        m_pVerts[i].vNormal.z = -temp;
        m_pVerts[i].vTetxtureCoord.y*=-1;
    }
    fseek(fp,lumps[kIndices].offset,SEEK_SET);
    fread(m_pIndices, m_numOfIndices,sizeof(int),fp);

    fseek(fp,lumps[kFaces].offset,SEEK_SET);
    fread(m_pFaces,m_numOfFaces,sizeof(tBSPFace),fp);
    std::cout<<m_numOfFaces<<" faces in the BSP\n";

    fseek(fp,lumps[kMaterials].offset,SEEK_SET);
    fread(m_pMaterials,m_numOfMaterials,sizeof(tBSPTexture),fp);

    for(i=0;i<m_numOfMaterials;i++){
        std::cout<<m_pMaterials[i].strName<<"\n";
    }

    fseek(fp,lumps[kLightmaps].offset,SEEK_SET);
    for(i=0;i<m_numOfLightmaps;i++){
        fread(&pLightmaps[i],1,sizeof(tBSPLightmap),fp);
        createLightmapTexture(m_lightmaps[i], (char *)pLightmaps[i].imageBits, 128, 128);
    }
    delete [] pLightmaps;

    m_numOfNodes = lumps[kNodes].length / sizeof(tBSPNode);
    m_pNodes = new tBSPNode[m_numOfNodes];


    fseek(fp,lumps[kNodes].offset,SEEK_SET);
    fread(m_pNodes,m_numOfNodes,sizeof(tBSPNode),fp);
    for(i=0;i<m_numOfNodes;i++){
        int temp = m_pNodes[i].min.y;
        m_pNodes[i].min.y = m_pNodes[i].min.z;
        m_pNodes[i].min.z=-temp;

        temp = m_pNodes[i].max.y;
        m_pNodes[i].max.y = m_pNodes[i].max.z;
        m_pNodes[i].max.z=-temp;
    }
    std::cout<<m_numOfNodes<<" nodes in the BSP.\n";

    m_numOfLeafs = lumps[kLeafs].length/sizeof(tBSPLeaf);
    m_pLeafs = new tBSPLeaf[m_numOfLeafs];
    std::cout<<m_numOfLeafs<<" leafs in BSP\n";
    fseek(fp, lumps[kLeafs].offset, SEEK_SET);
    fread(m_pLeafs, m_numOfLeafs, sizeof(tBSPLeaf), fp);

    m_numOfLeafFaces = lumps[kLeafFaces].length / sizeof(int);
    m_pLeafFaces = new int [m_numOfLeafFaces];
    std::cout<<m_numOfLeafFaces<<" leaf faces in the BSP\n";

    fseek(fp, lumps[kLeafFaces].offset, SEEK_SET);
    fread(m_pLeafFaces, m_numOfLeafFaces, sizeof(int), fp);

    m_numOfPlanes = lumps[kPlanes].length / sizeof(tBSPPlane);
    m_pPlanes = new tBSPPlane [m_numOfPlanes];
    std::cout<<m_numOfPlanes<<" planes in the BSP\n";

    fseek(fp, lumps[kPlanes].offset, SEEK_SET);
    fread(m_pPlanes, m_numOfPlanes, sizeof(tBSPPlane), fp);

    for(i=0;i<m_numOfPlanes;i++){
        float temp = m_pPlanes[i].vNormal.y;
        m_pPlanes[i].vNormal.y = m_pPlanes[i].vNormal.z;
        m_pPlanes[i].vNormal.z=-temp;
        //m_pPlanes[i].dist *=-1;
    }

    fseek(fp,lumps[kVisData].offset,SEEK_SET);

    if(lumps[kVisData].length){
        fread(&(m_clusters.numOfClusters),1,sizeof(int),fp);
        fread(&(m_clusters.charsPerCluster),1,sizeof(int),fp);

        int size = m_clusters.numOfClusters*m_clusters.charsPerCluster;
        m_clusters.pBitsets = new char[size];
        fread(m_clusters.pBitsets,1,sizeof(char)*size,fp);
    }else{
        m_clusters.pBitsets=NULL;
    }

    m_numOfBrushes = lumps[kBrushes].length/sizeof(int);
    m_pBrushes = new tBSPBrush[m_numOfBrushes];
    std::cout<<m_numOfBrushes<<" brushes in the BSP\n";

    fseek(fp,lumps[kBrushes].offset,SEEK_SET);
    fread(m_pBrushes,m_numOfBrushes,sizeof(tBSPBrush),fp);

    m_numOfBrushSides = lumps[kBrushSides].length/sizeof(int);
    m_pBrushSides = new tBSPBrushSide[m_numOfBrushSides];
    std::cout<<m_numOfBrushSides<<" brush sides in the BSP\n";

    fseek(fp,lumps[kBrushSides].offset,SEEK_SET);
    fread(m_pBrushSides,sizeof(tBSPBrushSide),m_numOfBrushSides,fp);

    m_numOfLeafBrushes = lumps[kLeafBrushes].length/sizeof(int);
    m_pLeafBrushes = new int[m_numOfLeafBrushes];
    std::cout<<m_numOfLeafBrushes<<" leaf brushes in the BSP\n";

    fseek(fp,lumps[kLeafBrushes].offset,SEEK_SET);
    fread(m_pLeafBrushes,sizeof(int),m_numOfLeafBrushes,fp);

    fclose(fp);

    m_FacesDrawn.resize(m_numOfFaces);
    
    pointLights = loadLightsFromBSP(entities);
    std::cout<<"Parsed"<<std::endl;
    for(int i=0;i<pointLights.size();i++){
        std::cout<<"Light "<<i<<"\n";
        std::cout<<" Pos: "<<pointLights[i].position.x<<", "
                << pointLights[i].position.y<<", "
                << pointLights[i].position.z<<"\n";
        std::cout<<" Colors: "<<
                pointLights[i].color.r<<", "<<
                pointLights[i].color.g<<", "<<
        pointLights[i].color.b<<"\n";
        std::cout<<" Distance: "<<pointLights[i].distance<<std::endl;
    }
    //parseBSPEntities(entities);
    buildMeshes();
    return true;
}

inline int BSP::isClusterVisible(int current, int test){
    if(!m_clusters.pBitsets||current<0)return 1;
    char visSet = m_clusters.pBitsets[(current*m_clusters.charsPerCluster)+(test/8)];
    int result = visSet & (1<<((test)&7));
    return (result);
}

float dot(glm::vec3 vVector1, glm::vec3 vVector2){
    return ((vVector1.x*vVector2.x)+(vVector1.y*vVector2.y)+(vVector1.z*vVector2.z));
}

void BSP::showIndex(){
    std::cout<<m_numOfVerts<<" vertices\n";
    std::cout<<m_numOfIndices<<" indices\n\n";
    for(int i=0;i<m_numOfFaces;i++){
        tBSPFace face = m_pFaces[i];
        if(face.type==FACE_PATCH){
            std::cout<<"Skipping face "<<i<<" due to it being a Patch face.\n";
            continue;
        }
        std::cout<<face.numOfVerts<<" vertices on face "<<i<<" using material "<<m_pMaterials[face.materialID].strName<<"\n";
        for(int j=0;j<face.numOfVerts;j++){
            std::cout<<face.startVertIndex+j;
            if(j==face.numOfVerts-1||j%6==5){
                std::cout<<"\n";
            }else{
                std::cout<<", ";
            }
        }
        std::cout<<"\n"<<face.numOfIndices<<" indices on face "<<i<<"\n";

        for(int j=0;j<face.numOfIndices;j++){
            std::cout<<m_pIndices[face.startIndex+j];
            if(j==face.numOfIndices-1||j%3==2){
                std::cout<<"\n";
            }else{
                std::cout<<", ";
            }
        }
        std::cout<<"\n\n";
    }

}

int BSP::getFaceCount(){
    return m_numOfFaces;
}

void BSP::destroy(){
    if(m_pVerts){
        delete [] m_pVerts;
    }
    if(m_pFaces){
        delete [] m_pFaces;
    }
    if(m_pIndices){
        delete [] m_pIndices;
        m_pIndices = NULL;
    }

    if(m_pNodes){
        delete [] m_pNodes;
    }

    if(m_pLeafs){
        delete [] m_pLeafs;
    }

    if(m_pLeafFaces){
        delete [] m_pLeafFaces;
    }

    if(m_pPlanes){
        delete [] m_pPlanes;
    }

    if(m_clusters.pBitsets){
        delete [] m_clusters.pBitsets;
    }

    if(m_pBrushes){
        delete[] m_pBrushes;
        m_pBrushes = NULL;
    }

    if(m_pBrushSides){
        delete [] m_pBrushSides;
        m_pBrushSides = NULL;
    }

    if(m_pLeafBrushes){
        delete [] m_pLeafBrushes;
        m_pLeafBrushes = NULL;
    }

    if(m_pMaterials){
        delete [] m_pMaterials;
        m_pMaterials = NULL;
    }
}

std::string BSP::readEntitiesFromBSP(FILE* fp, const tBSPLump& entityLump){
    std::string entities;
    entities.resize(entityLump.length);
    
    fseek(fp,entityLump.offset,SEEK_SET);
    fread(entities.data(),1,entityLump.length,fp);
    return entities;
}

std::vector<BSPEntity> BSP::parseBSPEntities(const std::string& text){
    std::vector<BSPEntity> entities;
    size_t i = 0;
    
    auto skipWhitespace = [&](){
        while(i<text.size() && std::isspace((unsigned char)text[i])){
            i++;
        }
    };
    
    auto parseQuotedString = [&]()->std::string {
        skipWhitespace();
        if(i>=text.size()||text[i]!='"'){
            return "";
        }
        i++;
        std::string value;
        while(i<text.size()&&text[i]!='"'){
            value+=text[i++];
        }
        if(i<text.size()&&text[i]=='"'){
            i++;
        }
        
        return value;
    };
    
    while(i<text.size()){
        skipWhitespace();
        if(i>=text.size()){
            break;
        }
        if(text[i]!='{'){
            i++;
            continue;
        }
        i++;
        BSPEntity entity;
        while(i<text.size()){
            skipWhitespace();
            if(i<text.size()&&text[i]=='}'){
                i++;
                break;
            }
            
            std::string key = parseQuotedString();
            std::string value = parseQuotedString();
            if(!key.empty()){
                entity[key]=value;
                std::cout<<key<<"->"<<value<<std::endl;
            }
        }
        std::cout<<""<<std::endl;
        entities.push_back(std::move(entity));
    }
    
    return entities;
}

std::vector<pointLight> BSP::loadLightsFromBSP(const std::string& entityString){
    std::vector<pointLight> lights;
    std::vector<BSPEntity> entities = parseBSPEntities(entityString);
    
    for(const BSPEntity& entity : entities){
        auto classnameIt = entity.find("classname");
        if(classnameIt==entity.end()){
            continue;
        }
        if(classnameIt->second!="light"){
            continue;
        }
        
        pointLight light;
        auto originIt = entity.find("origin");
        if(originIt !=entity.end()){
            light.position = parseVec3(originIt->second);
        }else{
            light.position = glm::vec3(0.0f);
        }
        
        {
            float oldY = light.position.y;
            light.position.y = light.position.z;
            light.position.z = -oldY;
        }
        
        auto colorIt = entity.find("_color");
        if(colorIt!=entity.end()){
            light.color = parseVec3(colorIt->second,glm::vec3(1.0f));
        }else{
            light.color = glm::vec3(1.0f);
        }
        
        float intensity = 300.0f;
        auto lightIt = entity.find("light");
        if(lightIt != entity.end()){
            intensity = parseFloat(lightIt->second,300.0f);
        }
        //light.color *=intensity;
        
        auto radiusIt = entity.find("_radius");
        if(radiusIt!=entity.end()){
            light.distance = parseFloat(radiusIt->second,intensity);
        }else{
            light.distance = intensity;
        }
        light.linear = true;
        
        lights.push_back(light);
    }
    std::cout<<lights.size()<<" lights in the BSP."<<std::endl;
    return lights;
}

BSPMeshCPU BSP::buildFaceMesh(int indexFace){
    tBSPFace face = m_pFaces[indexFace];
    
    std::vector<gpuVertex> vertices;
    std::vector<uint32_t> index;
    
    for(int i=0;i<face.numOfVerts;i++){
        gpuVertex vert;
        tBSPVertex temp = m_pVerts[face.startVertIndex+i];
        vert.vPosition = temp.vPosition;
        vert.vNormal = temp.vNormal;
        vert.vTetxtureCoord = temp.vTetxtureCoord;
        vert.vLightmapCoord = temp.vLightmapCoord;
        vert.bitangents = glm::vec3(0);
        vert.tangents = glm::vec3(0);
        
        vertices.push_back(vert);
    }
    
    for(int i=0;i<face.numOfIndices;i+=3){
        unsigned int i0 = m_pIndices[face.startIndex+i];
        unsigned int i1 = m_pIndices[face.startIndex+i+1];
        unsigned int i2 = m_pIndices[face.startIndex+i+2];
        
        index.push_back(i0);
        index.push_back(i2);
        index.push_back(i1);
    }
    
    for(int i=0;i<face.numOfIndices;i+=3){
        gpuVertex& v0 = vertices[index[i+2]];
        gpuVertex& v1 = vertices[index[i+1]];
        gpuVertex& v2 = vertices[index[i+0]];
        
        glm::vec3 p0 = v0.vPosition;
        glm::vec3 p1 = v1.vPosition;
        glm::vec3 p2 = v2.vPosition;
        
        glm::vec2 uv0 = v0.vTetxtureCoord;
        glm::vec2 uv1 = v1.vTetxtureCoord;
        glm::vec2 uv2 = v2.vTetxtureCoord;
        
        glm::vec3 edge1 = p1-p0;
        glm::vec3 edge2 = p2-p0;
        
        glm::vec2 dUV1 = uv1-uv0;
        glm::vec2 dUV2 = uv2-uv0;
        
        float denom = dUV1.x*dUV2.y-dUV2.x*dUV1.y;
        if(fabs(denom)<0.000001f){
            continue;
        }
        float f = 1.0f/denom;
        
        glm::vec3 tangent = f*(dUV2.y*edge1-dUV1.y*edge2);
        glm::vec3 bitangent = f*(-dUV2.x*edge1+dUV1.x*edge2);
        
        v0.tangents+=tangent;
        v1.tangents+=tangent;
        v2.tangents+=tangent;
        
        v0.bitangents+=bitangent;
        v1.bitangents+=bitangent;
        v2.bitangents+=bitangent;
    }
    
    for(gpuVertex& v : vertices){
        v.tangents = glm::normalize(v.tangents);
        v.bitangents = glm::normalize(v.bitangents);
    }
    
    BSPMeshCPU mesh = {vertices,index,face.materialID,face.lightmapID};
    return mesh;
}

void BSP::buildMeshes(){
    for(int i=0;i<m_numOfFaces;i++){
        BSPMeshCPU mesh = buildFaceMesh(i);
        m_faces.push_back(mesh);
    }
}

const std::vector<BSPMeshCPU>& BSP::getMeshes() const{
    return m_faces;
}

const std::vector<pointLight>& BSP::getPointLights() const{
    return pointLights;
}

BSP::~BSP(){
    destroy();
}

void BSP::printLightmapUVs() const {
    for(int faceIndex = 0;faceIndex < m_numOfFaces;faceIndex++){
        const tBSPFace& face = m_pFaces[faceIndex];
        std::cout<<"Face "<<faceIndex
                <<" lightmapID="<<face.lightmapID
                <<" verts="<<face.numOfVerts
                <<" indices="<<face.numOfIndices
        <<"\n";
        
        for(int i=0;i<face.numOfVerts;i++){
            const tBSPVertex& vert = m_pVerts[face.startVertIndex+i];
            std::cout<<"  local Vertex "<<i
                    <<"  globalVert "<<face.startVertIndex+i
            <<"  lmUV=("<<vert.vLightmapCoord.x<<", "<<vert.vLightmapCoord.y<<")\n";
        }
    }
}
