#ifndef _PzGpuDetectApi_h_
#define _PzGpuDetectApi_h_

/*
The host side of a detection phase that runs on a GPU (see pz_detect.h for the device side and the way the two are used).

The detection has to be a "post detection" (PzSetPostDetection, on by default): the hits are recorded as they are, the SDK
chooses their camera after the render. The probe rays of the other mode need the renderer to trace from the host, one hit
at a time.
*/

#include <stdint.h>

#include "API/PzDetectSampleApi.h"
/* PzExport.h is generated: next to the API headers in a package, at the root of the includes in the build tree */
#if defined(__has_include)
#  if __has_include("API/PzExport.h")
#    include "API/PzExport.h"
#  else
#    include "PzExport.h"
#  endif
#else
#  include "PzExport.h"
#endif
#include "../kernels/pz_detect.h"

namespace PresenZ {
namespace DetectSample {
namespace PRESENZ_VERSION_NS {

    /*
    Fills what the device needs to make the detection rays: the cameras, the cubemap of the resolution, the space the rays
    are in. To call once the phase has begun (PzPhaseBegin), a detection phase with post detection and a cubemap projection.
    Returns false (and error tells why, a static text, can be null) when the detection can not run on a GPU: the phase is
    not a detection, it probes, it uses the eco spherical projection, more than 256 cameras, the cameras it has seen
    (the other transparency passes) are skipped...
    */
    presenz_plugin_sdk_EXPORT bool PzGpuDetectGetParams(PzDetectParams& params, const char** error = nullptr);

    /*
    The SDK counts the rays that were shot through each pixel and the hits it got back, the detection uses them for the
    alpha of the background. A renderer that makes its own rays tells how many of them were valid (pz_detect_ray returned 1)
    for each pixel: width * height counters (the resolution of PzDetectParams), added to the ones of the SDK.
    */
    presenz_plugin_sdk_EXPORT void PzGpuDetectAddShotRays(const uint32_t* counts);

    /*A hit of the device as the sample PzProcessDetectSample takes (the sample index is the camera of the ray)*/
    inline PzDetectSample PzGpuDetectHitToSample(const PzDetectHit& hit)
    {
        PzDetectSample sample;
        sample.pixelX = hit.x;
        sample.pixelY = hit.y;
        sample.sampleIndex = hit.camera;
        sample.hitPoint = NozPoint(hit.position.x, hit.position.y, hit.position.z);
        sample.hitNormal = NozPoint(hit.normal.x, hit.normal.y, hit.normal.z);
        sample.isChaotic = (hit.flags & PZ_HIT_CHAOTIC) != 0;
        sample.isVolumetric = (hit.flags & PZ_HIT_VOLUMETRIC) != 0;
        sample.isHair = (hit.flags & PZ_HIT_HAIR) != 0;
        sample.isThin = (hit.flags & PZ_HIT_THIN) != 0;
        sample.isEnvironment = (hit.flags & PZ_HIT_ENVIRONMENT) != 0;
        if (hit.flags & PZ_HIT_GLASS)
            sample.transpType = DST_glass;
        else if (hit.flags & PZ_HIT_STENCIL_TRANSP)
            sample.transpType = DST_stencilTransp;
        return sample;
    }

}
using namespace PRESENZ_VERSION_NS;
}
}

#endif
