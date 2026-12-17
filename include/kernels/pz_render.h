#ifndef PZ_RENDER_H
#define PZ_RENDER_H
/*
PresenZ render phase, the part a GPU renderer runs itself: what the SDK answers to a renderer for each hit of a camera ray.

Same conventions as pz_detect.h (plain C, compiled as CUDA, HIP or C++, no SDK include). Every function is a port of
the function of the SDK it names, with the data it reads (the plaque of the pixel, the cameras, the view, the specular
point) in two structures the host fills once the render phase has begun (PzGpuRenderApi.h):

  - PzRenderParams : the view, the specular point, the cameras. One for the render.
  - PzPlaque       : what the detection found for a pixel (the table, one per pixel of the block that is rendered).

What a renderer does at a hit of a camera ray, as the CPU does with the SDK:

  pz_valid_eye_evaluation()           PzIsValidEyeEvaluation   the eye of the tagged surfaces
  pz_valid_evaluation()               PzIsValidEvaluation      is the hit where the plaque of the pixel is
  pz_bend_ray()                       PzGetBendRayRenderPhase  the direction the shaders see: seen from the specular point
  pz_should_shade()                   PzShouldShade            glass: shade here, go through, or stop
  pz_double_reflectance_transmitance  PzGetDoubleReflectanceTransmitance

The numbers are the same as the SDK's up to the precision of the functions of the math library (acos, tan, powf ...):
the tests of the SDK (Tests/gpuRenderTest.cpp) compare them.
*/

#include "pz_detect.h"

#define PZ_RENDER_VERSION 2
#define PZ_UNDERSCAN_NUM 4

enum PzPlaqueFlags
{
    PZ_PLAQUE_ESTIMATED = 1 << 0,
    PZ_PLAQUE_HAIR = 1 << 1,
    PZ_PLAQUE_CHAOTIC = 1 << 2,
    PZ_PLAQUE_VOLUMETRIC = 1 << 3,
    PZ_PLAQUE_NONE = 1 << 4 /*the grid is bigger than the plaques the detection found: no ray for this pixel*/
};

/*The transparency of a plaque (PresenZ::DetectSample::DetectSample_transp)*/
enum PzTransp
{
    PZ_TRANSP_OPAQUE = 0,
    PZ_TRANSP_GLASS = 1,
    PZ_TRANSP_STENCIL_TRANSP = 2,
    PZ_TRANSP_STENCIL_OPAQUE = 3
};

/*What the detection found for a pixel of the block (PresenZ::BinIO::DetectPlaqueInfo), 40 bytes*/
typedef struct PzPlaque
{
    float z;
    float minZ; /*the ray starts there (view space)*/
    float maxZ; /*the plaque ends there (view space)*/
    PzFloat3 normal;
    uint16_t x; /*the pixel of the cubemap of the camera*/
    uint16_t y;
    uint8_t cam;
    uint8_t bestCam;
    uint8_t expSize; /*underscan index*/
    uint8_t transp;  /*PzTransp*/
    uint8_t flags;   /*PzPlaqueFlags*/
    uint8_t padding[3];
} PzPlaque;

typedef struct PzRenderParams
{
    uint32_t version; /*PZ_RENDER_VERSION*/
    uint32_t width;   /*rendering resolution (the pixels of the plaque table)*/
    uint32_t height;
    uint32_t numCameras;
    float outputWidth; /*resolution of the cubemap that is output*/
    float outputHeight;
    int projection;        /*PzProjection*/
    int scaledDerivatives; /*as PzDetectParams*/
    float renderScale;     /*view space = world space * renderScale*/
    int sampleInCameraSpace;  /*PzSetSampleSpace(Camera): the points and vectors the renderer gives are in camera space*/
    int userMatchesInternal;  /*isUserWorldSpaceMatchPresenZSpace(): no conversion between the world of the renderer and the one of PresenZ*/
    int moveCameraOrigin;     /*froxtrumRayOrigin == moveCameraOrigin: the rays start at the plaque*/
    int froxtrum;             /*the chaotic tags are used (PzSetFroxtrum)*/
    int transparencyPass;     /*PzSetRenderTransparencyMode: 0 regular, 1 opaque, 2 transp, 3 both*/
    int clipperEnabled;       /*the clipping sphere (only when it clips what is outside of it)*/
    float clipperRadius;
    PzFloat3 clipperPosition; /*view space*/
    int eye;                  /*PresenZ::Phase::Eye of the render: 1 left, 2 right*/
    int stereoMode;           /*PresenZ::Phase::StereoMode: 0 all, 1 tagged only, 2 non tagged only*/
    float IPD;
    float angleWithUpVector;
    float cosAngleWithUpVector;
    float mergeExp;
    PzFloat3 specularPointWorld;
    PzFloat3 cameraUpDir;
    /*Matrices as PzDetectParams::toUser: a point is m[0] * x + m[1] * y + m[2] * z + m[3], a vector the same without m[3]*/
    float camToWorld[4][3];
    float camToWorldUser[4][3];
    float worldUserToCam[4][3];
    float userToInternal[4][3];
    float internalToUser[4][3];
    float worldToView[4][3];
    float underscanFactors[PZ_UNDERSCAN_NUM];
    PzFloat3 cameraWorld[PZ_MAX_CAMERAS]; /*scanCams_WS*/
    PzFloat3 cameraView[PZ_MAX_CAMERAS];  /*scanCams_VS*/
    PzFloat3 cameraCamera[PZ_MAX_CAMERAS]; /*scanCams_CS: where the camera rays start*/
} PzRenderParams;

/*PzCameraRay of PzGetRayRenderPhase, in the space of the renderer*/
typedef struct PzRenderRay
{
    PzFloat3 origin;
    PzFloat3 direction;
    PzFloat3 dDdx;
    PzFloat3 dDdy;
    float minZ; /*the ray starts at this distance (when the origin is not moved to the plaque)*/
} PzRenderRay;

typedef struct PzRenderBendRay
{
    PzFloat3 dir;
    PzFloat3 dDdx;
    PzFloat3 dDdy;
    PzReal wHitDistance;
    int valid;
} PzRenderBendRay;

/* ------------------------------------------------------------------------------------------------ math */

PZ_FUNC PzFloat3 pz_add(const PzFloat3 a, const PzFloat3 b)
{
    return pz_float3(a.x + b.x, a.y + b.y, a.z + b.z);
}
PZ_FUNC PzFloat3 pz_sub(const PzFloat3 a, const PzFloat3 b)
{
    return pz_float3(a.x - b.x, a.y - b.y, a.z - b.z);
}
PZ_FUNC PzFloat3 pz_mul(const PzFloat3 a, const float f)
{
    return pz_float3(a.x * f, a.y * f, a.z * f);
}
PZ_FUNC PzFloat3 pz_neg(const PzFloat3 a)
{
    return pz_float3(-a.x, -a.y, -a.z);
}
PZ_FUNC float pz_dot(const PzFloat3 a, const PzFloat3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
PZ_FUNC PzFloat3 pz_cross(const PzFloat3 a, const PzFloat3 b)
{
    return pz_float3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
PZ_FUNC float pz_length(const PzFloat3 a)
{
    return sqrtf(a.x * a.x + a.y * a.y + a.z * a.z);
}
/*NozVecNormalize: a multiplication by the inverse*/
PZ_FUNC PzFloat3 pz_normalize(const PzFloat3 a)
{
    float inverse = pz_length(a);
    if (inverse != 0.0f) {
        inverse = 1.0f / inverse;
    }
    return pz_float3(a.x * inverse, a.y * inverse, a.z * inverse);
}
PZ_FUNC float pz_distance(const PzFloat3 a, const PzFloat3 b)
{
    return pz_length(pz_sub(a, b));
}
/*NozVecDist_d: the same in double*/
PZ_FUNC PzReal pz_distance_d(const PzFloat3 a, const PzFloat3 b)
{
    const PzReal x = (PzReal)a.x - (PzReal)b.x;
    const PzReal y = (PzReal)a.y - (PzReal)b.y;
    const PzReal z = (PzReal)a.z - (PzReal)b.z;
    return sqrt(x * x + y * y + z * z);
}

PZ_FUNC PzFloat3 pz_mat_point(const float (*m)[3], const PzFloat3 v)
{
    return pz_float3(m[0][0] * v.x + m[1][0] * v.y + m[2][0] * v.z + m[3][0],
                         m[0][1] * v.x + m[1][1] * v.y + m[2][1] * v.z + m[3][1],
                         m[0][2] * v.x + m[1][2] * v.y + m[2][2] * v.z + m[3][2]);
}
PZ_FUNC PzFloat3 pz_mat_vector(const float (*m)[3], const PzFloat3 v)
{
    return pz_float3(m[0][0] * v.x + m[1][0] * v.y + m[2][0] * v.z,
                         m[0][1] * v.x + m[1][1] * v.y + m[2][1] * v.z,
                         m[0][2] * v.x + m[1][2] * v.y + m[2][2] * v.z);
}

/* ------------------------------------------------------------------------------------------------ the cubemap, backwards */

/*The face of a direction (cubeMapCamera.cpp: getCubeMapFaceFromDir)*/
PZ_FUNC int pz_cube_face_from_dir(const PzFloat3 d)
{
    const float ax = fabsf(d.x), ay = fabsf(d.y), az = fabsf(d.z);
    if (ax >= ay && ax >= az) {
        return d.x <= 0.0f ? PZ_CUBE_MINUS_X : PZ_CUBE_PLUS_X;
    }
    if (ay > ax && ay >= az) {
        return d.y <= 0.0f ? PZ_CUBE_MINUS_Y : PZ_CUBE_PLUS_Y;
    }
    return d.z <= 0.0f ? PZ_CUBE_MINUS_Z : PZ_CUBE_PLUS_Z;
}

PZ_FUNC PzReal pz_tangent_to_grid(const PzReal tangent, const int projection)
{
    return projection == PZ_PROJECTION_HOMOGENEOUS_CUBEMAP ? atan(tangent) / (PzReal)PZ_PI_OVER_4 : tangent;
}

/*The uv of a direction (computeUVFromCamRayDirection, the double version)*/
PZ_FUNC void pz_dir_uv(const PzFloat3 d, const int projection, PzReal *uval, PzReal *vval)
{
    const int face = pz_cube_face_from_dir(d);
    const PzReal e = (PzReal)1.192092896e-07f; /*FLT_EPSILON*/
    PzReal tu = PZ_R(0.0), tv = PZ_R(0.0), denom;
    switch (face) {
        case PZ_CUBE_PLUS_X:
            denom = fabs((PzReal)d.x) + e; tv = d.y / denom; tu = d.z / denom; break;
        case PZ_CUBE_PLUS_Z:
            denom = fabs((PzReal)d.z) + e; tu = -d.x / denom; tv = d.y / denom; break;
        case PZ_CUBE_MINUS_X:
            denom = fabs((PzReal)d.x) + e; tu = -d.z / denom; tv = d.y / denom; break;
        case PZ_CUBE_MINUS_Z:
            denom = fabs((PzReal)d.z) + e; tu = d.x / denom; tv = d.y / denom; break;
        case PZ_CUBE_PLUS_Y:
            denom = fabs((PzReal)d.y) + e; tu = -d.x / denom; tv = -d.z / denom; break;
        default:
            denom = fabs((PzReal)d.y) + e; tu = -d.x / denom; tv = d.z / denom; break;
    }
    const PzReal mu = pz_tangent_to_grid(tu, projection);
    const PzReal mv = pz_tangent_to_grid(tv, projection);
    /*not "half": a type of OpenCL C*/
    const PzReal one_half = PZ_R(0.5), third = PZ_R(3.0), two_thirds = PZ_R(2.0) / PZ_R(3.0);
    PzReal u = PZ_R(0.0), v = PZ_R(0.0);
    switch (face) {
        case PZ_CUBE_PLUS_X: v = mv * one_half - one_half; u = mu / third - two_thirds; break;
        case PZ_CUBE_PLUS_Z: u = mu / third; v = mv * one_half - one_half; break;
        case PZ_CUBE_MINUS_X: u = mu / third + two_thirds; v = mv * one_half - one_half; break;
        case PZ_CUBE_MINUS_Z: u = mu / third - two_thirds; v = mv * one_half + one_half; break;
        case PZ_CUBE_PLUS_Y: u = mu / third; v = mv * one_half + one_half; break;
        default: u = mu / third + two_thirds; v = mv * one_half + one_half; break;
    }
    *uval = (u + PZ_R(1.0)) / PZ_R(2.0);
    *vval = (v + PZ_R(1.0)) / PZ_R(2.0);
}

/*The uv of the pixel centre of a direction (computePixelCenterUVFromCamRayDirection, the double version)*/
PZ_FUNC void pz_pixel_center_uv(const PzFloat3 d, const PzReal xres, const PzReal yres, const int projection, PzReal *uval, PzReal *vval)
{
    PzReal u, v;
    pz_dir_uv(d, projection, &u, &v);
    *uval = (floor(u * xres) + PZ_R(0.5)) / xres;
    *vval = (floor(v * yres) + PZ_R(0.5)) / yres;
}

/*The ray of a uv (computeCameraRayFromUV: the same as pz_detect_ray, without the camera). dir can be null.*/
PZ_FUNC void pz_ray_from_uv(const float u, const float v, const int projection, const int scaledDerivatives, PzFloat3 *dir, PzFloat3 *dDdx, PzFloat3 *dDdy)
{
    const float sx = u * 2.0f - 1.0f;
    const float sy = v * 2.0f - 1.0f;
    const int face = pz_cube_face(sx, sy);
    float mu, mv;
    pz_face_grid(face, sx, sy, &mu, &mv);
    const float tu = pz_grid_to_tangent(mu, projection);
    const float tv = pz_grid_to_tangent(mv, projection);
    const float one_minus_eps = 1.0f - 1.192092896e-07f;

    PzFloat3 d, dx, dy;
    switch (face) {
        case PZ_CUBE_PLUS_X:
            d = pz_float3(1.0f, one_minus_eps * tv, one_minus_eps * tu);
            dx = pz_float3(0.0f, 0.0f, 3.0f); dy = pz_float3(0.0f, 2.0f, 0.0f); break;
        case PZ_CUBE_PLUS_Z:
            d = pz_float3(one_minus_eps * tu, one_minus_eps * tv, 1.0f);
            dx = pz_float3(-3.0f, 0.0f, 0.0f); dy = pz_float3(0.0f, 2.0f, 0.0f); break;
        case PZ_CUBE_MINUS_X:
            d = pz_float3(-1.0f, one_minus_eps * tv, one_minus_eps * tu);
            dx = pz_float3(0.0f, 0.0f, -3.0f); dy = pz_float3(0.0f, 2.0f, 0.0f); break;
        case PZ_CUBE_MINUS_Z:
            d = pz_float3(one_minus_eps * tu, one_minus_eps * tv, -1.0f);
            dx = pz_float3(3.0f, 0.0f, 0.0f); dy = pz_float3(0.0f, 2.0f, 0.0f); break;
        case PZ_CUBE_PLUS_Y:
            d = pz_float3(one_minus_eps * tu, 1.0f, one_minus_eps * tv);
            dx = pz_float3(-3.0f, 0.0f, 0.0f); dy = pz_float3(0.0f, 0.0f, -2.0f); break;
        default:
            d = pz_float3(one_minus_eps * tu, -1.0f, one_minus_eps * tv);
            dx = pz_float3(-3.0f, 0.0f, 0.0f); dy = pz_float3(0.0f, 0.0f, 2.0f); break;
    }
    const float length = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    if (dir) {
        const float inverse = 1.0f / length; /*the SDK divides with the inverse (NozPoint::operator/=)*/
        *dir = pz_float3(d.x * inverse, d.y * inverse, d.z * inverse);
    }
    const float du = pz_grid_to_tangent_derivative(mu, projection);
    const float dv = pz_grid_to_tangent_derivative(mv, projection);
    const float inverse_length = 1.0f / (scaledDerivatives ? length : 1.0f);
    *dDdx = pz_float3(((dx.x * du) * one_minus_eps) * inverse_length, ((dx.y * du) * one_minus_eps) * inverse_length,
                          ((dx.z * du) * one_minus_eps) * inverse_length);
    *dDdy = pz_float3(((dy.x * dv) * one_minus_eps) * inverse_length, ((dy.y * dv) * one_minus_eps) * inverse_length,
                          ((dy.z * dv) * one_minus_eps) * inverse_length);
}

PZ_FUNC void pz_ray_derivatives_from_uv(const float u, const float v, const int projection, const int scaledDerivatives, PzFloat3 *dDdx, PzFloat3 *dDdy)
{
    pz_ray_from_uv(u, v, projection, scaledDerivatives, 0, dDdx, dDdy);
}

/* ------------------------------------------------------------------------------------------------ the pixel */

/*PzIsValidEyeEvaluation: the right eye shades the surfaces the stereo mode tells*/
PZ_FUNC int pz_valid_eye_evaluation(const PzRenderParams *p, const int tagStereo)
{
    if (p->eye == 1) { /*always the left eye*/
        return 1;
    }
    if (p->eye == 2) {
        if (p->stereoMode == 0) return 1;
        if (p->stereoMode == 1) return tagStereo;
        return !tagStereo;
    }
    return 1;
}

/*PzDistanceFromCamera: the distance of a point from the origin of the ray of the plaque, in world units*/
PZ_FUNC float pz_distance_from_camera(const PzRenderParams *p, const PzPlaque *plaque, const PzFloat3 pos)
{
    const PzFloat3 pos_view = pz_mat_point(p->worldToView, pos);
    const PzFloat3 cam_view = p->cameraView[plaque->cam];
    const float new_dist_view = pz_distance(cam_view, pos_view);
    if (plaque->minZ != 0.0f && p->moveCameraOrigin) {
        return (new_dist_view - plaque->minZ) / p->renderScale;
    }
    return new_dist_view / p->renderScale;
}

/*PzIsValidEvaluation: is the hit at the distance where the plaque of the pixel is (hitDistance in world units)*/
PZ_FUNC int pz_valid_evaluation(const PzRenderParams *p, const PzPlaque *plaque, const PzReal world_hit_distance, int is_chaotic, const int is_volumetric)
{
    if (!p->froxtrum) {
        is_chaotic = 0;
    }
    const PzReal hit_distance = (PzReal)(float)((float)world_hit_distance * p->renderScale);
    const int plaque_chaotic = (plaque->flags & PZ_PLAQUE_CHAOTIC) != 0;
    const int plaque_volumetric = (plaque->flags & PZ_PLAQUE_VOLUMETRIC) != 0;
    if (!plaque_chaotic && !plaque_volumetric) {
        if (is_chaotic) return 0;
        if (is_volumetric && !plaque_volumetric) return 0;
        if (hit_distance > plaque->maxZ || hit_distance < plaque->minZ) return 0;
        return 1;
    }
    if (plaque_volumetric && !is_volumetric) return 0;
    const PzReal real_distance = p->moveCameraOrigin ? hit_distance + plaque->minZ : hit_distance;
    if (real_distance > plaque->maxZ || real_distance < plaque->minZ) return 0;
    return 1;
}

/*PzIsTransparent*/
PZ_FUNC int pz_plaque_transp(const PzPlaque *plaque)
{
    return plaque->transp;
}

/* ------------------------------------------------------------------------------------------------ the bend ray */

PZ_FUNC float pz_smoothstep(const float x)
{
    if (x < 0.0f) return 0.0f;
    if (x > 1.0f) return 1.0f;
    return x * x * (3.0f - 2.0f * x);
}

/*vrcamera.cpp: getEyeShiftFactor*/
PZ_FUNC float pz_eye_shift_factor(const float distance, const float ipd)
{
    const float ipd_factor = fabsf(ipd) > 1.192092896e-07f ? ipd : 1.192092896e-07f;
    const float adjusted = fabsf(distance * 3.1825f / ipd_factor);
    return 1.0f - pz_smoothstep((adjusted - 5000.0f) / 500.0f);
}

/*shading.cpp: getReflectDir (not normalized)*/
PZ_FUNC PzFloat3 pz_reflect_dir(const PzFloat3 normal, const PzFloat3 incident)
{
    const PzReal cos_i = -(PzReal)pz_dot(normal, incident);
    return pz_add(incident, pz_mul(normal, (float)(PZ_R(2.0) * cos_i)));
}

/*shading.cpp: getShiftedSpecularPointWorld*/
PZ_FUNC PzFloat3 pz_shifted_specular_point(const PzRenderParams *p, const int eye, const PzFloat3 world_point, const PzReal hit_distance, int *is_stereo)
{
    *is_stereo = 1;
    PzFloat3 zov_up = pz_mat_vector(p->camToWorld, p->cameraUpDir);
    if (!p->userMatchesInternal) {
        zov_up = pz_mat_vector(p->userToInternal, p->cameraUpDir);
    }

    float specular_shift = (float)(-((PzReal)p->IPD / PZ_R(20.0)) / (PzReal)p->renderScale);
    if (eye == 2) {
        specular_shift = -specular_shift;
    }
    specular_shift *= pz_eye_shift_factor((float)hit_distance, specular_shift);

    const PzFloat3 spec_to_point = pz_normalize(pz_sub(world_point, p->specularPointWorld));
    const float to_scene_up = fabsf(pz_dot(spec_to_point, zov_up));
    if (to_scene_up > p->cosAngleWithUpVector) {
        const float xval = 1.0f - (float)acos((PzReal)to_scene_up) / p->angleWithUpVector;
        float c = cosf(1.5707963267948966f * xval);
        c = c < 0.0f ? 0.0f : (c > 1.0f ? 1.0f : c);
        specular_shift *= powf(c, p->mergeExp);
    }
    if (specular_shift == 0.0f || p->IPD == 0.0f) {
        *is_stereo = 0;
    }
    const PzFloat3 side = pz_normalize(pz_cross(spec_to_point, zov_up));
    return pz_add(p->specularPointWorld, pz_mul(side, specular_shift));
}

/*
shading.cpp: PzGetBendRayRenderPhase(eye, gnormal, normal, cameraDir, hitPoint, hitDistance, bestCamWsPos).
The points and vectors are in the space the renderer gives them (PzSetSampleSpace).
*/
PZ_FUNC PzRenderBendRay pz_bend_ray_from(const PzRenderParams *p,
                                              const int eye,
                                              const PzFloat3 gnormal,
                                              const PzFloat3 normal,
                                              const PzFloat3 camera_dir,
                                              const PzFloat3 hit_point,
                                              const PzReal hit_distance,
                                              const PzFloat3 best_cam_ws)
{
    PzFloat3 world_normal = normal, world_gnormal = gnormal, world_camera_dir = camera_dir, world_hit = hit_point;
    if (p->sampleInCameraSpace) {
        world_hit = pz_mat_point(p->camToWorldUser, hit_point);
        world_normal = pz_mat_vector(p->camToWorldUser, normal);
        world_gnormal = pz_mat_vector(p->camToWorldUser, gnormal);
        world_camera_dir = pz_mat_vector(p->camToWorldUser, camera_dir);
    }
    else if (!p->userMatchesInternal) {
        world_normal = pz_mat_vector(p->userToInternal, normal);
        world_gnormal = pz_mat_vector(p->userToInternal, gnormal);
        world_camera_dir = pz_mat_vector(p->userToInternal, camera_dir);
        world_hit = pz_mat_point(p->userToInternal, hit_point);
    }

    PzFloat3 Nn = pz_normalize(world_normal);
    PzFloat3 Gn = pz_normalize(world_gnormal);

    int is_stereo = 0;
    const PzFloat3 shifted = pz_shifted_specular_point(p, eye, world_hit, hit_distance, &is_stereo);
    const PzFloat3 new_rd = pz_normalize(pz_sub(world_hit, shifted));
    PzFloat3 final_rd = new_rd;

    /*the bent direction ends up facing the object from behind: mirror it*/
    if (pz_dot(Nn, world_camera_dir) > 0.0f) {
        Nn = pz_neg(Nn);
    }
    if (pz_dot(Nn, new_rd) > 0.0f) {
        final_rd = pz_reflect_dir(Nn, new_rd);
    }
    /*facing backward according to the geometric normal*/
    if (pz_dot(Gn, world_camera_dir) > 0.0f) {
        Gn = pz_neg(Gn);
    }
    if (pz_dot(Gn, final_rd) * pz_dot(Nn, final_rd) < 0.0f) {
        final_rd = pz_reflect_dir(Gn, new_rd);
    }

    PzRenderBendRay ray;
    ray.dir = final_rd;
    ray.wHitDistance = (PzReal)pz_distance(world_hit, p->specularPointWorld);
    /*the left eye is always valid*/
    ray.valid = (p->eye == 1) || is_stereo;

    {
        const PzFloat3 best_direction_ws = pz_sub(world_hit, best_cam_ws);
        const PzFloat3 best_direction_vs = pz_normalize(pz_mat_vector(p->worldUserToCam, best_direction_ws));
        PzReal uval, vval;
        pz_pixel_center_uv(best_direction_vs, (PzReal)p->outputWidth, (PzReal)p->outputHeight, p->projection, &uval, &vval);
        pz_ray_derivatives_from_uv((float)uval, (float)vval, p->projection, p->scaledDerivatives, &ray.dDdx, &ray.dDdy);
    }

    if (p->sampleInCameraSpace) {
        ray.dir = pz_mat_vector(p->worldUserToCam, ray.dir);
    }
    else {
        ray.dDdx = pz_mat_vector(p->camToWorldUser, ray.dDdx);
        ray.dDdy = pz_mat_vector(p->camToWorldUser, ray.dDdy);
        if (!p->userMatchesInternal) {
            ray.dir = pz_mat_vector(p->internalToUser, ray.dir);
        }
    }
    return ray;
}

/*PzGetBendRayRenderPhase(gnormal, normal, hitPoint, pixelX, pixelY): the eye of the render, the camera of the plaque*/
PZ_FUNC PzRenderBendRay pz_bend_ray(const PzRenderParams *p,
                                         const PzPlaque *plaque,
                                         const PzFloat3 gnormal,
                                         const PzFloat3 normal,
                                         const PzFloat3 hit_point)
{
    const PzFloat3 best_cam_ws = p->cameraWorld[plaque->bestCam];
    const PzFloat3 cam_origin = p->cameraWorld[plaque->cam];
    const PzFloat3 camera_dir = pz_normalize(pz_sub(hit_point, cam_origin));
    const PzReal hit_distance = pz_distance_d(hit_point, cam_origin);
    return pz_bend_ray_from(p, p->eye, gnormal, normal, camera_dir, hit_point, hit_distance, best_cam_ws);
}

/* ------------------------------------------------------------------------------------------------ glass */

PZ_FUNC PzReal pz_clamp01(const PzReal v)
{
    return v < PZ_R(0.0) ? PZ_R(0.0) : (v > PZ_R(1.0) ? PZ_R(1.0) : v);
}

PZ_FUNC PzReal pz_fresnel(const PzFloat3 incident, const PzFloat3 normal, const PzReal n1, const PzReal n2, PzFloat3 *refracted)
{
    const PzReal n = n1 / n2;
    const PzReal cos_i = -(PzReal)pz_dot(normal, incident);
    const PzReal sin_t2 = n * n * (PZ_R(1.0) - cos_i * cos_i);
    if (sin_t2 > PZ_R(1.0)) {
        return PZ_R(1.0);
    }
    const PzReal cos_t = sqrt(PZ_R(1.0) - sin_t2);
    if (refracted) {
        const float a = (float)n;
        const float b = (float)(n * cos_i - cos_t);
        *refracted = pz_add(pz_mul(incident, a), pz_mul(normal, b));
    }
    const PzReal r_orth = (n1 * cos_i - n2 * cos_t) / (n1 * cos_i + n2 * cos_t);
    const PzReal r_par = (n2 * cos_i - n1 * cos_t) / (n2 * cos_i + n1 * cos_t);
    return pz_clamp01((r_orth * r_orth + r_par * r_par) / PZ_R(2.0));
}

/*PzGetDoubleReflectanceTransmitance: always true*/
PZ_FUNC void pz_double_reflectance_transmitance(PzReal *reflectance, PzReal *transmitance, const PzReal glass_transparency, const PzReal glass_ior, const PzFloat3 incident, const PzFloat3 normal)
{
    const PzFloat3 V = incident;
    PzFloat3 N = normal;
    const PzReal n1 = PZ_R(1.0);
    const PzReal n2 = glass_ior;
    if (!(pz_dot(pz_normalize(V), N) < 0.0f)) {
        N = pz_neg(N);
    }
    PzFloat3 t1 = pz_float3(0.0f, 0.0f, 0.0f), t2 = t1, r2, t3 = t1;
    const PzReal tr = glass_transparency;
    const PzReal R1 = pz_fresnel(pz_normalize(V), N, n1, n2, &t1);
    const PzReal T1 = PZ_R(1.0) - R1;
    const PzReal R2 = pz_fresnel(pz_normalize(t1), N, n2, n1, &t2);
    const PzReal T2 = PZ_R(1.0) - R2;
    r2 = pz_reflect_dir(pz_normalize(N), pz_normalize(t1));
    const PzReal T3 = PZ_R(1.0) - pz_fresnel(pz_normalize(r2), pz_neg(N), n2, n1, &t3);
    *reflectance = R1 + T1 * tr * R2 * tr * T3;
    *transmitance = T1 * T2 * tr;
}


/* ------------------------------------------------------------------------------------------------ the camera ray */

/*
PzGetRayRenderPhase(pixelX, pixelY, inPixelX, inPixelY): the camera ray of a pixel of the block, through the point
(inPixelX, inPixelY) of the pixel (0..1, the jitter of the sample: see pz_render_sampler.h). Returns 0 when the ray
is not valid (the clipping sphere). The renderer counts the rays that are valid, per pixel.
Only for a renderer that works in the world (PzSetCameraSpace(World)), see PzGpuRenderGetParams.
*/
PZ_FUNC int pz_render_ray(const PzRenderParams *p, const PzPlaque *plaque, const PzReal in_pixel_x, const PzReal in_pixel_y, PzRenderRay *ray)
{
    if (plaque->flags & PZ_PLAQUE_NONE) {
        return 0;
    }
    const PzReal size_factor = (PzReal)p->underscanFactors[plaque->expSize];
    const PzReal new_res_x = (PzReal)p->outputWidth / size_factor;
    const PzReal new_res_y = (PzReal)p->outputHeight / size_factor;
    const PzReal camuval = ((PzReal)plaque->x / size_factor + in_pixel_x) / new_res_x;
    const PzReal camvval = ((PzReal)plaque->y / size_factor + in_pixel_y) / new_res_y;

    PzFloat3 dir, ddx, ddy;
    pz_ray_from_uv((float)camuval, (float)camvval, p->projection, p->scaledDerivatives, &dir, &ddx, &ddy);

    PzFloat3 origin = p->cameraCamera[plaque->cam];
    ray->minZ = 0.0f;
    if (plaque->minZ != 0.0f) {
        const float cam_space_dist = plaque->minZ / p->renderScale;
        if (p->moveCameraOrigin) {
            origin = pz_add(origin, pz_mul(dir, cam_space_dist));
        }
        else {
            ray->minZ = cam_space_dist;
        }
    }

    if (p->clipperEnabled && !pz_ray_meets_sphere(p->cameraView[plaque->cam], dir, p->clipperPosition, p->clipperRadius)) {
        return 0;
    }

    ray->origin = pz_mat_point(p->camToWorldUser, origin);
    ray->direction = pz_mat_vector(p->camToWorldUser, dir);
    ray->dDdx = pz_mat_vector(p->camToWorldUser, ddx);
    ray->dDdy = pz_mat_vector(p->camToWorldUser, ddy);
    return 1;
}

/*PzGetRayMinMaxZ: the part of the ray that is in a volume, from the camera of the plaque*/
PZ_FUNC void pz_ray_min_max_z(const PzRenderParams *p, const PzPlaque *plaque, float *min_z, float *max_z, int *is_voxtrum)
{
    *is_voxtrum = (plaque->flags & PZ_PLAQUE_CHAOTIC) != 0;
    *min_z = plaque->minZ / p->renderScale;
    *max_z = plaque->maxZ / p->renderScale;
}

/* ------------------------------------------------------------------------------------------------ PzShouldShade */

/*RenderingContext::GetCenterDirection(x, y): the direction of the centre of the pixel (x, y) of the cubemap that is output*/
PZ_FUNC PzFloat3 pz_center_direction(const PzRenderParams *p, const uint32_t x, const uint32_t y)
{
    const PzReal fx = (PzReal)((float)x + 0.5f);
    const PzReal fy = (PzReal)((float)y + 0.5f);
    PzFloat3 dir, ddx, ddy;
    pz_ray_from_uv((float)(fx / (PzReal)p->outputWidth), (float)(fy / (PzReal)p->outputHeight), p->projection, 0, &dir, &ddx, &ddy);
    return dir;
}

/*GetPlaneIntersect of shading.cpp*/
PZ_FUNC PzFloat3 pz_plane_intersect(const PzFloat3 plane_point, const PzFloat3 plane_normal, const PzFloat3 line_point, const PzFloat3 line_dir)
{
    const PzReal denom = (PzReal)plane_normal.x * (PzReal)line_dir.x + (PzReal)plane_normal.y * (PzReal)line_dir.y + (PzReal)plane_normal.z * (PzReal)line_dir.z;
    if (fabs(denom) > (PzReal)1.192092896e-07f) {
        const float p0l0x = (float)((PzReal)plane_point.x - (PzReal)line_point.x);
        const float p0l0y = (float)((PzReal)plane_point.y - (PzReal)line_point.y);
        const float p0l0z = (float)((PzReal)plane_point.z - (PzReal)line_point.z);
        const PzReal num = (PzReal)p0l0x * (PzReal)plane_normal.x + (PzReal)p0l0y * (PzReal)plane_normal.y + (PzReal)p0l0z * (PzReal)plane_normal.z;
        const float t = (float)(num / denom);
        return pz_add(line_point, pz_mul(line_dir, t));
    }
    return plane_point;
}

/*Utils::zMatters with its default arguments (deltaPov 100, resolution 4000)*/
PZ_FUNC int pz_z_matters(const PzReal zmin, const PzReal zmax)
{
    const PzReal a = fabs(zmin), b = fabs(zmax);
    if (fabs(zmin - zmax) > PZ_R(0.1) * (a > b ? a : b)) return 1;
    const PzReal alpha_min = atan(zmin / PZ_R(100.0));
    const PzReal alpha_max = atan(zmax / PZ_R(100.0));
    return fabs(alpha_max - alpha_min) > (PzReal)(3.1415926535897931f / 4000.0f);
}

/*
PzShouldShade (render phase, the points in the world): returns 1 when the hit has to be shaded. When it is not,
*go_through tells the ray to go on (1) or to stop (0). Only the glass passes (transp, both) do not shade everything.
*/
PZ_FUNC int pz_should_shade(const PzRenderParams *p, const PzPlaque *plaque, const PzFloat3 hit_point, int *go_through)
{
    if (p->transparencyPass != 2 && p->transparencyPass != 3) {
        *go_through = 0;
        return 1;
    }

    const PzFloat3 sample_hit = pz_mat_point(p->worldToView, hit_point);
    const PzFloat3 sample_origin = p->cameraView[plaque->cam];
    const PzFloat3 plaque_point = pz_add(sample_origin, pz_mul(pz_normalize(pz_center_direction(p, plaque->x, plaque->y)), plaque->z));
    const PzFloat3 on_plaque = pz_plane_intersect(plaque_point, plaque->normal, sample_origin, pz_normalize(pz_sub(sample_hit, sample_origin)));

    const float dist_to_plaque = pz_distance(on_plaque, sample_origin);
    const float dist_to_sample = pz_distance(sample_hit, sample_origin);
    const float delta = dist_to_plaque - dist_to_sample;

    if (!pz_z_matters(plaque->z, (PzReal)plaque->z + (PzReal)delta)) {
        *go_through = 0;
        return 1;
    }
    *go_through = dist_to_sample < dist_to_plaque ? 1 : 0;
    return 0;
}

#endif /* PZ_RENDER_H */
