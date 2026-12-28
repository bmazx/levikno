#include "lvn_impl_wgl_loader.h"

#include <windows.h>

static const char* s_WingdiLibName = "gdi32.dll";

static void* lvn_loadWglFuncAddress(const LvnWglLoader* wglLoader, void* handle, const char* name);
static LRESULT CALLBACK lvn_wglTempWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
static LvnResult lvn_wglCreateTempWindow(LvnWglLoader* wglLoader, HINSTANCE instance);
static LvnResult lvn_wglCreateSurface(const LvnGraphicsContext* graphicsctx, const LvnWglLoader* wglLoader, LvnWglSurfaceData* surfaceData, void* nwh, HGLRC sharedContext);

static void* lvn_loadWglFuncAddress(const LvnWglLoader* wglLoader, void* handle, const char* name)
{
    LVN_ASSERT(wglLoader && name, "wglLoader and name cannot be null");

    void* pfn = (void*) wglLoader->wglGetProcAddress(name);

    if (!pfn ||
        pfn == 0 ||
        pfn == (void*)0x1 ||
        pfn == (void*)0x2 ||
        pfn == (void*)0x3 ||
        pfn == (void*)-1)
    {
        pfn = (void*) lvn_platformGetModuleSymbol(handle, name);
    }

    return pfn;
}

static LRESULT CALLBACK lvn_wglTempWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

static LvnResult lvn_wglCreateTempWindow(LvnWglLoader* wglLoader, HINSTANCE instance)
{
    WNDCLASSEXA wc = {0};
    HWND hwnd = NULL;
    HDC hdc = NULL;
    LvnResult errResult = Lvn_Result_Failure;

    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = lvn_wglTempWindowProc;
    wc.hInstance = instance;
    wc.lpszClassName = "LvnWglTempWindow";

    if (!RegisterClassExA(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        goto fail_cleanup;

    hwnd = CreateWindowExA(0, wc.lpszClassName, "", WS_POPUP, 0, 0, 1, 1, NULL, NULL, instance, NULL);
    if (!hwnd)
        goto fail_cleanup;

    hdc = GetDC(hwnd);
    if (!hdc)
        goto fail_cleanup;

    wglLoader->dummy.hwnd = hwnd;
    wglLoader->dummy.dc = hdc;

    return Lvn_Result_Success;

fail_cleanup:
    if (hdc && hwnd) { ReleaseDC(hwnd, hdc); }
    if (hwnd) { DestroyWindow(hwnd); }
    return errResult;
}

static LvnResult lvn_wglCreateSurface(const LvnGraphicsContext* graphicsctx, const LvnWglLoader* wglLoader, LvnWglSurfaceData* surfaceData, void* nwh, HGLRC sharedContext)
{
    LVN_ASSERT(graphicsctx && wglLoader && surfaceData && nwh, "graphicsctx, wglLoader, surfaceData, and nwh cannot be null");

    LvnResult errResult = Lvn_Result_Failure;

    surfaceData->hwnd = (HWND) nwh;

    surfaceData->dc = GetDC(surfaceData->hwnd);
    if (!surfaceData->dc)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "[wgl] failed to get hdc from hwnd native window handle");
        goto fail_cleanup;
    }

    // pixel format
    const int pixelFormatAttribs[] =
    {
        WGL_DRAW_TO_WINDOW_ARB, TRUE,
        WGL_SUPPORT_OPENGL_ARB, TRUE,
        WGL_DOUBLE_BUFFER_ARB, TRUE,
        WGL_PIXEL_TYPE_ARB, WGL_TYPE_RGBA_ARB,
        WGL_COLOR_BITS_ARB, 32,
        WGL_DEPTH_BITS_ARB, 24,
        WGL_STENCIL_BITS_ARB, 8,
        WGL_SAMPLE_BUFFERS_ARB, 1,
        WGL_SAMPLES_ARB, 4,
        0
    };

    int pixelFormat = 0;
    UINT numFormats = 0;

    BOOL result = wglLoader->wglChoosePixelFormatARB(surfaceData->dc, pixelFormatAttribs, NULL, 1, &pixelFormat, &numFormats);
    if (!result || numFormats == 0 || !pixelFormat)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "[wgl] failed to choose pixel format");
        goto fail_cleanup;
    }

    PIXELFORMATDESCRIPTOR pfd = {0};
    if (!wglLoader->DescribePixelFormat(surfaceData->dc, pixelFormat, sizeof(PIXELFORMATDESCRIPTOR), &pfd))
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "[wgl] failed to describe pixel format");
        goto fail_cleanup;
    }

    if (!wglLoader->SetPixelFormat(surfaceData->dc, pixelFormat, &pfd))
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "[wgl] failed to set pixel format");
        goto fail_cleanup;
    }

    // create context attribs
    const int contextAttribs[] =
    {
        WGL_CONTEXT_MAJOR_VERSION_ARB, LVN_OGL_CONTEXT_MAJOR,
        WGL_CONTEXT_MINOR_VERSION_ARB, LVN_OGL_CONTEXT_MINOR,
        WGL_CONTEXT_PROFILE_MASK_ARB,
        WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
        WGL_CONTEXT_FLAGS_ARB,
        WGL_CONTEXT_FORWARD_COMPATIBLE_BIT_ARB,
        0
    };

    surfaceData->context = wglLoader->wglCreateContextAttribsARB(surfaceData->dc, sharedContext, contextAttribs);

    if (!surfaceData->context)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "[wgl] failed to create context");
        goto fail_cleanup;
    }

    return Lvn_Result_Success;

fail_cleanup:
    if (surfaceData->context)
        wglLoader->wglDeleteContext(surfaceData->context);
    if (surfaceData->dc)
        ReleaseDC(surfaceData->hwnd, surfaceData->dc);
    return errResult;
}

LvnResult lvnWglLoaderInit(LvnOpenglBackends* oglBackends, const LvnPlatformData* platformData)
{
    LVN_ASSERT(oglBackends && platformData, "oglBackends and platformData cannot be null");

    LvnWglLoader* wglLoader = NULL;
    LvnResult errResult = Lvn_Result_Failure;

    if (!oglBackends->handle)
        goto fail_cleanup;
    if (!platformData->nwh)
        goto fail_cleanup;

    wglLoader = (LvnWglLoader*) lvn_calloc(sizeof(LvnWglLoader));

    if (!wglLoader)
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger, "[wgl] failed to allocate memory for LvnWglLoader");
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    oglBackends->loaderHandle = wglLoader;

    // load shared library module
    wglLoader->wingdiHandle = lvn_platformLoadModule(s_WingdiLibName);

    if (!wglLoader->wingdiHandle)
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger, "[wgl] failed to load wingdi shared library");
        goto fail_cleanup;
    }

    // load wgl function symbols
    wglLoader->wglCreateContext = (PFN_wglCreateContext)
        lvn_platformGetModuleSymbol(oglBackends->handle, "wglCreateContext");
    wglLoader->wglDeleteContext = (PFN_wglDeleteContext)
        lvn_platformGetModuleSymbol(oglBackends->handle, "wglDeleteContext");
    wglLoader->wglMakeCurrent = (PFN_wglMakeCurrent)
        lvn_platformGetModuleSymbol(oglBackends->handle, "wglMakeCurrent");
    wglLoader->wglGetProcAddress = (PFN_wglGetProcAddress)
        lvn_platformGetModuleSymbol(oglBackends->handle, "wglGetProcAddress");

    if (!wglLoader->wglCreateContext ||
        !wglLoader->wglDeleteContext ||
        !wglLoader->wglMakeCurrent ||
        !wglLoader->wglGetProcAddress)
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger, "[wgl] failed to load wgl function symbols");
        goto fail_cleanup;
    }

    // load gdi function symbols
    wglLoader->ChoosePixelFormat = (PFN_ChoosePixelFormat)
        lvn_platformGetModuleSymbol(wglLoader->wingdiHandle, "ChoosePixelFormat");
    wglLoader->DescribePixelFormat = (PFN_DescribePixelFormat)
        lvn_platformGetModuleSymbol(wglLoader->wingdiHandle, "DescribePixelFormat");
    wglLoader->SetPixelFormat = (PFN_SetPixelFormat)
        lvn_platformGetModuleSymbol(wglLoader->wingdiHandle, "SetPixelFormat");
    wglLoader->SwapBuffers = (PFN_SwapBuffers)
        lvn_platformGetModuleSymbol(wglLoader->wingdiHandle, "SwapBuffers");

    if (!wglLoader->ChoosePixelFormat ||
        !wglLoader->DescribePixelFormat ||
        !wglLoader->SetPixelFormat ||
        !wglLoader->SwapBuffers)
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger, "[wgl] failed to load gdi function symbols");
        goto fail_cleanup;
    }

    // create temp context
    HINSTANCE instance = GetModuleHandleA(NULL);

    LvnResult result = lvn_wglCreateTempWindow(wglLoader, instance);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger, "[wgl] failed to create temp window");
        errResult = result;
        goto fail_cleanup;
    }

    // set temp pixel format
    PIXELFORMATDESCRIPTOR pfd = {
        .nSize = sizeof(PIXELFORMATDESCRIPTOR),
        .nVersion = 1,
        .dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
        .iPixelType = PFD_TYPE_RGBA,
        .cColorBits = 32,
        .cDepthBits = 24,
        .cStencilBits = 8,
        .iLayerType = PFD_MAIN_PLANE,
    };

    int pixelFormat = wglLoader->ChoosePixelFormat(wglLoader->dummy.dc, &pfd);

    if (!pixelFormat)
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger, "[wgl] failed to choose temp pixel format");
        goto fail_cleanup;
    }

    if (!wglLoader->SetPixelFormat(wglLoader->dummy.dc, pixelFormat, &pfd))
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger, "[wgl] failed to set temp pixel format");
        goto fail_cleanup;
    }

    // create temp context
    wglLoader->dummy.context = wglLoader->wglCreateContext(wglLoader->dummy.dc);
    if (!wglLoader->dummy.context)
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger, "[wgl] failed to create temp context");
        goto fail_cleanup;
    }

    if (!wglLoader->wglMakeCurrent(wglLoader->dummy.dc, wglLoader->dummy.context))
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger, "[wgl] failed to make temp context current");
        goto fail_cleanup;
    }

    // load wgl extension functions
    wglLoader->wglCreateContextAttribsARB = (PFN_wglCreateContextAttribsARB)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "wglCreateContextAttribsARB");
    wglLoader->wglChoosePixelFormatARB = (PFN_wglChoosePixelFormatARB)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "wglChoosePixelFormatARB");
    // optional
    wglLoader->wglSwapIntervalEXT = (PFN_wglSwapIntervalEXT)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "wglSwapIntervalEXT");

    if (!wglLoader->wglCreateContextAttribsARB ||
        !wglLoader->wglChoosePixelFormatARB)
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger, "[wgl] failed to load wgl extension function symbols");
        goto fail_cleanup;
    }

    // create native context
    result = lvn_wglCreateSurface(oglBackends->graphicsctx, wglLoader, &wglLoader->defaultSurface, platformData->nwh, NULL);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger, "[wgl] failed to create wgl surface data");
        errResult = result;
        goto fail_cleanup;
    }

    if (!wglLoader->wglMakeCurrent(wglLoader->defaultSurface.dc, wglLoader->defaultSurface.context))
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger, "[wgl] failed to make default context current");
        goto fail_cleanup;
    }

    // get opengl function symbols
    oglBackends->glGetString = (PFNGLGETSTRINGPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glGetString");
    oglBackends->glGetError = (PFNGLGETERRORPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glGetError");
    oglBackends->glDebugMessageCallback = (PFNGLDEBUGMESSAGECALLBACKPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glDebugMessageCallback");
    oglBackends->glGetIntegerv = (PFNGLGETINTEGERVPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glGetIntegerv");
    oglBackends->glGetInternalformativ = (PFNGLGETINTERNALFORMATIVPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glGetInternalformativ");
    oglBackends->glEnable = (PFNGLENABLEPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glEnable");
    oglBackends->glEnablei = (PFNGLENABLEIPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glEnablei");
    oglBackends->glDisable = (PFNGLDISABLEPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glDisable");
    oglBackends->glDisablei = (PFNGLDISABLEIPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glDisablei");
    oglBackends->glCreateBuffers = (PFNGLCREATEBUFFERSPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glCreateBuffers");
    oglBackends->glDeleteBuffers = (PFNGLDELETEBUFFERSPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glDeleteBuffers");
    oglBackends->glCreateSamplers = (PFNGLCREATESAMPLERSPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glCreateSamplers");
    oglBackends->glDeleteSamplers = (PFNGLDELETESAMPLERSPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glDeleteSamplers");
    oglBackends->glCreateTextures = (PFNGLCREATETEXTURESPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glCreateTextures");
    oglBackends->glDeleteTextures = (PFNGLDELETETEXTURESPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glDeleteTextures");
    oglBackends->glCreateFramebuffers = (PFNGLCREATEFRAMEBUFFERSPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glCreateFramebuffers");
    oglBackends->glDeleteFramebuffers = (PFNGLDELETEFRAMEBUFFERSPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glDeleteFramebuffers");
    oglBackends->glCreateVertexArrays = (PFNGLCREATEVERTEXARRAYSPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glCreateVertexArrays");
    oglBackends->glDeleteVertexArrays = (PFNGLDELETEVERTEXARRAYSPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glDeleteVertexArrays");
    oglBackends->glCreateShader = (PFNGLCREATESHADERPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glCreateShader");
    oglBackends->glDeleteShader = (PFNGLDELETESHADERPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glDeleteShader");
    oglBackends->glCreateProgram = (PFNGLCREATEPROGRAMPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glCreateProgram");
    oglBackends->glDeleteProgram = (PFNGLDELETEPROGRAMPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glDeleteProgram");
    oglBackends->glFenceSync = (PFNGLFENCESYNCPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glFenceSync");
    oglBackends->glDeleteSync = (PFNGLDELETESYNCPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glDeleteSync");
    oglBackends->glClientWaitSync = (PFNGLCLIENTWAITSYNCPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glClientWaitSync");
    oglBackends->glWaitSync = (PFNGLWAITSYNCPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glWaitSync");
    oglBackends->glFlush = (PFNGLFLUSHPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glFlush");
    oglBackends->glCheckNamedFramebufferStatus = (PFNGLCHECKNAMEDFRAMEBUFFERSTATUSPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glCheckNamedFramebufferStatus");
    oglBackends->glNamedFramebufferTexture = (PFNGLNAMEDFRAMEBUFFERTEXTUREPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glNamedFramebufferTexture");
    oglBackends->glNamedFramebufferDrawBuffer = (PFNGLNAMEDFRAMEBUFFERDRAWBUFFERPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glNamedFramebufferDrawBuffer");
    oglBackends->glNamedFramebufferDrawBuffers = (PFNGLNAMEDFRAMEBUFFERDRAWBUFFERSPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glNamedFramebufferDrawBuffers");
    oglBackends->glNamedBufferSubData = (PFNGLNAMEDBUFFERSUBDATAPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glNamedBufferSubData");
    oglBackends->glSamplerParameteri = (PFNGLSAMPLERPARAMETERIPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glSamplerParameteri");
    oglBackends->glTextureParameteri = (PFNGLTEXTUREPARAMETERIPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glTextureParameteri");
    oglBackends->glTextureStorage2D = (PFNGLTEXTURESTORAGE2DPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glTextureStorage2D");
    oglBackends->glTextureStorage2DMultisample = (PFNGLTEXTURESTORAGE2DMULTISAMPLEPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glTextureStorage2DMultisample");
    oglBackends->glTextureSubImage2D = (PFNGLTEXTURESUBIMAGE2DPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glTextureSubImage2D");
    oglBackends->glShaderSource = (PFNGLSHADERSOURCEPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glShaderSource");
    oglBackends->glCompileShader = (PFNGLCOMPILESHADERPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glCompileShader");
    oglBackends->glGetShaderiv = (PFNGLGETSHADERIVPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glGetShaderiv");
    oglBackends->glAttachShader = (PFNGLATTACHSHADERPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glAttachShader");
    oglBackends->glLinkProgram = (PFNGLLINKPROGRAMPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glLinkProgram");
    oglBackends->glGetProgramiv = (PFNGLGETPROGRAMIVPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glGetProgramiv");
    oglBackends->glGetProgramInfoLog = (PFNGLGETPROGRAMINFOLOGPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glGetProgramInfoLog");
    oglBackends->glGetShaderInfoLog = (PFNGLGETSHADERINFOLOGPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glGetShaderInfoLog");
    oglBackends->glBlendFuncSeparatei = (PFNGLBLENDFUNCSEPARATEIPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glBlendFuncSeparatei");
    oglBackends->glBlendEquationSeparatei = (PFNGLBLENDEQUATIONSEPARATEIPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glBlendEquationSeparatei");
    oglBackends->glColorMaski = (PFNGLCOLORMASKIPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glColorMaski");
    oglBackends->glPolygonMode = (PFNGLPOLYGONMODEPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glPolygonMode");
    oglBackends->glNamedBufferStorage = (PFNGLNAMEDBUFFERSTORAGEPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glNamedBufferStorage");
    oglBackends->glNamedBufferData = (PFNGLNAMEDBUFFERDATAPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glNamedBufferData");
    oglBackends->glMapNamedBufferRange = (PFNGLMAPNAMEDBUFFERRANGEPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glMapNamedBufferRange");
    oglBackends->glUnmapNamedBuffer = (PFNGLUNMAPNAMEDBUFFERPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glUnmapNamedBuffer");
    oglBackends->glEnableVertexArrayAttrib = (PFNGLENABLEVERTEXARRAYATTRIBPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glEnableVertexArrayAttrib");
    oglBackends->glVertexArrayAttribBinding = (PFNGLVERTEXARRAYATTRIBBINDINGPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glVertexArrayAttribBinding");
    oglBackends->glVertexArrayAttribFormat = (PFNGLVERTEXARRAYATTRIBFORMATPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glVertexArrayAttribFormat");
    oglBackends->glVertexArrayAttribIFormat = (PFNGLVERTEXARRAYATTRIBIFORMATPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glVertexArrayAttribIFormat");
    oglBackends->glVertexArrayAttribLFormat = (PFNGLVERTEXARRAYATTRIBLFORMATPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glVertexArrayAttribLFormat");
    oglBackends->glVertexArrayVertexBuffer = (PFNGLVERTEXARRAYVERTEXBUFFERPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glVertexArrayVertexBuffer");
    oglBackends->glVertexArrayVertexBuffers = (PFNGLVERTEXARRAYVERTEXBUFFERSPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glVertexArrayVertexBuffers");
    oglBackends->glUseProgram = (PFNGLUSEPROGRAMPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glUseProgram");
    oglBackends->glBindBuffer = (PFNGLBINDBUFFERPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glBindBuffer");
    oglBackends->glBindVertexBuffers = (PFNGLBINDVERTEXBUFFERSPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glBindVertexBuffers");
    oglBackends->glBindVertexArray = (PFNGLBINDVERTEXARRAYPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glBindVertexArray");
    oglBackends->glBindFramebuffer = (PFNGLBINDFRAMEBUFFERPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glBindFramebuffer");
    oglBackends->glBindBufferRange = (PFNGLBINDBUFFERRANGEPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glBindBufferRange");
    oglBackends->glBindTextureUnit = (PFNGLBINDTEXTUREUNITPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glBindTextureUnit");
    oglBackends->glBlitFramebuffer = (PFNGLBLITFRAMEBUFFERPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glBlitFramebuffer");
    oglBackends->glClear = (PFNGLCLEARPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glClear");
    oglBackends->glClearColor = (PFNGLCLEARCOLORPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glClearColor");
    oglBackends->glClearNamedFramebufferiv = (PFNGLCLEARNAMEDFRAMEBUFFERIVPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glClearNamedFramebufferiv");
    oglBackends->glClearNamedFramebufferuiv = (PFNGLCLEARNAMEDFRAMEBUFFERUIVPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glClearNamedFramebufferuiv");
    oglBackends->glClearNamedFramebufferfv = (PFNGLCLEARNAMEDFRAMEBUFFERFVPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glClearNamedFramebufferfv");
    oglBackends->glClearNamedFramebufferfi = (PFNGLCLEARNAMEDFRAMEBUFFERFIPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glClearNamedFramebufferfi");
    oglBackends->glDrawArraysInstancedBaseInstance = (PFNGLDRAWARRAYSINSTANCEDBASEINSTANCEPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glDrawArraysInstancedBaseInstance");
    oglBackends->glDrawElementsInstancedBaseVertexBaseInstance = (PFNGLDRAWELEMENTSINSTANCEDBASEVERTEXBASEINSTANCEPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glDrawElementsInstancedBaseVertexBaseInstance");
    oglBackends->glDepthRange = (PFNGLDEPTHRANGEPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glDepthRange");
    oglBackends->glViewport = (PFNGLVIEWPORTPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glViewport");
    oglBackends->glScissor = (PFNGLSCISSORPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glScissor");
    oglBackends->glDepthMask = (PFNGLDEPTHMASKPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glDepthMask");
    oglBackends->glDepthFunc = (PFNGLDEPTHFUNCPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glDepthFunc");
    oglBackends->glCullFace = (PFNGLCULLFACEPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glCullFace");
    oglBackends->glFrontFace = (PFNGLFRONTFACEPROC)
        lvn_loadWglFuncAddress(wglLoader, oglBackends->handle, "glFrontFace");

    // bind function pointers
    oglBackends->ogllCreateSurface = lvnWglCreateSurface;
    oglBackends->ogllDestroySurface = lvnWglDestroySurface;
    oglBackends->ogllSurfaceResize = lvnWglSurfaceResize;
    oglBackends->ogllMakeCurrent = lvnWglMakeCurrent;
    oglBackends->ogllSwapBuffers = lvnWglSwapBuffers;
    oglBackends->ogllSwapInterval = lvnWglSwapInterval;

    // set default surface in opengl backend
    oglBackends->defaultSurface = (LvnSurface){
        .graphicsctx = oglBackends->graphicsctx,
        .surfaceData = &wglLoader->defaultSurface,
    };

    return Lvn_Result_Success;

fail_cleanup:
    lvnWglLoaderTerminate(oglBackends);
    return errResult;
}

void lvnWglLoaderTerminate(LvnOpenglBackends* oglBackends)
{
    LVN_ASSERT(oglBackends, "oglBackends cannot be null");

    if (!oglBackends->loaderHandle)
        return;

    LvnWglLoader* wglLoader = (LvnWglLoader*) oglBackends->loaderHandle;
    
    wglLoader->wglMakeCurrent(NULL, NULL);

    if (wglLoader->dummy.context)
        wglLoader->wglDeleteContext(wglLoader->dummy.context);
    if (wglLoader->dummy.dc && wglLoader->dummy.hwnd)
        ReleaseDC(wglLoader->dummy.hwnd, wglLoader->dummy.dc);
    if (wglLoader->dummy.hwnd)
        DestroyWindow(wglLoader->dummy.hwnd);

    if (wglLoader->defaultSurface.context)
        wglLoader->wglDeleteContext(wglLoader->defaultSurface.context);
    if (wglLoader->defaultSurface.dc)
        ReleaseDC(wglLoader->defaultSurface.hwnd, wglLoader->defaultSurface.dc);

    lvn_free(wglLoader);
    oglBackends->loaderHandle = NULL;
}

LvnResult lvnWglCreateSurface(const LvnOpenglBackends* oglBackends, LvnSurface* surface, const LvnSurfaceCreateInfo* createInfo)
{
    LVN_ASSERT(oglBackends && surface && createInfo, "oglBackends, surface, and createInfo cannot be null");

    const LvnWglLoader* wglLoader = (LvnWglLoader*) oglBackends->loaderHandle;

    LvnWglSurfaceData* surfaceData = NULL;
    LvnResult errResult = Lvn_Result_Failure;

    surfaceData = (LvnWglSurfaceData*) lvn_calloc(sizeof(LvnWglSurfaceData));
    if (!surfaceData)
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger,
                      "[wgl] failed to create wgl surface data when creating surface object at %p",
                      surface);
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    LvnResult result = lvn_wglCreateSurface(oglBackends->graphicsctx, wglLoader, surfaceData, createInfo->nwh, wglLoader->defaultSurface.context);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger, "[wgl] failed to create wgl surface data");
        errResult = result;
        goto fail_cleanup;
    }

    surface->surfaceData = surfaceData;

    return Lvn_Result_Success;

fail_cleanup:
    if (surfaceData)
    {
        if (surfaceData->context)
            wglLoader->wglDeleteContext(surfaceData->context);
        if (surfaceData->dc)
            ReleaseDC(surfaceData->hwnd, surfaceData->dc);
        lvn_free(surfaceData);
    }
    return errResult;
}

void lvnWglDestroySurface(const LvnOpenglBackends* oglBackends, LvnSurface* surface)
{
    LVN_ASSERT(oglBackends && surface, "oglBackends and surface cannot be null");

    const LvnWglLoader* wglLoader = (LvnWglLoader*) oglBackends->loaderHandle;
    LvnWglSurfaceData* surfaceData = (LvnWglSurfaceData*) surface->surfaceData;

    wglLoader->wglDeleteContext(surfaceData->context);
    ReleaseDC(surfaceData->hwnd, surfaceData->dc);
    lvn_free(surfaceData);
    surface->surfaceData = NULL;
}

void lvnWglSurfaceResize(const LvnOpenglBackends* oglBackends, const LvnSurface* surface, int width, int height)
{
    LVN_ASSERT(oglBackends && surface, "oglBackends and surface cannot be null");
}

void lvnWglMakeCurrent(const LvnOpenglBackends* oglBackends, const LvnSurface* surface)
{
    LVN_ASSERT(oglBackends, "oglBackends cannot be null");

    const LvnWglLoader* wglLoader = (LvnWglLoader*) oglBackends->loaderHandle;
    
    if (!surface)
    {
        wglLoader->wglMakeCurrent(NULL, NULL);
        return;
    }
    
    LvnWglSurfaceData* surfaceData = (LvnWglSurfaceData*) surface->surfaceData;
    if (!wglLoader->wglMakeCurrent(surfaceData->dc, surfaceData->context))
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger,
                      "[wgl] failed to make context current for surface %p",
                      surface);
    }
}

void lvnWglSwapBuffers(const LvnOpenglBackends* oglBackends, const LvnSurface* surface)
{
    LVN_ASSERT(oglBackends && surface, "oglBackends and surface cannot be null");

    const LvnWglLoader* wglLoader = (LvnWglLoader*) oglBackends->loaderHandle;
    LvnWglSurfaceData* surfaceData = (LvnWglSurfaceData*) surface->surfaceData;

    if (!wglLoader->SwapBuffers(surfaceData->dc))
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger,
                      "[wgl] failed to swap buffers for surface %p",
                      surface);
    }
}

void lvnWglSwapInterval(const LvnOpenglBackends* oglBackends, int interval)
{
    LVN_ASSERT(oglBackends, "oglBackends cannot be null");

    const LvnWglLoader* wglLoader = (LvnWglLoader*) oglBackends->loaderHandle;

    if (!wglLoader->wglSwapIntervalEXT)
        return;

    if (!wglLoader->wglSwapIntervalEXT(interval))
    {
        LVN_LOG_ERROR(oglBackends->graphicsctx->coreLogger, "[wgl] failed to set swap interval");
    }
}
