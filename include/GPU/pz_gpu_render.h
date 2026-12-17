/*Deprecated: the old name of kernels/pz_render.h, the code the CPU and the GPUs share. Include that header and use
the names without gpu (pz_gpu_x -> pz_x, PZ_GPU_X -> PZ_X, PzGpuX -> PzX, PzGpuBendRay -> PzRenderBendRay).
Kept for the renderers built against the old names (RenderMan XPU); removed once they are migrated.*/
#ifndef PZ_GPU_RENDER_COMPAT_H
#define PZ_GPU_RENDER_COMPAT_H

#include "pz_gpu_detect.h"

#include "../kernels/pz_render.h"

#define PZ_GPU_PLAQUE_CHAOTIC                  PZ_PLAQUE_CHAOTIC
#define PZ_GPU_PLAQUE_ESTIMATED                PZ_PLAQUE_ESTIMATED
#define PZ_GPU_PLAQUE_HAIR                     PZ_PLAQUE_HAIR
#define PZ_GPU_PLAQUE_NONE                     PZ_PLAQUE_NONE
#define PZ_GPU_PLAQUE_VOLUMETRIC               PZ_PLAQUE_VOLUMETRIC
#define PZ_GPU_RENDER_VERSION                  PZ_RENDER_VERSION
#define PZ_GPU_TRANSP_GLASS                    PZ_TRANSP_GLASS
#define PZ_GPU_TRANSP_OPAQUE                   PZ_TRANSP_OPAQUE
#define PZ_GPU_TRANSP_STENCIL_OPAQUE           PZ_TRANSP_STENCIL_OPAQUE
#define PZ_GPU_TRANSP_STENCIL_TRANSP           PZ_TRANSP_STENCIL_TRANSP
#define PZ_GPU_UNDERSCAN_NUM                   PZ_UNDERSCAN_NUM
#define PzGpuPlaque                            PzPlaque
#define PzGpuPlaqueFlags                       PzPlaqueFlags
#define PzGpuRenderParams                      PzRenderParams
#define PzGpuRenderRay                         PzRenderRay
#define PzGpuTransp                            PzTransp
#define pz_gpu_add                             pz_add
#define pz_gpu_bend_ray                        pz_bend_ray
#define pz_gpu_bend_ray_from                   pz_bend_ray_from
#define pz_gpu_center_direction                pz_center_direction
#define pz_gpu_clamp01                         pz_clamp01
#define pz_gpu_cross                           pz_cross
#define pz_gpu_cube_face_from_dir              pz_cube_face_from_dir
#define pz_gpu_dir_uv                          pz_dir_uv
#define pz_gpu_distance                        pz_distance
#define pz_gpu_distance_d                      pz_distance_d
#define pz_gpu_distance_from_camera            pz_distance_from_camera
#define pz_gpu_dot                             pz_dot
#define pz_gpu_double_reflectance_transmitance pz_double_reflectance_transmitance
#define pz_gpu_eye_shift_factor                pz_eye_shift_factor
#define pz_gpu_fresnel                         pz_fresnel
#define pz_gpu_length                          pz_length
#define pz_gpu_mat_point                       pz_mat_point
#define pz_gpu_mat_vector                      pz_mat_vector
#define pz_gpu_mul                             pz_mul
#define pz_gpu_neg                             pz_neg
#define pz_gpu_normalize                       pz_normalize
#define pz_gpu_pixel_center_uv                 pz_pixel_center_uv
#define pz_gpu_plane_intersect                 pz_plane_intersect
#define pz_gpu_plaque_transp                   pz_plaque_transp
#define pz_gpu_ray_derivatives_from_uv         pz_ray_derivatives_from_uv
#define pz_gpu_ray_from_uv                     pz_ray_from_uv
#define pz_gpu_ray_min_max_z                   pz_ray_min_max_z
#define pz_gpu_reflect_dir                     pz_reflect_dir
#define pz_gpu_render_ray                      pz_render_ray
#define pz_gpu_shifted_specular_point          pz_shifted_specular_point
#define pz_gpu_should_shade                    pz_should_shade
#define pz_gpu_smoothstep                      pz_smoothstep
#define pz_gpu_sub                             pz_sub
#define pz_gpu_tangent_to_grid                 pz_tangent_to_grid
#define pz_gpu_valid_evaluation                pz_valid_evaluation
#define pz_gpu_valid_eye_evaluation            pz_valid_eye_evaluation
#define pz_gpu_z_matters                       pz_z_matters

#endif /*PZ_GPU_RENDER_COMPAT_H*/
