#include <levikno/levikno.h>
#include <levikno/lvn_graphics.h>

#define LVN_GMATH_WHITELIST_INCLUDES
#define LVN_GMATH_INCLUDE_GRAPHICS_ESSENTIAL
#define LVN_GMATH_IMPL
#include <levikno/lvn_gmath.h>

#include <vector>
#include <stdio.h>

#include <GLFW/glfw3.h>

#if defined(LVN_PLATFORM_LINUX)
    #define GLFW_EXPOSE_NATIVE_WAYLAND
    #define GLFW_EXPOSE_NATIVE_X11
#elif defined(LVN_PLATFORM_WINDOWS)
    #define GLFW_EXPOSE_NATIVE_WIN32
#endif
#include <GLFW/glfw3native.h>

struct WindowData
{
    bool framebufferResized;
    int width, height;
};

struct UniformData
{
    LvnMat4 matrix;
};

static float s_Vertices[] = {
    /*    pos (x,y,z)    |      UV   */
     0.5f, -0.5f, -0.5f,    1.0f, 0.0f,
    -0.5f, -0.5f, -0.5f,    0.0f, 0.0f,
     0.5f,  0.5f, -0.5f,    1.0f, 1.0f,
    -0.5f,  0.5f, -0.5f,    0.0f, 1.0f,
     0.5f,  0.5f, -0.5f,    1.0f, 1.0f,
    -0.5f, -0.5f, -0.5f,    0.0f, 0.0f,

    -0.5f, -0.5f,  0.5f,    0.0f, 0.0f,
     0.5f, -0.5f,  0.5f,    1.0f, 0.0f,
     0.5f,  0.5f,  0.5f,    1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,    1.0f, 1.0f,
    -0.5f,  0.5f,  0.5f,    0.0f, 1.0f,
    -0.5f, -0.5f,  0.5f,    0.0f, 0.0f,

    -0.5f,  0.5f,  0.5f,    1.0f, 0.0f,
    -0.5f,  0.5f, -0.5f,    1.0f, 1.0f,
    -0.5f, -0.5f, -0.5f,    0.0f, 1.0f,
    -0.5f, -0.5f, -0.5f,    0.0f, 1.0f,
    -0.5f, -0.5f,  0.5f,    0.0f, 0.0f,
    -0.5f,  0.5f,  0.5f,    1.0f, 0.0f,

     0.5f,  0.5f, -0.5f,    1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,    1.0f, 0.0f,
     0.5f, -0.5f, -0.5f,    0.0f, 1.0f,
     0.5f, -0.5f,  0.5f,    0.0f, 0.0f,
     0.5f, -0.5f, -0.5f,    0.0f, 1.0f,
     0.5f,  0.5f,  0.5f,    1.0f, 0.0f,

    -0.5f, -0.5f, -0.5f,    0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,    1.0f, 1.0f,
     0.5f, -0.5f,  0.5f,    1.0f, 0.0f,
     0.5f, -0.5f,  0.5f,    1.0f, 0.0f,
    -0.5f, -0.5f,  0.5f,    0.0f, 0.0f,
    -0.5f, -0.5f, -0.5f,    0.0f, 1.0f,

     0.5f,  0.5f, -0.5f,    1.0f, 1.0f,
    -0.5f,  0.5f, -0.5f,    0.0f, 1.0f,
     0.5f,  0.5f,  0.5f,    1.0f, 0.0f,
    -0.5f,  0.5f,  0.5f,    0.0f, 0.0f,
     0.5f,  0.5f,  0.5f,    1.0f, 0.0f,
    -0.5f,  0.5f, -0.5f,    0.0f, 1.0f
};

static uint32_t s_Indices[] = {
    0, 1, 2,
    0, 2, 3,
};

static void GLFWerrorCallback(int error, const char* descripion)
{
    printf("[glfw]: (%d): %s\n", error, descripion);
}

static size_t s_MemAllocCount = 0;

void* customMalloc(size_t size, void* userData)
{
    if (!size) { return NULL; }
    void* ptr = malloc(size);
    if (!ptr) { printf("alloc fail\n"); exit(-1); }
    s_MemAllocCount++;
    return ptr;
}

void customFree(void* ptr, void* userData)
{
    if (!ptr) { return; }
    s_MemAllocCount--;
    free(ptr);
}

void* customRealloc(void* ptr, size_t size, void* userData)
{
    if (!ptr) { return customMalloc(size, userData); }
    void* newptr = realloc(ptr, size);
    if (!newptr) { printf("realloc fail\n"); exit(-1); }
    return newptr;
}

void resizeSemaphores(const LvnGraphicsContext* graphicsctx,
                      LvnSwapchain* swapchain,
                      std::vector<LvnSemaphore*>& pSemaphores)
{
    for (uint32_t i = 0; i < pSemaphores.size(); i++)
        lvnDestroySemaphore(pSemaphores[i]);

    uint32_t imageCount = lvnSwapchainGetImageCount(swapchain);
    pSemaphores.resize(imageCount);
    for (uint32_t i = 0; i < imageCount; i++)
        lvnCreateSemaphore(graphicsctx, &pSemaphores[i]);
}

static void framebufferResizeCallback(GLFWwindow* window, int width, int height)
{
    WindowData* winData = (WindowData*) glfwGetWindowUserPointer(window);
    winData->framebufferResized = true;
    winData->width = width;
    winData->height = height;
}

int main(int argc, char** argv)
{
    lvnSetMemAllocCallbacks(customMalloc, customFree, customRealloc, NULL);

    LvnContextCreateInfo ctxCreateInfo{};
    ctxCreateInfo.logging.enableLogging = true;

    LvnContext* ctx;
    lvnCreateContext(&ctx, &ctxCreateInfo);

    GLFWwindow* window;

    /* Initialize the library */
    if (!glfwInit())
        return -1;

    glfwSetErrorCallback(GLFWerrorCallback);

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    window = glfwCreateWindow(800, 600, "Hello World", NULL, NULL);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    glfwSetWindowSizeLimits(window, 400, 300, GLFW_DONT_CARE, GLFW_DONT_CARE);

    WindowData winData = {0};
    glfwSetWindowUserPointer(window, &winData);

    glfwSetFramebufferSizeCallback(window, framebufferResizeCallback);

#if defined(LVN_PLATFORM_LINUX)
    // struct wl_display* nativeDisplay = glfwGetWaylandDisplay();
    // struct wl_surface* nativeWindow = glfwGetWaylandWindow(window);

    Display* nativeDisplay = glfwGetX11Display();
    Window nativeWindow = glfwGetX11Window(window);
#elif defined(LVN_PLATFORM_WINDOWS)
    HWND nativeWindow = glfwGetWin32Window(window);
    HINSTANCE nativeDisplay = (HINSTANCE)GetWindowLongPtr(nativeWindow, GWLP_HINSTANCE);
#endif

    LvnPlatformData pd{};
    pd.ndh = nativeDisplay;
    pd.nwh = (void*)nativeWindow;

    LvnGraphicsContextCreateInfo graphicsCreateInfo{};
    graphicsCreateInfo.graphicsapi = Lvn_GraphicsApi_Vulkan;
    graphicsCreateInfo.presentationModeFlags = Lvn_PresentationModeFlag_Headless | Lvn_PresentationModeFlag_Surface;
    graphicsCreateInfo.platformData = &pd;
    graphicsCreateInfo.enableGraphicsApiDebugLogging = true;

    LvnGraphicsContext* graphicsctx;
    lvnCreateGraphicsContext(ctx, &graphicsctx, &graphicsCreateInfo);

    const LvnSurface* surface = lvnGetSurface(graphicsctx);

    uint32_t formatCount;
    lvnSurfaceGetSupportedFormats(surface, &formatCount, NULL);

    LvnFormat* formats = (LvnFormat*) malloc(formatCount * sizeof(LvnFormat));
    lvnSurfaceGetSupportedFormats(surface, &formatCount, formats);

    LvnFormat selFormat = formats[0];
    for (uint32_t i = 0; i < formatCount; i++)
    {
        if (formats[i] == Lvn_Format_B8G8R8A8_SRGB)
        {
            selFormat = formats[i];
            printf("found surface format\n");
            break;
        }
    }

    free(formats);

    uint32_t presentModeCount;
    lvnSurfaceGetSupportedPresentModes(surface, &presentModeCount, NULL);

    LvnPresentMode* presentModes = (LvnPresentMode*) malloc(presentModeCount * sizeof(LvnPresentMode));
    lvnSurfaceGetSupportedPresentModes(surface, &presentModeCount, presentModes);

    LvnPresentMode selPresentMode = Lvn_PresentMode_FIFO;
    for (uint32_t i = 0; i < presentModeCount; i++)
    {
        if (presentModes[i] == Lvn_PresentMode_FIFO)
        {
            selPresentMode = presentModes[i];
            printf("found present mode\n");
        }
    }

    free(presentModes);

    // depth format
    LvnFormat depthFormats[] = { Lvn_Format_D24_UNORM_S8_UINT, Lvn_Format_D32_FLOAT_S8_UINT, Lvn_Format_D32_FLOAT, Lvn_Format_D16_UNORM, };
    LvnFormat supportedDepthFormat = lvnFindSupportedDepthFormats(graphicsctx, LVN_ARRAY_LEN(depthFormats), depthFormats);

    // swapchain
    LvnSwapchainCreateInfo swapchainCreateInfo{};
    swapchainCreateInfo.surface = surface;
    swapchainCreateInfo.width = 800;
    swapchainCreateInfo.height = 600;
    swapchainCreateInfo.surfaceFormat = selFormat;
    swapchainCreateInfo.depthFormat = supportedDepthFormat;
    swapchainCreateInfo.presentMode = selPresentMode;
    swapchainCreateInfo.minImageCount = 3;

    LvnSwapchain* swapchain;
    lvnCreateSwapchain(graphicsctx, &swapchain, &swapchainCreateInfo);

    uint32_t imageCount = lvnSwapchainGetImageCount(swapchain);
    LvnExtent2D extent = lvnSwapchainGetExtent(swapchain);

    LvnFile vertfile = lvnLoadFileSrc("res/shaders/vk.vert.glsl");
    LvnFile fragfile = lvnLoadFileSrc("res/shaders/vk.frag.glsl");

    LvnShaderCreateInfo vertShCreateInfo{};
    vertShCreateInfo.pCode = vertfile.data;
    vertShCreateInfo.codeSize = vertfile.size;
    vertShCreateInfo.stage = Lvn_ShaderStageFlag_Vertex;
    vertShCreateInfo.sourceType = Lvn_ShaderSource_SrcStr;
    vertShCreateInfo.entryPoint = "main";

    LvnShader* vertShader;
    lvnCreateShader(graphicsctx, &vertShader, &vertShCreateInfo);

    LvnShaderCreateInfo fragShCreateInfo{};
    fragShCreateInfo.pCode = fragfile.data;
    fragShCreateInfo.codeSize = fragfile.size;
    fragShCreateInfo.stage = Lvn_ShaderStageFlag_Fragment;
    fragShCreateInfo.sourceType = Lvn_ShaderSource_SrcStr;
    fragShCreateInfo.entryPoint = "main";

    LvnShader* fragShader;
    lvnCreateShader(graphicsctx, &fragShader, &fragShCreateInfo);

    // descriptor layout
    LvnDescriptorBinding descriptorBindings[] = {
        { 0, Lvn_DescriptorType_UniformBuffer, Lvn_ShaderStageFlag_Vertex },
        { 1, Lvn_DescriptorType_CombinedImageSampler, Lvn_ShaderStageFlag_Fragment },
    };

    LvnDescriptorLayoutCreateInfo descriptorLayoutCreateInfo{};
    descriptorLayoutCreateInfo.descriptorBindingCount = LVN_ARRAY_LEN(descriptorBindings);
    descriptorLayoutCreateInfo.pDescriptorBindings = descriptorBindings;

    LvnDescriptorLayout* descriptorLayout;
    lvnCreateDescriptorLayout(graphicsctx, &descriptorLayout, &descriptorLayoutCreateInfo);

    // descriptor pool
    LvnDescriptorPoolSize descriptorPoolSizes[] = {
        { Lvn_DescriptorType_UniformBuffer, 1, },
        { Lvn_DescriptorType_CombinedImageSampler, 1, },
    };

    LvnDescriptorPoolCreateInfo descriptorPoolCreateInfo{};
    descriptorPoolCreateInfo.poolSizeCount = LVN_ARRAY_LEN(descriptorPoolSizes);
    descriptorPoolCreateInfo.pPoolSizes = descriptorPoolSizes;
    descriptorPoolCreateInfo.maxSets = 1;

    LvnDescriptorPool* descriptorPool;
    lvnCreateDescriptorPool(graphicsctx, &descriptorPool, &descriptorPoolCreateInfo);

    // descriptor set
    LvnDescriptorSetAllocateInfo descriptorSetAllocInfo{};
    descriptorSetAllocInfo.descriptorPool = descriptorPool;
    descriptorSetAllocInfo.descriptorSetCount = 1;
    descriptorSetAllocInfo.pDescriptorLayouts = descriptorLayout;

    LvnDescriptorSet* descriptorSet;
    lvnAllocateDescriptorSets(graphicsctx, &descriptorSet, &descriptorSetAllocInfo);

    // pipeline
    LvnPipelineFixedFunctions pipelineFixedFuncs = lvnConfigPipelineFixedFunctionsInit();
    pipelineFixedFuncs.depthstencil.depthTestEnable = true;
    pipelineFixedFuncs.depthstencil.depthWriteEnable = true;
    pipelineFixedFuncs.depthstencil.depthOpCompare = Lvn_CompareOp_LessOrEqual;
    // pipelineFixedFuncs.rasterizer.cullMode = Lvn_CullFaceMode_Back;
    // pipelineFixedFuncs.rasterizer.frontFace = Lvn_CullFrontFace_CounterClockwise;

    LvnVertexAttribute attributes[] =
    {
        { 0, 0, Lvn_Format_R32G32B32_FLOAT, 0 },
        { 0, 2, Lvn_Format_R32G32_FLOAT, (3 * sizeof(float)) },
    };

    LvnVertexBindingDescription vertexBindingDescription{};
    vertexBindingDescription.binding = 0;
    vertexBindingDescription.stride = 5 * sizeof(float);

    LvnShader* shaderStages[] = {
        vertShader, fragShader,
    };

    LvnFormat colorAttachmentFormat = lvnSwapchainGetFormat(swapchain);

    LvnPipelineCreateInfo pipelineCreateInfo{};
    pipelineCreateInfo.pipelineFixedFunctions = &pipelineFixedFuncs;
    pipelineCreateInfo.pVertexAttributes = attributes;
    pipelineCreateInfo.vertexAttributeCount = LVN_ARRAY_LEN(attributes);
    pipelineCreateInfo.pVertexBindingDescriptions = &vertexBindingDescription;
    pipelineCreateInfo.vertexBindingDescriptionCount = 1;
    pipelineCreateInfo.pDescriptorLayouts = &descriptorLayout;
    pipelineCreateInfo.descriptorLayoutCount = 1;
    pipelineCreateInfo.pShaderStages = shaderStages;
    pipelineCreateInfo.stageCount = LVN_ARRAY_LEN(shaderStages);
    pipelineCreateInfo.colorAttachmentCount = 1;
    pipelineCreateInfo.pColorAttachmentFormats = &colorAttachmentFormat;
    pipelineCreateInfo.depthStencilAttachmentFormat = supportedDepthFormat;

    LvnPipeline* pipeline;
    lvnCreatePipeline(graphicsctx, &pipeline, &pipelineCreateInfo);

    lvnDestroyShader(vertShader);
    lvnDestroyShader(fragShader);
    lvnUnloadFile(&vertfile);
    lvnUnloadFile(&fragfile);

    LvnCommandBuffer* cmdBuff;
    lvnCreateCommandBuffer(graphicsctx, &cmdBuff);

    LvnFence* fence;
    lvnCreateFence(graphicsctx, &fence, true);

    LvnSemaphore* imageWaitSemaphore;
    lvnCreateSemaphore(graphicsctx, &imageWaitSemaphore);

    std::vector<LvnSemaphore*> renderFinishedSemaphores(imageCount);
    for (uint32_t i = 0; i < imageCount; i++)
        lvnCreateSemaphore(graphicsctx, &renderFinishedSemaphores[i]);

    // vertex buffer
    LvnBufferCreateInfo bufferCreateInfo{};
    bufferCreateInfo.type = Lvn_BufferTypeFlag_Vertex;
    bufferCreateInfo.usage = Lvn_BufferMemoryUsage_CpuToGpu;
    bufferCreateInfo.data = s_Vertices;
    bufferCreateInfo.size = sizeof(s_Vertices);

    LvnBuffer* vertexBuffer;
    lvnCreateBuffer(graphicsctx, &vertexBuffer, &bufferCreateInfo);

    // index buffer
    bufferCreateInfo.type = Lvn_BufferTypeFlag_Index;
    bufferCreateInfo.usage = Lvn_BufferMemoryUsage_CpuToGpu;
    bufferCreateInfo.data = s_Indices;
    bufferCreateInfo.size = sizeof(s_Indices);

    LvnBuffer* indexBuffer;
    lvnCreateBuffer(graphicsctx, &indexBuffer, &bufferCreateInfo);

    // uniform buffer
    bufferCreateInfo.type = Lvn_BufferTypeFlag_Uniform;
    bufferCreateInfo.usage = Lvn_BufferMemoryUsage_CpuToGpu;
    bufferCreateInfo.size = sizeof(UniformData);
    bufferCreateInfo.data = NULL;

    LvnBuffer* uniformBuffer;
    lvnCreateBuffer(graphicsctx, &uniformBuffer, &bufferCreateInfo);

    LvnSamplerCreateInfo samplerCreateInfo{};
    samplerCreateInfo.magFilter = Lvn_TextureFilter_Nearest;
    samplerCreateInfo.minFilter = Lvn_TextureFilter_Nearest;
    samplerCreateInfo.wrapR = Lvn_TextureMode_Repeat;
    samplerCreateInfo.wrapS = Lvn_TextureMode_Repeat;
    samplerCreateInfo.wrapT = Lvn_TextureMode_Repeat;

    LvnSampler* sampler;
    lvnCreateSampler(graphicsctx, &sampler, &samplerCreateInfo);

    LvnLoadImageInfo loadImageInfo{};
    loadImageInfo.filepath = "res/images/debug.png";
    loadImageInfo.forceChannels = 4;
    loadImageInfo.flipVertically = true;

    LvnImage image = lvnLoadImage(&loadImageInfo);

    LvnTextureCreateInfo textureCreateInfo{};
    textureCreateInfo.format = Lvn_Format_R8G8B8A8_SRGB;
    textureCreateInfo.samples = Lvn_SampleCountFlag_1_Bit;
    textureCreateInfo.image = image.data;
    textureCreateInfo.width = image.width;
    textureCreateInfo.height = image.height;

    LvnTexture* texture;
    lvnCreateTexture(graphicsctx, &texture, &textureCreateInfo);

    LvnResult result;
    uint32_t imageIndex = 0;
    int fps = 0;
    double prevTime = 0.0;

    LvnDescriptorBufferInfo descriptorBufferInfo{};
    descriptorBufferInfo.buffer = uniformBuffer;
    descriptorBufferInfo.range = sizeof(UniformData);
    descriptorBufferInfo.offset = 0;

    LvnDescriptorImageInfo descriptorImageInfo{};
    descriptorImageInfo.texture = texture;
    descriptorImageInfo.sampler = sampler;

    LvnDescriptorSetWriteInfo descriptorWriteInfos[] = {
        {
            Lvn_DescriptorType_UniformBuffer,
            0,
            descriptorSet,
            &descriptorBufferInfo,
            NULL,
        },
        {
            Lvn_DescriptorType_CombinedImageSampler,
            1,
            descriptorSet,
            NULL,
            &descriptorImageInfo,
        },
    };

    lvnUpdateDescriptorSets(graphicsctx, LVN_ARRAY_LEN(descriptorWriteInfos), descriptorWriteInfos, 0, NULL);

    UniformData uboData{};
    lvn_mat4_identity(uboData.matrix);

    while (!glfwWindowShouldClose(window))
    {
        double currTime = glfwGetTime();
        double delta = currTime - prevTime;
        fps++;
        if (delta >= 1.0)
        {
            printf("fps: %d\n", fps);
            prevTime = currTime;
            fps = 0;
        }

        int width, height;
        glfwGetWindowSize(window, &width, &height);

        float aspect = (float)width / height;

        // uniform buffer
        LvnMat4 proj;
        lvn_perspectiveRHZO(proj, lvn_rad(60.0f), aspect, 0.01f, 1000.0f);
        proj[1][1] *= -1;

        LvnVec3 eye = {0.0f, 2.0f, 2.0f};
        LvnVec3 center = {0.0f, 0.0f, 0.0f};
        LvnVec3 up = {0.0f, 1.0f, 0.0f};
        LvnMat4 view;
        lvn_lookAtRH(view, eye, center, up);

        LvnMat4 model;
        lvn_mat4_identity(model);

        LvnVec3 t = {1.0f * (float)sin(currTime), 0.0f, 0.0f};
        lvn_translate(model, t);

        LvnVec3 r = {0.0f, 1.0f, 0.0f};
        lvn_rotate(model, lvn_rad((float)currTime * 20), r);

        LvnVec3 s = {1.0f * (float)sin(currTime * 2.0f), 1.0f, 1.0f};
        lvn_scale(model, s);

        LvnMat4 camera;
        LvnMat4* mpv[] = { &proj, &view, &model };
        lvn_mat4_mulN(mpv, LVN_ARRAY_LEN(mpv), camera);

        lvn_mat4_copy(camera, uboData.matrix);
        lvnBufferUpdate(uniformBuffer, &uboData, sizeof(UniformData), 0);

        lvnFenceWait(fence, UINT64_MAX);
        lvnFenceReset(fence);

        result = lvnSwapchainAcquireNextImage(swapchain, imageWaitSemaphore, NULL, &imageIndex);

        if (result == Lvn_Result_OutOfDate)
        {
            int width, height;
            glfwGetFramebufferSize(window, &width, &height);
            lvnSwapchainResize(swapchain, width, height);
            extent = lvnSwapchainGetExtent(swapchain);
            resizeSemaphores(graphicsctx, swapchain, renderFinishedSemaphores);
            imageCount = lvnSwapchainGetImageCount(swapchain);
            continue;
        }
        else if (result != Lvn_Result_Success)
        {
            fprintf(stderr, "failed to get image\n");
            continue;
        }

        lvnBeginCommandBuffer(cmdBuff);

        LvnColorAttachmentInfo colorAttachmentInfo{};
        colorAttachmentInfo.image = lvnSwapchainGetImage(swapchain, imageIndex);
        colorAttachmentInfo.loadOp = Lvn_AttachmentLoadOp_Clear;
        colorAttachmentInfo.storeOp = Lvn_AttachmentStoreOp_Store;
        colorAttachmentInfo.clearValue = {{ 0.0f, 0.1f, 0.2f, 1.0f }};

        LvnDepthStencilAttachmentInfo depthAttachmentInfo{};
        depthAttachmentInfo.image = lvnSwapchainGetDepthImage(swapchain, imageIndex);
        depthAttachmentInfo.depthLoadOp = Lvn_AttachmentLoadOp_Clear;
        depthAttachmentInfo.depthStoreOp = Lvn_AttachmentStoreOp_Store;
        depthAttachmentInfo.clearValue = {1.0f, 0};

        LvnRenderArea renderArea{};
        renderArea.extent = extent;
        renderArea.offset = { 0, 0 };

        LvnRenderingInfo renderInfo{};
        renderInfo.renderArea = renderArea;
        renderInfo.colorAttachmentCount = 1;
        renderInfo.pColorAttachments = &colorAttachmentInfo;
        renderInfo.depthStencilAttachment = &depthAttachmentInfo;

        lvnCmdBeginRendering(cmdBuff, &renderInfo);

        lvnCmdBindPipeline(cmdBuff, pipeline);

        LvnViewport viewport{};
        viewport.width = (float)extent.width;
        viewport.height = (float)extent.height;
        viewport.x = 0;
        viewport.y = 0;
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;

        lvnCmdSetViewport(cmdBuff, &viewport);
        lvnCmdSetScissor(cmdBuff, &renderArea);

        uint64_t offsets[] = {0};
        lvnCmdBindVertexBuffer(cmdBuff, 0, 1, &vertexBuffer, offsets);
        lvnCmdBindIndexBuffer(cmdBuff, indexBuffer, 0);

        lvnCmdBindDescriptorSets(cmdBuff, pipeline, 0, 1, &descriptorSet, 0, NULL);

        lvnCmdDraw(cmdBuff, LVN_ARRAY_LEN(s_Vertices), 1, 0, 0);

        lvnCmdEndRendering(cmdBuff);
        lvnEndCommandBuffer(cmdBuff);

        LvnSubmitInfo submitInfo{};
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = &imageWaitSemaphore;
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = &renderFinishedSemaphores[imageIndex];
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &cmdBuff;

        lvnRenderSubmit(graphicsctx, &submitInfo, 1, fence);

        LvnPresentInfo presentInfo{};
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = &renderFinishedSemaphores[imageIndex];
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = &swapchain;
        presentInfo.pImageIndices = &imageIndex;

        result = lvnRenderPresent(graphicsctx, &presentInfo);

        if (result == Lvn_Result_OutOfDate || winData.framebufferResized)
        {
            int width, height;
            glfwGetFramebufferSize(window, &width, &height);
            lvnSwapchainResize(swapchain, width, height);
            extent = lvnSwapchainGetExtent(swapchain);
            resizeSemaphores(graphicsctx, swapchain, renderFinishedSemaphores);
            imageCount = lvnSwapchainGetImageCount(swapchain);
            winData.framebufferResized = false;
        }
        glfwPollEvents();
    }

    lvnUnloadImage(&image);

    lvnDestroyDescriptorPool(descriptorPool);
    lvnDestroyDescriptorLayout(descriptorLayout);
    lvnDestroyCommandBuffer(cmdBuff);
    lvnDestroyTexture(texture);
    lvnDestroySampler(sampler);
    lvnDestroyBuffer(vertexBuffer);
    lvnDestroyBuffer(indexBuffer);
    lvnDestroyBuffer(uniformBuffer);
    lvnDestroyFence(fence);
    lvnDestroySemaphore(imageWaitSemaphore);
    lvnDestroyPipeline(pipeline);
    for (uint32_t i = 0; i < imageCount; i++)
        lvnDestroySemaphore(renderFinishedSemaphores[i]);

    lvnDestroySwapchain(swapchain);
    lvnDestroyGraphicsContext(graphicsctx);

    lvnDestroyContext(ctx);

    glfwDestroyWindow(window);
    glfwTerminate();

    printf("s_MemAllocCount: %zu\n", s_MemAllocCount);
}
