#import <Foundation/Foundation.h>
#include "render/MetalLightmapper.h"

int main(int argc, const char * argv[]) {
    @autoreleasepool {
        BSP bsp;
        
        if(!bsp.loadBSP("/Users/netrosis/documents/soundroom_q3.bsp")){
            return EXIT_FAILURE;
        }
        
        MetalLightmapper lightmapper;
        
        if(!lightmapper.init()){
            return EXIT_FAILURE;
        }
        
        if(!lightmapper.loadBSP(bsp)){
            return EXIT_FAILURE;
        }
        
        lightmapper.renderDebugLightmapUV("/Users/netrosis/documents/lightmapper/debug.png");
        lightmapper.renderDirectLightmap("/Users/netrosis/documents/lightmapper/lightmap.png");
    }
    
    return EXIT_SUCCESS;
}
