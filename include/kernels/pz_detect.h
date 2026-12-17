#ifndef PZ_DETECT_H
#define PZ_DETECT_H
/* a guard by name, not #pragma once: the file can be reached by two include paths (a package, a build tree) */
/*
PresenZ detection phase, the part a GPU renderer runs itself: the camera rays, and the hits it reports back.

Plain C, compiled as CUDA, HIP, SYCL (oneAPI) or C++ (the same file in the kernels of the renderer, in the CPU backends and in the
tests of the SDK, so that the three can be compared): no include of the SDK, no allocation, no virtual call. Same
conventions as src/trace_common.h of the raytracer (PZ_FUNC for RT_FUNC).

How a renderer uses it (the detection is a "post detection": the hits are recorded as they are, nothing is probed, the
SDK chooses the camera of each hit afterwards, see PzSetPostDetection):

  1. host:   PzGpuDetectGetParams(&params)            (PzGpuDetectApi.h) once the phase has begun, copy it to the device
  2. device: for every pixel (x, y) and camera c: pz_detect_ray(&params, x, y, c, &ray)
             trace the ray with the shaders of the renderer, as the CPU does: one hit per surface the ray stops
             on, and the surfaces tagged as glass / the transparent ones let the ray go on (the SDK would
             return the same decision, see PZ_HIT_* below)
             pz_detect_hit_push(&buffer, &hit) for each hit that has to be detected
  3. host:   download the hits, PzGpuDetectHitToSample + PzProcessDetectSample for each one (PzGpuDetectApi.h),
             PzGpuDetectAddShotRays with the number of rays that were valid for each pixel.

The ray of the camera c through the pixel (x, y) is the one PzGetRayDetectPhase(c, x, y) gives (the tests of the SDK
compare them): the sample index of a detection ray is the index of its camera.
*/

#include <stdint.h>

#if defined(__CUDACC__) || defined(__HIPCC__)
    #define PZ_FUNC __device__ __forceinline__
    #define PZ_ATOMIC_ADD(pointer, value) atomicAdd((pointer), (value))
#elif defined(SYCL_LANGUAGE_VERSION) || defined(__SYCL_DEVICE_ONLY__)
    /* oneAPI: a SYCL kernel, the counter is in the global memory of the device */
    #include <math.h>
    #include <sycl/sycl.hpp>
    #define PZ_FUNC static inline
    #define PZ_ATOMIC_ADD(pointer, value)         (sycl::atomic_ref<uint32_t, sycl::memory_order::relaxed, sycl::memory_scope::device, sycl::access::address_space::generic_space>(*(pointer)).fetch_add((uint32_t)(value)))
#else
    #include <math.h>
    #define PZ_FUNC static inline
    #if defined(_MSC_VER)
        #include <intrin.h>
        #define PZ_ATOMIC_ADD(pointer, value) ((uint32_t)_InterlockedExchangeAdd((volatile long*)(pointer), (long)(value)))
    #else
        #define PZ_ATOMIC_ADD(pointer, value) __atomic_fetch_add((pointer), (value), __ATOMIC_RELAXED)
    #endif
#endif

/*
PzReal: the precision of the values the SDK computes in double (the hit distance, the uv of a direction, the jitter, the
Fresnel terms ...). double by default, the same as the CPU. PZ_REAL_FLOAT makes it a float: faster on GPUs that run FP64 at
a fraction of FP32 (every consumer one), and the only choice for SYCL, since Intel Arc / Battlemage have no FP64 at all (a
double in a kernel fails to build). PZ_REAL_DOUBLE forces double, even for SYCL. The renderer must define it the same
way for every file that includes these headers (PzRenderBendRay changes size), host and kernels.
Write the constants of an expression with PZ_R(): 0.5 alone is a double, and makes the whole expression a double.
*/
#if !defined(PZ_REAL_FLOAT) && !defined(PZ_REAL_DOUBLE)
    #if defined(SYCL_LANGUAGE_VERSION) || defined(__SYCL_DEVICE_ONLY__)
        #define PZ_REAL_FLOAT
    #endif
#endif
#ifdef PZ_REAL_FLOAT
typedef float PzReal;
#else
typedef double PzReal;
#endif
#define PZ_R(x) ((PzReal)(x))

/*Bump when the structures change: the renderer compares it with PzGpuDetectGetParams(). Rebuild its kernels too.*/
#define PZ_DETECT_VERSION 1

/*The most cameras of a detection (the camera index is a uint8_t)*/
#define PZ_MAX_CAMERAS 256

typedef struct PzFloat3
{
    float x, y, z;
} PzFloat3;

/*The cubemap projection of the detection (PresenZ::Camera::ProjectionMode, the eco spherical one is not supported)*/
enum PzProjection
{
    PZ_PROJECTION_CUBEMAP = 1,
    PZ_PROJECTION_HOMOGENEOUS_CUBEMAP = 2
};

/*What PzDetectCamera::faces says about the directions a camera takes*/
enum PzFaceFlags
{
    PZ_FACE_PLUS_X = 1 << 0,
    PZ_FACE_MINUS_X = 1 << 1,
    PZ_FACE_PLUS_Y = 1 << 2,
    PZ_FACE_MINUS_Y = 1 << 3,
    PZ_FACE_PLUS_Z = 1 << 4,
    PZ_FACE_MINUS_Z = 1 << 5
};

typedef struct PzDetectCamera
{
    PzFloat3 origin;     /*position of the camera in the space of the rays (before toUser)*/
    PzFloat3 viewOrigin; /*position in view space: the clipping sphere is tested with it*/
    PzFloat3 normal;     /*scanning mesh: the normal a ray has to face*/
    uint8_t valid;          /*0: no ray (negative priority, or a draft detection: only the first camera)*/
    uint8_t faces;          /*PzFaceFlags: the directions of the cameras that scan the faces of the box*/
    uint8_t padding[2];
} PzDetectCamera;

typedef struct PzDetectParams
{
    uint32_t version; /*PZ_DETECT_VERSION*/
    uint32_t width;   /*rendering resolution, the one of the pixels the rays go through*/
    uint32_t height;
    uint32_t numCameras;
    int projection;          /*PzProjection*/
    int scaledDerivatives;   /*RDT_SCALED: 0: the derivatives do not follow the normalization of the ray, 1: they do (Arnold, V-Ray)*/
    int scanningMesh;        /*the cameras have a normal (window shapes) instead of faces*/
    int allDirections;       /*every camera takes every direction (rendering inside and outside the zone of view)*/
    int clipperEnabled;      /*the clipping sphere is used (only when the cameras are outside of it)*/
    float clipperRadius;     /*in view space*/
    PzFloat3 clipperPosition;
    /*Rays of the space of the cameras to the space of the renderer, as the SDK does it: a point is m[0] * x + m[1] * y + m[2] * z + m[3],
    a direction the same without m[3] (the NozMatrix of the SDK, rows of 3)*/
    float toUser[4][3];
    PzDetectCamera cameras[PZ_MAX_CAMERAS];
} PzDetectParams;

typedef struct PzDetectRay
{
    PzFloat3 origin;
    PzFloat3 direction;
    PzFloat3 dDdx; /*derivatives of the direction, along x and y of the image*/
    PzFloat3 dDdy;
} PzDetectRay;

/*Cube faces of the atlas of the cubemap (3 x 2): the order is not the one of the SDK, only what each face does is*/
enum PzCubeFace
{
    PZ_CUBE_PLUS_X = 0,
    PZ_CUBE_PLUS_Z = 1,
    PZ_CUBE_MINUS_X = 2,
    PZ_CUBE_MINUS_Z = 3,
    PZ_CUBE_PLUS_Y = 4,
    PZ_CUBE_MINUS_Y = 5
};

/*The face the atlas coordinates (sx, sy in [-1, 1]) are on (cubeMapCamera.cpp: getCubeMapFaceFromXY)*/
PZ_FUNC int pz_cube_face(const float sx, const float sy)
{
    if (sy >= 0.0f) {
        if (sx < -(1.0f / 3.0f)) return PZ_CUBE_MINUS_Z;
        if (sx < (1.0f / 3.0f)) return PZ_CUBE_PLUS_Y;
        return PZ_CUBE_MINUS_Y;
    }
    if (sx < -(1.0f / 3.0f)) return PZ_CUBE_PLUS_X;
    if (sx < (1.0f / 3.0f)) return PZ_CUBE_PLUS_Z;
    return PZ_CUBE_MINUS_X;
}

/*The grid coordinates of the face (in [-1, 1]), "u" is the one of sx, "v" the one of sy (getCubemapFaceGridCoords)*/
PZ_FUNC void pz_face_grid(const int face, const float sx, const float sy, float* mu, float* mv)
{
    switch (face) {
        case PZ_CUBE_PLUS_X: *mu = 3.0f * sx + 2.0f; *mv = 2.0f * sy + 1.0f; break;
        case PZ_CUBE_PLUS_Z: *mu = -3.0f * sx; *mv = 2.0f * sy + 1.0f; break;
        case PZ_CUBE_MINUS_X: *mu = -3.0f * sx + 2.0f; *mv = 2.0f * sy + 1.0f; break;
        case PZ_CUBE_MINUS_Z: *mu = 3.0f * sx + 2.0f; *mv = 2.0f * sy - 1.0f; break;
        case PZ_CUBE_PLUS_Y: *mu = -3.0f * sx; *mv = -2.0f * sy + 1.0f; break;
        default: *mu = -3.0f * sx + 2.0f; *mv = 2.0f * sy - 1.0f; break;
    }
}

/*
The homogeneous cubemap keeps the grid linear in angle: tangent = tan(grid * pi / 4). Double by default, the same as the SDK;
PZ_FLOAT_TAN switches to float (faster on a GPU, a few ulp away).
*/
#define PZ_PI_OVER_4 0.785398163397448275f

PZ_FUNC float pz_grid_to_tangent(const float grid, const int projection)
{
    if (projection != PZ_PROJECTION_HOMOGENEOUS_CUBEMAP) return grid;
#ifdef PZ_FLOAT_TAN
    return tanf(grid * PZ_PI_OVER_4);
#else
    return (float)tan((PzReal)grid * (PzReal)PZ_PI_OVER_4);
#endif
}

PZ_FUNC float pz_grid_to_tangent_derivative(const float grid, const int projection)
{
    if (projection != PZ_PROJECTION_HOMOGENEOUS_CUBEMAP) return 1.0f;
#ifdef PZ_FLOAT_TAN
    const float t = tanf(grid * PZ_PI_OVER_4);
    return PZ_PI_OVER_4 * (1.0f + t * t);
#else
    const PzReal t = tan((PzReal)grid * (PzReal)PZ_PI_OVER_4);
    return (float)((PzReal)PZ_PI_OVER_4 * (PZ_R(1.0) + t * t));
#endif
}

PZ_FUNC PzFloat3 pz_float3(const float x, const float y, const float z)
{
    PzFloat3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    return v;
}

/*A point / a direction of the space of the cameras in the one of the renderer*/
PZ_FUNC PzFloat3 pz_transform_point(const PzDetectParams* p, const PzFloat3 v)
{
    return pz_float3(p->toUser[0][0] * v.x + p->toUser[1][0] * v.y + p->toUser[2][0] * v.z + p->toUser[3][0],
                         p->toUser[0][1] * v.x + p->toUser[1][1] * v.y + p->toUser[2][1] * v.z + p->toUser[3][1],
                         p->toUser[0][2] * v.x + p->toUser[1][2] * v.y + p->toUser[2][2] * v.z + p->toUser[3][2]);
}

PZ_FUNC PzFloat3 pz_transform_direction(const PzDetectParams* p, const PzFloat3 v)
{
    return pz_float3(p->toUser[0][0] * v.x + p->toUser[1][0] * v.y + p->toUser[2][0] * v.z,
                         p->toUser[0][1] * v.x + p->toUser[1][1] * v.y + p->toUser[2][1] * v.z,
                         p->toUser[0][2] * v.x + p->toUser[1][2] * v.y + p->toUser[2][2] * v.z);
}

/*Does a camera take this direction (TCameraViewInfos::checkCamDirection)*/
PZ_FUNC int pz_camera_takes_direction(const PzDetectParams* p, const PzDetectCamera* camera, const PzFloat3 d)
{
    const float eps = 1.0e-4f; /*NOZ_EPSILON*/
    if (p->scanningMesh) return (camera->normal.x * d.x + camera->normal.y * d.y + camera->normal.z * d.z) > 0.0f;
    if (p->allDirections) return 1;
    const uint8_t f = camera->faces;
    if ((f & PZ_FACE_PLUS_X) && (d.x + eps) >= 0.0f) return 1;
    if ((f & PZ_FACE_PLUS_Y) && (d.y + eps) >= 0.0f) return 1;
    if ((f & PZ_FACE_PLUS_Z) && (d.z + eps) >= 0.0f) return 1;
    if ((f & PZ_FACE_MINUS_X) && (d.x - eps) < 0.0f) return 1;
    if ((f & PZ_FACE_MINUS_Y) && (d.y - eps) < 0.0f) return 1;
    if ((f & PZ_FACE_MINUS_Z) && (d.z - eps) < 0.0f) return 1;
    return 0;
}

/*Does a ray meet the clipping sphere (checkRaySphere)*/
PZ_FUNC int pz_ray_meets_sphere(const PzFloat3 origin, const PzFloat3 direction, const PzFloat3 center, const float radius)
{
    const float mx = origin.x - center.x;
    const float my = origin.y - center.y;
    const float mz = origin.z - center.z;
    const float b = mx * direction.x + my * direction.y + mz * direction.z;
    const float c = mx * mx + my * my + mz * mz - radius * radius;
    const float discriminant = b * b - c;
    if (discriminant < 1.192092896e-07f) return 0; /*FLT_EPSILON*/
    const float delta = sqrtf(discriminant);
    const float t1 = -b - delta;
    const float t2 = -b + delta;
    return !(t1 < 0.0f && t2 < 0.0f);
}

/*
The ray of the camera 'camera' through the pixel (x, y) in the space of the cameras, before toUser (pz_detect_ray below).
Returns 0 when there is none. The CPU calls it directly (PzGetRayDetectPhase): it applies toUser only when the space of the
renderer is not the one of the cameras, so that an identity matrix does not touch the values (a -0 stays a -0).
*/
PZ_FUNC int pz_detect_ray_local(const PzDetectParams* p, const uint32_t x, const uint32_t y, const uint32_t camera, PzDetectRay* ray)
{
    if (x >= p->width || y >= p->height || camera >= p->numCameras || camera >= PZ_MAX_CAMERAS) return 0;
    const PzDetectCamera* cam = &p->cameras[camera];
    if (!cam->valid) return 0;

    /*the center of the pixel, the atlas coordinates of the face*/
    const float u = (float)(((PzReal)x + PZ_R(0.5)) / (PzReal)p->width);
    const float v = (float)(((PzReal)y + PZ_R(0.5)) / (PzReal)p->height);
    const float sx = u * 2.0f - 1.0f;
    const float sy = v * 2.0f - 1.0f;
    const int face = pz_cube_face(sx, sy);

    float mu, mv;
    pz_face_grid(face, sx, sy, &mu, &mv);
    const float tu = pz_grid_to_tangent(mu, p->projection);
    const float tv = pz_grid_to_tangent(mv, p->projection);

    const float one_minus_eps = 1.0f - 1.192092896e-07f;
    PzFloat3 d;
    PzFloat3 dx, dy; /*constant derivatives of a plain cubemap*/
    switch (face) {
        case PZ_CUBE_PLUS_X:
            d = pz_float3(1.0f, one_minus_eps * tv, one_minus_eps * tu);
            dx = pz_float3(0.0f, 0.0f, 3.0f);
            dy = pz_float3(0.0f, 2.0f, 0.0f);
            break;
        case PZ_CUBE_PLUS_Z:
            d = pz_float3(one_minus_eps * tu, one_minus_eps * tv, 1.0f);
            dx = pz_float3(-3.0f, 0.0f, 0.0f);
            dy = pz_float3(0.0f, 2.0f, 0.0f);
            break;
        case PZ_CUBE_MINUS_X:
            d = pz_float3(-1.0f, one_minus_eps * tv, one_minus_eps * tu);
            dx = pz_float3(0.0f, 0.0f, -3.0f);
            dy = pz_float3(0.0f, 2.0f, 0.0f);
            break;
        case PZ_CUBE_MINUS_Z:
            d = pz_float3(one_minus_eps * tu, one_minus_eps * tv, -1.0f);
            dx = pz_float3(3.0f, 0.0f, 0.0f);
            dy = pz_float3(0.0f, 2.0f, 0.0f);
            break;
        case PZ_CUBE_PLUS_Y:
            d = pz_float3(one_minus_eps * tu, 1.0f, one_minus_eps * tv);
            dx = pz_float3(-3.0f, 0.0f, 0.0f);
            dy = pz_float3(0.0f, 0.0f, -2.0f);
            break;
        default: /*minus Y*/
            d = pz_float3(one_minus_eps * tu, -1.0f, one_minus_eps * tv);
            dx = pz_float3(-3.0f, 0.0f, 0.0f);
            dy = pz_float3(0.0f, 0.0f, 2.0f);
            break;
    }

    /*the SDK divides a vector with a multiplication by the inverse (NozPoint::operator/=)*/
    const float length = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    const float inverse_length = 1.0f / length;
    d.x *= inverse_length;
    d.y *= inverse_length;
    d.z *= inverse_length;

    /*same order of operations as computeCamRayDerivatesFromUV, so that the values are the same to the bit*/
    const float du = pz_grid_to_tangent_derivative(mu, p->projection);
    const float dv = pz_grid_to_tangent_derivative(mv, p->projection);
    const float inverse_derivative_length = 1.0f / (p->scaledDerivatives ? length : 1.0f);
    dx.x = ((dx.x * du) * one_minus_eps) * inverse_derivative_length;
    dx.y = ((dx.y * du) * one_minus_eps) * inverse_derivative_length;
    dx.z = ((dx.z * du) * one_minus_eps) * inverse_derivative_length;
    dy.x = ((dy.x * dv) * one_minus_eps) * inverse_derivative_length;
    dy.y = ((dy.y * dv) * one_minus_eps) * inverse_derivative_length;
    dy.z = ((dy.z * dv) * one_minus_eps) * inverse_derivative_length;

    if (!pz_camera_takes_direction(p, cam, d)) return 0;
    if (p->clipperEnabled && !pz_ray_meets_sphere(cam->viewOrigin, d, p->clipperPosition, p->clipperRadius)) return 0;

    ray->origin = cam->origin;
    ray->direction = d;
    ray->dDdx = dx;
    ray->dDdy = dy;
    return 1;
}

/*A ray of the space of the cameras in the one of the renderer (toUser)*/
PZ_FUNC void pz_detect_ray_to_user(const PzDetectParams* p, PzDetectRay* ray)
{
    ray->origin = pz_transform_point(p, ray->origin);
    ray->direction = pz_transform_direction(p, ray->direction);
    ray->dDdx = pz_transform_direction(p, ray->dDdx);
    ray->dDdy = pz_transform_direction(p, ray->dDdy);
}

/*
The ray of the camera 'camera' through the pixel (x, y), in the space of the renderer. Returns 0 when there is none (the SDK
gives an invalid ray: the renderer does not trace it, and does not count it in PzGpuDetectAddShotRays).
*/
PZ_FUNC int pz_detect_ray(const PzDetectParams* p, const uint32_t x, const uint32_t y, const uint32_t camera, PzDetectRay* ray)
{
    if (!pz_detect_ray_local(p, x, y, camera, ray)) return 0;
    pz_detect_ray_to_user(p, ray);
    return 1;
}

/*
What the renderer reports for a hit of a detection ray. Same fields as PresenZ::DetectSample::PzDetectSample, in 32 bytes;
the sample index is the camera of the ray. Positions and normals in the space of the renderer (PzSetSampleSpace).
*/
enum PzHitFlags
{
    PZ_HIT_CHAOTIC = 1 << 0,
    PZ_HIT_GLASS = 1 << 1,        /*tagged as glass: the SDK detects a transparent plaque and the ray goes on*/
    PZ_HIT_VOLUMETRIC = 1 << 2,
    PZ_HIT_HAIR = 1 << 3,
    PZ_HIT_ENVIRONMENT = 1 << 4,  /*the ray hit nothing: the point is at the max distance*/
    PZ_HIT_STENCIL_TRANSP = 1 << 5, /*partly see-through: the ray goes on*/
    PZ_HIT_THIN = 1 << 6           /*tagged as thin geometry (a sheet seen from both sides, PzDetectSample::isThin)*/
};

typedef struct PzDetectHit
{
    PzFloat3 position;
    PzFloat3 normal;
    uint16_t x;
    uint16_t y;
    uint8_t camera;
    uint8_t flags; /*PzHitFlags*/
    uint16_t padding;
} PzDetectHit;

/*The hits of a launch: the renderer allocates 'capacity' of them, the counter is read back after the launch*/
typedef struct PzDetectHitBuffer
{
    PzDetectHit* hits;
    uint32_t* count;  /*number of hits asked for, can be more than capacity*/
    uint32_t capacity;
    uint32_t padding;
} PzDetectHitBuffer;

/*Adds a hit. When the buffer is full the hit is lost, but counted: the host sees count > capacity and runs the launch again with a smaller batch.*/
PZ_FUNC void pz_detect_hit_push(const PzDetectHitBuffer* buffer, const PzDetectHit* hit)
{
    const uint32_t index = (uint32_t)PZ_ATOMIC_ADD(buffer->count, 1u);
    if (index < buffer->capacity) buffer->hits[index] = *hit;
}

#endif /* PZ_DETECT_H */
