#ifndef GLFUNCTIONS_HPP
#define GLFUNCTIONS_HPP

#include <GL/glcorearb.h>

// The bundled raylib is built for OpenGL 3.3 and gets a 3.3 context, so the
// compute and storage-buffer entry points are loaded here at runtime through
// the context's proc-address function (glfwGetProcAddress in the app). They
// work on a 4.3+ context, or on an older one that exposes the ARB extensions.
namespace gl {

using Proc = void (*)();
using Loader = Proc (*)(const char *name);

#define GL_FUNCTIONS(X)                                                        \
	X(PFNGLGETINTEGERVPROC, GetIntegerv)                                       \
	X(PFNGLGETSTRINGIPROC, GetStringi)                                         \
	X(PFNGLCREATESHADERPROC, CreateShader)                                     \
	X(PFNGLSHADERSOURCEPROC, ShaderSource)                                     \
	X(PFNGLCOMPILESHADERPROC, CompileShader)                                   \
	X(PFNGLGETSHADERIVPROC, GetShaderiv)                                       \
	X(PFNGLGETSHADERINFOLOGPROC, GetShaderInfoLog)                             \
	X(PFNGLDELETESHADERPROC, DeleteShader)                                     \
	X(PFNGLCREATEPROGRAMPROC, CreateProgram)                                   \
	X(PFNGLATTACHSHADERPROC, AttachShader)                                     \
	X(PFNGLLINKPROGRAMPROC, LinkProgram)                                       \
	X(PFNGLGETPROGRAMIVPROC, GetProgramiv)                                     \
	X(PFNGLGETPROGRAMINFOLOGPROC, GetProgramInfoLog)                           \
	X(PFNGLDELETEPROGRAMPROC, DeleteProgram)                                   \
	X(PFNGLUSEPROGRAMPROC, UseProgram)                                         \
	X(PFNGLGETUNIFORMLOCATIONPROC, GetUniformLocation)                         \
	X(PFNGLUNIFORM1UIPROC, Uniform1ui)                                         \
	X(PFNGLUNIFORM2UIPROC, Uniform2ui)                                         \
	X(PFNGLUNIFORM1FPROC, Uniform1f)                                           \
	X(PFNGLUNIFORM2FPROC, Uniform2f)                                           \
	X(PFNGLUNIFORM4FVPROC, Uniform4fv)                                         \
	X(PFNGLUNIFORMMATRIX4FVPROC, UniformMatrix4fv)                             \
	X(PFNGLGENBUFFERSPROC, GenBuffers)                                         \
	X(PFNGLDELETEBUFFERSPROC, DeleteBuffers)                                   \
	X(PFNGLBINDBUFFERPROC, BindBuffer)                                         \
	X(PFNGLBUFFERDATAPROC, BufferData)                                         \
	X(PFNGLBUFFERSUBDATAPROC, BufferSubData)                                   \
	X(PFNGLGETBUFFERSUBDATAPROC, GetBufferSubData)                             \
	X(PFNGLBINDBUFFERBASEPROC, BindBufferBase)                                 \
	X(PFNGLDISPATCHCOMPUTEPROC, DispatchCompute)                               \
	X(PFNGLMEMORYBARRIERPROC, MemoryBarrier)                                   \
	X(PFNGLGENVERTEXARRAYSPROC, GenVertexArrays)                               \
	X(PFNGLDELETEVERTEXARRAYSPROC, DeleteVertexArrays)                         \
	X(PFNGLBINDVERTEXARRAYPROC, BindVertexArray)                               \
	X(PFNGLDRAWARRAYSINSTANCEDPROC, DrawArraysInstanced)                       \
	X(PFNGLFINISHPROC, Finish)

#define GL_DECLARE_FUNCTION(type, name) extern type name;
GL_FUNCTIONS(GL_DECLARE_FUNCTION)
#undef GL_DECLARE_FUNCTION

// Loads every function and checks compute shaders are usable.
bool load(Loader loader) noexcept;
// #version line (plus extension directives on pre-4.3 contexts) to put in
// front of every shader for the given stage.
const char *shaderHeader(GLenum stage) noexcept;

} // namespace gl

#endif // GLFUNCTIONS_HPP
