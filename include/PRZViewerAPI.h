#pragma once
/*
PRZRender viewer as a library: a host application (the Houdini SOP) opens the viewer window and sends it przRender data
from memory, as many times as the data changes.

The viewer runs in its own thread, with its own window. The functions can be called from any thread.

The data is passed as the objects of the PresenZ SDK (PresenZ::BinIO::PRZDATAHEADER / PRZFILEDATA, binIO.h): the host and
the viewer must be built with the same SDK and the same compiler runtime. PRV_SetPrzData takes the content out of the
objects (they are left empty).
*/
#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32)
	#ifdef PRV_BUILDING_API
		#define PRV_API __declspec(dllexport)
	#else
		#define PRV_API __declspec(dllimport)
	#endif
#else
	#define PRV_API __attribute__((visibility("default")))
#endif

/*Version of this interface, changes when something here is not compatible anymore*/
#define PRV_API_VERSION 1
PRV_API int PRV_GetApiVersion(void);

typedef struct PRZViewer PRZViewer;

/*
Opens the viewer window (in its own thread). Returns the viewer that is already open if there is one (one viewer per
process), NULL if it could not be started (license, GPU...). log_directory can be NULL.
*/
PRV_API PRZViewer* PRV_Create(const char* title, const char* log_directory);

/*Closes the window and waits for the viewer thread*/
PRV_API void PRV_Destroy(PRZViewer* viewer);

/*0 once the window was closed (by the user, or by PRV_Destroy)*/
PRV_API int PRV_IsOpen(PRZViewer* viewer);

/*
Shows this data, replacing the previous one. header is a PresenZ::BinIO::PRZDATAHEADER*, data a PresenZ::BinIO::PRZFILEDATA*
(render data). Returns immediately, the geometry is built by the viewer in the background: when several data arrive
while one is being built, only the newest is shown. Returns 0 if the viewer is not open.
*/
PRV_API int PRV_SetPrzData(PRZViewer* viewer, void* header, void* data);

/*
Brings the window to the front, restored if it was minimized (done by the viewer thread at its next frame). For a host that is
asked to open the viewer when it is already open: the window may be behind the host. Returns 0 if the viewer is not open.
Added after version 1, like PRV_SetColours.
*/
PRV_API int PRV_Show(PRZViewer* viewer);

/*
For when only the colors of the data changed since the last PRV_SetPrzData (same samples, same geometry): replaces the colors
without building the geometry and the acceleration structure again. left_rgb / right_rgb: 3 floats (r g b) per sample for the
left / right eye of the data (NULL: that eye stays as it is), copied. count is the number of samples of the data on screen.
Applied after the data that is being built; newer PRV_SetPrzData data replaces it. Returns immediately, 0 if the viewer is not
open or there is nothing to send. Added after version 1: a host should find it with its name and use PRV_SetPrzData if
it is not there.
*/
PRV_API int PRV_SetColours(PRZViewer* viewer, const float* left_rgb, const float* right_rgb, unsigned int count);

typedef struct PRVDenoiseSettings
{
	float strength;        /*0: the noisy image, 1: fully denoised*/
	int use_normals;       /*the normals of the points guide the denoiser*/
	const char* guide_aov; /*color AOV of the data that guides the denoiser ("albedo", ...), NULL or "" for none. Ignored when the data does not have it*/
} PRVDenoiseSettings;

/*Called between two images of the bake with the progress (0..1), return 0 to cancel it*/
typedef int (*PRVProgressFn)(float progress, void* user_data);

/*
Bakes the denoising on the points, without any window (the viewer does not have to be open): the data is rendered from each of
its cameras, at the resolution and with the projection of its header, with the OptiX denoiser, and the denoised pixels are
averaged on the points they show (see the Bake button of the viewer).

header / data: as PRV_SetPrzData, render data whose content is taken out of the objects (they are left empty).
left_rgb / right_rgb: where the colors of the points are written, 3 floats (r g b) per sample, for the left / right eye of the data
(NULL: not wanted). Only the eyes that the data has are written.
Runs in the calling thread (a few minutes for a big file). Returns 1 when done, 0 if it failed or was cancelled, error then has the
reason (error_size is the size of the buffer, can be NULL).
*/
PRV_API int PRV_BakeDenoise(void* header, void* data, const PRVDenoiseSettings* settings, PRVProgressFn progress, void* user_data,
                            float* left_rgb, float* right_rgb, char* error, int error_size);

/*
------------------------------------------------------------------------------------------------------------------------------
Viewport renderer: the same ray tracing without any window, for a host that draws the images itself (the PresenZ scene hook of
the Houdini viewport). Added after version 1: a host finds these functions with their names.

The renderer has its own thread: the host sends the data (PRV_ViewportSetPrzData), asks for the view it shows
(PRV_ViewportRequest) and takes the newest image (PRV_ViewportGetImage) each time it draws. The images refine while the view
does not move (more rays per pixel); the redraw callback (from the render thread) tells the host when a new one is ready.

Backends: the GPU one (OptiX...) when the points fit in the free GPU memory (minus a reserve for the host, see PRV_ViewportSetMemory),
Embree (CPU) otherwise. The memory is checked again for every data, and while the GPU renders: when the host takes the GPU memory,
the data moves to Embree (and back to the GPU with the next data that fits).
------------------------------------------------------------------------------------------------------------------------------
*/
typedef struct PRVViewport PRVViewport;

/*
A view, in the space of the data (PresenZ space, the positions of the points of the loader). The rays of the pixel (sx, sy), sx and sy
from -1 to 1 across the image (sx: left to right, sy: top to bottom):
	perspective:  from position, direction right * sx + up * sy + forward
	orthographic: from position + right * sx + up * sy, direction forward
*/
typedef struct PRVCamera
{
	float position[3];
	float right[3];
	float up[3];      /*towards the bottom of the image*/
	float forward[3];
	int orthographic;
	float near_clip;  /*<= 0: none*/
	float far_clip;   /*<= 0: infinite*/
} PRVCamera;

typedef void (*PRVRedrawFn)(void* user_data);

/*Backend used for the points*/
enum PRVBackendPolicy
{
	PRV_BACKEND_AUTO = 0, /*the GPU, Embree when the points do not fit in its free memory*/
	PRV_BACKEND_GPU = 1,  /*the GPU only (a proxy of the points when they do not fit)*/
	PRV_BACKEND_CPU = 2,  /*Embree only*/
	PRV_BACKEND_OPTIX = 3, /*the GPU only, with OptiX (Embree when it can not start). An older library takes it as AUTO.*/
	PRV_BACKEND_HIPRT = 4  /*the GPU only, with HIP RT (Embree when it can not start). An older library takes it as AUTO.*/
};

typedef struct PRVViewportStatus
{
	char backend[32];  /*"optix", "embree"... empty before the first data*/
	char device[128];
	char note[512];    /*why the backend is the one it is, the memory, the last error*/
	int on_cpu_for_memory; /*1: Embree because the GPU memory is short (PRV_BACKEND_AUTO)*/
	int rendering;     /*1: the image is refining*/
	int passes;        /*images rendered for the current view (refinement: 3 when done)*/
	float last_pass_ms; /*time of the last image*/
	unsigned long long points;
} PRVViewportStatus;

/*Starts the renderer (license, backends). NULL if it can not start, error then has the reason.*/
PRV_API PRVViewport* PRV_ViewportCreate(char* error, int error_size);
/*Stops the render thread and frees everything. The redraw callback is not called anymore once it returns.*/
PRV_API void PRV_ViewportDestroy(PRVViewport* viewport);
/*Called from the render thread each time a new image is ready (NULL: none)*/
PRV_API void PRV_ViewportSetRedrawCallback(PRVViewport* viewport, PRVRedrawFn callback, void* user_data);
/*Backend policy and the GPU memory kept for the host in MB (<= 0: max(1 GB, 1/8 of the GPU))*/
PRV_API void PRV_ViewportSetMemory(PRVViewport* viewport, int policy, int reserve_mb);
/*As PRV_SetPrzData. Returns 0 on invalid arguments.*/
PRV_API int PRV_ViewportSetPrzData(PRVViewport* viewport, void* header, void* data);
/*As PRV_SetColours*/
PRV_API int PRV_ViewportSetColours(PRVViewport* viewport, const float* left_rgb, const float* right_rgb, unsigned int count);
/*How the points are shown, like the plaques of the Houdini viewport: plaques plaque_scale times bigger (1: their size), moved by
their velocity times velocity (0 to 1), one sample out of proxy in x and y (1: all), the ones farther than max_distance from the
origin of the data hidden (0: none). Kept for the next data. (Added after the other viewport functions: optional for a host.)*/
PRV_API void PRV_ViewportSetDisplay(PRVViewport* viewport, float plaque_scale, float velocity, int proxy, float max_distance);
/*Removes the data (nothing is drawn)*/
PRV_API void PRV_ViewportClear(PRVViewport* viewport);
/*The view to render, and the size of the image in pixels. Cheap: call it every time the host draws.*/
PRV_API void PRV_ViewportRequest(PRVViewport* viewport, const PRVCamera* camera, int width, int height, int right_eye);
/*
The newest image: linear colors premultiplied by the alpha (RGBA floats, row 0 = top), the camera it was rendered with. rgba NULL:
only the size (width, height) and the serial. capacity: number of floats of rgba. Returns 1 when there is an image (copied if rgba
and capacity allow it), 0 when there is none. serial changes with each new image.
*/
PRV_API int PRV_ViewportGetImage(PRVViewport* viewport, unsigned long long* serial, PRVCamera* camera, int* width, int* height,
                                 float* rgba, unsigned long long capacity);
/*
As PRV_ViewportGetImage, the RGBA as IEEE half floats (half the bytes to copy and to upload to a texture), and the depth of each
pixel: the distance of the first visible point along camera->forward, in units of its length (a perspective camera with forward
= the direction of the view at distance 1: the depth of the view), -1 where there is nothing; for the host to write it in its
depth buffer. rgba (4 halves per pixel) and depth (1 float per pixel) can be NULL; pixels: their capacity in pixels. Added after the
first viewport functions: a host finds it with its name.
*/
PRV_API int PRV_ViewportGetImageHalf(PRVViewport* viewport, unsigned long long* serial, PRVCamera* camera, int* width, int* height,
                                     unsigned short* rgba, float* depth, unsigned long long pixels);
PRV_API void PRV_ViewportGetStatus(PRVViewport* viewport, PRVViewportStatus* status);
/*
Waits (at most timeout_ms) for the image of the last view asked for (PRV_ViewportRequest), for a host that draws the view it asks
for in the same frame: without it the image it draws is the one of a previous view (it lags behind when the view moves). Returns 1
when that image is ready, 0 on timeout or when there is nothing to wait for (no data yet, data being placed). Added after the
first viewport functions: a host finds it with its name.
*/
PRV_API int PRV_ViewportWait(PRVViewport* viewport, int timeout_ms);

/*
GPU memory of a Vulkan host shared with the renderer: its GPU backend writes the images straight into buffers of the host (no copies
through host memory). Each target holds one image of width x height pixels: width * height RGBA (RGB premultiplied by A) half floats
(8 bytes a pixel) from its start, then width * height depths (floats, as PRV_ViewportGetImageHalf). Added after the first viewport
functions: a host finds these with their names.
*/
typedef struct PRVSharedTarget
{
	void* handle;                       /*the exported memory (dedicated allocation): Windows NT HANDLE (opaque win32), Linux opaque fd in
	                                      the pointer value. The host keeps it.*/
	unsigned long long allocation_size; /*bytes of that allocation*/
} PRVSharedTarget;

/*
The targets of the images of width x height on the device device_uuid (16 bytes, VkPhysicalDeviceIDProperties::deviceUUID), count 0:
none. Returns once the renderer let the previous ones go (the host can then free them), 1 when its GPU backend writes in these (it
runs on that device and could import them), 0 when the images stay in host memory (the reason is in the status note). 3 or more
targets: one the host draws, one ready, one being rendered.
*/
PRV_API int PRV_ViewportShareTargets(PRVViewport* viewport, const unsigned char* device_uuid, const PRVSharedTarget* targets, int count,
                                     int width, int height);
/*
The newest image when its serial is not known_serial: 1 when it is in a target (*target, *generation of the targets): the host
draws it from there and gives it back with PRV_ViewportReleaseTarget once its GPU is done with it; 0 when it is in host memory
(PRV_ViewportGetImageHalf, *target = -1). -1: nothing new.
*/
PRV_API int PRV_ViewportGetSharedImage(PRVViewport* viewport, unsigned long long known_serial, unsigned long long* serial,
                                       PRVCamera* camera, int* width, int* height, int* target, unsigned int* generation);
PRV_API void PRV_ViewportReleaseTarget(PRVViewport* viewport, int target, unsigned int generation);

#ifdef __cplusplus
}; //extern "C"
#endif
