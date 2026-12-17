/*Deprecated: the old name of kernels/pz_render_sampler.h, the code the CPU and the GPUs share. Include that header and use
the names without gpu (pz_gpu_x -> pz_x, PZ_GPU_X -> PZ_X, PzGpuX -> PzX, PzGpuBendRay -> PzRenderBendRay).
Kept for the renderers built against the old names (RenderMan XPU); removed once they are migrated.*/
#ifndef PZ_GPU_RENDER_SAMPLER_COMPAT_H
#define PZ_GPU_RENDER_SAMPLER_COMPAT_H

#include "pz_gpu_render.h"

#include "../kernels/pz_render_sampler.h"

#define pz_gpu_render_jitter pz_render_jitter

#endif /*PZ_GPU_RENDER_SAMPLER_COMPAT_H*/
