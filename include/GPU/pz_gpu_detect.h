/*Deprecated: the old name of kernels/pz_detect.h, the code the CPU and the GPUs share. Include that header and use
the names without gpu (pz_gpu_x -> pz_x, PZ_GPU_X -> PZ_X, PzGpuX -> PzX, PzGpuBendRay -> PzRenderBendRay).
Kept for the renderers built against the old names (RenderMan XPU); removed once they are migrated.*/
#ifndef PZ_GPU_DETECT_COMPAT_H
#define PZ_GPU_DETECT_COMPAT_H

#if defined(PZ_GPU_FLOAT_TAN) && !defined(PZ_FLOAT_TAN)
    #define PZ_FLOAT_TAN
#endif
#if defined(PZ_GPU_REAL_DOUBLE) && !defined(PZ_REAL_DOUBLE)
    #define PZ_REAL_DOUBLE
#endif
#if defined(PZ_GPU_REAL_FLOAT) && !defined(PZ_REAL_FLOAT)
    #define PZ_REAL_FLOAT
#endif

#include "../kernels/pz_detect.h"

#if defined(PZ_FLOAT_TAN) && !defined(PZ_GPU_FLOAT_TAN)
    #define PZ_GPU_FLOAT_TAN
#endif
#if defined(PZ_REAL_DOUBLE) && !defined(PZ_GPU_REAL_DOUBLE)
    #define PZ_GPU_REAL_DOUBLE
#endif
#if defined(PZ_REAL_FLOAT) && !defined(PZ_GPU_REAL_FLOAT)
    #define PZ_GPU_REAL_FLOAT
#endif

#define PZ_GPU_ATOMIC_ADD                     PZ_ATOMIC_ADD
#define PZ_GPU_CUBE_MINUS_X                   PZ_CUBE_MINUS_X
#define PZ_GPU_CUBE_MINUS_Y                   PZ_CUBE_MINUS_Y
#define PZ_GPU_CUBE_MINUS_Z                   PZ_CUBE_MINUS_Z
#define PZ_GPU_CUBE_PLUS_X                    PZ_CUBE_PLUS_X
#define PZ_GPU_CUBE_PLUS_Y                    PZ_CUBE_PLUS_Y
#define PZ_GPU_CUBE_PLUS_Z                    PZ_CUBE_PLUS_Z
#define PZ_GPU_DETECT_VERSION                 PZ_DETECT_VERSION
#define PZ_GPU_FACE_MINUS_X                   PZ_FACE_MINUS_X
#define PZ_GPU_FACE_MINUS_Y                   PZ_FACE_MINUS_Y
#define PZ_GPU_FACE_MINUS_Z                   PZ_FACE_MINUS_Z
#define PZ_GPU_FACE_PLUS_X                    PZ_FACE_PLUS_X
#define PZ_GPU_FACE_PLUS_Y                    PZ_FACE_PLUS_Y
#define PZ_GPU_FACE_PLUS_Z                    PZ_FACE_PLUS_Z
#define PZ_GPU_FUNC                           PZ_FUNC
#define PZ_GPU_HIT_CHAOTIC                    PZ_HIT_CHAOTIC
#define PZ_GPU_HIT_ENVIRONMENT                PZ_HIT_ENVIRONMENT
#define PZ_GPU_HIT_GLASS                      PZ_HIT_GLASS
#define PZ_GPU_HIT_HAIR                       PZ_HIT_HAIR
#define PZ_GPU_HIT_STENCIL_TRANSP             PZ_HIT_STENCIL_TRANSP
#define PZ_GPU_HIT_VOLUMETRIC                 PZ_HIT_VOLUMETRIC
#define PZ_GPU_MAX_CAMERAS                    PZ_MAX_CAMERAS
#define PZ_GPU_PI_OVER_4                      PZ_PI_OVER_4
#define PZ_GPU_PROJECTION_CUBEMAP             PZ_PROJECTION_CUBEMAP
#define PZ_GPU_PROJECTION_HOMOGENEOUS_CUBEMAP PZ_PROJECTION_HOMOGENEOUS_CUBEMAP
#define PZ_GPU_R                              PZ_R
#define PzGpuCubeFace                         PzCubeFace
#define PzGpuDetectCamera                     PzDetectCamera
#define PzGpuDetectHit                        PzDetectHit
#define PzGpuDetectHitBuffer                  PzDetectHitBuffer
#define PzGpuDetectParams                     PzDetectParams
#define PzGpuDetectRay                        PzDetectRay
#define PzGpuFaceFlags                        PzFaceFlags
#define PzGpuFloat3                           PzFloat3
#define PzGpuHitFlags                         PzHitFlags
#define PzGpuProjection                       PzProjection
#define PzGpuReal                             PzReal
#define PzGpuBendRay                          PzRenderBendRay
#define pz_gpu_camera_takes_direction         pz_camera_takes_direction
#define pz_gpu_cube_face                      pz_cube_face
#define pz_gpu_detect_hit_push                pz_detect_hit_push
#define pz_gpu_detect_ray                     pz_detect_ray
#define pz_gpu_face_grid                      pz_face_grid
#define pz_gpu_float3                         pz_float3
#define pz_gpu_grid_to_tangent                pz_grid_to_tangent
#define pz_gpu_grid_to_tangent_derivative     pz_grid_to_tangent_derivative
#define pz_gpu_ray_meets_sphere               pz_ray_meets_sphere
#define pz_gpu_transform_direction            pz_transform_direction
#define pz_gpu_transform_point                pz_transform_point

#endif /*PZ_GPU_DETECT_COMPAT_H*/
