//////////////////////////////////////////////////////////////////////////
// Copyright (C) V-Nova 2025. All rights reserved.
// All rights reserved.

/// \file PzDetectSampleApi.h


#ifndef _PzDetectSampleAPI_h_
#define _PzDetectSampleAPI_h_

#include "PzExport.h"
#include "PzConstants.h"
#include "common/vector.h"
#include "common/color.h"
#include <stdint.h>

namespace PresenZ {
namespace Camera {
namespace PRESENZ_VERSION_NS {
	
/// \defgroup PzDetectSampleApi Detection Sample interface
/// \brief Contains the interface for the PresenZ probe casting, this interface is used in the detect phase to 
/// \details calculate ray intersections with objects in the scene.These intersections also return information on the type of object that was hit. 
/// For instance, whether hair or glass was hit in the scene.
/// In the case a transparent object is hit (tagged with a "prz_transparent" tag), probe casting will ignore it and continue the detection 
/// ray until it either hits an opaque object or reaches the maximum allowed rendering distance. The interface is mostly concerned with detecting
/// which parts of the scene are visble from within the Zone Of View, we gather geometry information and forward these to PresenZ.	
/// \{
	
    ///\brief Helper function: will tell if two points can be considered the same based on their depths.
    /// @param[in] zMin The depth of the first hitpoint.
    /// @param[in] zMax The depth of the second hitpoint.
    /// @param[in] permissiveNess A factor to scale the sensitivity at which two points are considered close enough.
    /// @return True if two points are close enough to be indistinguishable, False if the points are noticeably far from eachother.
    presenz_plugin_sdk_EXPORT bool PzIsAtProximity(float zMin, float zMax, const float permissiveNess = 1.0f);

    ///\brief Check if two points are close enough to be indistinguishable
    /// @param[in] zMin The depth of the first hitpoint.
    /// @param[in] zMax The depth of the second hitpoint.
    /// @param[in] resolutionX The horizontal resolution (in pixels) proximity is evaluated against.
    /// @param[in] permissiveNess A factor to scale the sensitivity at which two points are considered close enough.
    /// @return True if two points are close enough to be indistinguishable, False if the points are noticeably far from eachother.
    presenz_plugin_sdk_EXPORT bool PzCheckProximity(float zMin, float zMax, float resolutionX, const float permissiveNess = 1.0f);

    /// \defgroup PzStatelessDepthApi Stateless depth/angle quantization helpers
    /// \brief PresenZ encodes depth (in cm) as a 15-bit quantized angle (atan-space), so that depth precision
    /// scales with angular resolution instead of linear distance. These helpers expose that codec directly,
    /// without needing a PresenZ Phase context.
    /// \{

    /// @brief Decode a 15-bit atan-quantized value back into a depth, in cm.
    /// @param[in] angle16 The quantized value, in the [0, 2^15 - 1] range.
    /// @return The decoded depth, in cm.
    presenz_plugin_sdk_EXPORT float PzAngle16ToDepth(int angle16);

    /// @brief Encode a depth (in cm) into a 15-bit atan-quantized value, refined to pick the closest of the two
    /// candidate quantization steps that straddle the input depth.
    /// @param[in] z The depth to encode, in cm.
    /// @return The quantized value, in the [0, 2^15 - 1] range.
    presenz_plugin_sdk_EXPORT int PzDepthToAngle16(float z);

    /// \}
}
using namespace PRESENZ_VERSION_NS;
}
}

namespace PresenZ {
namespace DetectSample {
namespace PRESENZ_VERSION_NS {

    typedef struct PzDetectDataStructureStorage        PzDetectDataStructureStorage;

    ///\brief RayTestResult is a simplistic structure that holds the 3D hitpoint of the ray, the normal at that point, and the total distance of the ray.
    struct RayTestResult
    {
        inline RayTestResult() : hit(0.0f), normal(0.0f), d(0.0) {}

		/// 3D hitpoint.
        NozPoint hit;		
		/// normal at the hitpoint.
        NozVector normal;	
		/// distance of ray.
        double d;	
    };

    struct SaveDataStructure
    {
        inline SaveDataStructure() : camera(0), isEstimated(false), isHair(false), isChaotic(false), isVolumetric(false), expSize(0), transpType(0), isThin(false), z(0.0f), minZ(0.0f), maxZ(NOZ_INFINITE), normal(0.0f), bestCam(0), pixelX(-1), pixelY(-1) {}
        uint8_t camera;
        bool isEstimated;
        bool isHair;
        bool isChaotic;
        bool isVolumetric;
        uint8_t expSize;
        uint8_t transpType;
        bool isThin; // PzDetectSample::isThin
        float z;
        float minZ; // Ray offset
        float maxZ; // Max distance to shot the ray
        NozPoint normal;
        uint8_t bestCam; // regardless of occlusion and priorities.
        int pixelX;
        int pixelY;
        uint32_t objectId = 0; // PzProcessDetectSampleWithObject, 0 = unknown
    };

    /// \brief Store the previous intersection along a camera ray
/// this is used to avoid the detection of glass back layer 
    struct PzPreviousDetectGlassSample
    {
        inline PzPreviousDetectGlassSample() : hitPoint(0.0f), hitNormal(0.0f) {}
        NozPoint hitPoint;
        NozVector hitNormal;
    };

	///\brief Callback for ray test intersection.
    typedef bool(*RayTestCallback)(const NozVector& origin, const NozVector& dir, const double dist, RayTestResult& outP, void* userData);
    ///\brief Callback for saving data.
    typedef bool(*SaveDataCallBack)(const SaveDataStructure& info, void* userData);
    ///\brief Callback for getting or saving the previous hit data
    typedef bool(*PreviousHitDataCallBack)(PzPreviousDetectGlassSample& prevSample, bool save, void* userData);

    ///\brief This interface is forwarded to PzProcessDetectSample() so that PresenZ can perform an additional visibility check. 
    struct RayTestInterface
    {
		/// user data pointer
        void *userdata = nullptr;
		/// Callback for raytracing intersection test
        RayTestCallback probe = nullptr;
        /// Callback for saving the data if the renderer is responsible for it
        SaveDataCallBack saveData = nullptr;
        /// previous hit in case of glass surfaces
        PreviousHitDataCallBack previousHit = nullptr;
        RayTestInterface(void* userdata, RayTestCallback probe, SaveDataCallBack saveData, PreviousHitDataCallBack previousHit)
            : userdata(userdata), probe(probe), saveData(saveData), previousHit(previousHit) { }
    };

    //////////////////////////////////////////////////////////////////////////
    ///\brief PzDetectSample defines the structure of a detection sample. 
    struct PzDetectSample
    {
        inline PzDetectSample() : isHair(false), isChaotic(false), isVolumetric(false), isThin(false), pixelX(0), pixelY(0), sampleIndex(0), transpType(DST_opaque), isEnvironment(false) {}
		/// Is the hit object tagged as hair.
        bool isHair;
        /// Is the hit object a chaotic geometry
        bool isChaotic;
        /// Is the hit object a volumetric
        bool isVolumetric;
        /// Is the hit object a thin geometry: a sheet without thickness (paper, leaf, cloth) seen from both sides. With the
        /// post detection, the plaques of thin geometry seen from the back are tagged to be shaded as their front side when
        /// the front can be seen from the zone of view (DetectPlaqueInfo::isBackSide, PzIsBackSidePlaque).
        bool isThin;
		/// Render image x coordinate.
        int pixelX;
		/// Render image y coordinate.
        int pixelY;
		/// The index of the current detect sample.
        size_t sampleIndex;
		/// Is the hit object opque/glass/semi-Transp
        DetectSample_transp transpType;
		/// Normal of the hit point in the sample coordinates (see PzSetSampleSpace(Space renderSpace)).
        NozPoint hitNormal;
		/// Hitpoint  in the sample coordinates (see PzSetSampleSpace(Space renderSpace)).
        NozPoint hitPoint;
        /// The ray hit the environment (sky, infinite light): hitPoint is on a sphere around the ZOV (or at the
        /// renderer's max distance). With the post detection, the ones far enough to show no parallax between the
        /// cameras skip the post filter: one plaque per pixel, for the best ranked camera that saw the environment there.
        bool isEnvironment;
    };

	/// \brief During the detection phase, ray intersections need to be notified to PresenZ through PzProcessDetectSample(). This function needs to be called for each
    /// sample in the detection phase.
    /// This version of the call should be used if you are using the PresenZ bucket system.
    /// @param[in] intfPtr A pointer to the ray test interface structure containing the information of the probe. Can be set to null for reflection detection.
    /// @param[in] sample The PzDetectSample 
    /// @param[in] threadIndex The index of the thread processing the sample (== same thread id as the bucket rendering this pixel)
    /// @return RGBA values of the sample
    presenz_plugin_sdk_EXPORT NozRGBA PzProcessDetectSample(RayTestInterface *intfPtr, const PzDetectSample& sample, const size_t &threadIndex);

    /// \brief During the detection phase, ray intersections need to be notified to PresenZ through PzProcessDetectSample(). This function needs to be called for each
    /// sample in the detection phase.
    /// This version of the call should be used if you don't use the PresenZ bucket system.
    /// @param[in] intfPtr A pointer to the ray test interface structure containing the information of the probe. Can be set to null for reflection detection.
    /// @param[in] sample The PzDetectSample 
    /// @return RGBA values of the sample
    presenz_plugin_sdk_EXPORT NozRGBA PzProcessDetectSample(RayTestInterface* intfPtr, const PzDetectSample& sample);

    /// \brief PzProcessDetectSample() with the identifier of the hit object (a hash of its name: the same for all its hits and
    /// stable from frame to frame). Used for the thin geometry (PzDetectSample::isThin): with the post detection, each thin
    /// object is shaded as one side, its front if its front can be seen from the zone of view, its back otherwise. 0 (what
    /// PzProcessDetectSample() gives) is an unknown object: its thin plaques choose their side one by one.
    /// This version of the call should be used if you are using the PresenZ bucket system.
    presenz_plugin_sdk_EXPORT NozRGBA PzProcessDetectSampleWithObject(RayTestInterface* intfPtr, const PzDetectSample& sample, const size_t& threadIndex, uint32_t objectId);

    /// \brief PzProcessDetectSample() with the identifier of the hit object, see above.
    /// This version of the call should be used if you don't use the PresenZ bucket system.
    presenz_plugin_sdk_EXPORT NozRGBA PzProcessDetectSampleWithObject(RayTestInterface* intfPtr, const PzDetectSample& sample, uint32_t objectId);
    //////////////////////////////////////////////////////////////////////////
    
    //////////////////////////////////////////////////////////////////////////
    ///\brief PzDetectSample needs to know what is the sampleIndex. In some renderers, this information can't be 
    /// reliably obtained. If this is the case, PresenZ can guess the sample index from the ray origin. 
    /// @param[in] sample The PzDetectSample 
    /// @param[in] rayOriginWorldPos The ray origin, usually the camera position.
    presenz_plugin_sdk_EXPORT void PzMatchSampleIndex(PzDetectSample& sample, const NozPoint& rayOriginWorldPos);


    /**
     * @brief Creates a detect storage container.
     *
     * The storage owns an internal list/arena of records per pixel.
     * @count is for memory reservation. It's usually the maximum number of records per pixel,
     * but you can have several depths, it can be higher. The storage with grow as needed,
     * but providing a good initial count can minimize reallocations and thread locking.
     * This function is thread-safe and can be called concurrently by multiple threads to add records.
     *
     * @param[out] outStorage  Receives the newly created storage handle. Must not be NULL.
     * @param[in]  count       Expected number of records.
     * @return PZ_OK on success, error otherwise.
     */
    presenz_plugin_sdk_EXPORT
       PzResult PzCreateStorage(PzDetectDataStructureStorage** outStorage, uint32_t count);


    /**
     * @brief Re-use a detect-record storage container.
     *
     * It will re-use the storage without redoing any memory allocation.
     *
     * @param[out] storage     the storage handle. Must not be NULL.
     * @return PZ_OK on success, error otherwise.
     */
    presenz_plugin_sdk_EXPORT
        PzResult PzReassignStorage(PzDetectDataStructureStorage* storage);

    /**
     * @brief Destroys a storage and frees all owned records.
     *
     * @param[in] storage  Storage to destroy (NULL is allowed and is a no-op).
     * @return PZ_OK on success.
     */
    presenz_plugin_sdk_EXPORT
        PzResult PzDestroyStorage(PzDetectDataStructureStorage* storage);

    /**
    * @brief Adds the current builder state as a sample into a storage.
    *
    * The builder�s contents are copied into @p storage�s internal list.
    * The builder remains valid; reuse it after @ref PzResetSampleBuilder.
    *
    * @param[in,out] storage  Target storage. Must not be NULL.
    * @param[in]     record   Source record.
    * @return PZ_OK on success.
    */
    presenz_plugin_sdk_EXPORT
        PzResult PzAddSampleToStorage(PzDetectDataStructureStorage* storage, const SaveDataStructure& record);

    presenz_plugin_sdk_EXPORT
        PzResult PzFlushStorage(PzDetectDataStructureStorage* storage);

    /**
    * @brief Flushes the records of several storages at once (the pixels of a block of the tile).
    *
    * A flush writes its records to the file of their camera, one write per camera: with the storages of many
    * pixels in one flush each write takes the hits of all of them instead of the few of one pixel, and the
    * threads flushing a tile stop contending for the files.
    */
    presenz_plugin_sdk_EXPORT
        PzResult PzFlushStorages(PzDetectDataStructureStorage* const* storages, size_t count);

    presenz_plugin_sdk_EXPORT NozPoint PzGetScanCam(int i);
/// \}	
}
using namespace PRESENZ_VERSION_NS;
}
}

#endif