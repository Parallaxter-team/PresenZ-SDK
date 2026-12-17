#ifndef _PzGpuRenderApi_h_
#define _PzGpuRenderApi_h_

/*
The host side of a render phase that runs on a GPU (see pz_render.h for the device side).

Only what the SDK computes from the detection and from the view is exported here: the plaque of every pixel and the
view / specular point / cameras of the render. What the kernels do with them (the bend ray, the validity of a hit, the
glass) is in pz_render.h. The samples a render makes still go to the SDK (the host side of it, PzGpuRenderApi
will get the replay of the samples).
*/

#include <stddef.h>
#include <stdint.h>

#include "API/PzAll.h"
#if defined(__has_include)
#  if __has_include("API/PzExport.h")
#    include "API/PzExport.h"
#  else
#    include "PzExport.h"
#  endif
#else
#  include "PzExport.h"
#endif
#include "../kernels/pz_render.h"

namespace PresenZ {
namespace RenderSample {
namespace PRESENZ_VERSION_NS {

    /*
    Fills the view, the specular point and the cameras of the render. To call once the render phase has begun
    (PzPhaseBegin). Returns false (and error tells why, a static text, can be null) when the phase is not a render, or uses
    something the device code does not have (the eco spherical projection, more than 256 cameras).
    */
    presenz_plugin_sdk_EXPORT bool PzGpuRenderGetParams(PzRenderParams& params, const char** error = nullptr);

    /*
    The cache of the OpenQMC sampler (PmjBn) the render uses for the jitter inside a pixel: copy it to the device and give
    it to pz_render_jitter (pz_render_sampler.h). Valid until the phase ends.
    */
    presenz_plugin_sdk_EXPORT bool PzGpuRenderGetSamplerCache(const void** data, size_t* size);

    /* The plaque of every pixel of the block that is rendered (width * height of the params, row after row). */
    presenz_plugin_sdk_EXPORT size_t PzGpuRenderGetPlaqueCount();
    presenz_plugin_sdk_EXPORT bool PzGpuRenderGetPlaques(PzPlaque* plaques, size_t count);

}
using namespace PRESENZ_VERSION_NS;
}
}

#endif
