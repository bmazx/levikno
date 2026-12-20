#ifndef HG_LVN_IMPL_WGL_LOADER_H
#define HG_LVN_IMPL_WGL_LOADER_H

#include "lvn_impl_ogl.h"

#include <windows.h>


#define WGL_DRAW_TO_WINDOW_ARB 0x2001
#define WGL_SUPPORT_OPENGL_ARB 0x2010
#define WGL_DOUBLE_BUFFER_ARB 0x2011
#define WGL_PIXEL_TYPE_ARB 0x2013
#define WGL_TYPE_RGBA_ARB 0x202B
#define WGL_COLOR_BITS_ARB 0x2014
#define WGL_DEPTH_BITS_ARB 0x2022
#define WGL_STENCIL_BITS_ARB 0x2023
#define WGL_SAMPLE_BUFFERS_ARB 0x2041
#define WGL_SAMPLES_ARB 0x2042

#define WGL_CONTEXT_MAJOR_VERSION_ARB 0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB 0x2092
#define WGL_CONTEXT_FLAGS_ARB 0x2094
#define WGL_CONTEXT_PROFILE_MASK_ARB 0x9126

#define WGL_CONTEXT_DEBUG_BIT_ARB 0x0001
#define WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB 0x0002
#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB 0x00000001

typedef HGLRC (WINAPI *PFN_wglCreateContext)(HDC);
typedef BOOL (WINAPI *PFN_wglDeleteContext)(HGLRC);
typedef BOOL (WINAPI *PFN_wglMakeCurrent)(HDC, HGLRC);
typedef PROC (WINAPI *PFN_wglGetProcAddress)(LPCSTR);
typedef HGLRC (WINAPI *PFN_wglCreateContextAttribsARB)(HDC, HGLRC, const int*);
typedef BOOL (WINAPI *PFN_wglChoosePixelFormatARB)(HDC, const int*, const FLOAT*, UINT, int*, UINT*);
typedef int (WINAPI *PFN_ChoosePixelFormat)(HDC, const PIXELFORMATDESCRIPTOR*);
typedef BOOL(WINAPI *PFN_SetPixelFormat)(HDC, int, const PIXELFORMATDESCRIPTOR*);
typedef BOOL (WINAPI *PFN_wglSwapIntervalEXT)(int);

typedef struct LvnWglSurfaceData
{
    void* temp;
} LvnWglSurfaceData;

typedef struct LvnWglLoader
{
    void*                             wingdiHandle;
    HWND                              hwnd;
    HDC                               dc;
    HGLRC                             context;

    struct
    {
        HWND                          window;
        HDC                           dc;
        HGLRC                         context;
    } temp;

    PFN_wglCreateContext              wglCreateContext;
    PFN_wglDeleteContext              wglDeleteContext;
    PFN_wglMakeCurrent                wglMakeCurrent;
    PFN_wglGetProcAddress             wglGetProcAddress;
    PFN_wglCreateContextAttribsARB    wglCreateContextAttribsARB;
    PFN_wglChoosePixelFormatARB       wglChoosePixelFormatARB;
    PFN_ChoosePixelFormat             ChoosePixelFormat;
    PFN_SetPixelFormat                SetPixelFormat;
    PFN_wglSwapIntervalEXT            wglSwapIntervalEXT;
} LvnWglLoader;


LvnResult lvnWglLoaderInit(LvnOpenglBackends* oglBackends, const LvnPlatformData* platformData);
void      lvnWglLoaderTerminate(LvnOpenglBackends* oglBackends);
LvnResult lvnWglCreateSurface(const LvnOpenglBackends* oglBackends, LvnSurface* surface, const LvnSurfaceCreateInfo* createInfo);
void      lvnWglDestroySurface(const LvnOpenglBackends* oglBackends, LvnSurface* surface);
void      lvnWglSurfaceResize(const LvnOpenglBackends* oglBackends, const LvnSurface* surface, int width, int height);
void      lvnWglMakeCurrent(const LvnOpenglBackends* oglBackends, const LvnSurface* surface);
void      lvnWglSwapBuffers(const LvnOpenglBackends* oglBackends, const LvnSurface* surface);
void      lvnWglSwapInterval(const LvnOpenglBackends* oglBackends, int interval);


#endif // !HG_LVN_IMPL_WGL_LOADER_H