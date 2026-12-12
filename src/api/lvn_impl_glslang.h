#ifndef HG_LVN_IMPL_GLSLANG_H
#define HG_LVN_IMPL_GLSLANG_H

#include "lvn_graphics_internal.h"

LvnResult lvn_glslangLoadLibrary(LvnGraphicsContext* graphicsctx);
void      lvn_glslangUnloadLibrary(LvnGraphicsContext* graphicsctx);
LvnResult lvn_glslangCompileShaderToSPIRV(const LvnGraphicsContext* graphicsctx, const LvnSPIRVCompileInfo* compileInfo, LvnSPIRVData* spirvData);


#endif // !HG_LVN_IMPL_GLSLANG_H
