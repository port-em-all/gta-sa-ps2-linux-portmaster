// GL ES 2 build (no librw-vulkan): the PlayStation 2's own passes over car meshes
// (PS2 Graphics' env map and specular passes, PortPipeDrawConsolePass in
// renderer/custom_pipes.cpp) exist only in the Vulkan fork's renderer. The
// game's car pipeline still calls them; here they draw nothing, as PS2 Graphics'
// scene passes are off on this renderer (PS2 Colour Tone and glow work on it).
#include "../glue/custompipes.h"

void PortPipeDrawConsolePass(RwResEntry *, RwInt32, RwTexture *, RwInt32, const RwReal *, const RwReal *, RwReal, RwReal,
                             const RwV3d *)
{
}
