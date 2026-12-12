#include "lvn_impl_glslang.h"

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

LvnResult lvn_glslangLoadLibrary(LvnGraphicsContext* graphicsctx)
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

#ifdef LVN_GLSLANG_STATIC_LINKING
    glslangBackend->glslang_initialize_process = glslang_initialize_process;
    glslangBackend->glslang_finalize_process = glslang_finalize_process;
    glslangBackend->glslang_shader_create = glslang_shader_create;
    glslangBackend->glslang_shader_delete = glslang_shader_delete;
    glslangBackend->glslang_shader_set_preamble = glslang_shader_set_preamble;
    glslangBackend->glslang_shader_shift_binding = glslang_shader_shift_binding;
    glslangBackend->glslang_shader_shift_binding_for_set = glslang_shader_shift_binding_for_set;
    glslangBackend->glslang_shader_set_options = glslang_shader_set_options;
    glslangBackend->glslang_shader_set_glsl_version = glslang_shader_set_glsl_version;
    glslangBackend->glslang_shader_preprocess = glslang_shader_preprocess;
    glslangBackend->glslang_shader_parse = glslang_shader_parse;
    glslangBackend->glslang_shader_get_preprocessed_code = glslang_shader_get_preprocessed_code;
    glslangBackend->glslang_shader_get_info_log = glslang_shader_get_info_log;
    glslangBackend->glslang_shader_get_info_debug_log = glslang_shader_get_info_debug_log;
    glslangBackend->glslang_program_create = glslang_program_create;
    glslangBackend->glslang_program_delete = glslang_program_delete;
    glslangBackend->glslang_program_add_shader = glslang_program_add_shader;
    glslangBackend->glslang_program_link = glslang_program_link;
    glslangBackend->glslang_program_add_source_text = glslang_program_add_source_text;
    glslangBackend->glslang_program_set_source_file = glslang_program_set_source_file;
    glslangBackend->glslang_program_map_io = glslang_program_map_io;
    glslangBackend->glslang_program_SPIRV_generate = glslang_program_SPIRV_generate;
    glslangBackend->glslang_program_SPIRV_generate_with_options = glslang_program_SPIRV_generate_with_options;
    glslangBackend->glslang_program_SPIRV_get_size = glslang_program_SPIRV_get_size;
    glslangBackend->glslang_program_SPIRV_get = glslang_program_SPIRV_get;
    glslangBackend->glslang_program_SPIRV_get_ptr = glslang_program_SPIRV_get_ptr;
    glslangBackend->glslang_program_SPIRV_get_messages = glslang_program_SPIRV_get_messages;
    glslangBackend->glslang_program_get_info_log = glslang_program_get_info_log;
    glslangBackend->glslang_program_get_info_debug_log = glslang_program_get_info_debug_log;
    (void)s_LvnGlslangLibNames; // avoids warning for unuesed variable
#else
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
#endif // LVN_GLSLANG_STATIC_LINKING

    glslangBackend->glslang_initialize_process();

    return Lvn_Result_Success;

fail_cleanup:
    if (glslangBackend)
    {
        if (glslangBackend->handle) { lvn_platformFreeModule(glslangBackend->handle); }
        lvn_free(glslangBackend);
    }
    return errResult;
}

void lvn_glslangUnloadLibrary(LvnGraphicsContext* graphicsctx)
{
    LVN_ASSERT(graphicsctx, "graphicsctx cannot be null");

    LvnGlslangBackend* glslangBackend = (LvnGlslangBackend*) graphicsctx->implGlslangBackend;

    glslangBackend->glslang_finalize_process();

    if (glslangBackend->handle) { lvn_platformFreeModule(glslangBackend->handle); }
    lvn_free(glslangBackend);

    graphicsctx->implGlslangBackend = NULL;
}

LvnResult lvn_glslangCompileShaderToSPIRV(const LvnGraphicsContext* graphicsctx, const LvnSPIRVCompileInfo* compileInfo, LvnSPIRVData* spirvData)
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

    return Lvn_Result_Success;

fail_cleanup:
    if (spirvData->data) { lvn_free(spirvData->data); }
    if (program) { glslangBackend->glslang_program_delete(program); }
    if (shader) { glslangBackend->glslang_shader_delete(shader); }
    return errResult;
}

#endif // LVN_INCLUDE_GLSLANG
