#pragma once
/*
Live stream of a render to the PRZRender viewer, on this machine: the samples are sent while they are rendered (bucket by bucket)
so the viewer shows the render growing, before the przRender is written.

The viewer listens on 127.0.0.1 (PZ_LIVE_DEFAULT_PORT, or $PRESENZ_LIVE_VIEWER), a render connects to it: one connection is
one stream (one block, one eye, one phase). Several renders can stream into the same viewer at the same time.

Never slows the render down: the samples are copied into a bounded queue and sent by a thread of their own; what does not fit
(the viewer is slow, or gone) is dropped. The przRender written at the end has everything, the stream is a preview.

Protocol: messages of a PzLiveMessageHeader then 'size' bytes, little endian:
  BEGIN    uint32 phase (PZ_LIVE_PHASE_*), uint32 reserved, then a przRender file with the header only (no sample: the cameras,
           the resolution, the projection... of the render, in the format of the files)
  SAMPLES  uint32 count, uint32 progress of the phase (millionths, PZ_LIVE_NO_PROGRESS: not known), then count PzLiveSample
           (count can be 0: the progress only)
  END      int32 status (0: the file was written), uint32 samples the sender dropped, then the path of the przRender (utf-8, no
           terminating 0)
  LOG      uint32 level (PresenZ::Logger::LogLevel: 0 error, 1 warning, 2 info), uint32 reserved, then the text (utf-8, no
           terminating 0): the messages of the PresenZ log while the stream is open
  STATUS   uint32 progress of the step (millionths, PZ_LIVE_NO_PROGRESS: not known), uint32 PZ_LIVE_STATUS_* flags, then the name
           of the step (utf-8, no terminating 0, can be empty): what the render does besides its buckets, the post processing
           once they are all done (the steps of the PresenZ progress: filtering, froxelizing...)
  COLOR    uint32 reserved, uint32 reserved, then text (utf-8, no terminating 0), one "key=value" per line: the color settings
           of the host application, for the viewer to show the renders as the host does. Keys: config (the path of an OCIO
           config), space (the color space the renders are in), display, view, look (empty: none). A key that is not there
           leaves that setting unchanged. Sent by the host itself (a connection of its own, no BEGIN), not by the renders.
A connection can send several BEGIN ... END (frames of a sequence). A viewer ignores the types it does not know.
*/
#include "PzExport.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PZ_LIVE_MAGIC 0x564C5A50u /*"PZLV"*/
#define PZ_LIVE_VERSION 1
#define PZ_LIVE_DEFAULT_PORT 47615
#define PZ_LIVE_NO_PROGRESS 0xFFFFFFFFu
#define PZ_LIVE_ENV "PRESENZ_LIVE_VIEWER" /*"1" or "on": the default port, a port (1024 or more): that one, "0" or "off": no stream*/

enum PzLiveMessageType
{
    PZ_LIVE_BEGIN = 1,
    PZ_LIVE_SAMPLES = 2,
    PZ_LIVE_END = 3,
    PZ_LIVE_LOG = 4,
    PZ_LIVE_STATUS = 5,
    PZ_LIVE_COLOR = 6
};

#define PZ_LIVE_STATUS_POST_PROCESSING 1u /*the buckets are all done: the steps that follow before the file is written*/

enum PzLivePhase
{
    PZ_LIVE_PHASE_RENDER = 0,
    PZ_LIVE_PHASE_DETECT = 1
};

typedef struct PzLiveMessageHeader
{
    uint32_t magic;   /*PZ_LIVE_MAGIC*/
    uint16_t version; /*PZ_LIVE_VERSION*/
    uint16_t type;    /*PzLiveMessageType*/
    uint64_t size;    /*bytes that follow*/
} PzLiveMessageHeader;

/*
One sample, what a przRender keeps of it (geometry and color), 44 bytes. The color is the preview one: render, the sample's own
aggregate without the neighbor filtering of the end of the render, alpha already multiplied by the coverage ratio; detect, the
normal (0.5 + 0.5 * n).
*/
typedef struct PzLiveSample
{
    float z;
    float normal[3];
    uint32_t flags;       /*PresenZ::BinIO::GeometryFlagBits*/
    uint16_t x, y;        /*position in the image of the camera (PRZFILEDATA geometry positionXY)*/
    uint16_t rgba[4];     /*half floats*/
    uint16_t velocity[3]; /*half floats*/
    uint8_t cam;
    uint8_t sizeExp;
    uint8_t transp;
    uint8_t reserved[3];
} PzLiveSample;

#ifdef __cplusplus
static_assert(sizeof(PzLiveSample) == 44, "PzLiveSample is part of the protocol");
static_assert(sizeof(PzLiveMessageHeader) == 16, "PzLiveMessageHeader is part of the protocol");
#endif

/*
Sender. PzLiveOpen connects to the viewer (port 0: $PRESENZ_LIVE_VIEWER, nothing when it is not set) and returns a stream, null
when there is no viewer or no stream is wanted: the other functions accept null and do nothing then.
PzLiveSamples only copies (thread safe, several render threads can call it): the samples that do not fit in the queue are dropped.
progress: how far the phase is (0 to 1), negative when it is not known.
PzLiveClose sends what is queued (up to timeoutMs) and closes.
*/
typedef struct PzLiveStream PzLiveStream;

presenz_plugin_sdk_EXPORT PzLiveStream* PzLiveOpen(int port);
presenz_plugin_sdk_EXPORT void PzLiveBegin(PzLiveStream* stream, int phase, const void* headerFile, size_t headerFileSize);
presenz_plugin_sdk_EXPORT void PzLiveSamples(PzLiveStream* stream, const PzLiveSample* samples, size_t count, float progress);
presenz_plugin_sdk_EXPORT void PzLiveEnd(PzLiveStream* stream, int status, const char* path);
presenz_plugin_sdk_EXPORT void PzLiveClose(PzLiveStream* stream, int timeoutMs);
/*
A message of the log, a step and its progress (progress: 0 to 1, negative when it is not known; flags: PZ_LIVE_STATUS_*). The
steps that follow a status with PZ_LIVE_STATUS_POST_PROCESSING keep that flag. Dropped like the samples when the viewer is slow.
*/
presenz_plugin_sdk_EXPORT void PzLiveLog(PzLiveStream* stream, int level, const char* text);
presenz_plugin_sdk_EXPORT void PzLiveStatus(PzLiveStream* stream, float progress, unsigned int flags, const char* step);
/*The same to every stream that is open (the PresenZ log and its progress use them). PzLiveActive: some stream is open.*/
presenz_plugin_sdk_EXPORT void PzLiveLogAll(int level, const char* text);
presenz_plugin_sdk_EXPORT void PzLiveStatusAll(float progress, const char* step);
presenz_plugin_sdk_EXPORT int PzLiveActive(void);
/*What was dropped since the stream was opened (samples)*/
presenz_plugin_sdk_EXPORT uint64_t PzLiveDropped(const PzLiveStream* stream);

/*The port a value of $PRESENZ_LIVE_VIEWER means: a number from 1024 is that port, anything else ("1", "on") the default one*/
presenz_plugin_sdk_EXPORT int PzLivePort(const char* value);

/*Half float bits of a float, for PzLiveSample*/
presenz_plugin_sdk_EXPORT uint16_t PzLiveHalf(float value);

#ifdef __cplusplus
}
#endif
