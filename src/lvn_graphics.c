#include "lvn_graphics_internal.h"

#include <string.h>

#ifdef LVN_INCLUDE_OPENGL
    #include "lvn_impl_ogl.h"
#endif
#ifdef LVN_INCLUDE_VULKAN
    #include "lvn_impl_vk.h"
#endif


#ifdef LVN_INCLUDE_GLSLANG

#include <glslang/Include/glslang_c_interface.h>

#if defined(LVN_PLATFORM_LINUX)
    static const char* s_LvnGlslangLibNames[] = { "libglslang.so.16", "libglslang.so" };
#elif defined(LVN_PLATFORM_WINDOWS)
    static const char* s_LvnGlslangLibNames[] = { "glslang.dll" };
#elif defined(LVN_PLATFORM_MACOS)
    static const char* s_LvnGlslangLibNames[] = { "libglslang.dylib", "libglslang.16.dylib" };
#endif

typedef int (*PFN_glslang_initialize_process)(void);
typedef void (*PFN_glslang_finalize_process)(void);
typedef glslang_shader_t* (*PFN_glslang_shader_create)(const glslang_input_t* input);
typedef void (*PFN_glslang_shader_delete)(glslang_shader_t* shader);
typedef void (*PFN_glslang_shader_set_preamble)(glslang_shader_t* shader, const char* s);
typedef void (*PFN_glslang_shader_shift_binding)(glslang_shader_t* shader, glslang_resource_type_t res, unsigned int base);
typedef void (*PFN_glslang_shader_shift_binding_for_set)(glslang_shader_t* shader, glslang_resource_type_t res, unsigned int base, unsigned int set);
typedef void (*PFN_glslang_shader_set_options)(glslang_shader_t* shader, int options);
typedef void (*PFN_glslang_shader_set_glsl_version)(glslang_shader_t* shader, int version);
typedef int (*PFN_glslang_shader_preprocess)(glslang_shader_t* shader, const glslang_input_t* input);
typedef int (*PFN_glslang_shader_parse)(glslang_shader_t* shader, const glslang_input_t* input);
typedef const char* (*PFN_glslang_shader_get_preprocessed_code)(glslang_shader_t* shader);
typedef const char* (*PFN_glslang_shader_get_info_log)(glslang_shader_t* shader);
typedef const char* (*PFN_glslang_shader_get_info_debug_log)(glslang_shader_t* shader);
typedef glslang_program_t* (*PFN_glslang_program_create)(void);
typedef void (*PFN_glslang_program_delete)(glslang_program_t* program);
typedef void (*PFN_glslang_program_add_shader)(glslang_program_t* program, glslang_shader_t* shader);
typedef int (*PFN_glslang_program_link)(glslang_program_t* program, int messages);
typedef void (*PFN_glslang_program_add_source_text)(glslang_program_t* program, glslang_stage_t stage, const char* text, size_t len);
typedef void (*PFN_glslang_program_set_source_file)(glslang_program_t* program, glslang_stage_t stage, const char* file);
typedef int (*PFN_glslang_program_map_io)(glslang_program_t* program);
typedef void (*PFN_glslang_program_SPIRV_generate)(glslang_program_t* program, glslang_stage_t stage);
typedef void (*PFN_glslang_program_SPIRV_generate_with_options)(glslang_program_t* program, glslang_stage_t stage, glslang_spv_options_t* spv_options);
typedef size_t (*PFN_glslang_program_SPIRV_get_size)(glslang_program_t* program);
typedef void (*PFN_glslang_program_SPIRV_get)(glslang_program_t* program, unsigned int*);
typedef unsigned int* (*PFN_glslang_program_SPIRV_get_ptr)(glslang_program_t* program);
typedef const char* (*PFN_glslang_program_SPIRV_get_messages)(glslang_program_t* program);
typedef const char* (*PFN_glslang_program_get_info_log)(glslang_program_t* program);
typedef const char* (*PFN_glslang_program_get_info_debug_log)(glslang_program_t* program);

typedef struct LvnGlslangBackend
{
    void* handle;
    PFN_glslang_initialize_process glslang_initialize_process;
    PFN_glslang_finalize_process glslang_finalize_process;
    PFN_glslang_shader_create glslang_shader_create;
    PFN_glslang_shader_delete glslang_shader_delete;
    PFN_glslang_shader_set_preamble glslang_shader_set_preamble;
    PFN_glslang_shader_shift_binding glslang_shader_shift_binding;
    PFN_glslang_shader_shift_binding_for_set glslang_shader_shift_binding_for_set;
    PFN_glslang_shader_set_options glslang_shader_set_options;
    PFN_glslang_shader_set_glsl_version glslang_shader_set_glsl_version;
    PFN_glslang_shader_preprocess glslang_shader_preprocess;
    PFN_glslang_shader_parse glslang_shader_parse;
    PFN_glslang_shader_get_preprocessed_code glslang_shader_get_preprocessed_code;
    PFN_glslang_shader_get_info_log glslang_shader_get_info_log;
    PFN_glslang_shader_get_info_debug_log glslang_shader_get_info_debug_log;
    PFN_glslang_program_create glslang_program_create;
    PFN_glslang_program_delete glslang_program_delete;
    PFN_glslang_program_add_shader glslang_program_add_shader;
    PFN_glslang_program_link glslang_program_link;
    PFN_glslang_program_add_source_text glslang_program_add_source_text;
    PFN_glslang_program_set_source_file glslang_program_set_source_file;
    PFN_glslang_program_map_io glslang_program_map_io;
    PFN_glslang_program_SPIRV_generate glslang_program_SPIRV_generate;
    PFN_glslang_program_SPIRV_generate_with_options glslang_program_SPIRV_generate_with_options;
    PFN_glslang_program_SPIRV_get_size glslang_program_SPIRV_get_size;
    PFN_glslang_program_SPIRV_get glslang_program_SPIRV_get;
    PFN_glslang_program_SPIRV_get_ptr glslang_program_SPIRV_get_ptr;
    PFN_glslang_program_SPIRV_get_messages glslang_program_SPIRV_get_messages;
    PFN_glslang_program_get_info_log glslang_program_get_info_log;
    PFN_glslang_program_get_info_debug_log glslang_program_get_info_debug_log;
} LvnGlslangBackend;

static LvnResult lvn_loadGlslangLibrary(LvnGraphicsContext* graphicsctx);
static void      lvn_unloadGlslangLibrary(LvnGraphicsContext* graphicsctx);
static LvnResult lvn_compileShaderToSPIRV_glslang(const LvnGraphicsContext* graphicsctx, const LvnSPIRVCompileInfo* compileInfo, LvnSPIRVData* spirvData);

static LvnResult lvn_loadGlslangLibrary(LvnGraphicsContext* graphicsctx)
{
    LVN_ASSERT(graphicsctx, "graphicsctx cannot be null");

    LvnGlslangBackend* glslangBackend = NULL;
    LvnResult errResult = Lvn_Result_Failure;

    glslangBackend = (LvnGlslangBackend*) lvn_calloc(sizeof(LvnGlslangBackend));
    if (!glslangBackend)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger, "[glslang] failed to allocate memory for glslang backend");
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    graphicsctx->implGlslangBackend = glslangBackend;

    // load glslang library
    for (uint32_t i = 0; i < LVN_ARRAY_LEN(s_LvnGlslangLibNames); i++)
    {
        glslangBackend->handle = lvn_platformLoadModule(s_LvnGlslangLibNames[i]);
        if (glslangBackend->handle)
            break;
    }

    if (!glslangBackend->handle)
    {
        errResult = Lvn_Result_Unsupported;
        goto fail_cleanup;
    }

    // load glslang function symbols
    glslangBackend->glslang_initialize_process = (PFN_glslang_initialize_process)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_initialize_process");
    glslangBackend->glslang_finalize_process = (PFN_glslang_finalize_process)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_finalize_process");
    glslangBackend->glslang_shader_create = (PFN_glslang_shader_create)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_shader_create");
    glslangBackend->glslang_shader_delete = (PFN_glslang_shader_delete)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_shader_delete");
    glslangBackend->glslang_shader_set_preamble = (PFN_glslang_shader_set_preamble)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_shader_set_preamble");
    glslangBackend->glslang_shader_shift_binding = (PFN_glslang_shader_shift_binding)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_shader_shift_binding");
    glslangBackend->glslang_shader_shift_binding_for_set = (PFN_glslang_shader_shift_binding_for_set)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_shader_shift_binding_for_set");
    glslangBackend->glslang_shader_set_options = (PFN_glslang_shader_set_options)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_shader_set_options");
    glslangBackend->glslang_shader_set_glsl_version = (PFN_glslang_shader_set_glsl_version)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_shader_set_glsl_version");
    glslangBackend->glslang_shader_preprocess = (PFN_glslang_shader_preprocess)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_shader_preprocess");
    glslangBackend->glslang_shader_parse = (PFN_glslang_shader_parse)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_shader_parse");
    glslangBackend->glslang_shader_get_preprocessed_code = (PFN_glslang_shader_get_preprocessed_code)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_shader_get_preprocessed_code");
    glslangBackend->glslang_shader_get_info_log = (PFN_glslang_shader_get_info_log)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_shader_get_info_log");
    glslangBackend->glslang_shader_get_info_debug_log = (PFN_glslang_shader_get_info_debug_log)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_shader_get_info_debug_log");
    glslangBackend->glslang_program_create = (PFN_glslang_program_create)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_program_create");
    glslangBackend->glslang_program_delete = (PFN_glslang_program_delete)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_program_delete");
    glslangBackend->glslang_program_add_shader = (PFN_glslang_program_add_shader)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_program_add_shader");
    glslangBackend->glslang_program_link = (PFN_glslang_program_link)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_program_link");
    glslangBackend->glslang_program_add_source_text = (PFN_glslang_program_add_source_text)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_program_add_source_text");
    glslangBackend->glslang_program_set_source_file = (PFN_glslang_program_set_source_file)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_program_set_source_file");
    glslangBackend->glslang_program_map_io = (PFN_glslang_program_map_io)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_program_map_io");
    glslangBackend->glslang_program_SPIRV_generate = (PFN_glslang_program_SPIRV_generate)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_program_SPIRV_generate");
    glslangBackend->glslang_program_SPIRV_generate_with_options = (PFN_glslang_program_SPIRV_generate_with_options)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_program_SPIRV_generate_with_options");
    glslangBackend->glslang_program_SPIRV_get_size = (PFN_glslang_program_SPIRV_get_size)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_program_SPIRV_get_size");
    glslangBackend->glslang_program_SPIRV_get = (PFN_glslang_program_SPIRV_get)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_program_SPIRV_get");
    glslangBackend->glslang_program_SPIRV_get_ptr = (PFN_glslang_program_SPIRV_get_ptr)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_program_SPIRV_get_ptr");
    glslangBackend->glslang_program_SPIRV_get_messages = (PFN_glslang_program_SPIRV_get_messages)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_program_SPIRV_get_messages");
    glslangBackend->glslang_program_get_info_log = (PFN_glslang_program_get_info_log)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_program_get_info_log");
    glslangBackend->glslang_program_get_info_debug_log = (PFN_glslang_program_get_info_debug_log)
        lvn_platformGetModuleSymbol(glslangBackend->handle, "glslang_program_get_info_debug_log");

    if (!glslangBackend->glslang_initialize_process ||
        !glslangBackend->glslang_finalize_process ||
        !glslangBackend->glslang_shader_create ||
        !glslangBackend->glslang_shader_delete ||
        !glslangBackend->glslang_shader_set_preamble ||
        !glslangBackend->glslang_shader_shift_binding ||
        !glslangBackend->glslang_shader_shift_binding_for_set ||
        !glslangBackend->glslang_shader_set_options ||
        !glslangBackend->glslang_shader_set_glsl_version ||
        !glslangBackend->glslang_shader_preprocess ||
        !glslangBackend->glslang_shader_parse ||
        !glslangBackend->glslang_shader_get_preprocessed_code ||
        !glslangBackend->glslang_shader_get_info_log ||
        !glslangBackend->glslang_shader_get_info_debug_log ||
        !glslangBackend->glslang_program_create ||
        !glslangBackend->glslang_program_delete ||
        !glslangBackend->glslang_program_add_shader ||
        !glslangBackend->glslang_program_link ||
        !glslangBackend->glslang_program_add_source_text ||
        !glslangBackend->glslang_program_set_source_file ||
        !glslangBackend->glslang_program_map_io ||
        !glslangBackend->glslang_program_SPIRV_generate ||
        !glslangBackend->glslang_program_SPIRV_generate_with_options ||
        !glslangBackend->glslang_program_SPIRV_get_size ||
        !glslangBackend->glslang_program_SPIRV_get ||
        !glslangBackend->glslang_program_SPIRV_get_ptr ||
        !glslangBackend->glslang_program_SPIRV_get_messages ||
        !glslangBackend->glslang_program_get_info_log ||
        !glslangBackend->glslang_program_get_info_debug_log)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger, "[glslang] failed to load glslang function symbols");
        goto fail_cleanup;
    }

    return Lvn_Result_Success;

fail_cleanup:
    if (glslangBackend)
    {
        if (glslangBackend->handle) { lvn_platformFreeModule(glslangBackend->handle); }
        lvn_free(glslangBackend);
    }
    return errResult;
}

static void lvn_unloadGlslangLibrary(LvnGraphicsContext* graphicsctx)
{
    LVN_ASSERT(graphicsctx, "graphicsctx cannot be null");

    LvnGlslangBackend* glslangBackend = (LvnGlslangBackend*) graphicsctx->implGlslangBackend;

    if (glslangBackend->handle) { lvn_platformFreeModule(glslangBackend->handle); }
    lvn_free(glslangBackend);

    graphicsctx->implGlslangBackend = NULL;
}

static LvnResult lvn_compileShaderToSPIRV_glslang(const LvnGraphicsContext* graphicsctx, const LvnSPIRVCompileInfo* compileInfo, LvnSPIRVData* spirvData)
{
    LVN_ASSERT(graphicsctx && compileInfo && spirvData, "graphicsctx, compileInfo, and spirvData cannot be null");

    glslang_shader_t* shader = NULL;
    glslang_program_t* program = NULL;
    LvnResult errResult = Lvn_Result_Failure;

    const LvnGlslangBackend* glslangBackend = (const LvnGlslangBackend*) graphicsctx->implGlslangBackend;
    if (!glslangBackend)
    {
        errResult = Lvn_Result_Unsupported;
        goto fail_cleanup;
    }

    glslangBackend->glslang_initialize_process();

    glslang_resource_t defaultResources =
    {
        .max_lights =                                         32,
        .max_clip_planes =                                    6,
        .max_texture_units =                                  32,
        .max_texture_coords =                                 32,
        .max_vertex_attribs =                                 64,
        .max_vertex_uniform_components =                      4096,
        .max_varying_floats =                                 64,
        .max_vertex_texture_image_units =                     32,
        .max_combined_texture_image_units =                   80,
        .max_texture_image_units =                            32,
        .max_fragment_uniform_components =                    4096,
        .max_draw_buffers =                                   32,
        .max_vertex_uniform_vectors =                         128,
        .max_varying_vectors =                                8,
        .max_fragment_uniform_vectors =                       16,
        .max_vertex_output_vectors =                          16,
        .max_fragment_input_vectors =                         15,
        .min_program_texel_offset =                           -8,
        .max_program_texel_offset =                           7,
        .max_clip_distances =                                 8,
        .max_compute_work_group_count_x =                     65535,
        .max_compute_work_group_count_y =                     65535,
        .max_compute_work_group_count_z =                     65535,
        .max_compute_work_group_size_x =                      1024,
        .max_compute_work_group_size_y =                      1024,
        .max_compute_work_group_size_z =                      64,
        .max_compute_uniform_components =                     1024,
        .max_compute_texture_image_units =                    16,
        .max_compute_image_uniforms =                         8,
        .max_compute_atomic_counters =                        8,
        .max_compute_atomic_counter_buffers =                 1,
        .max_varying_components =                             60,
        .max_vertex_output_components =                       64,
        .max_geometry_input_components =                      64,
        .max_geometry_output_components =                     128,
        .max_fragment_input_components =                      128,
        .max_image_units =                                    8,
        .max_combined_image_units_and_fragment_outputs =      8,
        .max_combined_shader_output_resources =               8,
        .max_image_samples =                                  0,
        .max_vertex_image_uniforms =                          0,
        .max_tess_control_image_uniforms =                    0,
        .max_tess_evaluation_image_uniforms =                 0,
        .max_geometry_image_uniforms =                        0,
        .max_fragment_image_uniforms =                        8,
        .max_combined_image_uniforms =                        8,
        .max_geometry_texture_image_units =                   16,
        .max_geometry_output_vertices =                       256,
        .max_geometry_total_output_components =               1024,
        .max_geometry_uniform_components =                    1024,
        .max_geometry_varying_components =                    64,
        .max_tess_control_input_components =                  128,
        .max_tess_control_output_components =                 128,
        .max_tess_control_texture_image_units =               16,
        .max_tess_control_uniform_components =                1024,
        .max_tess_control_total_output_components =           4096,
        .max_tess_evaluation_input_components =               128,
        .max_tess_evaluation_output_components =              128,
        .max_tess_evaluation_texture_image_units =            16,
        .max_tess_evaluation_uniform_components =             1024,
        .max_tess_patch_components =                          120,
        .max_patch_vertices =                                 32,
        .max_tess_gen_level =                                 64,
        .max_viewports =                                      16,
        .max_vertex_atomic_counters =                         0,
        .max_tess_control_atomic_counters =                   0,
        .max_tess_evaluation_atomic_counters =                0,
        .max_geometry_atomic_counters =                       0,
        .max_fragment_atomic_counters =                       8,
        .max_combined_atomic_counters =                       8,
        .max_atomic_counter_bindings =                        1,
        .max_vertex_atomic_counter_buffers =                  0,
        .max_tess_control_atomic_counter_buffers =            0,
        .max_tess_evaluation_atomic_counter_buffers =         0,
        .max_geometry_atomic_counter_buffers =                0,
        .max_fragment_atomic_counter_buffers =                1,
        .max_combined_atomic_counter_buffers =                1,
        .max_atomic_counter_buffer_size =                     16384,
        .max_transform_feedback_buffers =                     4,
        .max_transform_feedback_interleaved_components =      64,
        .max_cull_distances =                                 8,
        .max_combined_clip_and_cull_distances =               8,
        .max_samples =                                        4,
        .max_mesh_output_vertices_nv =                        256,
        .max_mesh_output_primitives_nv =                      512,
        .max_mesh_work_group_size_x_nv =                      32,
        .max_mesh_work_group_size_y_nv =                      1,
        .max_mesh_work_group_size_z_nv =                      1,
        .max_task_work_group_size_x_nv =                      32,
        .max_task_work_group_size_y_nv =                      1,
        .max_task_work_group_size_z_nv =                      1,
        .max_mesh_view_count_nv =                             4,
        .max_mesh_output_vertices_ext =                       256,
        .max_mesh_output_primitives_ext =                     256,
        .max_mesh_work_group_size_x_ext =                     128,
        .max_mesh_work_group_size_y_ext =                     128,
        .max_mesh_work_group_size_z_ext =                     128,
        .max_task_work_group_size_x_ext =                     128,
        .max_task_work_group_size_y_ext =                     128,
        .max_task_work_group_size_z_ext =                     128,
        .max_mesh_view_count_ext =                            4,
        .maxDualSourceDrawBuffersEXT =                        1,

        .limits =
        {
            .non_inductive_for_loops =                        1,
            .while_loops =                                    1,
            .do_while_loops =                                 1,
            .general_uniform_indexing =                       1, /* defualt: 0 */
            .general_attribute_matrix_vector_indexing =       1,
            .general_varying_indexing =                       1,
            .general_sampler_indexing =                       1,
            .general_variable_indexing =                      1,
            .general_constant_matrix_vector_indexing =        1,
        }
    };

    glslang_stage_t stage;
    switch (compileInfo->stage)
    {
        case Lvn_ShaderStageFlag_Vertex: { stage = GLSLANG_STAGE_VERTEX; break; }
        case Lvn_ShaderStageFlag_Fragment: { stage = GLSLANG_STAGE_FRAGMENT; break; }
        default: { goto fail_cleanup; }
    }

    const glslang_input_t input =
    {
        .language =                              GLSLANG_SOURCE_GLSL,
        .stage =                                 stage,
        .client =                                GLSLANG_CLIENT_VULKAN,
        .client_version =                        GLSLANG_TARGET_VULKAN_1_2,
        .target_language =                       GLSLANG_TARGET_SPV,
        .target_language_version =               GLSLANG_TARGET_SPV_1_5,
        .code =                                  compileInfo->shaderSource,
        .default_version =                       100,
        .default_profile =                       GLSLANG_NO_PROFILE,
        .force_default_version_and_profile =     false,
        .forward_compatible =                    false,
        .messages =                              GLSLANG_MSG_DEFAULT_BIT,
        .resource =                              &defaultResources,
    };

    shader = glslangBackend->glslang_shader_create(&input);
    if (!shader)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger, "[glslang] failed to create glslang shader from shader:\n%s", input.code);
        goto fail_cleanup;
    }

    if (!glslangBackend->glslang_shader_preprocess(shader, &input))
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger, "[glslang] GLSL preprocessing failed when compiling from shader source:\n%s\ninfo: %s\ndebug: %s",
                      input.code,
                      glslangBackend->glslang_shader_get_info_log(shader),
                      glslangBackend->glslang_shader_get_info_debug_log(shader));
        goto fail_cleanup;
    }

    if (!glslangBackend->glslang_shader_parse(shader, &input))
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger, "[glslang] GLSL parsing failed when compiling from shader source:\n%s\ninfo: %s\ndebug: %s\npreprocessed code: %s",
                      input.code,
                      glslangBackend->glslang_shader_get_info_log(shader),
                      glslangBackend->glslang_shader_get_info_debug_log(shader),
                      glslangBackend->glslang_shader_get_preprocessed_code(shader));
        goto fail_cleanup;
    }

    program = glslangBackend->glslang_program_create();
    glslangBackend->glslang_program_add_shader(program, shader);

    if (!glslangBackend->glslang_program_link(program, GLSLANG_MSG_SPV_RULES_BIT | GLSLANG_MSG_VULKAN_RULES_BIT))
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger, "[glslang] GLSL linking failed when compiling from shader source:\n%s\ninfo: %s\ndebug: %s",
                      input.code,
                      glslangBackend->glslang_shader_get_info_log(shader),
                      glslangBackend->glslang_shader_get_info_debug_log(shader));
        goto fail_cleanup;
    }

    glslangBackend->glslang_program_SPIRV_generate(program, stage);

    // convert size from uint32_t to uint8_t (4 bytes)
    spirvData->size = sizeof(uint32_t) * glslangBackend->glslang_program_SPIRV_get_size(program);
    spirvData->data = lvn_calloc(spirvData->size);
    if (!spirvData->data)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger, "[glslang] failed to allocate memory for shader binary data, spirvData->data");
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    glslangBackend->glslang_program_SPIRV_get(program, (uint32_t*)spirvData->data);

    const char* spirv_messages = glslangBackend->glslang_program_SPIRV_get_messages(program);
    if (spirv_messages)
    {
        LVN_LOG_TRACE(graphicsctx->coreLogger, "[glslang] %s", spirv_messages);
    }

    glslangBackend->glslang_program_delete(program);
    glslangBackend->glslang_shader_delete(shader);
    glslangBackend->glslang_finalize_process();

    return Lvn_Result_Success;

fail_cleanup:
    if (spirvData->data) { lvn_free(spirvData->data); }
    if (program) { glslangBackend->glslang_program_delete(program); }
    if (shader) { glslangBackend->glslang_shader_delete(shader); }
    glslangBackend->glslang_finalize_process();
    return errResult;
}

#endif // LVN_INCLUDE_GLSLANG


static const char* lvn_getGraphicsApiEnumName(LvnGraphicsApi api);
static LvnResult lvn_setCustomGraphicsContextPfn(LvnGraphicsContext* graphicsctx, const LvnGraphicsContextCreateInfo* createInfo);

static const char* lvn_getGraphicsApiEnumName(LvnGraphicsApi api)
{
    switch (api)
    {
        case Lvn_GraphicsApi_None:   { return "none"; }
        case Lvn_GraphicsApi_Opengl: { return "opengl"; }
        case Lvn_GraphicsApi_Vulkan: { return "vulkan"; }
        case LVN_GRAPHICSAPI_ENUM_MAX: { break; }
    }

    LVN_ASSERT(false, "invalid graphics api enum value");
    return NULL;
}

static LvnResult lvn_setCustomGraphicsContextPfn(LvnGraphicsContext* graphicsctx, const LvnGraphicsContextCreateInfo* createInfo)
{
    LVN_ASSERT(graphicsctx, "graphicsctx cannot be null");

    if (!createInfo->gctxFuncs)
        return Lvn_Result_Failure;

    graphicsctx->implGetSurface = createInfo->gctxFuncs->getSurface;
    graphicsctx->implFindSupportedDepthFormats = createInfo->gctxFuncs->findSupportedDepthFormats;
    graphicsctx->implCreateSurface = createInfo->gctxFuncs->createSurface;
    graphicsctx->implDestroySurface = createInfo->gctxFuncs->destroySurface;
    graphicsctx->implCreateSwapchain = createInfo->gctxFuncs->createSwapchain;
    graphicsctx->implDestroySwapchain = createInfo->gctxFuncs->destroySwapchain;
    graphicsctx->implCreateRenderPass = createInfo->gctxFuncs->createRenderPass;
    graphicsctx->implDestroyRenderPass = createInfo->gctxFuncs->destroyRenderPass;
    graphicsctx->implCreateFramebuffer = createInfo->gctxFuncs->createFramebuffer;
    graphicsctx->implDestroyFramebuffer = createInfo->gctxFuncs->destroyFramebuffer;
    graphicsctx->implCreateShader = createInfo->gctxFuncs->createShader;
    graphicsctx->implDestroyShader = createInfo->gctxFuncs->destroyShader;
    graphicsctx->implCreateDescriptorLayout = createInfo->gctxFuncs->createDescriptorLayout;
    graphicsctx->implDestroyDescriptorLayout = createInfo->gctxFuncs->destroyDescriptorLayout;
    graphicsctx->implCreateDescriptorPool = createInfo->gctxFuncs->createDescriptorPool;
    graphicsctx->implDestroyDescriptorPool = createInfo->gctxFuncs->destroyDescriptorPool;
    graphicsctx->implCreatePipeline = createInfo->gctxFuncs->createPipeline;
    graphicsctx->implDestroyPipeline = createInfo->gctxFuncs->destroyPipeline;
    graphicsctx->implCreateFence = createInfo->gctxFuncs->createFence;
    graphicsctx->implDestroyFence = createInfo->gctxFuncs->destroyFence;
    graphicsctx->implCreateSemaphore = createInfo->gctxFuncs->createSemaphore;
    graphicsctx->implDestroySemaphore = createInfo->gctxFuncs->destroySemaphore;
    graphicsctx->implCreateBuffer = createInfo->gctxFuncs->createBuffer;
    graphicsctx->implDestroyBuffer = createInfo->gctxFuncs->destroyBuffer;
    graphicsctx->implCreateSampler = createInfo->gctxFuncs->createSampler;
    graphicsctx->implDestroySampler = createInfo->gctxFuncs->destroySampler;
    graphicsctx->implCreateTexture = createInfo->gctxFuncs->createTexture;
    graphicsctx->implDestroyTexture = createInfo->gctxFuncs->destroyTexture;
    graphicsctx->implCreateCommandBuffer = createInfo->gctxFuncs->createCommandBuffer;
    graphicsctx->implDestroyCommandBuffer = createInfo->gctxFuncs->destroyCommandBuffer;
    graphicsctx->implAllocateDescriptorSets = createInfo->gctxFuncs->allocateDescriptorSets;
    graphicsctx->implResetDescriptorPool = createInfo->gctxFuncs->resetDescriptorPool;
    graphicsctx->implUpdateDescriptorSets = createInfo->gctxFuncs->updateDescriptorSets;
    graphicsctx->implSurfaceGetSupportedFormats = createInfo->gctxFuncs->surfaceGetSupportedFormats;
    graphicsctx->implSurfaceGetSupportedPresentModes = createInfo->gctxFuncs->surfaceGetSupportedPresentModes;
    graphicsctx->implSwapchainGetImageCount = createInfo->gctxFuncs->swapchainGetImageCount;
    graphicsctx->implSwapchainGetImage = createInfo->gctxFuncs->swapchainGetImage;
    graphicsctx->implSwapchainGetDepthImage = createInfo->gctxFuncs->swapchainGetDepthImage;
    graphicsctx->implSwapchainResize = createInfo->gctxFuncs->swapchainResize;
    graphicsctx->implSwapchainAcquireNextImage = createInfo->gctxFuncs->swapchainAcquireNextImage;
    graphicsctx->implFenceWait = createInfo->gctxFuncs->fenceWait;
    graphicsctx->implFenceReset = createInfo->gctxFuncs->fenceReset;
    graphicsctx->implBufferUpdate = createInfo->gctxFuncs->bufferUpdate;
    graphicsctx->implBeginCommandBuffer = createInfo->gctxFuncs->beginCommandBuffer;
    graphicsctx->implEndCommandBuffer = createInfo->gctxFuncs->endCommandBuffer;
    graphicsctx->implCmdBeginRenderPass = createInfo->gctxFuncs->cmdBeginRenderPass;
    graphicsctx->implCmdEndRenderPass = createInfo->gctxFuncs->cmdEndRenderPass;
    graphicsctx->implCmdBindPipeline = createInfo->gctxFuncs->cmdBindPipeline;
    graphicsctx->implCmdBindVertexBuffer = createInfo->gctxFuncs->cmdBindVertexBuffer;
    graphicsctx->implCmdBindIndexBuffer = createInfo->gctxFuncs->cmdBindIndexBuffer;
    graphicsctx->implCmdBindDescriptorSets = createInfo->gctxFuncs->cmdBindDescriptorSets;
    graphicsctx->implCmdSetViewport = createInfo->gctxFuncs->cmdSetViewport;
    graphicsctx->implCmdSetScissor = createInfo->gctxFuncs->cmdSetScissor;
    graphicsctx->implCmdDraw = createInfo->gctxFuncs->cmdDraw;
    graphicsctx->implCmdDrawIndexed = createInfo->gctxFuncs->cmdDrawIndexed;
    graphicsctx->implRenderSubmit = createInfo->gctxFuncs->renderSubmit;
    graphicsctx->implRenderPresent = createInfo->gctxFuncs->renderPresent;

    return Lvn_Result_Success;
}

LvnResult lvnCreateGraphicsContext(struct LvnContext* ctx, LvnGraphicsContext** graphicsctx, const LvnGraphicsContextCreateInfo* createInfo)
{
    LVN_ASSERT(ctx && graphicsctx && createInfo, "ctx, graphicsctx, and createInfo cannot be null");

    if (createInfo->presentationModeFlags & Lvn_PresentationModeFlag_Surface && !createInfo->platformData)
    {
        LVN_LOG_ERROR(&ctx->coreLogger, "failed to create graphics context, createInfo->presentationModeFlags has Lvn_PresentationModeFlag_Surface bit set but createInfo->platformData was null");
        return Lvn_Result_Failure;
    }

    LvnResult result = Lvn_Result_Success;

    // create and init graphics context
    *graphicsctx = (LvnGraphicsContext*) lvn_calloc(sizeof(LvnGraphicsContext));

    if (!*graphicsctx)
    {
        LVN_LOG_ERROR(&ctx->coreLogger, "failed to allocate memory for graphics context");
        result = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    LvnGraphicsContext* gctxPtr = *graphicsctx;
    gctxPtr->graphicsapi = createInfo->graphicsapi;
    gctxPtr->ctx = ctx;
    gctxPtr->coreLogger = &ctx->coreLogger;
    gctxPtr->presentModeFlags = createInfo->presentationModeFlags;
    gctxPtr->enableGraphicsApiDebugLogging = createInfo->enableGraphicsApiDebugLogging;

    // memory
    gctxPtr->memory.baseFrameArenaSize = createInfo->memory.baseFrameArenaSize;
    gctxPtr->memory.baseCmdBuffFrameArenaSize = createInfo->memory.baseCmdBuffFrameArenaSize;
    gctxPtr->memory.baseCmdBuffByteStreamSize = createInfo->memory.baseCmdBuffByteStreamSize;

    // setup graphics api
    result = Lvn_Result_Failure;
    switch (createInfo->graphicsapi)
    {
        case Lvn_GraphicsApi_None:
            if (createInfo->gctxFuncs)
                result = lvn_setCustomGraphicsContextPfn(gctxPtr, createInfo);
            break;
        case Lvn_GraphicsApi_Opengl:
#ifdef LVN_INCLUDE_OPENGL
            result = lvnImplOglInit(gctxPtr, createInfo);
#endif
            break;
        case Lvn_GraphicsApi_Vulkan:
#ifdef LVN_INCLUDE_VULKAN
            result = lvnImplVkInit(gctxPtr, createInfo);
#endif
            break;
        case LVN_GRAPHICSAPI_ENUM_MAX: { break; }
    }

    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(gctxPtr->coreLogger,
                      "failed to create graphics context, graphics api: %s",
                      lvn_getGraphicsApiEnumName(createInfo->graphicsapi));
        goto fail_cleanup;
    }

    // glslang
#ifdef LVN_INCLUDE_GLSLANG
    lvn_loadGlslangLibrary(gctxPtr);
#endif

    if (!gctxPtr->implGetSurface ||
        !gctxPtr->implFindSupportedDepthFormats ||
        !gctxPtr->implCreateSurface ||
        !gctxPtr->implDestroySurface ||
        !gctxPtr->implCreateSwapchain ||
        !gctxPtr->implDestroySwapchain ||
        !gctxPtr->implCreateRenderPass ||
        !gctxPtr->implDestroyRenderPass ||
        !gctxPtr->implCreateFramebuffer ||
        !gctxPtr->implDestroyFramebuffer ||
        !gctxPtr->implCreateShader ||
        !gctxPtr->implDestroyShader ||
        !gctxPtr->implCreateDescriptorLayout ||
        !gctxPtr->implDestroyDescriptorLayout ||
        !gctxPtr->implCreateDescriptorPool ||
        !gctxPtr->implDestroyDescriptorPool ||
        !gctxPtr->implCreatePipeline ||
        !gctxPtr->implDestroyPipeline ||
        !gctxPtr->implCreateFence ||
        !gctxPtr->implDestroyFence ||
        !gctxPtr->implCreateSemaphore ||
        !gctxPtr->implDestroySemaphore ||
        !gctxPtr->implCreateBuffer ||
        !gctxPtr->implDestroyBuffer ||
        !gctxPtr->implCreateSampler ||
        !gctxPtr->implDestroySampler ||
        !gctxPtr->implCreateTexture ||
        !gctxPtr->implDestroyTexture ||
        !gctxPtr->implCreateCommandBuffer ||
        !gctxPtr->implDestroyCommandBuffer ||
        !gctxPtr->implAllocateDescriptorSets ||
        !gctxPtr->implResetDescriptorPool ||
        !gctxPtr->implUpdateDescriptorSets ||
        !gctxPtr->implSurfaceGetSupportedFormats ||
        !gctxPtr->implSurfaceGetSupportedPresentModes ||
        !gctxPtr->implSwapchainGetImageCount ||
        !gctxPtr->implSwapchainGetImage ||
        !gctxPtr->implSwapchainGetDepthImage ||
        !gctxPtr->implSwapchainResize ||
        !gctxPtr->implSwapchainAcquireNextImage ||
        !gctxPtr->implFenceWait ||
        !gctxPtr->implFenceReset ||
        !gctxPtr->implBufferUpdate ||
        !gctxPtr->implBeginCommandBuffer ||
        !gctxPtr->implEndCommandBuffer ||
        !gctxPtr->implCmdBeginRenderPass ||
        !gctxPtr->implCmdEndRenderPass ||
        !gctxPtr->implCmdBindPipeline ||
        !gctxPtr->implCmdBindVertexBuffer ||
        !gctxPtr->implCmdBindIndexBuffer ||
        !gctxPtr->implCmdBindDescriptorSets ||
        !gctxPtr->implCmdSetViewport ||
        !gctxPtr->implCmdSetScissor ||
        !gctxPtr->implCmdDraw ||
        !gctxPtr->implCmdDrawIndexed ||
        !gctxPtr->implRenderSubmit ||
        !gctxPtr->implRenderPresent)
    {
        LVN_LOG_ERROR(gctxPtr->coreLogger,
                      "failed to create graphics context, failed to load graphics api impl function symbols");
        goto fail_cleanup;
    }

    LVN_LOG_TRACE(gctxPtr->coreLogger,
                  "graphics context created: (%p), graphics api: %s",
                  *graphicsctx,
                  lvn_getGraphicsApiEnumName(createInfo->graphicsapi));

    return Lvn_Result_Success;

fail_cleanup:
    if (*graphicsctx)
    {
        lvnDestroyGraphicsContext(*graphicsctx);
        *graphicsctx = NULL;
    }
    return result;
}

void lvnDestroyGraphicsContext(LvnGraphicsContext* graphicsctx)
{
    if (!graphicsctx) { return; }

    switch (graphicsctx->graphicsapi)
    {
        case Lvn_GraphicsApi_None:
            break;
        case Lvn_GraphicsApi_Opengl:
#ifdef LVN_INCLUDE_OPENGL
            lvnImplOglTerminate(graphicsctx);
#endif
            break;
        case Lvn_GraphicsApi_Vulkan:
#ifdef LVN_INCLUDE_VULKAN
            lvnImplVkTerminate(graphicsctx);
#endif
            break;
        case LVN_GRAPHICSAPI_ENUM_MAX: { break; }
    }

    // glslang
#ifdef LVN_INCLUDE_GLSLANG
    lvn_unloadGlslangLibrary(graphicsctx);
#endif

    LVN_LOG_TRACE(graphicsctx->coreLogger, "graphics context terminated: (%p)", graphicsctx);

    lvn_free(graphicsctx);
}

const LvnSurface* lvnGetSurface(const LvnGraphicsContext* graphicsctx)
{
    LVN_ASSERT(graphicsctx, "graphicsctx cannot be null");

    if (graphicsctx->presentModeFlags & Lvn_PresentationModeFlag_Surface)
        return graphicsctx->implGetSurface(graphicsctx);
    else
        return NULL;
}

LvnFormat lvnFindSupportedDepthFormats(const LvnGraphicsContext* graphicsctx, uint32_t formatCount, LvnFormat* pFormats)
{
    LVN_ASSERT(graphicsctx && formatCount, "graphicsctx and formatCount cannot be null");
    return graphicsctx->implFindSupportedDepthFormats(graphicsctx, formatCount, pFormats);
}

LvnResult lvnCreateSurface(const LvnGraphicsContext* graphicsctx, LvnSurface** surface, const LvnSurfaceCreateInfo* createInfo)
{
    LVN_ASSERT(graphicsctx && surface && createInfo, "graphicsctx, surface, and createInfo cannot be null");

    LvnResult errResult = Lvn_Result_Failure;
    *surface = NULL;

    *surface = (LvnSurface*) lvn_calloc(sizeof(LvnSurface));
    if (!*surface)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to allocate memory for surface at %p",
                      surface);
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    LvnSurface* surfacePtr = *surface;
    surfacePtr->graphicsctx = graphicsctx;

    LvnResult result = graphicsctx->implCreateSurface(graphicsctx, *surface, createInfo);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create surface at %p",
                      surface);
        errResult = result;
        goto fail_cleanup;
    }

    return Lvn_Result_Success;

fail_cleanup:
    if (*surface)
    {
        lvn_free(*surface);
        *surface = NULL;
    }
    return errResult;
}

void lvnDestroySurface(LvnSurface* surface)
{
    if (!surface) { return; }
    const LvnGraphicsContext* graphicsctx = surface->graphicsctx;
    graphicsctx->implDestroySurface(surface);
    lvn_free(surface);
}

LvnResult lvnCreateSwapchain(const LvnGraphicsContext* graphicsctx, LvnSwapchain** swapchain, const LvnSwapchainCreateInfo* createInfo)
{
    LVN_ASSERT(graphicsctx && swapchain && createInfo, "graphicsctx, swapchain, and createInfo cannot be null");

    *swapchain = (LvnSwapchain*) lvn_calloc(sizeof(LvnSwapchain));

    if (!*swapchain)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger, "failed to allocate memory for swapchain at %p", swapchain);
        return Lvn_Result_OutOfMemory;
    }

    LvnSwapchain* swapchainPtr = *swapchain;
    swapchainPtr->graphicsctx = graphicsctx;

    LvnResult result = graphicsctx->implCreateSwapchain(graphicsctx, *swapchain, createInfo);
    if (result != Lvn_Result_Success)
        lvn_free(*swapchain);

    return result;
}

void lvnDestroySwapchain(LvnSwapchain* swapchain)
{
    if (!swapchain) { return; }
    const LvnGraphicsContext* graphicsctx = swapchain->graphicsctx;
    graphicsctx->implDestroySwapchain(swapchain);
    lvn_free(swapchain);
}

LvnResult lvnCreateRenderPass(const LvnGraphicsContext* graphicsctx, LvnRenderPass** renderpass, const LvnRenderPassCreateInfo* createInfo)
{
    LVN_ASSERT(graphicsctx && renderpass && createInfo, "graphicsctx, renderpass, and createInfo cannot be null");

    if (createInfo->colorAttachmentCount > 0 && !createInfo->pColorAttachments)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create renderpass at (%p), createInfo->colorAttachmentCount is greater than zero (%u) but createInfo->pColorAttachments is null",
                      renderpass, createInfo->colorAttachmentCount);
        return Lvn_Result_Failure;
    }
    if (createInfo->colorAttachmentCount == 0 && !createInfo->depthStencilAttachment)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create renderpass at (%p), createInfo->colorAttachmentCount is zero and createInfo->depthStencilAttachment is null; cannot create renderpass with no attachments",
                      renderpass);
        return Lvn_Result_Failure;
    }

    for (uint32_t i = 0; i < createInfo->colorAttachmentCount; i++)
    {
        if (createInfo->pColorAttachments[i].samples != Lvn_SampleCountFlag_1_Bit && !createInfo->pColorAttachments[i].resolveAttachment)
        {
            LVN_LOG_WARN(graphicsctx->coreLogger,
                          "when creating renderpass at (%p), createInfo->pColorAttachments[%u] has multisampled count but does not have a resolve attachment",
                          renderpass, i);
        }
        if (createInfo->pColorAttachments[i].resolveAttachment)
        {
            if (createInfo->pColorAttachments[i].format != createInfo->pColorAttachments[i].resolveAttachment->format)
            {
                LVN_LOG_ERROR(graphicsctx->coreLogger,
                              "failed to create renderpass at (%p), createInfo->pColorAttachments[%u].format does not have the same format to createInfo->pColorAttachments.resolveAttachment->format; the formats of the color attachment and resolve attachment must be the same",
                              renderpass, i);
                return Lvn_Result_Failure;
            }
        }
        if (createInfo->pColorAttachments[i].samples != createInfo->pColorAttachments[(i + 1) % createInfo->colorAttachmentCount].samples)
        {
            LVN_LOG_ERROR(graphicsctx->coreLogger,
                          "failed to create renderpass at (%p), misaligned sample count, all color attachments must have the same sample count, createInfo->pColorAttachments[%u] and createInfo->pColorAttachments[%u]",
                          renderpass, i, (i + 1) % createInfo->colorAttachmentCount);
            return Lvn_Result_Failure;
        }
        if (createInfo->depthStencilAttachment)
        {
            if (createInfo->pColorAttachments[i].samples != createInfo->depthStencilAttachment->samples)
            {
                LVN_LOG_ERROR(graphicsctx->coreLogger,
                              "failed to create renderpass at (%p), createInfo->pColorAttachments[%u].samples does not have the same sample count to createInfo->depthStencilAttachment->samples; the depthStencilAttachment must have the same sample count to the color attachments",
                              renderpass, i);
                return Lvn_Result_Failure;
            }
        }
    }

    LvnResult errResult = Lvn_Result_Failure;
    *renderpass = NULL;

    *renderpass = (LvnRenderPass*) lvn_calloc(sizeof(LvnRenderPass));
    if (!*renderpass)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to allocate memory for renderpass at %p",
                      renderpass);
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    LvnRenderPass* renderpassPtr = *renderpass;
    renderpassPtr->graphicsctx = graphicsctx;

    // create api renderpass
    LvnResult result = graphicsctx->implCreateRenderPass(graphicsctx, *renderpass, createInfo);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create renderpass at %p",
                      renderpass);
        errResult = result;
        goto fail_cleanup;
    }

    return Lvn_Result_Success;

fail_cleanup:
    if (*renderpass)
    {
        lvn_free(*renderpass);
        *renderpass = NULL;
    }
    return errResult;
}

void lvnDestroyRenderPass(LvnRenderPass* renderpass)
{
    if (!renderpass) { return; }
    const LvnGraphicsContext* graphicsctx = renderpass->graphicsctx;
    graphicsctx->implDestroyRenderPass(renderpass);
    lvn_free(renderpass);
}

LvnResult lvnCreateFramebuffer(const LvnGraphicsContext* graphicsctx, LvnFramebuffer** framebuffer, const LvnFramebufferCreateInfo* createInfo)
{
    LVN_ASSERT(graphicsctx && framebuffer && createInfo, "graphicsctx, framebuffer, and createInfo cannot be null");

    LvnResult errResult = Lvn_Result_Failure;
    *framebuffer = NULL;

    *framebuffer = (LvnFramebuffer*) lvn_calloc(sizeof(LvnFramebuffer));
    if (!*framebuffer)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to allocate memory for framebuffer at %p",
                      framebuffer);
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    LvnFramebuffer* framebufferPtr = *framebuffer;
    framebufferPtr->graphicsctx = graphicsctx;

    LvnResult result = graphicsctx->implCreateFramebuffer(graphicsctx, *framebuffer, createInfo);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create framebuffer at %p",
                      framebuffer);
        errResult = result;
        goto fail_cleanup;
    }

    return Lvn_Result_Success;

fail_cleanup:
    if (*framebuffer)
    {
        lvn_free(*framebuffer);
        *framebuffer = NULL;
    }
    return errResult;
}

void lvnDestroyFramebuffer(LvnFramebuffer* framebuffer)
{
    if (!framebuffer) { return; }
    const LvnGraphicsContext* graphicsctx = framebuffer->graphicsctx;
    graphicsctx->implDestroyFramebuffer(framebuffer);
    lvn_free(framebuffer);
}

LvnResult lvnCreateShader(const LvnGraphicsContext* graphicsctx, LvnShader** shader, const LvnShaderCreateInfo* createInfo)
{
    LVN_ASSERT(graphicsctx && shader && createInfo, "graphicsctx, shader, and createInfo cannot be null");

    LvnResult errResult = Lvn_Result_Failure;
    *shader = NULL;

    *shader = (LvnShader*) lvn_calloc(sizeof(LvnShader));
    if (!*shader)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to allocate memory for shader at %p",
                      shader);
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    LvnShader* shaderPtr = *shader;
    shaderPtr->graphicsctx = graphicsctx;

    LvnResult result = graphicsctx->implCreateShader(graphicsctx, *shader, createInfo);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create shader at %p",
                      shader);
        errResult = result;
        goto fail_cleanup;
    }

    return Lvn_Result_Success;

fail_cleanup:
    if (*shader)
    {
        lvn_free(*shader);
        *shader = NULL;
    }
    return errResult;
}

void lvnDestroyShader(LvnShader* shader)
{
    if (!shader) { return; }
    const LvnGraphicsContext* graphicsctx = shader->graphicsctx;
    graphicsctx->implDestroyShader(shader);
    lvn_free(shader);
}

LvnResult lvnCreateDescriptorLayout(const LvnGraphicsContext* graphicsctx, LvnDescriptorLayout** descriptorLayout, const LvnDescriptorLayoutCreateInfo* createInfo)
{
    LVN_ASSERT(graphicsctx && descriptorLayout && createInfo, "graphicsctx, descriptorLayout, and createInfo cannot be null");

    LvnResult errResult = Lvn_Result_Failure;
    *descriptorLayout = NULL;

    *descriptorLayout = (LvnDescriptorLayout*) lvn_calloc(sizeof(LvnDescriptorLayout));
    if (!*descriptorLayout)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to allocate memory for descriptorLayout at %p",
                      descriptorLayout);
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    LvnDescriptorLayout* descriptorLayoutPtr = *descriptorLayout;
    descriptorLayoutPtr->graphicsctx = graphicsctx;

    LvnResult result = graphicsctx->implCreateDescriptorLayout(graphicsctx, *descriptorLayout, createInfo);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create descriptorLayout at %p",
                      descriptorLayout);
        errResult = result;
        goto fail_cleanup;
    }

    return Lvn_Result_Success;

fail_cleanup:
    if (*descriptorLayout)
    {
        lvn_free(*descriptorLayout);
        *descriptorLayout = NULL;
    }
    return errResult;
}

void lvnDestroyDescriptorLayout(LvnDescriptorLayout* descriptorLayout)
{
    if (!descriptorLayout) { return; }
    const LvnGraphicsContext* graphicsctx = descriptorLayout->graphicsctx;
    graphicsctx->implDestroyDescriptorLayout(descriptorLayout);
    lvn_free(descriptorLayout);
}

LvnResult lvnCreateDescriptorPool(const LvnGraphicsContext* graphicsctx, LvnDescriptorPool** descriptorPool, const LvnDescriptorPoolCreateInfo* createInfo)
{
    LVN_ASSERT(graphicsctx && descriptorPool && createInfo, "graphicsctx, descriptorPool, and createInfo cannot be null");

    LvnResult errResult = Lvn_Result_Failure;
    *descriptorPool = NULL;

    *descriptorPool = (LvnDescriptorPool*) lvn_calloc(sizeof(LvnDescriptorPool));
    if (!*descriptorPool)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to allocate memory for descriptorPool at %p",
                      descriptorPool);
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    LvnDescriptorPool* descriptorPoolPtr = *descriptorPool;
    descriptorPoolPtr->graphicsctx = graphicsctx;

    // descriptor set memory pool
    LvnMemoryPoolCreateInfo memPoolCreateInfo = {
        .stride = sizeof(LvnDescriptorSet),
        .count = createInfo->maxSets,
        .align = LVN_DEFAULT_ALIGN,
    };

    int cmaResult = lvn_memPoolCreate(&descriptorPoolPtr->setPool, &memPoolCreateInfo);
    if (cmaResult != LVN_CMA_SUCCESS)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create set pool for descriptorPool at %p",
                      descriptorPool);
        goto fail_cleanup;
    }

    // create descriptor pool
    LvnResult result = graphicsctx->implCreateDescriptorPool(graphicsctx, *descriptorPool, createInfo);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create descriptorPool at %p",
                      descriptorPool);
        errResult = result;
        goto fail_cleanup;
    }

    return Lvn_Result_Success;

fail_cleanup:
    if (*descriptorPool)
    {
        lvn_memPoolDestroy(&(*descriptorPool)->setPool);
        lvn_free(*descriptorPool);
        *descriptorPool = NULL;
    }
    return errResult;
}

void lvnDestroyDescriptorPool(LvnDescriptorPool* descriptorPool)
{
    if (!descriptorPool) { return; }
    const LvnGraphicsContext* graphicsctx = descriptorPool->graphicsctx;
    graphicsctx->implDestroyDescriptorPool(descriptorPool);
    lvn_memPoolDestroy(&descriptorPool->setPool);
    lvn_free(descriptorPool);
}

LvnResult lvnCreatePipeline(const LvnGraphicsContext* graphicsctx, LvnPipeline** pipeline, const LvnPipelineCreateInfo* createInfo)
{
    LVN_ASSERT(graphicsctx && pipeline && createInfo, "graphicsctx, pipeline, and createInfo cannot be null");

    LvnResult errResult = Lvn_Result_Failure;
    *pipeline = NULL;

    *pipeline = (LvnPipeline*) lvn_calloc(sizeof(LvnPipeline));
    if (!*pipeline)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to allocate memory for pipeline at %p",
                      pipeline);
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    LvnPipeline* pipelinePtr = *pipeline;
    pipelinePtr->graphicsctx = graphicsctx;

    LvnResult result = graphicsctx->implCreatePipeline(graphicsctx, *pipeline, createInfo);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create pipeline at %p",
                      pipeline);
        errResult = result;
        goto fail_cleanup;
    }

    return Lvn_Result_Success;

fail_cleanup:
    if (*pipeline)
    {
        lvn_free(*pipeline);
        *pipeline = NULL;
    }
    return errResult;
}

void lvnDestroyPipeline(LvnPipeline* pipeline)
{
    if (!pipeline) { return; }
    const LvnGraphicsContext* graphicsctx = pipeline->graphicsctx;
    graphicsctx->implDestroyPipeline(pipeline);
    lvn_free(pipeline);
}

LvnResult lvnCreateFence(const LvnGraphicsContext* graphicsctx, LvnFence** fence, bool signaled)
{
    LVN_ASSERT(graphicsctx && fence, "graphicsctx and fence cannot be null");

    LvnResult errResult = Lvn_Result_Failure;
    *fence = NULL;

    *fence = (LvnFence*) lvn_calloc(sizeof(LvnFence));
    if (!*fence)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to allocate memory for fence at %p",
                      fence);
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    LvnFence* fencePtr = *fence;
    fencePtr->graphicsctx = graphicsctx;

    LvnResult result = graphicsctx->implCreateFence(graphicsctx, *fence, signaled);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create fence at %p",
                      fence);
        errResult = result;
        goto fail_cleanup;
    }

    return Lvn_Result_Success;

fail_cleanup:
    if (*fence)
    {
        lvn_free(*fence);
        *fence = NULL;
    }
    return errResult;
}

void lvnDestroyFence(LvnFence* fence)
{
    if (!fence) { return; }
    const LvnGraphicsContext* graphicsctx = fence->graphicsctx;
    graphicsctx->implDestroyFence(fence);
    lvn_free(fence);
}

LvnResult lvnCreateSemaphore(const LvnGraphicsContext* graphicsctx, LvnSemaphore** semaphore)
{
    LVN_ASSERT(graphicsctx && semaphore, "graphicsctx and semaphore cannot be null");

    LvnResult errResult = Lvn_Result_Failure;
    *semaphore = NULL;

    *semaphore = (LvnSemaphore*) lvn_calloc(sizeof(LvnSemaphore));
    if (!*semaphore)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to allocate memory for fence at %p",
                      semaphore);
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    LvnSemaphore* semaphorePtr = *semaphore;
    semaphorePtr->graphicsctx = graphicsctx;

    LvnResult result = graphicsctx->implCreateSemaphore(graphicsctx, *semaphore);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create semaphore at %p",
                      semaphore);
        errResult = result;
        goto fail_cleanup;
    }

    return Lvn_Result_Success;

fail_cleanup:
    if (*semaphore)
    {
        lvn_free(*semaphore);
        *semaphore = NULL;
    }
    return errResult;
}

void lvnDestroySemaphore(LvnSemaphore* semaphore)
{
    if (!semaphore) { return; }
    const LvnGraphicsContext* graphicsctx = semaphore->graphicsctx;
    graphicsctx->implDestroySemaphore(semaphore);
    lvn_free(semaphore);
}

LvnResult lvnCreateBuffer(const LvnGraphicsContext* graphicsctx, LvnBuffer** buffer, const LvnBufferCreateInfo* createInfo)
{
    LVN_ASSERT(graphicsctx && buffer && createInfo, "graphicsctx, buffer, and createInfo cannot be null");

    LvnResult errResult = Lvn_Result_Failure;
    *buffer = NULL;

    *buffer = (LvnBuffer*) lvn_calloc(sizeof(LvnBuffer));
    if (!*buffer)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to allocate memory for buffer at %p",
                      buffer);
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    LvnBuffer* bufferPtr = *buffer;
    bufferPtr->graphicsctx = graphicsctx;
    bufferPtr->size = createInfo->size;
    bufferPtr->type = createInfo->type;
    bufferPtr->usage = createInfo->usage;

    LvnResult result = graphicsctx->implCreateBuffer(graphicsctx, *buffer, createInfo);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create buffer at %p",
                      buffer);
        errResult = result;
        goto fail_cleanup;
    }

    return Lvn_Result_Success;

fail_cleanup:
    if (*buffer)
    {
        lvn_free(*buffer);
        *buffer = NULL;
    }
    return errResult;
}

void lvnDestroyBuffer(LvnBuffer* buffer)
{
    if (!buffer) { return; }
    const LvnGraphicsContext* graphicsctx = buffer->graphicsctx;
    graphicsctx->implDestroyBuffer(buffer);
    lvn_free(buffer);
}

LvnResult lvnCreateSampler(const LvnGraphicsContext* graphicsctx, LvnSampler** sampler, const LvnSamplerCreateInfo* createInfo)
{
    LVN_ASSERT(graphicsctx && sampler && createInfo, "graphicsctx, sampler, and createInfo cannot be null");

    LvnResult errResult = Lvn_Result_Failure;
    *sampler = NULL;

    *sampler = (LvnSampler*) lvn_calloc(sizeof(LvnSampler));
    if (!*sampler)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to allocate memory for sampler at %p",
                      sampler);
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    LvnSampler* samplerPtr = *sampler;
    samplerPtr->graphicsctx = graphicsctx;

    LvnResult result = graphicsctx->implCreateSampler(graphicsctx, *sampler, createInfo);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create sampler at %p",
                      sampler);
        errResult = result;
        goto fail_cleanup;
    }

    return Lvn_Result_Success;

fail_cleanup:
    if (*sampler)
    {
        lvn_free(*sampler);
        *sampler = NULL;
    }
    return errResult;
}

void lvnDestroySampler(LvnSampler* sampler)
{
    if (!sampler) { return; }
    const LvnGraphicsContext* graphicsctx = sampler->graphicsctx;
    graphicsctx->implDestroySampler(sampler);
    lvn_free(sampler);
}

LvnResult lvnCreateTexture(const LvnGraphicsContext* graphicsctx, LvnTexture** texture, const LvnTextureCreateInfo* createInfo)
{
    LVN_ASSERT(graphicsctx && texture && createInfo, "graphicsctx, texture, and createInfo cannot be null");

    LvnResult errResult = Lvn_Result_Failure;
    *texture = NULL;

    *texture = (LvnTexture*) lvn_calloc(sizeof(LvnTexture));
    if (!*texture)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger, "failed to allocate memory for texture at %p", texture);
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    LvnTexture* texturePtr = *texture;
    texturePtr->graphicsctx = graphicsctx;

    LvnResult result = graphicsctx->implCreateTexture(graphicsctx, *texture, createInfo);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create texture at %p",
                      texture);
        errResult = result;
        goto fail_cleanup;
    }

    return Lvn_Result_Success;

fail_cleanup:
    if (*texture)
    {
        lvn_free(*texture);
        *texture = NULL;
    }
    return errResult;
}

void lvnDestroyTexture(LvnTexture* texture)
{
    if (!texture) { return; }
    const LvnGraphicsContext* graphicsctx = texture->graphicsctx;
    graphicsctx->implDestroyTexture(texture);
    lvn_free(texture);
}

LvnResult lvnCreateCommandBuffer(const LvnGraphicsContext* graphicsctx, LvnCommandBuffer** commandBuffer)
{
    LVN_ASSERT(graphicsctx && commandBuffer, "graphicsctx and commandBuffers cannot be null");

    LvnResult errResult = Lvn_Result_Failure;
    *commandBuffer = NULL;

    // allocate commandBuffer
    *commandBuffer = (LvnCommandBuffer*) lvn_calloc(sizeof(LvnCommandBuffer));
    if (!*commandBuffer)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to allocate memory for commandBuffer at %p",
                      commandBuffer);
        errResult = Lvn_Result_OutOfMemory;
        goto fail_cleanup;
    }

    LvnCommandBuffer* commandBufferPtr = *commandBuffer;
    commandBufferPtr->graphicsctx = graphicsctx;

    // frame arena
    LvnMemoryArenaCreateInfo arenaCreateInfo = {
        .size = graphicsctx->memory.baseCmdBuffFrameArenaSize,
        .align = LVN_DEFAULT_ALIGN,
        .flags = Lvn_MemoryArenaFlag_DynamicGrowth,
    };

    int cmaResult = lvn_memArenaCreate(&commandBufferPtr->frameArena, &arenaCreateInfo);
    if (cmaResult != LVN_CMA_SUCCESS)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create memory arena for command buffer at %p",
                      commandBuffer);
        goto fail_cleanup;
    }

    LvnResult result = graphicsctx->implCreateCommandBuffer(graphicsctx, commandBufferPtr);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to create commandBuffer at %p",
                      commandBuffer);
        errResult = result;
        goto fail_cleanup;
    }

    return Lvn_Result_Success;

fail_cleanup:
    if (*commandBuffer)
    {
        lvn_memArenaDestroy(&(*commandBuffer)->frameArena);
        lvn_free(*commandBuffer);
        *commandBuffer = NULL;
    }
    return errResult;
}

void lvnDestroyCommandBuffer(LvnCommandBuffer* commandBuffer)
{
    if (!commandBuffer) { return; }
    const LvnGraphicsContext* graphicsctx = commandBuffer->graphicsctx;
    graphicsctx->implDestroyCommandBuffer(commandBuffer);
    lvn_memArenaDestroy(&commandBuffer->frameArena);
    lvn_free(commandBuffer);
}

LvnResult lvnAllocateDescriptorSets(const LvnGraphicsContext* graphicsctx, LvnDescriptorSet** pDescriptorSets, LvnDescriptorSetAllocateInfo* allocInfo)
{
    LVN_ASSERT(graphicsctx && pDescriptorSets && allocInfo, "graphicsctx, pDescriptorSets, and allocInfo cannot be null");

    if (!allocInfo->descriptorPool)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger, "failed to allocate descriptor sets, allocInfo->descriptorPool was null");
        return Lvn_Result_Failure;
    }

    for (uint32_t i = 0; i < allocInfo->descriptorSetCount; i++)
    {
        pDescriptorSets[i] = (LvnDescriptorSet*) lvn_memPoolAlloc(&allocInfo->descriptorPool->setPool);
        if (!pDescriptorSets[i])
        {
            LVN_LOG_ERROR(graphicsctx->coreLogger,
                          "failed to allocate memory from descriptor set pool for descriptor sets at %p",
                          pDescriptorSets);
            return Lvn_Result_OutOfMemory;
        }
    }

    return graphicsctx->implAllocateDescriptorSets(graphicsctx, pDescriptorSets, allocInfo);
}

LvnResult lvnResetDescriptorPool(const LvnGraphicsContext* graphicsctx, LvnDescriptorPool* descriptorPool)
{
    LVN_ASSERT(graphicsctx && descriptorPool, "graphicsctx and descriptorPool cannot be null");

    LvnResult result = graphicsctx->implResetDescriptorPool(graphicsctx, descriptorPool);
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to reset descriptor pool %p",
                      descriptorPool);
        return result;
    }

    result = lvn_memPoolResetMergeBlocks(&descriptorPool->setPool) != Lvn_Result_Success;
    if (result != Lvn_Result_Success)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger,
                      "failed to reset set memory pool for descriptor pool %p",
                      descriptorPool);
        return result;
    }

    return Lvn_Result_Success;
}

LvnResult lvnUpdateDescriptorSets(const LvnGraphicsContext* graphicsctx, uint32_t descriptorWriteCount, const LvnDescriptorSetWriteInfo* pDescriptorWrites, uint32_t descriptorCopyCount, const LvnDescriptorSetCopyInfo* pDescriptorCopies)
{
    LVN_ASSERT(graphicsctx, "graphicsctx cannot be null");
    return graphicsctx->implUpdateDescriptorSets(graphicsctx, descriptorWriteCount, pDescriptorWrites, descriptorCopyCount, pDescriptorCopies);
}

void lvnSurfaceGetSupportedFormats(const LvnSurface* surface, uint32_t* formatCount, LvnFormat* pSurfaceFormats)
{
    LVN_ASSERT(surface && formatCount, "surface and formatCount cannot be null");
    const LvnGraphicsContext* graphicsctx = surface->graphicsctx;
    graphicsctx->implSurfaceGetSupportedFormats(surface, formatCount, pSurfaceFormats);
}

void lvnSurfaceGetSupportedPresentModes(const LvnSurface* surface, uint32_t* presentModeCount, LvnPresentMode* pPresentModes)
{
    LVN_ASSERT(surface && presentModeCount, "surface and presentModeCount cannot be null");
    const LvnGraphicsContext* graphicsctx = surface->graphicsctx;
    graphicsctx->implSurfaceGetSupportedPresentModes(surface, presentModeCount, pPresentModes);
}

LvnFormat lvnSwapchainGetFormat(const LvnSwapchain* swapchain)
{
    LVN_ASSERT(swapchain, "swapchain cannot be null");
    return swapchain->format;
}

LvnExtent2D lvnSwapchainGetExtent(const LvnSwapchain* swapchain)
{
    LVN_ASSERT(swapchain, "swapchain cannot be null");
    return swapchain->extent;
}

uint32_t lvnSwapchainGetImageCount(const LvnSwapchain* swapchain)
{
    LVN_ASSERT(swapchain, "swapchain cannot be null");
    const LvnGraphicsContext* graphicsctx = swapchain->graphicsctx;
    return graphicsctx->implSwapchainGetImageCount(swapchain);
}

LvnTexture* lvnSwapchainGetImage(LvnSwapchain* swapchain, uint32_t imageIndex)
{
    LVN_ASSERT(swapchain, "swapchain cannot be null");
    const LvnGraphicsContext* graphicsctx = swapchain->graphicsctx;
    return graphicsctx->implSwapchainGetImage(swapchain, imageIndex);
}

LvnTexture* lvnSwapchainGetDepthImage(LvnSwapchain* swapchain)
{
    LVN_ASSERT(swapchain, "swapchain cannot be null");
    const LvnGraphicsContext* graphicsctx = swapchain->graphicsctx;
    return graphicsctx->implSwapchainGetDepthImage(swapchain);
}

LvnResult lvnSwapchainResize(LvnSwapchain* swapchain, uint32_t width, uint32_t height)
{
    LVN_ASSERT(swapchain, "swapchain cannot be null");
    const LvnGraphicsContext* graphicsctx = swapchain->graphicsctx;
    return graphicsctx->implSwapchainResize(swapchain, width, height);
}

LvnResult lvnSwapchainAcquireNextImage(LvnSwapchain* swapchain, LvnSemaphore* semaphore, LvnFence* fence, uint32_t* imageIndex)
{
    LVN_ASSERT(swapchain && imageIndex, "swapchain and imageIndex cannot be null");
    const LvnGraphicsContext* graphicsctx = swapchain->graphicsctx;
    return graphicsctx->implSwapchainAcquireNextImage(swapchain, semaphore, fence, imageIndex);
}

LvnPipelineFixedFunctions lvnConfigPipelineFixedFunctionsInit(void)
{
    LvnPipelineFixedFunctions pipelineFixedFunctions = {0};

    // input assembly
    pipelineFixedFunctions.inputAssembly.topology = Lvn_TopologyType_Triangle;
    pipelineFixedFunctions.inputAssembly.primitiveRestartEnable = false;

    // rasterizer
    pipelineFixedFunctions.rasterizer.depthClampEnable = false;
    pipelineFixedFunctions.rasterizer.rasterizerDiscardEnable = false;
    pipelineFixedFunctions.rasterizer.lineWidth = 1.0f;
    pipelineFixedFunctions.rasterizer.cullMode = Lvn_CullFaceMode_Disable;
    pipelineFixedFunctions.rasterizer.frontFace = Lvn_CullFrontFace_Clockwise;
    pipelineFixedFunctions.rasterizer.polygonMode = Lvn_PolygonMode_Fill;
    pipelineFixedFunctions.rasterizer.depthBiasEnable = false;
    pipelineFixedFunctions.rasterizer.depthBiasConstantFactor = 0.0f;
    pipelineFixedFunctions.rasterizer.depthBiasClamp = 0.0f;
    pipelineFixedFunctions.rasterizer.depthBiasSlopeFactor = 0.0f;

    // multisampling
    pipelineFixedFunctions.multisampling.sampleShadingEnable = false;
    pipelineFixedFunctions.multisampling.rasterizationSamples = Lvn_SampleCountFlag_1_Bit;
    pipelineFixedFunctions.multisampling.minSampleShading = 1.0f;
    pipelineFixedFunctions.multisampling.sampleMask = NULL;
    pipelineFixedFunctions.multisampling.alphaToCoverageEnable = false;
    pipelineFixedFunctions.multisampling.alphaToOneEnable = false;

    // color attachments
    pipelineFixedFunctions.colorBlend.colorBlendAttachmentCount = 0; // if no attachments are provided, an attachment will automatically be created
    pipelineFixedFunctions.colorBlend.pColorBlendAttachments = NULL;

    // color blend
    pipelineFixedFunctions.colorBlend.logicOpEnable = false;
    pipelineFixedFunctions.colorBlend.logicOp = Lvn_LogicOp_Copy;
    pipelineFixedFunctions.colorBlend.blendConstants[0] = 0.0f;
    pipelineFixedFunctions.colorBlend.blendConstants[1] = 0.0f;
    pipelineFixedFunctions.colorBlend.blendConstants[2] = 0.0f;
    pipelineFixedFunctions.colorBlend.blendConstants[3] = 0.0f;

    // depth stencil
    pipelineFixedFunctions.depthstencil.depthTestEnable = false;
    pipelineFixedFunctions.depthstencil.depthOpCompare = Lvn_CompareOp_Never;
    pipelineFixedFunctions.depthstencil.stencilTestEnable = false;
    pipelineFixedFunctions.depthstencil.stencil.compareMask = 0;
    pipelineFixedFunctions.depthstencil.stencil.writeMask = 0;
    pipelineFixedFunctions.depthstencil.stencil.reference = 0;
    pipelineFixedFunctions.depthstencil.stencil.compareOp = Lvn_CompareOp_Never;
    pipelineFixedFunctions.depthstencil.stencil.depthFailOp = Lvn_StencilOp_Keep;
    pipelineFixedFunctions.depthstencil.stencil.failOp = Lvn_StencilOp_Keep;
    pipelineFixedFunctions.depthstencil.stencil.passOp = Lvn_StencilOp_Keep;

    return pipelineFixedFunctions;
}

LvnResult lvnFenceWait(LvnFence* fence, uint64_t timeout)
{
    LVN_ASSERT(fence, "fence cannot be null");
    const LvnGraphicsContext* graphicsctx = fence->graphicsctx;
    return graphicsctx->implFenceWait(fence, timeout);
}

LvnResult lvnFenceReset(LvnFence* fence)
{
    LVN_ASSERT(fence, "fence cannot be null");
    const LvnGraphicsContext* graphicsctx = fence->graphicsctx;
    return graphicsctx->implFenceReset(fence);
}

void lvnBufferUpdate(LvnBuffer* buffer, void* data, uint64_t size, uint64_t offset)
{
    LVN_ASSERT(buffer, "buffer cannot be null");
    const LvnGraphicsContext* graphicsctx = buffer->graphicsctx;
    graphicsctx->implBufferUpdate(buffer, data, size, offset);
}

void lvnBeginCommandBuffer(LvnCommandBuffer* commandBuffer)
{
    LVN_ASSERT(commandBuffer, "commandBuffer cannot be null");
    const LvnGraphicsContext* graphicsctx = commandBuffer->graphicsctx;
    graphicsctx->implBeginCommandBuffer(commandBuffer);
}

void lvnEndCommandBuffer(LvnCommandBuffer* commandBuffer)
{
    LVN_ASSERT(commandBuffer, "commandBuffer cannot be null");
    const LvnGraphicsContext* graphicsctx = commandBuffer->graphicsctx;
    graphicsctx->implEndCommandBuffer(commandBuffer);
}

void lvnCmdBeginRenderPass(LvnCommandBuffer* commandBuffer, LvnRenderPassBeginInfo* beginInfo)
{
    LVN_ASSERT(commandBuffer, "commandBuffer cannot be null");
    const LvnGraphicsContext* graphicsctx = commandBuffer->graphicsctx;
    graphicsctx->implCmdBeginRenderPass(commandBuffer, beginInfo);
}

void lvnCmdEndRenderPass(LvnCommandBuffer* commandBuffer)
{
    LVN_ASSERT(commandBuffer, "commandBuffer cannot be null");
    const LvnGraphicsContext* graphicsctx = commandBuffer->graphicsctx;
    graphicsctx->implCmdEndRenderPass(commandBuffer);
}

void lvnCmdBindPipeline(LvnCommandBuffer* commandBuffer, LvnPipeline* pipeline)
{
    LVN_ASSERT(commandBuffer, "commandBuffer cannot be null");
    const LvnGraphicsContext* graphicsctx = commandBuffer->graphicsctx;
    graphicsctx->implCmdBindPipeline(commandBuffer, pipeline);
}

void lvnCmdBindVertexBuffer(LvnCommandBuffer* commandBuffer, uint32_t firstBinding, uint32_t bindingCount, LvnBuffer** pBuffers, uint64_t* pOffsets)
{
    LVN_ASSERT(commandBuffer, "commandBuffer cannot be null");
    const LvnGraphicsContext* graphicsctx = commandBuffer->graphicsctx;
    graphicsctx->implCmdBindVertexBuffer(commandBuffer, firstBinding, bindingCount, pBuffers, pOffsets);
}

void lvnCmdBindIndexBuffer(LvnCommandBuffer* commandBuffer, LvnBuffer* buffer, uint64_t offset)
{
    LVN_ASSERT(commandBuffer, "commandBuffer cannot be null");
    const LvnGraphicsContext* graphicsctx = commandBuffer->graphicsctx;
    graphicsctx->implCmdBindIndexBuffer(commandBuffer, buffer, offset);
}

void lvnCmdBindDescriptorSets(LvnCommandBuffer* commandBuffer, LvnPipeline* pipeline, uint32_t firstSet, uint32_t descriptorSetCount, LvnDescriptorSet* const* pDescriptorSets, uint32_t dynamicOffsetCount, const uint32_t* pDynamicOffsets)
{
    LVN_ASSERT(commandBuffer, "commandBuffer cannot be null");
    const LvnGraphicsContext* graphicsctx = commandBuffer->graphicsctx;
    graphicsctx->implCmdBindDescriptorSets(commandBuffer, pipeline, firstSet, descriptorSetCount, pDescriptorSets, dynamicOffsetCount, pDynamicOffsets);
}

void lvnCmdSetViewport(LvnCommandBuffer* commandBuffer, const LvnViewport* viewport)
{
    LVN_ASSERT(commandBuffer && viewport, "commandBuffer and viewport cannot be null");
    const LvnGraphicsContext* graphicsctx = commandBuffer->graphicsctx;
    graphicsctx->implCmdSetViewport(commandBuffer, viewport);
}

void lvnCmdSetScissor(LvnCommandBuffer* commandBuffer, const LvnRenderArea* scissor)
{
    LVN_ASSERT(commandBuffer && scissor, "commandBuffer and scissor cannot be null");
    const LvnGraphicsContext* graphicsctx = commandBuffer->graphicsctx;
    graphicsctx->implCmdSetScissor(commandBuffer, scissor);
}

void lvnCmdDraw(LvnCommandBuffer* commandBuffer, uint32_t vertexCount, uint32_t instanceCount, uint32_t firstVertex, uint32_t firstInstance)
{
    LVN_ASSERT(commandBuffer, "commandBuffer cannot be null");
    const LvnGraphicsContext* graphicsctx = commandBuffer->graphicsctx;
    graphicsctx->implCmdDraw(commandBuffer, vertexCount, instanceCount, firstVertex, firstInstance);
}

void lvnCmdDrawIndexed(LvnCommandBuffer* commandBuffer, uint32_t indexCount, uint32_t instanceCount, uint32_t firstIndex, int32_t vertexOffset, uint32_t firstInstance)
{
    LVN_ASSERT(commandBuffer, "commandBuffer cannot be null");
    const LvnGraphicsContext* graphicsctx = commandBuffer->graphicsctx;
    graphicsctx->implCmdDrawIndexed(commandBuffer, indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);
}

LvnResult lvnRenderSubmit(const LvnGraphicsContext* graphicsctx, const LvnSubmitInfo* pSubmits, uint32_t submitCount, LvnFence* fence)
{
    LVN_ASSERT(graphicsctx, "graphicsctx cannot be null");
    return graphicsctx->implRenderSubmit(graphicsctx, pSubmits, submitCount, fence);
}

LvnResult lvnRenderPresent(const LvnGraphicsContext* graphicsctx, const LvnPresentInfo* presentInfo)
{
    LVN_ASSERT(graphicsctx && presentInfo, "graphicsctx and presentInfo cannot be null");
    return graphicsctx->implRenderPresent(graphicsctx, presentInfo);
}

const char* lvn_getShaderStageEnumName(LvnShaderStageFlagBits stage)
{
    switch (stage)
    {
        case Lvn_ShaderStageFlag_Vertex:   { return "vertex"; }
        case Lvn_ShaderStageFlag_Fragment: { return "fragment"; }
        case LVN_SHADERSTAGEFLAG_ENUM_MAX: { break; }
    }

    LVN_ASSERT(false, "invalid stage enum value");
    return NULL;
}

// SPIRV
LvnResult lvn_compileShaderGLSLToSPIRV(const LvnGraphicsContext* graphicsctx, const LvnSPIRVCompileInfo* compileInfo, LvnSPIRVData* spirvData)
{
    LVN_ASSERT(graphicsctx && compileInfo && spirvData, "graphicsctx, compileInfo, and spirvData cannot be null");

    LvnResult result = Lvn_Result_Failure;

#ifdef LVN_INCLUDE_GLSLANG
    result = lvn_compileShaderToSPIRV_glslang(graphicsctx, compileInfo, spirvData);
    if (result == Lvn_Result_Success)
        return Lvn_Result_Success;
#endif

    if (result == Lvn_Result_Unsupported)
    {
        LVN_LOG_ERROR(graphicsctx->coreLogger, "[SPIRV] cannot find supported compiler to compile glsl to spirv");
        return Lvn_Result_Unsupported;
    }

    LVN_LOG_ERROR(graphicsctx->coreLogger, "[SPIRV] failed to compile shader from glsl to spirv");
    return Lvn_Result_Failure;
}
