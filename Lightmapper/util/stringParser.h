#include <string>
#include <glm/glm.hpp>

float parseFloat(const std::string& value, float fallback = 0.0f){
    char* end = nullptr;
    float result = std::strtof(value.c_str(),&end);
    if(end==value.c_str()){
        return fallback;
    }
    return result;
}

glm::vec3 parseVec3(const std::string& value, glm::vec3 fallback=glm::vec3(0.0f)){
    glm::vec3 result = fallback;
    int count = std::sscanf(value.c_str(),"%f %f %f",&result.x,&result.y,&result.z);
    if(count !=3){
        return fallback;
    }
    return result;
}
