//////////////////////////////////////////////////////////////////////////
// Copyright (C) V-Nova 2025. All rights reserved.
// All rights reserved.

/// \file PzCameraApi.h


#ifndef _PZCAMERAAPI_h_
#define _PZCAMERAAPI_h_

#include "PzExport.h"
#include "PzConstants.h"
#include "common/vector.h"

namespace PresenZ {
namespace Camera {
namespace PRESENZ_VERSION_NS {

/// \defgroup PzCameraApi Camera interface
/// \brief Contains the interface for the camera, so that the plugin camera can set up the origin/dir/derivates per pixel
/// \details For a specific pixel on the target image, you can request a PzCameraRay.
///
/// Depending the current phase of rendering. PzGetCameraRay() will internally invoke PzGetRayDetectPhase() / PzGetRayRenderPhase() depending of the current rendering phase.
///
/// A PzCameraRay is a small structure consisting of an origin, a direction, derivatives and finally a 
/// boolean telling if the ray is meaningful (valid) or not. If a ray is not meaningful, the ray tracer 
/// can just skip the ray and skip computation early. 
///
/// \section detection Detection Phase
///
/// The Detect phase should generate 256 samples per pixel (fixed sampling). 
///
/// \section rendering Rendering Phase
///
/// PzGetRayRenderPhase() will take x,y as an input and it can support a deviation from the pixel center (typical of 
/// filtering systems).
///
/// 
/// \section misc Misc. Phase
///
/// If needed, you can also use PzGetSpecularRay() to have a ray as if it was shot exactly at the central position 
/// of the camera. This is most likely needed when the ray tracer is generating global illumination caching 
/// data. 
/// \{
	
    ///@brief PzCameraRay defines the return value from PzGetRayDetectPhase() / PzGetRayRenderPhase() containing data (origin/dir) related to rays
    struct PzCameraRay 
    {        
        inline PzCameraRay() : valid(false),minZ(0.f) {}
		/// True if the ray should be cast, False if the ray can be discarded.
        bool valid;      
		/// ray origin
        NozPoint origin; 
		/// ray direction
        NozVector dir;   
		/// ray direction derivatives with respect to the x of target image
        NozVector dDdx;  
		/// ray direction derivatives with respect to the y of target image
        NozVector dDdy;  
		/// ray strating distance from the origin.
        float minZ;
        /// Return if the structure is valid or not.
        bool isValid() const { return valid; };
    };

    /// @brief If you are using a external counter (PzSetExternalCounter(true)), you are responsible to increase or set the sample counter for each camera ray at rendering phase using this function. 
    /// @param[in] x Horizontal position in screen space of the pixel on the target image.
    /// @param[in] y Vertical position in screen space of the pixel on the target image.
    /// @param[in] count The current count from your counter.
    /// @return true if the counter was properly incremented.
    presenz_plugin_sdk_EXPORT bool PzSetSampleIndexCount(const int& pixelX, const int& pixelY, const int &count);

    /// @brief If you are using a external counter (PzSetExternalCounter(true)), you are responsible to increase the sample counter for each camera ray at rendering phase using this function. 
    /// @param[in] x Horizontal position in screen space of the pixel on the target image.
    /// @param[in] y Vertical position in screen space of the pixel on the target image.
    /// @return true if the counter was properly incremented.
    presenz_plugin_sdk_EXPORT bool PzIncrementSampleIndexCount(const int& pixelX, const int& pixelY);

    /// @brief Return a ray for a given pixel X/Y coordinate  for the current PresenZ phase. 
    /// @param[in] x Horizontal position in screen space of the pixel on the target image.
    /// @param[in] y Vertical position in screen space of the pixel on the target image.
    /// @return All the ray information contained in a PzCameraRay structure
    presenz_plugin_sdk_EXPORT PzCameraRay PzGetCameraRay(const double &x, const double &y);

    /// @brief Return a ray for a given pixel X/Y coordinate  for the current PresenZ phase. 
    /// @param[in] pixelX Horizontal position in screen space of the pixel on the target image.
    /// @param[in] pixelY Vertical position in screen space of the pixel on the target image.
    /// @param[in] pixelSampleIndex The index of the current sample.
    /// @return All the ray information contained in a PzCameraRay structure
    presenz_plugin_sdk_EXPORT PzCameraRay PzGetCameraRay(const int& pixelX, const int& pixelY, const int& pixelSampleIndex);

    /// @brief Return a ray for a given pixel X/Y coordinate  for the current PresenZ phase. 
    /// @param[in] pixelX Horizontal position in screen space of the pixel on the target image.
    /// @param[in] pixelY Vertical position in screen space of the pixel on the target image.
    /// @return All the ray information contained in a PzCameraRay structure
    presenz_plugin_sdk_EXPORT PzCameraRay PzGetCameraRay(const int &pixelX, const int &pixelY);

    /// @brief Return a ray for a given pixel X/Y coordinate during the Detection Phase.
    /// The function user PzGetCurrentSampleIndexCount() internally. Use PzCameraRay.isValid() to check if the generated structure is valid.
    /// @deprecated Since 2.5.0 use PzGetCameraRay instead.
    /// @param[in] x Horizontal position in screen space of the pixel on the target image.
    /// @param[in] y Vertical position in screen space of the pixel on the target image.
    /// @return All the ray information contained in a PzCameraRay structure
    presenz_plugin_sdk_EXPORT PzCameraRay PzGetRayDetectPhase(const int &x, const int &y);


    /// @brief Return a rendering ray according to pixel X/Y coordinate in screen space.
    /// This function intenally uses PzGetCurrentSampleIndexCount() and PzGetSeed() to generate a different position inside the pixel on each call.
    /// If you are using our seeder, this function is easier to use than the others.
    /// @deprecated Since 2.5.0 use PzGetCameraRay instead.
    /// @param[in] pixelX Horizontal coordinate of the pixel on the target image.
    /// @param[in] pixelY Vertical coordinate of the pixel on the target image.
    /// @return All the ray information contained in a PzCameraRay structure
    presenz_plugin_sdk_EXPORT PzCameraRay PzGetRayRenderPhase(const int &pixelX, const int &pixelY);


    /// @brief Return the near & far clip planes for a given pixel.
    /// @param[in] pixelX Horizontal coordinate of the pixel on the target image.
    /// @param[in] pixelY Vertical coordinate of the pixel on the target image.
    /// @param[out] isVoxtrum True if the current pixel part of a voxtrum.
    /// @param[out] minz near clio plane, or -1 if invalid.
    /// @param[out] maxz far clio plane, or -1 if invalid.
    /// @return true if the ray is valid and min/max z is populated.
    presenz_plugin_sdk_EXPORT bool PzGetRayMinMaxZ(const int &pixelX, const int &pixelY, bool &isVoxtrum, float &minz, float &maxz);

    /// @brief Return a ray as if it was cast from the specularPoint of the camera. 
    /// @param[in] x Horizontal position in screen space of the pixel on the target image.
    /// @param[in] y Vertical position in screen space of the pixel on the target image.
    /// @return All the ray information contained in a PzCameraRay structure
    presenz_plugin_sdk_EXPORT  PzCameraRay PzGetSpecularRay(const double &x, const double &y);

    /// @brief Return a ray as if it was cast from the center of the camera. 
    /// @param[in] x Horizontal position in screen space of the pixel on the target image.
    /// @param[in] y Vertical position in screen space of the pixel on the target image.
	/// @param[in] xres Horizontal resolution of the target image.
    /// @param[in] yres Horizontal resolution of the target image.
    /// @return All the ray information contained in a PzCameraRay structure
    presenz_plugin_sdk_EXPORT  PzCameraRay PzGetCenterRay(const double &x, const double &y, const double &xres, double &yres);

    /// @brief Given a direction (X,Y,Z), this will return the u,v screen coordinates of the cubeMap projection.
    presenz_plugin_sdk_EXPORT void PzGetUVFromRay(const NozVector& dir, double& uval, double& vval);

    /// @brief Given a camera-space direction (X,Y,Z), this will return the u,v screen coordinates of the
    /// cubeMap projection. Unlike PzGetUVFromRay(), this does NOT require PresenZ to be initialized and does not
    /// apply any PresenZ user/internal space transform - dir is expected to already be in the target camera space.
    /// Meant to be used together with PzGetCubeMapCameraRay() as an initialization-independent fallback.
    /// @param[in] projectionMode The cubemap projection mode to use. Must match whatever was used to produce dir
    /// (e.g. the same mode passed to PzGetCubeMapCameraRay() that generated the ray dir came from).
    presenz_plugin_sdk_EXPORT void PzGetCubeMapUVFromRay(const NozVector& dir, double& uval, double& vval, const PzProjectionMode& projectionMode = PZ_PROJ_Cubemap);

    /// @brief Return a cubeMap-projected ray for a given screen-space sample position, using pure geometric
    /// projection only. Unlike PzGetCameraRay(), this does NOT require PresenZ to be initialized
    /// (PzInitPhase()/PzPhaseBegin()) and does not consult any PresenZ context, sample counters or
    /// detection/render data - it simply reproduces the same cubeMap layout PresenZ normally renders into.
    /// This is intended as an easy fallback for camera plugins so they can keep producing a sensible
    /// image when PresenZ has not been properly initialized: sx/sy are taken as-is, exactly as sampled by
    /// the host renderer (e.g. Arnold's AtCameraInput::sx/sy), with no resolution-based pixel reconstruction -
    /// unlike the normal, initialized path, this does not re-derive a position within the pixel.
    /// @param[in] sx Horizontal screen-space sample position, in [-1, 1].
    /// @param[in] sy Vertical screen-space sample position, in [-1, 1].
    /// @param[in] projectionMode The cubemap projection mode to use.
    /// @return All the ray information contained in a PzCameraRay structure. Always valid.
    presenz_plugin_sdk_EXPORT PzCameraRay PzGetCubeMapCameraRay(const double &sx, const double &sy, const PzProjectionMode& projectionMode = PZ_PROJ_Cubemap);


    ///@brief Space for point & vector coordinates.
    ///For the function that return a point or a vector, this will define witch space will be used.
    enum Space
    {
        /// camera space.
        CameraSpace = 1,
        /// world space.
        WorldSpace = 2
    };

    // @brief Given a direction (X,Y,Z), this will return the closest corresponding X,Y coordinates on the target image.
    /// @param[in] dir The input direction.
    /// @param[out] outX The output horizontal coordinate of the closest pixel on the target image.
    /// @param[out] outY The output vertical coordinate of the closest pixel on the target image.
    /// @param[in] space The space coordinate of dir. 1 = camera space, 2 = world space.
    presenz_plugin_sdk_EXPORT bool PzGetClosestCamDirXY(const NozVector& dir, int& outX, int& outY, const Space& space = CameraSpace);

    /// \defgroup Stateless camera math helpers
    /// \brief Pure cubemap-projection math, independent from any PzInitPhase()/PzPhaseBegin() context.
    /// \details These helpers only need a target resolution and (optionally) a projection mode: they do not
    /// require a PresenZ Phase to have been initialized, and are safe to call from tools that only process
    /// PresenZ point-cloud/geometry data outside of an actual render.
    /// \{

    /// @brief Compute the camera ray direction that a given pixel center maps to on a cubemap-projected image
    /// of the given resolution. Stateless equivalent of PzGetCameraRay(), without needing a PresenZ Phase context.
    /// @param[out] dir The resulting camera ray direction (normalized).
    /// @param[in] resX Horizontal resolution of the target image.
    /// @param[in] resY Vertical resolution of the target image.
    /// @param[in] pixelX Horizontal coordinate of the pixel on the target image.
    /// @param[in] pixelY Vertical coordinate of the pixel on the target image.
    /// @param[in] projectionMode The cubemap projection mode to use.
    /// @return true if the direction was computed successfully.
    presenz_plugin_sdk_EXPORT bool PzComputeCamDirectionFromPixelXY(NozVector& dir, const int& resX, const int& resY, const int& pixelX, const int& pixelY, const PzProjectionMode& projectionMode = PZ_PROJ_Cubemap);

    /// @brief Compute the camera ray direction for an arbitrary (sub-pixel) UV coordinate on a cubemap-projected
    /// image, e.g. for jittered/multi-sampled rays within a pixel.
    /// @param[out] dir The resulting camera ray direction (normalized).
    /// @param[in] origuval Horizontal coordinate, normalized to [0, 1] across the target image.
    /// @param[in] origvval Vertical coordinate, normalized to [0, 1] across the target image.
    /// @param[in] resX Horizontal resolution of the target image.
    /// @param[in] resY Vertical resolution of the target image.
    /// @param[in] projectionMode The cubemap projection mode to use.
    /// @return true if the direction was computed successfully.
    presenz_plugin_sdk_EXPORT bool PzComputeCamDirectionFromUV(NozVector& dir, const float& origuval, const float& origvval, const int& resX, const int& resY, const PzProjectionMode& projectionMode = PZ_PROJ_Cubemap);

    /// @brief Given an arbitrary direction, find the closest pixel center on a cubemap-projected image of the
    /// given resolution, and the (re-normalized) direction that pixel center corresponds to. Stateless equivalent
    /// of PzGetClosestCamDirXY(), without needing a PresenZ Phase context (does not use any detection fetch map).
    /// @param[in] dir The input direction.
    /// @param[in] resX Horizontal resolution of the target image.
    /// @param[in] resY Vertical resolution of the target image.
    /// @param[out] outDir The direction of the center of the closest pixel.
    /// @param[out] outPixelX The output horizontal coordinate of the closest pixel on the target image.
    /// @param[out] outPixelY The output vertical coordinate of the closest pixel on the target image.
    /// @param[in] projectionMode The cubemap projection mode to use.
    /// @return true if the closest pixel was found successfully.
    presenz_plugin_sdk_EXPORT bool PzComputeClosestCamDirXY(const NozVector& dir, const int& resX, const int& resY, NozVector& outDir, int& outPixelX, int& outPixelY, const PzProjectionMode& projectionMode = PZ_PROJ_Cubemap);

    /// \}

    /// @brief Return the number of cameras in PresenZ's default camera array - the fixed set of view-space
    /// scan-camera positions normally used for detection/probing (see PresenZ::Camera::getCameras()). Stateless,
    /// does not require PresenZ to be initialized.
    /// @param[in] full360 Whether to use the 360 degree camera layout instead of the 180 degree (outward-facing) one.
    /// @return The number of cameras in the array (currently always 256).
    presenz_plugin_sdk_EXPORT int PzGetDefaultCameraCount(const bool& full360 = true);

    /// @brief Return the position of one camera from PresenZ's default camera array, by index. Meant e.g. to let a
    /// camera plugin preview the scene from one of PresenZ's standard scan-camera positions without needing an
    /// actual PresenZ detection/render to have run. Stateless, does not require PresenZ to be initialized.
    /// @param[in] cameraIndex Index of the camera to query, in [0, PzGetDefaultCameraCount()-1].
    /// @param[out] outPosition The queried camera's position, in PresenZ's internal box units (i.e. the same
    /// space/scale as the box offsets written to a przRender/przDetect header - typically centimeters, to be
    /// scaled down to scene units the same way PzGetSpecularRay()'s specularPointOffset is, see its implementation).
    /// @param[in] full360 Whether to use the 360 degree camera layout instead of the 180 degree (outward-facing) one.
    /// @return true if cameraIndex is valid, false otherwise (outPosition is left untouched).
    presenz_plugin_sdk_EXPORT bool PzGetDefaultCameraPosition(const int& cameraIndex, NozPoint& outPosition, const bool& full360 = true);

/// \}
}
using namespace PRESENZ_VERSION_NS;
}
}

#endif
