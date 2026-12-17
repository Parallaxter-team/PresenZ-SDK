#ifndef PZ_RENDER_SAMPLER_H
#define PZ_RENDER_SAMPLER_H
/*
The jitter of a camera ray inside its pixel: the OpenQMC PmjBn sampler the SDK uses (PzGetRayRenderPhase(sampleIndex, x, y)).
OpenQMC compiles for CUDA and HIP (OQMC_HOST_DEVICE), so the same code runs on the host and on the device: this header is
the only one of the GPU headers that needs C++ and OpenQMC. The cache is the one of PzGpuRenderGetSamplerCache, copied to the
device.
*/

/* OpenQMC marks its functions for the device with CUDA only. For HIP every function of OpenQMC and of this file is made callable
   from the device, whatever its marker. */
#if defined(__HIPCC__)
/* the headers of the system come first, they keep their own markers (and the asserts of OpenQMC are not for a device) */
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <type_traits>
#pragma clang force_cuda_host_device begin
#ifndef NDEBUG
#define PZ_NDEBUG_SET
#define NDEBUG
#include <cassert>
#endif
#endif

#include <oqmc/pmjbn.h>

#include "pz_render.h"

/*The point of the pixel the sample 'sample_index' of the pixel goes through (0..1 in x and y)*/
OQMC_HOST_DEVICE inline void pz_render_jitter(const void *cache, const PzPlaque *plaque, const int sample_index, PzReal *in_pixel_x, PzReal *in_pixel_y)
{
    const oqmc::PmjBnSampler base(plaque->x, plaque->y, 0, sample_index, cache);
    const oqmc::PmjBnSampler domain = base.newDomain(plaque->cam);
    float sample[2];
    domain.drawSample<2>(sample);
    *in_pixel_x = sample[0];
    *in_pixel_y = sample[1];
}

#if defined(__HIPCC__)
#pragma clang force_cuda_host_device end
#ifdef PZ_NDEBUG_SET
#undef PZ_NDEBUG_SET
#undef NDEBUG
#include <cassert>
#endif
#endif

#endif /* PZ_RENDER_SAMPLER_H */
