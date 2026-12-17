//////////////////////////////////////////////////////////////////////////
// Copyright (C) V-Nova 2025. All rights reserved.
// All rights reserved.

/// \file PzGeometryApi.h

#ifndef _PZGEOMETRYAPI_h_
#define _PZGEOMETRYAPI_h_

#include "PzExport.h"
#include "common/vector.h"

namespace PresenZ {
namespace Geometry {
namespace PRESENZ_VERSION_NS {

/// \defgroup PzGeometryApi Stateless geometry helpers
/// \brief Plane-fitting, cluster-normal-variance and Jenks-split helpers used when merging/aggregating
/// scan samples that landed on the same ray/cluster. 
/// All stateless: no PresenZ Phase context is required.
/// \{

/// @brief Intersect a line with a plane.
/// @param[in] planePoint A point on the plane.
/// @param[in] planeNormal The plane's normal.
/// @param[in] linePoint A point on the line.
/// @param[in] lineDir The line's direction.
/// @param[in] epsilon If the line is near-parallel to the plane (below this threshold), planePoint is returned as-is.
/// @return The intersection point, or planePoint if the line is (near-)parallel to the plane.
presenz_plugin_sdk_EXPORT NozVector PzGetPlaneIntersect(const NozVector& planePoint, const NozVector& planeNormal, const NozVector& linePoint, const NozVector& lineDir, float epsilon = 1e-6f);

/// @brief Fit a plane to a set of points via covariance analysis.
/// @param[in] positions The points to fit a plane to.
/// @param[in] count Number of points in positions. Must be at least 3.
/// @param[out] outPlanePoint A point on the fitted plane (the centroid of positions).
/// @param[out] outPlaneNormal The fitted plane's normal (normalized).
/// @return true if a plane could be fit (count >= 3 and the covariance matrix is non-degenerate).
presenz_plugin_sdk_EXPORT bool PzFitPlaneFromPoints(const NozVector* positions, int count, NozVector& outPlanePoint, NozVector& outPlaneNormal);

/// @brief Fit a plane to a set of points (see PzFitPlaneFromPoints), then validate that every point actually
/// lies close to its own camera-ray projection onto that plane.
/// @param[in] positions The points to fit a plane to.
/// @param[in] count Number of points in positions. Must be at least 3.
/// @param[in] cameraPosition The camera position each point is assumed to be seen from.
/// @param[in] resolutionX The horizontal resolution (in pixels) the proximity validation is evaluated against.
/// @param[out] outPlaneNormal The fitted plane's normal (normalized).
/// @param[out] outPlanePoint A point on the fitted plane.
/// @return true if a plane could be fit and every point validated against it.
presenz_plugin_sdk_EXPORT bool PzFitAndValidatePlane(const NozVector* positions, int count, const NozVector& cameraPosition, int resolutionX, NozVector& outPlaneNormal, NozVector& outPlanePoint);

/// @brief Compute how much a set of normals deviates from their average, as a measure of how flat a
/// cluster of samples is (low variance means that the cluster is well described by its normal).
/// @param[in] normals The normals to measure.
/// @param[in] count Number of normals.
/// @param[in] averageNormal The average of normals (normalized), against which deviation is measured.
/// @return The root mean square deviation of normals from averageNormal, or 0 if count is 0.
presenz_plugin_sdk_EXPORT float PzComputeClusterNormalVariance(const NozVector* normals, int count, const NozVector& averageNormal);

/// @brief Stricter variant of PzCheckProximity, parameterized by an explicit factor: used to validate that a
/// plane fit's projected distance is not significantly farther than the point's raw depth
/// i.e. that the plane is a plausible explanation for the point rather than a misaligned fit.
/// @param[in] zMin The smaller of the two depths being compared.
/// @param[in] zMax The larger of the two depths being compared.
/// @param[in] factor Scales how much depth divergence is tolerated before the two depths are considered distinct.
/// @param[in] deltaPov A reference depth (in cm) the angular tolerance is computed against.
/// @param[in] tanPiRes tan(pi / resolutionX): the per-pixel angular tolerance of the target resolution.
/// @return True if zMin and zMax are close enough to be indistinguishable under this stricter test.
presenz_plugin_sdk_EXPORT bool PzCheckProximityStrict(float zMin, float zMax, float factor, float deltaPov, float tanPiRes);

/// @brief Find the best 2-group split point of a sorted list of values, using the O(n) prefix-sum Jenks
/// natural-breaks algorithm.
/// @param[in] values The values to split. Must already be sorted ascending.
/// @param[in] count Number of values. Must be at least 2.
/// @return The index (relative to values, 0-based) of the last element of the first group: split the array
/// into values[0..result] and values[result+1..count-1]. Returns 0 if count <= 1.
presenz_plugin_sdk_EXPORT int PzJenksBestSplit(const float* values, int count);

}
using namespace PRESENZ_VERSION_NS;
}

namespace Underscan {
    namespace PRESENZ_VERSION_NS {
/// @brief Determines the appropriate underscan level for a point based on the camera position, surface geometry, resolution, and underscan settings.
/// @param[in] zovScale zov scale factors.
/// @param[in] cameraPosition Camera position in world space.
/// @param[in] underscanFactors Underscan subdivision factors used to select the level.
/// @param[in] underscanCount Number of entries in underscanFactors.
/// @param[in] projectionMode Camera projection mode.
/// @param[in] resolutionX Horizontal image resolution.
/// @param[in] resolutionY Vertical image resolution.
/// @param[in] posx Pixel X coordinate.
/// @param[in] posy Pixel Y coordinate.
/// @param[in] z Depth of the point relative to the camera.
/// @param[in] normal Surface normal at the point.
/// @param[in] minDistToSurface Minimum allowed distance to the surface.
/// @param[in] angleMult Multiplier applied by dividing the underscan level selection thresholds; it does not affect underscanInflationFactor.
/// @param[out] underscanInflationFactor Ratio between the base underscan cone and the constrained cone/ellipse, excluding angleMult.
/// @return The selected underscan level.

presenz_plugin_sdk_EXPORT uint32_t PzGetUnderscanLvl(const NozPoint& zovScale, const NozPoint& cameraPosition, const int32_t* underscanFactors, int32_t underscanCount, const int projectionMode, const int resolutionX, const int resolutionY,
    const int posx, const int posy, const float z, const NozVector& normal,
    const float minDistToSurface, const float angleMult,
    float& underscanInflationFactor      
);

/// @brief Computes an underscan point origin by moving from the origin toward a point while keeping the result inside the ZOV bounding box.
/// @param[in] zovScale ZOV scale factors defining the bounding box.
/// @param[in] pzPt Position of the point in the coordinate space of the ZOV. Defines the ray direction from the origin toward the point.
/// @param[in] minDistToSurface Minimum distance to maintain from the point along the ray toward the origin.
/// @return The computed underscan point origin, clamped to the ZOV bounding box along the ray from the origin toward pzPt.
presenz_plugin_sdk_EXPORT NozPoint PzGetUnderscanPointOrigin(const NozPoint& zovScale, const NozPoint& pzPt, const float minDistToSurface);



/// \}

}
using namespace PRESENZ_VERSION_NS;
}
}

#endif
