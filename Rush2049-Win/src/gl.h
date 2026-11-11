/* Rush2049-Win/src/gl.h — OpenGL 3.3 core entry points for the Windows app.
 *
 * GL 1.1 functions come straight from opengl32 (SDL_opengl.h declares them);
 * everything newer is loaded once through SDL_GL_GetProcAddress by gl_load()
 * after the context is current. Code calls the usual names (glCreateShader,
 * ...): they are macros onto the loaded pointers. Host code, not game logic. */
#ifndef RUSH_GL_H
#define RUSH_GL_H

#include <SDL.h>
#include <SDL_opengl.h>

#define RUSH_GL_FUNCS(X) \
    X(PFNGLCREATESHADERPROC, glCreateShader) \
    X(PFNGLSHADERSOURCEPROC, glShaderSource) \
    X(PFNGLCOMPILESHADERPROC, glCompileShader) \
    X(PFNGLGETSHADERIVPROC, glGetShaderiv) \
    X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog) \
    X(PFNGLDELETESHADERPROC, glDeleteShader) \
    X(PFNGLCREATEPROGRAMPROC, glCreateProgram) \
    X(PFNGLATTACHSHADERPROC, glAttachShader) \
    X(PFNGLLINKPROGRAMPROC, glLinkProgram) \
    X(PFNGLGETPROGRAMIVPROC, glGetProgramiv) \
    X(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog) \
    X(PFNGLDELETEPROGRAMPROC, glDeleteProgram) \
    X(PFNGLUSEPROGRAMPROC, glUseProgram) \
    X(PFNGLBINDATTRIBLOCATIONPROC, glBindAttribLocation) \
    X(PFNGLBINDFRAGDATALOCATIONPROC, glBindFragDataLocation) \
    X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) \
    X(PFNGLUNIFORM1IPROC, glUniform1i) \
    X(PFNGLUNIFORM1FPROC, glUniform1f) \
    X(PFNGLUNIFORM2FPROC, glUniform2f) \
    X(PFNGLUNIFORM3FPROC, glUniform3f) \
    X(PFNGLUNIFORM4FPROC, glUniform4f) \
    X(PFNGLUNIFORM1IVPROC, glUniform1iv) \
    X(PFNGLUNIFORM4FVPROC, glUniform4fv) \
    X(PFNGLUNIFORM4IVPROC, glUniform4iv) \
    X(PFNGLUNIFORMMATRIX4FVPROC, glUniformMatrix4fv) \
    X(PFNGLGETUNIFORMBLOCKINDEXPROC, glGetUniformBlockIndex) \
    X(PFNGLUNIFORMBLOCKBINDINGPROC, glUniformBlockBinding) \
    X(PFNGLBINDBUFFERBASEPROC, glBindBufferBase) \
    X(PFNGLGENBUFFERSPROC, glGenBuffers) \
    X(PFNGLDELETEBUFFERSPROC, glDeleteBuffers) \
    X(PFNGLBINDBUFFERPROC, glBindBuffer) \
    X(PFNGLBUFFERDATAPROC, glBufferData) \
    X(PFNGLBUFFERSUBDATAPROC, glBufferSubData) \
    X(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays) \
    X(PFNGLDELETEVERTEXARRAYSPROC, glDeleteVertexArrays) \
    X(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray) \
    X(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer) \
    X(PFNGLVERTEXATTRIBIPOINTERPROC, glVertexAttribIPointer) \
    X(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) \
    X(PFNGLDISABLEVERTEXATTRIBARRAYPROC, glDisableVertexAttribArray) \
    X(PFNGLACTIVETEXTUREPROC, glActiveTexture) \
    X(PFNGLGENERATEMIPMAPPROC, glGenerateMipmap) \
    X(PFNGLGENSAMPLERSPROC, glGenSamplers) \
    X(PFNGLDELETESAMPLERSPROC, glDeleteSamplers) \
    X(PFNGLBINDSAMPLERPROC, glBindSampler) \
    X(PFNGLSAMPLERPARAMETERIPROC, glSamplerParameteri) \
    X(PFNGLBLENDFUNCSEPARATEPROC, glBlendFuncSeparate) \
    X(PFNGLBLENDEQUATIONPROC, glBlendEquation) \
    X(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers) \
    X(PFNGLDELETEFRAMEBUFFERSPROC, glDeleteFramebuffers) \
    X(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer) \
    X(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D) \
    X(PFNGLGENRENDERBUFFERSPROC, glGenRenderbuffers) \
    X(PFNGLDELETERENDERBUFFERSPROC, glDeleteRenderbuffers) \
    X(PFNGLBINDRENDERBUFFERPROC, glBindRenderbuffer) \
    X(PFNGLRENDERBUFFERSTORAGEPROC, glRenderbufferStorage) \
    X(PFNGLFRAMEBUFFERRENDERBUFFERPROC, glFramebufferRenderbuffer) \
    X(PFNGLCHECKFRAMEBUFFERSTATUSPROC, glCheckFramebufferStatus)

#define RUSH_GL_DECL(type, name) extern type rgl_##name;
RUSH_GL_FUNCS(RUSH_GL_DECL)
#undef RUSH_GL_DECL

#ifndef RUSH_GL_IMPL
#define glCreateShader rgl_glCreateShader
#define glShaderSource rgl_glShaderSource
#define glCompileShader rgl_glCompileShader
#define glGetShaderiv rgl_glGetShaderiv
#define glGetShaderInfoLog rgl_glGetShaderInfoLog
#define glDeleteShader rgl_glDeleteShader
#define glCreateProgram rgl_glCreateProgram
#define glAttachShader rgl_glAttachShader
#define glLinkProgram rgl_glLinkProgram
#define glGetProgramiv rgl_glGetProgramiv
#define glGetProgramInfoLog rgl_glGetProgramInfoLog
#define glDeleteProgram rgl_glDeleteProgram
#define glUseProgram rgl_glUseProgram
#define glBindAttribLocation rgl_glBindAttribLocation
#define glBindFragDataLocation rgl_glBindFragDataLocation
#define glGetUniformLocation rgl_glGetUniformLocation
#define glUniform1i rgl_glUniform1i
#define glUniform1f rgl_glUniform1f
#define glUniform2f rgl_glUniform2f
#define glUniform3f rgl_glUniform3f
#define glUniform4f rgl_glUniform4f
#define glUniform1iv rgl_glUniform1iv
#define glUniform4fv rgl_glUniform4fv
#define glUniform4iv rgl_glUniform4iv
#define glUniformMatrix4fv rgl_glUniformMatrix4fv
#define glGetUniformBlockIndex rgl_glGetUniformBlockIndex
#define glUniformBlockBinding rgl_glUniformBlockBinding
#define glBindBufferBase rgl_glBindBufferBase
#define glGenBuffers rgl_glGenBuffers
#define glDeleteBuffers rgl_glDeleteBuffers
#define glBindBuffer rgl_glBindBuffer
#define glBufferData rgl_glBufferData
#define glBufferSubData rgl_glBufferSubData
#define glGenVertexArrays rgl_glGenVertexArrays
#define glDeleteVertexArrays rgl_glDeleteVertexArrays
#define glBindVertexArray rgl_glBindVertexArray
#define glVertexAttribPointer rgl_glVertexAttribPointer
#define glVertexAttribIPointer rgl_glVertexAttribIPointer
#define glEnableVertexAttribArray rgl_glEnableVertexAttribArray
#define glDisableVertexAttribArray rgl_glDisableVertexAttribArray
#define glActiveTexture rgl_glActiveTexture
#define glGenerateMipmap rgl_glGenerateMipmap
#define glGenSamplers rgl_glGenSamplers
#define glDeleteSamplers rgl_glDeleteSamplers
#define glBindSampler rgl_glBindSampler
#define glSamplerParameteri rgl_glSamplerParameteri
#define glBlendFuncSeparate rgl_glBlendFuncSeparate
#define glBlendEquation rgl_glBlendEquation
#define glGenFramebuffers rgl_glGenFramebuffers
#define glDeleteFramebuffers rgl_glDeleteFramebuffers
#define glBindFramebuffer rgl_glBindFramebuffer
#define glFramebufferTexture2D rgl_glFramebufferTexture2D
#define glGenRenderbuffers rgl_glGenRenderbuffers
#define glDeleteRenderbuffers rgl_glDeleteRenderbuffers
#define glBindRenderbuffer rgl_glBindRenderbuffer
#define glRenderbufferStorage rgl_glRenderbufferStorage
#define glFramebufferRenderbuffer rgl_glFramebufferRenderbuffer
#define glCheckFramebufferStatus rgl_glCheckFramebufferStatus
#endif

/* Load every entry point above; 0 ok, -1 (and a message on stderr) if any is missing. */
int gl_load(void);

/* Compile + link a vertex/fragment program (GLSL 330 core sources); 0 on error
 * (log on stderr). `what` names it in the log. */
GLuint gl_program(const char *what, const char *vs, const char *fs);

/* RGBA8 texture from straight-alpha pixels (w*h*4 bytes). */
GLuint gl_texture_rgba(int w, int h, const unsigned char *rgba);

#endif
