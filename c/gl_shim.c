#include "gl_shim.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <GL/gl.h>
#include <immintrin.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Extra GL/ES3/WGL constants not in Windows GL/gl.h */
#ifndef GL_FRAMEBUFFER
#define GL_FRAMEBUFFER                  0x8D40
#define GL_READ_FRAMEBUFFER             0x8CA8
#define GL_DRAW_FRAMEBUFFER             0x8CA9
#define GL_RENDERBUFFER                 0x8D41
#define GL_COLOR_ATTACHMENT0            0x8CE0
#define GL_DEPTH_STENCIL_ATTACHMENT     0x821A
#define GL_DEPTH_ATTACHMENT             0x8D00
#define GL_STENCIL_ATTACHMENT           0x8D20
#define GL_DEPTH24_STENCIL8             0x88F0
#define GL_FRAMEBUFFER_COMPLETE         0x8CD5
#define GL_FRAMEBUFFER_BINDING          0x8CA6
#define GL_ARRAY_BUFFER                 0x8892
#define GL_ELEMENT_ARRAY_BUFFER         0x8893
#define GL_ARRAY_BUFFER_BINDING         0x8894
#define GL_ELEMENT_ARRAY_BUFFER_BINDING 0x8895
#define GL_DYNAMIC_DRAW                 0x88E8
#define GL_CLAMP_TO_EDGE                0x812F
#define GL_TEXTURE_EXTERNAL_OES         0x8D65
#define GL_NUM_COMPRESSED_TEXTURE_FORMATS 0x86A2
#define GL_MAX_VERTEX_ATTRIBS           0x8869
#define GL_MAX_TEXTURE_IMAGE_UNITS      0x8872
#define GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS 0x8B4D
#define GL_MAX_VERTEX_UNIFORM_VECTORS   0x8DFB
#define GL_MAX_VARYING_VECTORS          0x8DFC
#define GL_MAX_FRAGMENT_UNIFORM_VECTORS 0x8DFD
#define GL_MAX_RENDERBUFFER_SIZE        0x84E8
#define GL_MAJOR_VERSION                0x821B
#define GL_MINOR_VERSION                0x821C
#define GL_ALREADY_SIGNALED             0x911A
#define GL_HALF_FLOAT                   0x140B
#define GL_HALF_FLOAT_OES               0x8D61
#define GL_NUM_EXTENSIONS               0x821D
#define GL_SHADER_COMPILER              0x8DFA
#define GL_MAX_TEXTURE_SIZE_VAL         0x0D33
#endif

#ifndef WGL_CONTEXT_MAJOR_VERSION_ARB
#define WGL_CONTEXT_MAJOR_VERSION_ARB   0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB   0x2092
#define WGL_CONTEXT_PROFILE_MASK_ARB    0x9126
#define WGL_CONTEXT_ES2_PROFILE_BIT_EXT 0x0004
#endif

typedef char GLchar;
typedef ptrdiff_t GLintptr;
typedef ptrdiff_t GLsizeiptr;
typedef int64_t GLint64;
typedef uint64_t GLuint64;
typedef void* GLsync;

/* WGL function pointer */
typedef HGLRC (WINAPI *PFN_wglCreateContextAttribsARB)(HDC, HGLRC, const int*);

/* Dynamically resolved GL/ES3 procs */
typedef void (APIENTRY *PFN_glActiveTexture)(GLenum);
typedef void (APIENTRY *PFN_glAttachShader)(GLuint, GLuint);
typedef void (APIENTRY *PFN_glBindAttribLocation)(GLuint, GLuint, const GLchar*);
typedef void (APIENTRY *PFN_glBindBuffer)(GLenum, GLuint);
typedef void (APIENTRY *PFN_glBindBufferBase)(GLenum, GLuint, GLuint);
typedef void (APIENTRY *PFN_glBindBufferRange)(GLenum, GLuint, GLuint, GLintptr, GLsizeiptr);
typedef void (APIENTRY *PFN_glBindFramebuffer)(GLenum, GLuint);
typedef void (APIENTRY *PFN_glBindRenderbuffer)(GLenum, GLuint);
typedef void (APIENTRY *PFN_glBindSampler)(GLuint, GLuint);
typedef void (APIENTRY *PFN_glBindVertexArray)(GLuint);
typedef void (APIENTRY *PFN_glBlendColor)(GLfloat, GLfloat, GLfloat, GLfloat);
typedef void (APIENTRY *PFN_glBlendEquation)(GLenum);
typedef void (APIENTRY *PFN_glBlendEquationSeparate)(GLenum, GLenum);
typedef void (APIENTRY *PFN_glBlendFuncSeparate)(GLenum, GLenum, GLenum, GLenum);
typedef void (APIENTRY *PFN_glBlitFramebuffer)(GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum);
typedef void (APIENTRY *PFN_glBufferData)(GLenum, GLsizeiptr, const void*, GLenum);
typedef void (APIENTRY *PFN_glBufferSubData)(GLenum, GLintptr, GLsizeiptr, const void*);
typedef GLenum (APIENTRY *PFN_glCheckFramebufferStatus)(GLenum);
typedef void (APIENTRY *PFN_glClearDepthf)(GLfloat);
typedef void (APIENTRY *PFN_glCompileShader)(GLuint);
typedef void (APIENTRY *PFN_glCompressedTexImage2D)(GLenum, GLint, GLenum, GLsizei, GLsizei, GLint, GLsizei, const void*);
typedef void (APIENTRY *PFN_glCompressedTexSubImage2D)(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLsizei, const void*);
typedef void (APIENTRY *PFN_glCopyBufferSubData)(GLenum, GLenum, GLintptr, GLintptr, GLsizeiptr);
typedef GLuint (APIENTRY *PFN_glCreateProgram)(void);
typedef GLuint (APIENTRY *PFN_glCreateShader)(GLenum);
typedef void (APIENTRY *PFN_glDeleteBuffers)(GLsizei, const GLuint*);
typedef void (APIENTRY *PFN_glDeleteFramebuffers)(GLsizei, const GLuint*);
typedef void (APIENTRY *PFN_glDeleteProgram)(GLuint);
typedef void (APIENTRY *PFN_glDeleteQueries)(GLsizei, const GLuint*);
typedef void (APIENTRY *PFN_glDeleteRenderbuffers)(GLsizei, const GLuint*);
typedef void (APIENTRY *PFN_glDeleteSamplers)(GLsizei, const GLuint*);
typedef void (APIENTRY *PFN_glDeleteShader)(GLuint);
typedef void (APIENTRY *PFN_glDeleteVertexArrays)(GLsizei, const GLuint*);
typedef void (APIENTRY *PFN_glDepthRangef)(GLfloat, GLfloat);
typedef void (APIENTRY *PFN_glDetachShader)(GLuint, GLuint);
typedef void (APIENTRY *PFN_glDisableVertexAttribArray)(GLuint);
typedef void (APIENTRY *PFN_glDrawArraysInstanced)(GLenum, GLint, GLsizei, GLsizei);
typedef void (APIENTRY *PFN_glDrawBuffers)(GLsizei, const GLenum*);
typedef void (APIENTRY *PFN_glDrawElementsInstanced)(GLenum, GLsizei, GLenum, const void*, GLsizei);
typedef void (APIENTRY *PFN_glEnableVertexAttribArray)(GLuint);
typedef void (APIENTRY *PFN_glFramebufferRenderbuffer)(GLenum, GLenum, GLenum, GLuint);
typedef void (APIENTRY *PFN_glFramebufferTexture2D)(GLenum, GLenum, GLenum, GLuint, GLint);
typedef void (APIENTRY *PFN_glGenBuffers)(GLsizei, GLuint*);
typedef void (APIENTRY *PFN_glGenerateMipmap)(GLenum);
typedef void (APIENTRY *PFN_glGenFramebuffers)(GLsizei, GLuint*);
typedef void (APIENTRY *PFN_glGenQueries)(GLsizei, GLuint*);
typedef void (APIENTRY *PFN_glGenRenderbuffers)(GLsizei, GLuint*);
typedef void (APIENTRY *PFN_glGenSamplers)(GLsizei, GLuint*);
typedef void (APIENTRY *PFN_glGenVertexArrays)(GLsizei, GLuint*);
typedef void (APIENTRY *PFN_glGetActiveAttrib)(GLuint, GLuint, GLsizei, GLsizei*, GLint*, GLenum*, GLchar*);
typedef void (APIENTRY *PFN_glGetActiveUniform)(GLuint, GLuint, GLsizei, GLsizei*, GLint*, GLenum*, GLchar*);
typedef void (APIENTRY *PFN_glGetAttachedShaders)(GLuint, GLsizei, GLsizei*, GLuint*);
typedef GLint (APIENTRY *PFN_glGetAttribLocation)(GLuint, const GLchar*);
typedef void (APIENTRY *PFN_glGetBufferParameteriv)(GLenum, GLenum, GLint*);
typedef GLint (APIENTRY *PFN_glGetFragDataLocation)(GLuint, const GLchar*);
typedef void (APIENTRY *PFN_glGetActiveUniformBlockiv)(GLuint, GLuint, GLenum, GLint*);
typedef void (APIENTRY *PFN_glGetActiveUniformBlockName)(GLuint, GLuint, GLsizei, GLsizei*, GLchar*);
typedef void (APIENTRY *PFN_glGetActiveUniformsiv)(GLuint, GLsizei, const GLuint*, GLenum, GLint*);
typedef void (APIENTRY *PFN_glGetFramebufferAttachmentParameteriv)(GLenum, GLenum, GLenum, GLint*);
typedef void (APIENTRY *PFN_glGetInteger64v)(GLenum, GLint64*);
typedef void (APIENTRY *PFN_glGetIntegeri_v)(GLenum, GLuint, GLint*);
typedef void (APIENTRY *PFN_glGetInternalformativ)(GLenum, GLenum, GLenum, GLsizei, GLint*);
typedef void (APIENTRY *PFN_glGetProgramInfoLog)(GLuint, GLsizei, GLsizei*, GLchar*);
typedef void (APIENTRY *PFN_glGetProgramiv)(GLuint, GLenum, GLint*);
typedef void (APIENTRY *PFN_glGetRenderbufferParameteriv)(GLenum, GLenum, GLint*);
typedef void (APIENTRY *PFN_glGetShaderInfoLog)(GLuint, GLsizei, GLsizei*, GLchar*);
typedef void (APIENTRY *PFN_glGetShaderiv)(GLuint, GLenum, GLint*);
typedef void (APIENTRY *PFN_glGetShaderPrecisionFormat)(GLenum, GLenum, GLint*, GLint*);
typedef GLuint (APIENTRY *PFN_glGetUniformBlockIndex)(GLuint, const GLchar*);
typedef GLint (APIENTRY *PFN_glGetUniformLocation)(GLuint, const GLchar*);
typedef void (APIENTRY *PFN_glGetVertexAttribiv)(GLuint, GLenum, GLint*);
typedef void (APIENTRY *PFN_glInvalidateFramebuffer)(GLenum, GLsizei, const GLenum*);
typedef void (APIENTRY *PFN_glInvalidateSubFramebuffer)(GLenum, GLsizei, const GLenum*, GLint, GLint, GLsizei, GLsizei);
typedef GLboolean (APIENTRY *PFN_glIsBuffer)(GLuint);
typedef GLboolean (APIENTRY *PFN_glIsFramebuffer)(GLuint);
typedef GLboolean (APIENTRY *PFN_glIsProgram)(GLuint);
typedef GLboolean (APIENTRY *PFN_glIsRenderbuffer)(GLuint);
typedef GLboolean (APIENTRY *PFN_glIsShader)(GLuint);
typedef GLboolean (APIENTRY *PFN_glIsVertexArray)(GLuint);
typedef void (APIENTRY *PFN_glLinkProgram)(GLuint);
typedef void (APIENTRY *PFN_glProgramParameteri)(GLuint, GLenum, GLint);
typedef void (APIENTRY *PFN_glReleaseShaderCompiler)(void);
typedef void (APIENTRY *PFN_glRenderbufferStorage)(GLenum, GLenum, GLsizei, GLsizei);
typedef void (APIENTRY *PFN_glRenderbufferStorageMultisample)(GLenum, GLsizei, GLenum, GLsizei, GLsizei);
typedef void (APIENTRY *PFN_glSampleCoverage)(GLfloat, GLboolean);
typedef void (APIENTRY *PFN_glSamplerParameterf)(GLuint, GLenum, GLfloat);
typedef void (APIENTRY *PFN_glSamplerParameteri)(GLuint, GLenum, GLint);
typedef void (APIENTRY *PFN_glSamplerParameterfv)(GLuint, GLenum, const GLfloat*);
typedef void (APIENTRY *PFN_glSamplerParameteriv)(GLuint, GLenum, const GLint*);
typedef void (APIENTRY *PFN_glShaderSource)(GLuint, GLsizei, const GLchar* const*, const GLint*);
typedef void (APIENTRY *PFN_glStencilFuncSeparate)(GLenum, GLenum, GLint, GLuint);
typedef void (APIENTRY *PFN_glStencilMaskSeparate)(GLenum, GLuint);
typedef void (APIENTRY *PFN_glStencilOpSeparate)(GLenum, GLenum, GLenum, GLenum);
typedef void (APIENTRY *PFN_glTexStorage2D)(GLenum, GLsizei, GLenum, GLsizei, GLsizei);
typedef void (APIENTRY *PFN_glUniform1f)(GLint, GLfloat);
typedef void (APIENTRY *PFN_glUniform1fv)(GLint, GLsizei, const GLfloat*);
typedef void (APIENTRY *PFN_glUniform1i)(GLint, GLint);
typedef void (APIENTRY *PFN_glUniform1iv)(GLint, GLsizei, const GLint*);
typedef void (APIENTRY *PFN_glUniform1ui)(GLint, GLuint);
typedef void (APIENTRY *PFN_glUniform1uiv)(GLint, GLsizei, const GLuint*);
typedef void (APIENTRY *PFN_glUniform2f)(GLint, GLfloat, GLfloat);
typedef void (APIENTRY *PFN_glUniform2fv)(GLint, GLsizei, const GLfloat*);
typedef void (APIENTRY *PFN_glUniform2i)(GLint, GLint, GLint);
typedef void (APIENTRY *PFN_glUniform2iv)(GLint, GLsizei, const GLint*);
typedef void (APIENTRY *PFN_glUniform2ui)(GLint, GLuint, GLuint);
typedef void (APIENTRY *PFN_glUniform2uiv)(GLint, GLsizei, const GLuint*);
typedef void (APIENTRY *PFN_glUniform3f)(GLint, GLfloat, GLfloat, GLfloat);
typedef void (APIENTRY *PFN_glUniform3fv)(GLint, GLsizei, const GLfloat*);
typedef void (APIENTRY *PFN_glUniform3i)(GLint, GLint, GLint, GLint);
typedef void (APIENTRY *PFN_glUniform3iv)(GLint, GLsizei, const GLint*);
typedef void (APIENTRY *PFN_glUniform3ui)(GLint, GLuint, GLuint, GLuint);
typedef void (APIENTRY *PFN_glUniform3uiv)(GLint, GLsizei, const GLuint*);
typedef void (APIENTRY *PFN_glUniform4f)(GLint, GLfloat, GLfloat, GLfloat, GLfloat);
typedef void (APIENTRY *PFN_glUniform4fv)(GLint, GLsizei, const GLfloat*);
typedef void (APIENTRY *PFN_glUniform4i)(GLint, GLint, GLint, GLint, GLint);
typedef void (APIENTRY *PFN_glUniform4iv)(GLint, GLsizei, const GLint*);
typedef void (APIENTRY *PFN_glUniform4ui)(GLint, GLuint, GLuint, GLuint, GLuint);
typedef void (APIENTRY *PFN_glUniform4uiv)(GLint, GLsizei, const GLuint*);
typedef void (APIENTRY *PFN_glUniformBlockBinding)(GLuint, GLuint, GLuint);
typedef void (APIENTRY *PFN_glUniformMatrix2fv)(GLint, GLsizei, GLboolean, const GLfloat*);
typedef void (APIENTRY *PFN_glUniformMatrix3fv)(GLint, GLsizei, GLboolean, const GLfloat*);
typedef void (APIENTRY *PFN_glUniformMatrix4fv)(GLint, GLsizei, GLboolean, const GLfloat*);
typedef void (APIENTRY *PFN_glUniformMatrix2x3fv)(GLint, GLsizei, GLboolean, const GLfloat*);
typedef void (APIENTRY *PFN_glUniformMatrix3x2fv)(GLint, GLsizei, GLboolean, const GLfloat*);
typedef void (APIENTRY *PFN_glUniformMatrix2x4fv)(GLint, GLsizei, GLboolean, const GLfloat*);
typedef void (APIENTRY *PFN_glUniformMatrix4x2fv)(GLint, GLsizei, GLboolean, const GLfloat*);
typedef void (APIENTRY *PFN_glUniformMatrix3x4fv)(GLint, GLsizei, GLboolean, const GLfloat*);
typedef void (APIENTRY *PFN_glUniformMatrix4x3fv)(GLint, GLsizei, GLboolean, const GLfloat*);
typedef void (APIENTRY *PFN_glUseProgram)(GLuint);
typedef void (APIENTRY *PFN_glValidateProgram)(GLuint);
typedef void (APIENTRY *PFN_glVertexAttrib1f)(GLuint, GLfloat);
typedef void (APIENTRY *PFN_glVertexAttrib1fv)(GLuint, const GLfloat*);
typedef void (APIENTRY *PFN_glVertexAttrib2f)(GLuint, GLfloat, GLfloat);
typedef void (APIENTRY *PFN_glVertexAttrib2fv)(GLuint, const GLfloat*);
typedef void (APIENTRY *PFN_glVertexAttrib3f)(GLuint, GLfloat, GLfloat, GLfloat);
typedef void (APIENTRY *PFN_glVertexAttrib3fv)(GLuint, const GLfloat*);
typedef void (APIENTRY *PFN_glVertexAttrib4f)(GLuint, GLfloat, GLfloat, GLfloat, GLfloat);
typedef void (APIENTRY *PFN_glVertexAttrib4fv)(GLuint, const GLfloat*);
typedef void (APIENTRY *PFN_glVertexAttribDivisor)(GLuint, GLuint);
typedef void (APIENTRY *PFN_glVertexAttribIPointer)(GLuint, GLint, GLenum, GLsizei, const void*);
typedef void (APIENTRY *PFN_glVertexAttribPointer)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);
typedef void (APIENTRY *PFN_glBeginQuery)(GLenum, GLuint);
typedef void (APIENTRY *PFN_glEndQuery)(GLenum);
typedef void (APIENTRY *PFN_glGetQueryiv)(GLenum, GLenum, GLint*);
typedef void (APIENTRY *PFN_glGetQueryObjectuiv)(GLuint, GLenum, GLuint*);
typedef GLboolean (APIENTRY *PFN_glIsQuery)(GLuint);
typedef void (APIENTRY *PFN_glClearBufferiv)(GLenum, GLint, const GLint*);
typedef void (APIENTRY *PFN_glClearBufferuiv)(GLenum, GLint, const GLuint*);
typedef void (APIENTRY *PFN_glClearBufferfv)(GLenum, GLint, const GLfloat*);
typedef void (APIENTRY *PFN_glClearBufferfi)(GLenum, GLint, GLfloat, GLint);

#define GL_PROC_LIST(X) \
    X(glActiveTexture) X(glAttachShader) X(glBindAttribLocation) \
    X(glBindBuffer) X(glBindBufferBase) X(glBindBufferRange) \
    X(glBindFramebuffer) X(glBindRenderbuffer) X(glBindSampler) X(glBindVertexArray) \
    X(glBlendColor) X(glBlendEquation) X(glBlendEquationSeparate) X(glBlendFuncSeparate) \
    X(glBlitFramebuffer) X(glBufferData) X(glBufferSubData) X(glCheckFramebufferStatus) \
    X(glClearDepthf) X(glCompileShader) X(glCompressedTexImage2D) X(glCompressedTexSubImage2D) \
    X(glCopyBufferSubData) X(glCreateProgram) X(glCreateShader) \
    X(glDeleteBuffers) X(glDeleteFramebuffers) X(glDeleteProgram) X(glDeleteQueries) \
    X(glDeleteRenderbuffers) X(glDeleteSamplers) X(glDeleteShader) X(glDeleteVertexArrays) \
    X(glDepthRangef) X(glDetachShader) X(glDisableVertexAttribArray) \
    X(glDrawArraysInstanced) X(glDrawBuffers) X(glDrawElementsInstanced) \
    X(glEnableVertexAttribArray) X(glFramebufferRenderbuffer) X(glFramebufferTexture2D) \
    X(glGenBuffers) X(glGenerateMipmap) X(glGenFramebuffers) X(glGenQueries) \
    X(glGenRenderbuffers) X(glGenSamplers) X(glGenVertexArrays) \
    X(glGetActiveAttrib) X(glGetActiveUniform) X(glGetAttachedShaders) X(glGetAttribLocation) \
    X(glGetBufferParameteriv) X(glGetFragDataLocation) X(glGetActiveUniformBlockiv) X(glGetActiveUniformBlockName) X(glGetActiveUniformsiv) X(glGetFramebufferAttachmentParameteriv) \
    X(glGetInteger64v) X(glGetIntegeri_v) X(glGetInternalformativ) \
    X(glGetProgramInfoLog) X(glGetProgramiv) X(glGetRenderbufferParameteriv) \
    X(glGetShaderInfoLog) X(glGetShaderiv) X(glGetShaderPrecisionFormat) \
    X(glGetUniformBlockIndex) X(glGetUniformLocation) X(glGetVertexAttribiv) \
    X(glInvalidateFramebuffer) X(glInvalidateSubFramebuffer) \
    X(glIsBuffer) X(glIsFramebuffer) X(glIsProgram) X(glIsRenderbuffer) X(glIsShader) X(glIsVertexArray) \
    X(glLinkProgram) X(glProgramParameteri) X(glReleaseShaderCompiler) \
    X(glRenderbufferStorage) X(glRenderbufferStorageMultisample) \
    X(glSampleCoverage) X(glSamplerParameterf) X(glSamplerParameteri) \
    X(glSamplerParameterfv) X(glSamplerParameteriv) X(glShaderSource) \
    X(glStencilFuncSeparate) X(glStencilMaskSeparate) X(glStencilOpSeparate) \
    X(glTexStorage2D) \
    X(glUniform1f) X(glUniform1fv) X(glUniform1i) X(glUniform1iv) X(glUniform1ui) X(glUniform1uiv) \
    X(glUniform2f) X(glUniform2fv) X(glUniform2i) X(glUniform2iv) X(glUniform2ui) X(glUniform2uiv) \
    X(glUniform3f) X(glUniform3fv) X(glUniform3i) X(glUniform3iv) X(glUniform3ui) X(glUniform3uiv) \
    X(glUniform4f) X(glUniform4fv) X(glUniform4i) X(glUniform4iv) X(glUniform4ui) X(glUniform4uiv) \
    X(glUniformBlockBinding) \
    X(glUniformMatrix2fv) X(glUniformMatrix3fv) X(glUniformMatrix4fv) \
    X(glUniformMatrix2x3fv) X(glUniformMatrix3x2fv) X(glUniformMatrix2x4fv) \
    X(glUniformMatrix4x2fv) X(glUniformMatrix3x4fv) X(glUniformMatrix4x3fv) \
    X(glUseProgram) X(glValidateProgram) \
    X(glVertexAttrib1f) X(glVertexAttrib1fv) X(glVertexAttrib2f) X(glVertexAttrib2fv) \
    X(glVertexAttrib3f) X(glVertexAttrib3fv) X(glVertexAttrib4f) X(glVertexAttrib4fv) \
    X(glVertexAttribDivisor) X(glVertexAttribIPointer) X(glVertexAttribPointer) \
    X(glBeginQuery) X(glEndQuery) X(glGetQueryiv) X(glGetQueryObjectuiv) X(glIsQuery) \
    X(glClearBufferiv) X(glClearBufferuiv) X(glClearBufferfv) X(glClearBufferfi)

#define DECL_PROC(name) static PFN_##name p_##name = NULL;
GL_PROC_LIST(DECL_PROC)
#undef DECL_PROC

/* Global WGL & state */
static int g_initialized = 0;
static int g_use_hw = 0;
static int g_gl_mode_pref = 0; /* 0=auto, 1=hw, 2=sw_cpu */
static int g_is_es = 0;
static int g_has_oes_ext = 0;
static HWND g_hwnd = NULL;
static HDC g_hdc = NULL;
static HGLRC g_hrc = NULL;
static HWND g_present_hwnd = NULL;
static HDC g_present_hdc = NULL;
static int g_present_ready = 0;   /* 1 = GL swapchain on window, -1 = GL unusable -> GDI */
static HMODULE g_gl_dll = NULL;
static PFN_wglCreateContextAttribsARB p_wglCreateContextAttribsARB = NULL;

static uint32_t g_next_dummy_id = 1;
static uint64_t g_next_sync_id = 1;

/* CPU software fallback clear color */
static uint8_t g_clear_r = 0, g_clear_g = 0, g_clear_b = 0, g_clear_a = 255;

#define MAX_CBS         2048
#define MAX_SURFS       4096
#define MAX_CTXS        256
#define MAX_TEX_ALIASES 4096
#define MAX_RB_ALIASES  1024

typedef struct {
    uint32_t id;
    uint32_t w;
    uint32_t h;
    uint32_t fmt;
    GLuint tex;
    GLuint fbo;
    GLuint depth_rb;
    uint8_t* cpu_rgba;
    int used;
} CbEntry;

typedef struct {
    uint32_t surf_id;
    uint32_t cb_id;
    int used;
} SurfEntry;

#define MAX_CTX_VAOS 64
#define MAX_BUF_SHADOW 8192

typedef struct {
    uint32_t id;
    uint32_t ebo;
    uint16_t enabled_mask;
    uint32_t attrib_vbo[16];
    int used;
} VaoShadow;

typedef struct {
    uint32_t ctx_id;
    HGLRC hrc;
    int owns_hrc;
    GLuint draw_fbo;
    GLuint active_draw_fbo;
    GLuint client_vbo[16];
    uint32_t client_vbo_size[16];
    GLuint client_ebo;
    uint32_t client_ebo_size;
    uint32_t bound_ab;
    uint32_t bound_vao;
    VaoShadow vaos[MAX_CTX_VAOS];
    uint32_t draw_surf;
    uint32_t draw_cb;
    uint32_t bound_cb_on_fbo;
    GLuint guest_fbo;
    uint32_t active_unit;
    uint32_t bound_tex_2d[16];
    uint32_t bound_tex_ext[16];
    uint32_t last_tex_target[16];
    uint32_t current_prog;
    uint32_t bound_rb;
    int used;
} CtxEntry;

static uint32_t g_buf_size[MAX_BUF_SHADOW];
static uint8_t  g_buf_alive[MAX_BUF_SHADOW];

static VaoShadow* get_vao_shadow(CtxEntry* c, uint32_t vao_id) {
    if (vao_id == 0) {
        c->vaos[0].used = 1;
        c->vaos[0].id = 0;
        return &c->vaos[0];
    }
    int free_slot = -1;
    for (int i = 1; i < MAX_CTX_VAOS; ++i) {
        if (c->vaos[i].used && c->vaos[i].id == vao_id) return &c->vaos[i];
        if (!c->vaos[i].used && free_slot < 0) free_slot = i;
    }
    int slot = (free_slot >= 0) ? free_slot : 0;
    if (slot > 0) {
        memset(&c->vaos[slot], 0, sizeof(VaoShadow));
        c->vaos[slot].used = 1;
        c->vaos[slot].id = vao_id;
    }
    return &c->vaos[slot];
}

static uint32_t shadow_buf_size(CtxEntry* ctx, uint32_t id) {
    if (id == 0) return 0;
    if (ctx) {
        if (id == ctx->client_ebo) return ctx->client_ebo_size;
        for (int i = 0; i < 16; ++i) {
            if (id == ctx->client_vbo[i]) return ctx->client_vbo_size[i];
        }
    }
    if (id < MAX_BUF_SHADOW) {
        return g_buf_alive[id] ? g_buf_size[id] : 0u;
    }
    return 0x7FFFFFFFu;
}

static uint8_t g_shader_is_oes[2048];
static uint8_t g_prog_is_oes[2048];

typedef struct {
    uint32_t guest_id;
    uint32_t cb_id;
    int used;
} AliasEntry;

static CbEntry g_cbs[MAX_CBS];
static SurfEntry g_surfs[MAX_SURFS];
static CtxEntry g_ctxs[MAX_CTXS];
static AliasEntry g_tex_aliases[MAX_TEX_ALIASES];
static AliasEntry g_rb_aliases[MAX_RB_ALIASES];

static void* load_gl_proc(const char* name) {
    void* p = (void*)wglGetProcAddress(name);
    if (!p || p == (void*)0x1 || p == (void*)0x2 || p == (void*)0x3 || p == (void*)-1) {
        if (g_gl_dll) p = (void*)GetProcAddress(g_gl_dll, name);
    }
    return p;
}

static CbEntry* find_cb(uint32_t id) {
    if (!id) return NULL;
    for (int i = 0; i < MAX_CBS; ++i) {
        if (g_cbs[i].used && g_cbs[i].id == id) return &g_cbs[i];
    }
    return NULL;
}

static SurfEntry* find_surf(uint32_t sid) {
    if (!sid) return NULL;
    for (int i = 0; i < MAX_SURFS; ++i) {
        if (g_surfs[i].used && g_surfs[i].surf_id == sid) return &g_surfs[i];
    }
    return NULL;
}

static int g_surf_evict = 0;

static SurfEntry* get_or_add_surf(uint32_t sid) {
    SurfEntry* s = find_surf(sid);
    if (s) return s;
    for (int i = 0; i < MAX_SURFS; ++i) {
        if (!g_surfs[i].used) {
            g_surfs[i].used = 1;
            g_surfs[i].surf_id = sid;
            g_surfs[i].cb_id = 0;
            return &g_surfs[i];
        }
    }
    int slot = g_surf_evict % MAX_SURFS;
    g_surf_evict = (g_surf_evict + 1) % MAX_SURFS;
    g_surfs[slot].used = 1;
    g_surfs[slot].surf_id = sid;
    g_surfs[slot].cb_id = 0;
    return &g_surfs[slot];
}

static void set_alias(AliasEntry* tbl, int cap, uint32_t guest_id, uint32_t cb_id) {
    if (!guest_id || !cb_id) return;
    int free_slot = -1;
    for (int i = 0; i < cap; ++i) {
        if (tbl[i].used && tbl[i].guest_id == guest_id) {
            tbl[i].cb_id = cb_id;
            return;
        }
        if (!tbl[i].used && free_slot < 0) free_slot = i;
    }
    if (free_slot >= 0) {
        tbl[free_slot].used = 1;
        tbl[free_slot].guest_id = guest_id;
        tbl[free_slot].cb_id = cb_id;
    }
}

static void clear_alias_guest(AliasEntry* tbl, int cap, uint32_t guest_id) {
    if (!guest_id) return;
    for (int i = 0; i < cap; ++i) {
        if (tbl[i].used && tbl[i].guest_id == guest_id) {
            tbl[i].used = 0;
            tbl[i].guest_id = 0;
            tbl[i].cb_id = 0;
            return;
        }
    }
}

static void clear_alias_cb(AliasEntry* tbl, int cap, uint32_t cb_id) {
    if (!cb_id) return;
    for (int i = 0; i < cap; ++i) {
        if (tbl[i].used && tbl[i].cb_id == cb_id) {
            tbl[i].used = 0;
            tbl[i].guest_id = 0;
            tbl[i].cb_id = 0;
        }
    }
}

static uint32_t resolve_tex(uint32_t guest_tex) {
    if (!guest_tex) return 0;
    for (int i = 0; i < MAX_TEX_ALIASES; ++i) {
        if (g_tex_aliases[i].used && g_tex_aliases[i].guest_id == guest_tex) {
            CbEntry* cb = find_cb(g_tex_aliases[i].cb_id);
            if (cb && cb->tex) return cb->tex;
            return guest_tex;
        }
    }
    return guest_tex;
}

static uint32_t resolve_rb_cb(uint32_t guest_rb) {
    if (!guest_rb) return 0;
    for (int i = 0; i < MAX_RB_ALIASES; ++i) {
        if (g_rb_aliases[i].used && g_rb_aliases[i].guest_id == guest_rb) {
            return g_rb_aliases[i].cb_id;
        }
    }
    return 0;
}

static GLenum map_tex_target(GLenum t) {
    return (t == GL_TEXTURE_EXTERNAL_OES) ? GL_TEXTURE_2D : t;
}

static GLenum map_tex_type(GLenum t) {
    return (t == GL_HALF_FLOAT_OES) ? GL_HALF_FLOAT : t;
}

static HGLRC enter_master_ctx(void) {
    if (!g_use_hw || !g_hdc || !g_hrc) return NULL;
    HGLRC prev = wglGetCurrentContext();
    if (prev != g_hrc || wglGetCurrentDC() != g_hdc) {
        wglMakeCurrent(g_hdc, g_hrc);
    }
    return prev;
}

static void leave_master_ctx(HGLRC prev) {
    if (g_use_hw && g_hdc && prev && prev != g_hrc) {
        wglMakeCurrent(g_hdc, prev);
    }
}

static void init_ctx_gl_objs(CtxEntry* c) {
    if (!g_use_hw || !c->hrc) return;
    HGLRC prev = wglGetCurrentContext();
    if (prev != c->hrc) wglMakeCurrent(g_hdc, c->hrc);
    if (p_glGenBuffers) {
        p_glGenBuffers(16, c->client_vbo);
        p_glGenBuffers(1, &c->client_ebo);
    }
    if (p_glGenFramebuffers) {
        p_glGenFramebuffers(1, &c->draw_fbo);
    }
    if (prev && prev != c->hrc) wglMakeCurrent(g_hdc, prev);
}

static CtxEntry* find_ctx(uint32_t ctx_id) {
    for (int i = 0; i < MAX_CTXS; ++i) {
        if (g_ctxs[i].used && g_ctxs[i].ctx_id == ctx_id) return &g_ctxs[i];
    }
    return NULL;
}

static CtxEntry* get_or_create_ctx(uint32_t ctx_id) {
    CtxEntry* existing = find_ctx(ctx_id);
    if (existing) return existing;

    int slot = -1;
    for (int i = 0; i < MAX_CTXS; ++i) {
        if (!g_ctxs[i].used) { slot = i; break; }
    }
    if (slot < 0) return &g_ctxs[0];

    CtxEntry* c = &g_ctxs[slot];
    memset(c, 0, sizeof(*c));
    c->used = 1;
    c->ctx_id = ctx_id;

    if (ctx_id == 0 || !g_use_hw) {
        c->hrc = g_hrc;
        c->owns_hrc = 0;
    } else {
        HGLRC hrc = NULL;
        if (p_wglCreateContextAttribsARB) {
            int es3[] = { WGL_CONTEXT_MAJOR_VERSION_ARB, 3, WGL_CONTEXT_MINOR_VERSION_ARB, 0,
                          WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_ES2_PROFILE_BIT_EXT, 0 };
            hrc = p_wglCreateContextAttribsARB(g_hdc, g_hrc, es3);
            if (!hrc) {
                int es2[] = { WGL_CONTEXT_MAJOR_VERSION_ARB, 2, WGL_CONTEXT_MINOR_VERSION_ARB, 0,
                              WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_ES2_PROFILE_BIT_EXT, 0 };
                hrc = p_wglCreateContextAttribsARB(g_hdc, g_hrc, es2);
            }
        }
        if (!hrc) {
            hrc = wglCreateContext(g_hdc);
            if (hrc && g_hrc) {
                if (!wglShareLists(g_hrc, hrc)) {
                    wglDeleteContext(hrc);
                    hrc = NULL;
                }
            }
        }
        if (hrc) {
            c->hrc = hrc;
            c->owns_hrc = 1;
        } else {
            c->hrc = g_hrc;
            c->owns_hrc = 0;
        }
    }
    if (g_use_hw && c->hrc) {
        init_ctx_gl_objs(c);
    }
    return c;
}

static void ensure_ctx(CtxEntry* c) {
    if (!g_use_hw || !g_hdc || !c || !c->hrc) return;
    if (wglGetCurrentContext() != c->hrc) {
        wglMakeCurrent(g_hdc, c->hrc);
    }
    if (c->draw_surf != 0) {
        SurfEntry* s = find_surf(c->draw_surf);
        uint32_t want_cb = s ? s->cb_id : c->draw_cb;
        c->draw_cb = want_cb;
        if (want_cb != c->bound_cb_on_fbo && c->draw_fbo && p_glBindFramebuffer && p_glFramebufferTexture2D) {
            CbEntry* cb = find_cb(want_cb);
            if (cb && cb->tex) {
                GLuint prev_draw = c->active_draw_fbo;
                p_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, c->draw_fbo);
                p_glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, cb->tex, 0);
                if (cb->depth_rb && p_glFramebufferRenderbuffer) {
                    p_glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, cb->depth_rb);
                }
                c->bound_cb_on_fbo = want_cb;
                if (c->guest_fbo == 0) {
                    c->active_draw_fbo = c->draw_fbo;
                } else {
                    p_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, prev_draw);
                    c->active_draw_fbo = prev_draw;
                }
            }
        }
    }
    if (c->guest_fbo == 0 && c->draw_fbo && p_glBindFramebuffer && c->active_draw_fbo != c->draw_fbo) {
        p_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, c->draw_fbo);
        c->active_draw_fbo = c->draw_fbo;
    }
}

static void sync_draw_textures(CtxEntry* ctx) {
    if (!g_use_hw || !ctx) return;
    int want_oes = (ctx->current_prog < 2048 && g_prog_is_oes[ctx->current_prog]);
    uint32_t prev_act = ctx->active_unit & 15;
    for (uint32_t u = 0; u < 4; ++u) {
        uint32_t pick = (want_oes && ctx->bound_tex_ext[u] != 0) ? ctx->bound_tex_ext[u] : ctx->bound_tex_2d[u];
        if (pick != 0) {
            if (p_glActiveTexture) p_glActiveTexture(0x84C0 + u);
            glBindTexture(GL_TEXTURE_2D, resolve_tex(pick));
        }
    }
    if (p_glActiveTexture) p_glActiveTexture(0x84C0 + prev_act);
}

/* Zero-query draw validation backed by shadow buffer/VAO/program state. */
static int validate_draw_state(CtxEntry* ctx, int need_ebo, int32_t count, uint32_t idx_type, uint32_t idx_off) {
    if (!ctx || count <= 0 || ctx->current_prog == 0) return 0;
    VaoShadow* vao = get_vao_shadow(ctx, ctx->bound_vao);

    if (need_ebo) {
        uint32_t esz = (idx_type == GL_UNSIGNED_BYTE) ? 1u :
                       (idx_type == GL_UNSIGNED_SHORT) ? 2u :
                       (idx_type == GL_UNSIGNED_INT) ? 4u : 0u;
        if (esz == 0) return 0;
        uint32_t eb = vao->ebo;
        uint32_t ebsz = shadow_buf_size(ctx, eb);
        if (eb == 0 || ebsz == 0 || (uint64_t)idx_off + (uint64_t)count * (uint64_t)esz > (uint64_t)ebsz) {
            return 0;
        }
    }

    uint16_t mask = vao->enabled_mask;
    for (uint32_t loc = 0; mask != 0 && loc < 16; ++loc, mask >>= 1) {
        if ((mask & 1u) == 0) continue;
        uint32_t ab = vao->attrib_vbo[loc];
        if (ab == 0 || shadow_buf_size(ctx, ab) == 0) {
            return 0;
        }
    }
    return 1;
}

static void bind_tex_param_target(CtxEntry* ctx, uint32_t raw_tgt) {
    if (!g_use_hw || !ctx) return;
    uint32_t u = ctx->active_unit & 15;
    if (raw_tgt == GL_TEXTURE_EXTERNAL_OES && ctx->bound_tex_ext[u] != 0) {
        glBindTexture(GL_TEXTURE_2D, resolve_tex(ctx->bound_tex_ext[u]));
    } else if (raw_tgt == GL_TEXTURE_2D && ctx->bound_tex_2d[u] != 0) {
        glBindTexture(GL_TEXTURE_2D, resolve_tex(ctx->bound_tex_2d[u]));
    }
}

/* Safe little-endian readers / writers */
static uint8_t r_u8(const uint8_t* b, uint32_t len, uint32_t off) {
    return (off < len) ? b[off] : 0;
}
static uint32_t r_u32(const uint8_t* b, uint32_t len, uint32_t off) {
    if (off + 4 > len) return 0;
    uint32_t v;
    memcpy(&v, b + off, 4);
    return v;
}
static int32_t r_i32(const uint8_t* b, uint32_t len, uint32_t off) {
    return (int32_t)r_u32(b, len, off);
}
static float r_f32(const uint8_t* b, uint32_t len, uint32_t off) {
    if (off + 4 > len) return 0.0f;
    float v;
    memcpy(&v, b + off, 4);
    return v;
}
static void w_u32(uint8_t* out, uint32_t cap, uint32_t off, uint32_t v) {
    if (off + 4 <= cap) memcpy(out + off, &v, 4);
}
static void w_i32(uint8_t* out, uint32_t cap, uint32_t off, int32_t v) {
    w_u32(out, cap, off, (uint32_t)v);
}

static int ensure_compose_program(void);

/* ---- GL State Command Journal (for VM snapshot save/restore) ---- */
#define GLJ_TAG_CREATE_CTX   1u
#define GLJ_TAG_DESTROY_CTX  2u
#define GLJ_TAG_CREATE_CB    3u
#define GLJ_TAG_DESTROY_CB   4u
#define GLJ_TAG_BIND_WIN_CB  5u
#define GLJ_TAG_MAKE_CURRENT 6u
#define GLJ_TAG_BIND_CB_TEX  7u
#define GLJ_TAG_BIND_CB_RB   8u
#define GLJ_TAG_UPDATE_CB    9u
#define GLJ_TAG_COMPOSE      10u
#define GLJ_TAG_EXEC_PKT     11u

static uint8_t* g_jbuf = NULL;
static size_t g_jlen = 0;
static size_t g_jcap = 0;
static int g_j_enabled = 0;
static int g_j_replaying = 0;

static void j_reset(void) {
    free(g_jbuf);
    g_jbuf = NULL;
    g_jlen = 0;
    g_jcap = 0;
}

static int j_reserve(size_t extra) {
    if (g_jlen + extra <= g_jcap) return 1;
    size_t ncap = g_jcap ? g_jcap * 2 : (4u * 1024u * 1024u);
    while (ncap < g_jlen + extra) {
        if (ncap > (512u * 1024u * 1024u)) return 0;
        ncap *= 2;
    }
    uint8_t* nb = (uint8_t*)realloc(g_jbuf, ncap);
    if (!nb) return 0;
    g_jbuf = nb;
    g_jcap = ncap;
    return 1;
}

static void j_write(uint8_t tag, const void* hdr, uint32_t hdr_len, const void* payload, uint32_t pay_len) {
    if (!g_j_enabled || g_j_replaying) return;
    size_t need = 5u + (size_t)hdr_len + (size_t)pay_len;
    if (!j_reserve(need)) return;
    uint32_t total = hdr_len + pay_len;
    g_jbuf[g_jlen++] = tag;
    memcpy(g_jbuf + g_jlen, &total, 4); g_jlen += 4;
    if (hdr_len > 0) { memcpy(g_jbuf + g_jlen, hdr, hdr_len); g_jlen += hdr_len; }
    if (pay_len > 0 && payload) { memcpy(g_jbuf + g_jlen, payload, pay_len); g_jlen += pay_len; }
}

static int gl_op_is_query(uint32_t op) {
    switch (op) {
    case 2062: /* glCheckFramebufferStatus */
    case 2092: case 2093: /* glFinish, glFlush */
    case 2102: case 2103: case 2104: case 2105:
    case 2106: case 2107: case 2108: case 2109:
    case 2110: case 2111: case 2112: case 2113:
    case 2114: case 2115: case 2116: case 2117:
    case 2120: case 2121: case 2124:
    case 2129: case 2130: case 2131: case 2132: case 2133: case 2134: case 2135:
    case 2140: case 2141:
    case 2205: case 2253: case 2255: case 2259: case 2266: case 2281: case 2283: case 2284: case 2285:
    case 2326: case 2327: case 2329: case 2330:
    case 2339:
    case 2365: case 2366: case 2367:
    case 2370: case 2371: case 2372: case 2373:
    case 2464:
        return 1;
    default:
        return 0;
    }
}

static int gl_op_is_id_lifecycle(uint32_t op) {
    switch (op) {
    case 2097: case 2076: /* glGenBuffers, glDeleteBuffers */
    case 2101: case 2081: /* glGenTextures, glDeleteTextures */
    case 2099: case 2077: /* glGenFramebuffers, glDeleteFramebuffers */
    case 2100: case 2079: /* glGenRenderbuffers, glDeleteRenderbuffers */
    case 2074: case 2080: /* glCreateShader, glDeleteShader */
    case 2073: case 2078: /* glCreateProgram, glDeleteProgram */
    case 2204: case 2256: case 2203: case 2258: /* VAOs */
    case 2351: case 2352: /* Samplers */
    case 2361: case 2362: /* Queries */
        return 1;
    default:
        return 0;
    }
}

static CRITICAL_SECTION g_gl_api_cs;
static INIT_ONCE g_gl_cs_once = INIT_ONCE_STATIC_INIT;

static BOOL CALLBACK init_gl_cs_cb(PINIT_ONCE once, PVOID param, PVOID* ctx) {
    (void)once; (void)param; (void)ctx;
    InitializeCriticalSection(&g_gl_api_cs);
    return TRUE;
}

static void lock_gl_api(void) {
    InitOnceExecuteOnce(&g_gl_cs_once, init_gl_cs_cb, NULL, NULL);
    EnterCriticalSection(&g_gl_api_cs);
}

static void unlock_gl_api(void) {
    LeaveCriticalSection(&g_gl_api_cs);
}

static int j_write_all(HANDLE h, const uint8_t* data, size_t len) {
    size_t done = 0;
    while (done < len) {
        size_t rem = len - done;
        DWORD chunk = (rem > 16u * 1024u * 1024u) ? (16u * 1024u * 1024u) : (DWORD)rem;
        DWORD put = 0;
        if (!WriteFile(h, data + done, chunk, &put, NULL) || put == 0) return -1;
        done += (size_t)put;
    }
    return 0;
}

void gl_shim_journal_enable(int32_t enable) {
    lock_gl_api();
    g_j_enabled = enable ? 1 : 0;
    unlock_gl_api();
}

int32_t gl_shim_save_journal(const char* path) {
    if (!path) return -1;
    lock_gl_api();

    /* Pass 1: locate last destroy for contexts/textures and last compose per target CB. */
    size_t* dead_ctx_off = (size_t*)calloc(4096, sizeof(size_t));
    size_t* del_tex_off = (size_t*)calloc(65536, sizeof(size_t));
    size_t last_compose_off[512];
    for (int i = 0; i < 512; ++i) last_compose_off[i] = (size_t)-1;

    if (dead_ctx_off && del_tex_off) {
        size_t pos = 0;
        while (pos + 5 <= g_jlen) {
            size_t entry_off = pos;
            uint8_t tag = g_jbuf[pos++];
            uint32_t total = 0;
            memcpy(&total, g_jbuf + pos, 4); pos += 4;
            if (pos + (size_t)total > g_jlen) break;
            const uint8_t* p = g_jbuf + pos;
            pos += (size_t)total;
            if (tag == GLJ_TAG_DESTROY_CTX && total >= 4) {
                uint32_t cid = r_u32(p, total, 0);
                if (cid < 4096) dead_ctx_off[cid] = entry_off;
            } else if (tag == GLJ_TAG_COMPOSE && total >= 16) {
                uint32_t ver = r_u32(p, total, 0);
                uint32_t tcb = (ver == 1) ? r_u32(p, total, 4) : (ver == 2 ? r_u32(p, total, 8) : 0u);
                if (tcb > 0 && tcb < 512) last_compose_off[tcb] = entry_off;
            } else if (tag == GLJ_TAG_EXEC_PKT && total >= 16) {
                uint32_t op = r_u32(p, total, 4);
                if (op == 2081) { /* glDeleteTextures */
                    const uint8_t* args = p + 8;
                    uint32_t alen = total - 8;
                    int32_t n = r_i32(args, alen, 0);
                    uint32_t sz = r_u32(args, alen, 4);
                    if (n > 0 && 8 + sz <= alen) {
                        for (int32_t k = 0; k < n && (uint32_t)(k + 1) * 4 <= sz; ++k) {
                            uint32_t tid = r_u32(args, alen, 8u + (uint32_t)k * 4u);
                            if (tid < 65536) del_tex_off[tid] = entry_off;
                        }
                    }
                }
            }
        }
    }

    HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        free(dead_ctx_off);
        free(del_tex_off);
        unlock_gl_api();
        return -2;
    }

    const size_t ob_cap = 4u * 1024u * 1024u;
    uint8_t* ob = (uint8_t*)malloc(ob_cap);
    uint32_t* cur_tex = (uint32_t*)calloc(4096, sizeof(uint32_t));
    const char magic[8] = "BLDGLJ01";
    uint64_t comp_len = 0;
    int32_t rc = 0;

    if (!ob || !cur_tex) {
        rc = -3;
    } else if (j_write_all(h, (const uint8_t*)magic, 8) != 0 ||
               j_write_all(h, (const uint8_t*)&comp_len, 8) != 0) {
        rc = -4;
    } else {
        /* Pass 2: stream only live/non-superseded entries. */
        size_t pos = 0;
        size_t ob_used = 0;
        while (pos + 5 <= g_jlen) {
            size_t entry_off = pos;
            uint8_t tag = g_jbuf[pos];
            uint32_t total = 0;
            memcpy(&total, g_jbuf + pos + 1, 4);
            size_t rec_len = 5u + (size_t)total;
            if (pos + rec_len > g_jlen) break;
            const uint8_t* p = g_jbuf + pos + 5;
            int keep = 1;

            if (tag == GLJ_TAG_COMPOSE && total >= 16) {
                uint32_t ver = r_u32(p, total, 0);
                uint32_t tcb = (ver == 1) ? r_u32(p, total, 4) : (ver == 2 ? r_u32(p, total, 8) : 0u);
                if (tcb > 0 && tcb < 512 && entry_off != last_compose_off[tcb]) {
                    keep = 0;
                }
            } else if (tag == GLJ_TAG_EXEC_PKT && total >= 8) {
                uint32_t ctx = r_u32(p, total, 0);
                uint32_t op = r_u32(p, total, 4);
                const uint8_t* args = p + 8;
                uint32_t alen = total - 8;
                if (op == 2054 && alen >= 8 && ctx < 4096) {
                    cur_tex[ctx] = r_u32(args, alen, 4);
                }
                if (dead_ctx_off && ctx < 4096 && entry_off < dead_ctx_off[ctx] && !gl_op_is_id_lifecycle(op)) {
                    int is_shared_tex_op = (op == 2054 || op == 2138 || op == 2153 || op == 2154 ||
                                            op == 2155 || op == 2156 || op == 2157 || op == 2158 ||
                                            op == 2338 || op == 2069 || op == 2070 || op == 2098);
                    if (!is_shared_tex_op) {
                        keep = 0;
                    }
                }
                if (keep && del_tex_off && (op == 2153 || op == 2158 || op == 2069 || op == 2070) &&
                    ctx < 4096 && cur_tex[ctx] < 65536 && entry_off < del_tex_off[cur_tex[ctx]]) {
                    keep = 0;
                }
            }

            if (keep) {
                if (rec_len > ob_cap) {
                    if (ob_used > 0) {
                        if (j_write_all(h, ob, ob_used) != 0) { rc = -5; break; }
                        ob_used = 0;
                    }
                    if (j_write_all(h, g_jbuf + pos, rec_len) != 0) { rc = -5; break; }
                } else {
                    if (ob_used + rec_len > ob_cap) {
                        if (j_write_all(h, ob, ob_used) != 0) { rc = -5; break; }
                        ob_used = 0;
                    }
                    memcpy(ob + ob_used, g_jbuf + pos, rec_len);
                    ob_used += rec_len;
                }
                comp_len += (uint64_t)rec_len;
            }
            pos += rec_len;
        }
        if (rc == 0 && ob_used > 0 && j_write_all(h, ob, ob_used) != 0) {
            rc = -5;
        }
        if (rc == 0) {
            LARGE_INTEGER off8; off8.QuadPart = 8;
            if (!SetFilePointerEx(h, off8, NULL, FILE_BEGIN) ||
                j_write_all(h, (const uint8_t*)&comp_len, 8) != 0) {
                rc = -6;
            }
        }
    }
    if (rc == 0) FlushFileBuffers(h);
    CloseHandle(h);
    free(cur_tex);
    free(ob);
    free(dead_ctx_off);
    free(del_tex_off);
    unlock_gl_api();
    return rc;
}

static int32_t gl_shim_init_impl(void);
static void    gl_shim_shutdown_impl(void);
static int32_t gl_shim_create_context_impl(uint32_t ctx_id);
static void    gl_shim_destroy_context_impl(uint32_t ctx_id);
static int32_t gl_shim_create_color_buffer_impl(uint32_t cb_id, uint32_t width, uint32_t height, uint32_t internal_fmt);
static void    gl_shim_destroy_color_buffer_impl(uint32_t cb_id);
static void    gl_shim_bind_window_cb_impl(uint32_t surf_id, uint32_t cb_id);
static void    gl_shim_flush_window_cb_impl(uint32_t ctx_id, uint32_t surf_id);
static int32_t gl_shim_make_current_impl(uint32_t ctx_id, uint32_t draw_surf, uint32_t read_surf);
static int32_t gl_shim_bind_cb_texture_impl(uint32_t ctx_id, uint32_t cb_id);
static int32_t gl_shim_bind_cb_renderbuffer_impl(uint32_t ctx_id, uint32_t cb_id);
static int32_t gl_shim_update_color_buffer_impl(uint32_t cb_id, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t fmt, uint32_t typ, const uint8_t* pixels, uint32_t len);
static int32_t gl_shim_read_color_buffer_impl(uint32_t cb_id, uint8_t* dst_rgba, uint32_t dst_len);
static void    gl_shim_attach_window_impl(uint64_t hwnd);
static int32_t gl_shim_present_cb_impl(uint32_t cb_id);
static int32_t gl_shim_compose_impl(const uint8_t* buf, uint32_t len);
static int32_t gl_shim_exec_packet_impl(uint32_t ctx_id, uint32_t op, const uint8_t* args, uint32_t args_len, uint8_t* out_buf, uint32_t out_cap);

static int32_t gl_shim_load_journal_impl(const char* path) {
    if (!path) return -1;
    if (!g_initialized) gl_shim_init_impl();
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return -2;
    char magic[8];
    uint64_t len64 = 0;
    DWORD got = 0;
    if (!ReadFile(h, magic, 8, &got, NULL) || got != 8 || memcmp(magic, "BLDGLJ01", 8) != 0 ||
        !ReadFile(h, &len64, 8, &got, NULL) || got != 8 || len64 > 512ull * 1024ull * 1024ull) {
        CloseHandle(h);
        return -3;
    }
    uint8_t* buf = (len64 > 0) ? (uint8_t*)malloc((size_t)len64) : NULL;
    if (len64 > 0 && !buf) { CloseHandle(h); return -4; }
    size_t done = 0;
    while (done < (size_t)len64) {
        size_t rem = (size_t)len64 - done;
        DWORD chunk = (rem > 16u * 1024u * 1024u) ? (16u * 1024u * 1024u) : (DWORD)rem;
        if (!ReadFile(h, buf + done, chunk, &got, NULL) || got == 0) {
            free(buf);
            CloseHandle(h);
            return -5;
        }
        done += (size_t)got;
    }
    CloseHandle(h);

    uint8_t* scratch = (uint8_t*)malloc(65536);
    if (!scratch) { free(buf); return -6; }

    int prev_rep = g_j_replaying;
    g_j_replaying = 1;
    size_t pos = 0;
    int32_t entries = 0;
    while (pos + 5 <= (size_t)len64) {
        uint8_t tag = buf[pos++];
        uint32_t total = 0;
        memcpy(&total, buf + pos, 4); pos += 4;
        if (pos + (size_t)total > (size_t)len64) break;
        const uint8_t* p = buf + pos;
        pos += (size_t)total;
        switch (tag) {
        case GLJ_TAG_CREATE_CTX:
            if (total >= 4) gl_shim_create_context_impl(r_u32(p, total, 0));
            break;
        case GLJ_TAG_DESTROY_CTX:
            if (total >= 4) gl_shim_destroy_context_impl(r_u32(p, total, 0));
            break;
        case GLJ_TAG_CREATE_CB:
            if (total >= 16) gl_shim_create_color_buffer_impl(r_u32(p, total, 0), r_u32(p, total, 4), r_u32(p, total, 8), r_u32(p, total, 12));
            break;
        case GLJ_TAG_DESTROY_CB:
            if (total >= 4) gl_shim_destroy_color_buffer_impl(r_u32(p, total, 0));
            break;
        case GLJ_TAG_BIND_WIN_CB:
            if (total >= 8) gl_shim_bind_window_cb_impl(r_u32(p, total, 0), r_u32(p, total, 4));
            break;
        case GLJ_TAG_MAKE_CURRENT:
            if (total >= 12) gl_shim_make_current_impl(r_u32(p, total, 0), r_u32(p, total, 4), r_u32(p, total, 8));
            break;
        case GLJ_TAG_BIND_CB_TEX:
            if (total >= 8) gl_shim_bind_cb_texture_impl(r_u32(p, total, 0), r_u32(p, total, 4));
            break;
        case GLJ_TAG_BIND_CB_RB:
            if (total >= 8) gl_shim_bind_cb_renderbuffer_impl(r_u32(p, total, 0), r_u32(p, total, 4));
            break;
        case GLJ_TAG_UPDATE_CB:
            if (total >= 28) {
                gl_shim_update_color_buffer_impl(
                    r_u32(p, total, 0), r_u32(p, total, 4), r_u32(p, total, 8),
                    r_u32(p, total, 12), r_u32(p, total, 16), r_u32(p, total, 20),
                    r_u32(p, total, 24), p + 28, total - 28
                );
            }
            break;
        case GLJ_TAG_COMPOSE:
            if (total >= 16) gl_shim_compose_impl(p, total);
            break;
        case GLJ_TAG_EXEC_PKT:
            if (total >= 8) {
                gl_shim_exec_packet_impl(r_u32(p, total, 0), r_u32(p, total, 4), p + 8, total - 8, scratch, 65536);
            }
            break;
        default:
            break;
        }
        entries++;
    }
    g_j_replaying = prev_rep;
    free(scratch);

    if (g_j_enabled && buf) {
        free(g_jbuf);
        g_jbuf = buf;
        g_jlen = (size_t)len64;
        g_jcap = (size_t)len64;
    } else {
        free(buf);
    }
    return entries;
}

static int g_gl_cls_registered = 0;

void gl_shim_set_mode(int32_t mode) {
    g_gl_mode_pref = (mode == 2) ? 2 : (mode == 1 ? 1 : 0);
}

static int32_t gl_shim_init_impl(void) {
    if (g_initialized) return g_use_hw;
    g_initialized = 1;
    g_use_hw = 0;

    if (g_gl_mode_pref == 2) {
        memset(g_ctxs, 0, sizeof(g_ctxs));
        memset(g_tex_aliases, 0, sizeof(g_tex_aliases));
        memset(g_rb_aliases, 0, sizeof(g_rb_aliases));
        memset(g_shader_is_oes, 0, sizeof(g_shader_is_oes));
        memset(g_prog_is_oes, 0, sizeof(g_prog_is_oes));
        memset(g_buf_size, 0, sizeof(g_buf_size));
        memset(g_buf_alive, 0, sizeof(g_buf_alive));
        get_or_create_ctx(0);
        return 0;
    }

    g_gl_dll = GetModuleHandleA("opengl32.dll");
    if (!g_gl_dll) g_gl_dll = LoadLibraryA("opengl32.dll");

    HINSTANCE hinst = GetModuleHandleA(NULL);
    const char* cls_name = "BloodGlHiddenCtx";
    if (!g_gl_cls_registered) {
        WNDCLASSA wc;
        memset(&wc, 0, sizeof(wc));
        wc.style = CS_OWNDC; /* private persistent DC valid across threads */
        wc.lpfnWndProc = DefWindowProcA;
        wc.hInstance = hinst;
        wc.lpszClassName = cls_name;
        RegisterClassA(&wc);
        g_gl_cls_registered = 1;
    }
    g_hwnd = CreateWindowExA(0, cls_name, "blood_gl_ctx", 0, 0, 0, 16, 16, NULL, NULL, hinst, NULL);
    if (!g_hwnd) return 0;
    g_hdc = GetDC(g_hwnd);
    if (!g_hdc) return 0;

    PIXELFORMATDESCRIPTOR pfd;
    memset(&pfd, 0, sizeof(pfd));
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cAlphaBits = 8;
    pfd.cDepthBits = 24;
    pfd.cStencilBits = 8;
    int pf = ChoosePixelFormat(g_hdc, &pfd);
    if (!pf || !SetPixelFormat(g_hdc, pf, &pfd)) return 0;

    HGLRC boot_rc = wglCreateContext(g_hdc);
    if (!boot_rc || !wglMakeCurrent(g_hdc, boot_rc)) {
        if (boot_rc) wglDeleteContext(boot_rc);
        return 0;
    }

    p_wglCreateContextAttribsARB =
        (PFN_wglCreateContextAttribsARB)wglGetProcAddress("wglCreateContextAttribsARB");
    HGLRC final_rc = NULL;
    if (p_wglCreateContextAttribsARB) {
        int es3[] = { WGL_CONTEXT_MAJOR_VERSION_ARB, 3, WGL_CONTEXT_MINOR_VERSION_ARB, 0,
                      WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_ES2_PROFILE_BIT_EXT, 0 };
        final_rc = p_wglCreateContextAttribsARB(g_hdc, NULL, es3);
        if (final_rc) {
            g_is_es = 1;
        } else {
            int es2[] = { WGL_CONTEXT_MAJOR_VERSION_ARB, 2, WGL_CONTEXT_MINOR_VERSION_ARB, 0,
                          WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_ES2_PROFILE_BIT_EXT, 0 };
            final_rc = p_wglCreateContextAttribsARB(g_hdc, NULL, es2);
            if (final_rc) g_is_es = 1;
        }
    }
    if (final_rc) {
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(boot_rc);
        g_hrc = final_rc;
        wglMakeCurrent(g_hdc, g_hrc);
    } else {
        g_hrc = boot_rc;
        g_is_es = 0;
    }

#define LOAD_PROC(name) p_##name = (PFN_##name)load_gl_proc(#name);
    GL_PROC_LIST(LOAD_PROC)
#undef LOAD_PROC

    if (!p_glGenFramebuffers || !p_glBindFramebuffer || !p_glCreateShader || !p_glCreateProgram) {
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(g_hrc);
        g_hrc = NULL;
        return 0;
    }

    const char* exts = (const char*)glGetString(GL_EXTENSIONS);
    if (exts && strstr(exts, "GL_OES_EGL_image_external")) {
        g_has_oes_ext = 1;
    }

    memset(g_ctxs, 0, sizeof(g_ctxs));
    memset(g_tex_aliases, 0, sizeof(g_tex_aliases));
    memset(g_rb_aliases, 0, sizeof(g_rb_aliases));
    memset(g_shader_is_oes, 0, sizeof(g_shader_is_oes));
    memset(g_prog_is_oes, 0, sizeof(g_prog_is_oes));
    memset(g_buf_size, 0, sizeof(g_buf_size));
    memset(g_buf_alive, 0, sizeof(g_buf_alive));

    g_use_hw = 1;
    CtxEntry* def_ctx = get_or_create_ctx(0);
    (void)def_ctx;
    /* Pre-create compose GL program/VAO/VBO so IDs stay identical on snapshot restore. */
    ensure_compose_program();
    return 1;
}

static void gl_shim_shutdown_impl(void) {
    if (!g_initialized) return;
    g_j_enabled = 0;
    j_reset();
    for (int i = 0; i < MAX_CTXS; ++i) {
        if (g_ctxs[i].used && g_ctxs[i].ctx_id != 0) {
            gl_shim_destroy_context_impl(g_ctxs[i].ctx_id);
        }
    }
    for (int i = 0; i < MAX_CBS; ++i) {
        if (g_cbs[i].used) {
            gl_shim_destroy_color_buffer_impl(g_cbs[i].id);
        }
    }
    if (g_hrc) {
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(g_hrc);
        g_hrc = NULL;
    }
    if (g_hdc && g_hwnd) {
        ReleaseDC(g_hwnd, g_hdc);
        g_hdc = NULL;
    }
    if (g_hwnd) {
        DestroyWindow(g_hwnd);
        g_hwnd = NULL;
    }
    memset(g_ctxs, 0, sizeof(g_ctxs));
    memset(g_tex_aliases, 0, sizeof(g_tex_aliases));
    memset(g_rb_aliases, 0, sizeof(g_rb_aliases));
    memset(g_shader_is_oes, 0, sizeof(g_shader_is_oes));
    memset(g_prog_is_oes, 0, sizeof(g_prog_is_oes));
    memset(g_buf_size, 0, sizeof(g_buf_size));
    memset(g_buf_alive, 0, sizeof(g_buf_alive));
    g_present_hwnd = NULL;
    g_present_hdc = NULL;
    g_present_ready = 0;
    g_use_hw = 0;
    g_initialized = 0;
}

int32_t gl_shim_is_hw(void) {
    return g_use_hw;
}

static int32_t gl_shim_create_context_impl(uint32_t ctx_id) {
    if (!g_initialized) gl_shim_init_impl();
    uint32_t h[1] = { ctx_id };
    j_write(GLJ_TAG_CREATE_CTX, h, 4, NULL, 0);
    CtxEntry* c = get_or_create_ctx(ctx_id);
    return c ? (int32_t)ctx_id : -1;
}

static void gl_shim_destroy_context_impl(uint32_t ctx_id) {
    if (!ctx_id) return;
    uint32_t h[1] = { ctx_id };
    j_write(GLJ_TAG_DESTROY_CTX, h, 4, NULL, 0);
    CtxEntry* c = find_ctx(ctx_id);
    if (!c) return;
    if (g_use_hw && c->hrc) {
        HGLRC prev = wglGetCurrentContext();
        wglMakeCurrent(g_hdc, c->hrc);
        if (c->draw_fbo && p_glDeleteFramebuffers) p_glDeleteFramebuffers(1, &c->draw_fbo);
        if (p_glDeleteBuffers) {
            p_glDeleteBuffers(16, c->client_vbo);
            if (c->client_ebo) p_glDeleteBuffers(1, &c->client_ebo);
        }
        if (c->owns_hrc) {
            wglMakeCurrent(NULL, NULL);
            wglDeleteContext(c->hrc);
            if (prev && prev != c->hrc) wglMakeCurrent(g_hdc, prev);
        } else if (prev && prev != c->hrc) {
            wglMakeCurrent(g_hdc, prev);
        }
    }
    memset(c, 0, sizeof(*c));
}

static int32_t gl_shim_create_color_buffer_impl(uint32_t cb_id, uint32_t width, uint32_t height, uint32_t internal_fmt) {
    if (!g_initialized) gl_shim_init_impl();
    if (!cb_id || width == 0 || height == 0) return -1;
    uint64_t bytes = (uint64_t)width * (uint64_t)height * 4ULL;
    if (bytes > 16ULL * 1024ULL * 1024ULL) return -1;

    CbEntry* existing = find_cb(cb_id);
    if (existing) {
        int prev_rep = g_j_replaying;
        g_j_replaying = 1;
        gl_shim_destroy_color_buffer_impl(cb_id);
        g_j_replaying = prev_rep;
    }
    uint32_t jh[4] = { cb_id, width, height, internal_fmt };
    j_write(GLJ_TAG_CREATE_CB, jh, 16, NULL, 0);

    int slot = -1;
    for (int i = 0; i < MAX_CBS; ++i) {
        if (!g_cbs[i].used) { slot = i; break; }
    }
    if (slot < 0) return -1;

    CbEntry* cb = &g_cbs[slot];
    memset(cb, 0, sizeof(*cb));
    cb->used = 1;
    cb->id = cb_id;
    cb->w = width;
    cb->h = height;
    cb->fmt = internal_fmt;
    cb->cpu_rgba = (uint8_t*)calloc(1, (size_t)bytes);

    if (g_use_hw) {
        HGLRC prev = enter_master_ctx();
        GLint prev_tex = 0, prev_fbo = 0, prev_rb = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &prev_tex);
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prev_fbo);
        glGetIntegerv(0x8CA7 /* GL_RENDERBUFFER_BINDING */, &prev_rb);

        glGenTextures(1, &cb->tex);
        glBindTexture(GL_TEXTURE_2D, cb->tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, (GLsizei)width, (GLsizei)height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

        p_glGenRenderbuffers(1, &cb->depth_rb);
        p_glBindRenderbuffer(GL_RENDERBUFFER, cb->depth_rb);
        p_glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, (GLsizei)width, (GLsizei)height);

        p_glGenFramebuffers(1, &cb->fbo);
        p_glBindFramebuffer(GL_FRAMEBUFFER, cb->fbo);
        p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, cb->tex, 0);
        p_glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, cb->depth_rb);

        glBindTexture(GL_TEXTURE_2D, (GLuint)prev_tex);
        p_glBindRenderbuffer(GL_RENDERBUFFER, (GLuint)prev_rb);
        p_glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)prev_fbo);
        leave_master_ctx(prev);
    }
    return 0;
}

static void gl_shim_destroy_color_buffer_impl(uint32_t cb_id) {
    uint32_t jh[1] = { cb_id };
    j_write(GLJ_TAG_DESTROY_CB, jh, 4, NULL, 0);
    CbEntry* cb = find_cb(cb_id);
    if (!cb) return;
    clear_alias_cb(g_tex_aliases, MAX_TEX_ALIASES, cb_id);
    clear_alias_cb(g_rb_aliases, MAX_RB_ALIASES, cb_id);
    for (int i = 0; i < MAX_CTXS; ++i) {
        if (g_ctxs[i].used && g_ctxs[i].bound_cb_on_fbo == cb_id) {
            g_ctxs[i].bound_cb_on_fbo = 0;
        }
        if (g_ctxs[i].used && g_ctxs[i].draw_cb == cb_id) {
            g_ctxs[i].draw_cb = 0;
        }
    }
    if (g_use_hw) {
        HGLRC prev = enter_master_ctx();
        if (cb->fbo && p_glDeleteFramebuffers) p_glDeleteFramebuffers(1, &cb->fbo);
        if (cb->depth_rb && p_glDeleteRenderbuffers) p_glDeleteRenderbuffers(1, &cb->depth_rb);
        if (cb->tex) glDeleteTextures(1, &cb->tex);
        leave_master_ctx(prev);
    }
    if (cb->cpu_rgba) free(cb->cpu_rgba);
    memset(cb, 0, sizeof(*cb));
}

static void gl_shim_bind_window_cb_impl(uint32_t surf_id, uint32_t cb_id) {
    uint32_t jh[2] = { surf_id, cb_id };
    j_write(GLJ_TAG_BIND_WIN_CB, jh, 8, NULL, 0);
    SurfEntry* s = get_or_add_surf(surf_id);
    if (!s) return;
    s->cb_id = cb_id;
    for (int i = 0; i < MAX_CTXS; ++i) {
        if (g_ctxs[i].used && g_ctxs[i].draw_surf == surf_id) {
            g_ctxs[i].draw_cb = cb_id;
        }
    }
}

static void gl_shim_flush_window_cb_impl(uint32_t ctx_id, uint32_t surf_id) {
    (void)surf_id;
    if (!g_use_hw) return;
    CtxEntry* c = get_or_create_ctx(ctx_id);
    ensure_ctx(c);
    glFinish();
}

static int32_t gl_shim_make_current_impl(uint32_t ctx_id, uint32_t draw_surf, uint32_t read_surf) {
    uint32_t jh[3] = { ctx_id, draw_surf, read_surf };
    j_write(GLJ_TAG_MAKE_CURRENT, jh, 12, NULL, 0);
    (void)read_surf;
    if (!g_initialized) gl_shim_init_impl();
    CtxEntry* c = get_or_create_ctx(ctx_id);
    c->draw_surf = draw_surf;
    SurfEntry* s = find_surf(draw_surf);
    CbEntry* cb = s ? find_cb(s->cb_id) : NULL;
    c->draw_cb = cb ? cb->id : 0;
    c->bound_cb_on_fbo = 0;
    if (g_use_hw) {
        ensure_ctx(c);
        if (c->guest_fbo == 0 && cb) {
            glViewport(0, 0, (GLsizei)cb->w, (GLsizei)cb->h);
        }
    }
    return 1;
}

static int32_t gl_shim_bind_cb_texture_impl(uint32_t ctx_id, uint32_t cb_id) {
    uint32_t jh[2] = { ctx_id, cb_id };
    j_write(GLJ_TAG_BIND_CB_TEX, jh, 8, NULL, 0);
    CbEntry* cb = find_cb(cb_id);
    if (!cb) return -1;
    CtxEntry* c = get_or_create_ctx(ctx_id);
    uint32_t u = c->active_unit & 15;
    uint32_t gt = (c->last_tex_target[u] == GL_TEXTURE_EXTERNAL_OES) ? c->bound_tex_ext[u] : c->bound_tex_2d[u];
    if (gt != 0) {
        set_alias(g_tex_aliases, MAX_TEX_ALIASES, gt, cb_id);
    }
    if (g_use_hw && cb->tex) {
        ensure_ctx(c);
        glBindTexture(GL_TEXTURE_2D, cb->tex);
    }
    return 0;
}

static int32_t gl_shim_bind_cb_renderbuffer_impl(uint32_t ctx_id, uint32_t cb_id) {
    uint32_t jh[2] = { ctx_id, cb_id };
    j_write(GLJ_TAG_BIND_CB_RB, jh, 8, NULL, 0);
    CbEntry* cb = find_cb(cb_id);
    if (!cb) return -1;
    CtxEntry* c = get_or_create_ctx(ctx_id);
    if (c->bound_rb != 0) {
        set_alias(g_rb_aliases, MAX_RB_ALIASES, c->bound_rb, cb_id);
    }
    return 0;
}

static int32_t gl_shim_update_color_buffer_impl(
    uint32_t cb_id, uint32_t x, uint32_t y, uint32_t w, uint32_t h,
    uint32_t fmt, uint32_t typ, const uint8_t* pixels, uint32_t len
) {
    CbEntry* cb = find_cb(cb_id);
    if (!cb || !pixels || w == 0 || h == 0) return -1;
    uint32_t row_bytes = w * 4;
    if ((uint64_t)row_bytes * (uint64_t)h > (uint64_t)len) return -1;
    uint32_t jh[7] = { cb_id, x, y, w, h, fmt, typ };
    j_write(GLJ_TAG_UPDATE_CB, jh, 28, pixels, len);
    if (cb->cpu_rgba && x + w <= cb->w && y + h <= cb->h) {
        for (uint32_t row = 0; row < h; ++row) {
            memcpy(cb->cpu_rgba + ((size_t)(y + row) * cb->w + x) * 4,
                   pixels + (size_t)row * row_bytes, row_bytes);
        }
    }
    if (g_use_hw && cb->tex) {
        HGLRC prev = enter_master_ctx();
        GLint prev_tex = 0, prev_align = 4;
        GLint prev_row_len = 0, prev_skip_rows = 0, prev_skip_px = 0, prev_pbo = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &prev_tex);
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &prev_align);
        glGetIntegerv(0x0CF2 /* GL_UNPACK_ROW_LENGTH */, &prev_row_len);
        glGetIntegerv(0x0CF3 /* GL_UNPACK_SKIP_ROWS */, &prev_skip_rows);
        glGetIntegerv(0x0CF4 /* GL_UNPACK_SKIP_PIXELS */, &prev_skip_px);
        glGetIntegerv(0x88EF /* GL_PIXEL_UNPACK_BUFFER_BINDING */, &prev_pbo);
        if (p_glBindBuffer && prev_pbo) p_glBindBuffer(0x88EC /* GL_PIXEL_UNPACK_BUFFER */, 0);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glPixelStorei(0x0CF2 /* GL_UNPACK_ROW_LENGTH */, 0);
        glPixelStorei(0x0CF3 /* GL_UNPACK_SKIP_ROWS */, 0);
        glPixelStorei(0x0CF4 /* GL_UNPACK_SKIP_PIXELS */, 0);
        glBindTexture(GL_TEXTURE_2D, cb->tex);
        glTexSubImage2D(GL_TEXTURE_2D, 0, (GLint)x, (GLint)y, (GLsizei)w, (GLsizei)h,
                        fmt ? fmt : GL_RGBA, typ ? map_tex_type(typ) : GL_UNSIGNED_BYTE, pixels);
        glPixelStorei(GL_UNPACK_ALIGNMENT, prev_align);
        glPixelStorei(0x0CF2 /* GL_UNPACK_ROW_LENGTH */, prev_row_len);
        glPixelStorei(0x0CF3 /* GL_UNPACK_SKIP_ROWS */, prev_skip_rows);
        glPixelStorei(0x0CF4 /* GL_UNPACK_SKIP_PIXELS */, prev_skip_px);
        if (p_glBindBuffer && prev_pbo) p_glBindBuffer(0x88EC /* GL_PIXEL_UNPACK_BUFFER */, (GLuint)prev_pbo);
        glBindTexture(GL_TEXTURE_2D, (GLuint)prev_tex);
        leave_master_ctx(prev);
    }
    return 0;
}

static int32_t gl_shim_read_color_buffer_impl(uint32_t cb_id, uint8_t* dst_rgba, uint32_t dst_len) {
    CbEntry* cb = find_cb(cb_id);
    if (!cb || !dst_rgba) return -1;
    uint64_t need = (uint64_t)cb->w * (uint64_t)cb->h * 4ULL;
    if (dst_len < need) return -1;
    if (g_use_hw && cb->fbo) {
        HGLRC prev = enter_master_ctx();
        GLint prev_fbo = 0, prev_align = 4, prev_pbo = 0;
        GLint prev_row_len = 0, prev_skip_rows = 0, prev_skip_px = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prev_fbo);
        glGetIntegerv(GL_PACK_ALIGNMENT, &prev_align);
        glGetIntegerv(0x88ED /* GL_PIXEL_PACK_BUFFER_BINDING */, &prev_pbo);
        glGetIntegerv(0x0D02 /* GL_PACK_ROW_LENGTH */, &prev_row_len);
        glGetIntegerv(0x0D03 /* GL_PACK_SKIP_ROWS */, &prev_skip_rows);
        glGetIntegerv(0x0D04 /* GL_PACK_SKIP_PIXELS */, &prev_skip_px);
        glFinish();
        if (p_glBindBuffer && prev_pbo) p_glBindBuffer(0x88EB /* GL_PIXEL_PACK_BUFFER */, 0);
        p_glBindFramebuffer(GL_FRAMEBUFFER, cb->fbo);
        glPixelStorei(GL_PACK_ALIGNMENT, 4);
        glPixelStorei(0x0D02 /* GL_PACK_ROW_LENGTH */, 0);
        glPixelStorei(0x0D03 /* GL_PACK_SKIP_ROWS */, 0);
        glPixelStorei(0x0D04 /* GL_PACK_SKIP_PIXELS */, 0);
        glReadPixels(0, 0, (GLsizei)cb->w, (GLsizei)cb->h, GL_RGBA, GL_UNSIGNED_BYTE, dst_rgba);
        /* OpenGL glReadPixels is bottom-up; flip rows to match top-down Android framebuffer */
        if (cb->h > 1) {
            size_t row_bytes = (size_t)cb->w * 4;
            uint8_t* tmp_row = (uint8_t*)malloc(row_bytes);
            if (tmp_row) {
                for (uint32_t y = 0; y < cb->h / 2; ++y) {
                    uint8_t* r_top = dst_rgba + (size_t)y * row_bytes;
                    uint8_t* r_bot = dst_rgba + (size_t)(cb->h - 1 - y) * row_bytes;
                    memcpy(tmp_row, r_top, row_bytes);
                    memcpy(r_top, r_bot, row_bytes);
                    memcpy(r_bot, tmp_row, row_bytes);
                }
                free(tmp_row);
            }
        }
        glPixelStorei(GL_PACK_ALIGNMENT, prev_align);
        glPixelStorei(0x0D02 /* GL_PACK_ROW_LENGTH */, prev_row_len);
        glPixelStorei(0x0D03 /* GL_PACK_SKIP_ROWS */, prev_skip_rows);
        glPixelStorei(0x0D04 /* GL_PACK_SKIP_PIXELS */, prev_skip_px);
        if (p_glBindBuffer && prev_pbo) p_glBindBuffer(0x88EB /* GL_PIXEL_PACK_BUFFER */, (GLuint)prev_pbo);
        p_glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)prev_fbo);
        leave_master_ctx(prev);
        return (int32_t)need;
    }
    if (cb->cpu_rgba) {
        memcpy(dst_rgba, cb->cpu_rgba, (size_t)need);
        return (int32_t)need;
    }
    return -1;
}

/* ---- Direct window presentation (zero glReadPixels, zero CPU pixel loop) ---- */
typedef BOOL (WINAPI *PFN_wglSwapIntervalEXT)(int);
static uint8_t* g_present_bgra = NULL;
static size_t g_present_bgra_cap = 0;

static int setup_present_gl(void);

static void gl_shim_attach_window_impl(uint64_t hwnd) {
    g_present_hwnd = (HWND)(uintptr_t)hwnd;
    g_present_hdc = NULL;
    g_present_ready = 0;
    /* Run SetPixelFormat + wglSwapIntervalEXT(0) eagerly on the GL worker thread. */
    if (g_initialized && g_use_hw && g_present_hwnd) {
        setup_present_gl();
    }
}

void gl_shim_release_thread(void) {
    /* Dedicated GL worker thread owns all WGL contexts permanently; no-op. */
}

static int setup_present_gl(void) {
    if (g_present_ready != 0) return g_present_ready;
    g_present_ready = -1;
    if (!g_use_hw || !g_hrc || !g_present_hwnd) return -1;
    HDC hdc = GetDC(g_present_hwnd);
    if (!hdc) return -1;
    /* Window must carry the same pixel format as the shared context's DC. */
    int pf_master = GetPixelFormat(g_hdc);
    PIXELFORMATDESCRIPTOR pfd;
    memset(&pfd, 0, sizeof(pfd));
    DescribePixelFormat(g_hdc, pf_master, sizeof(pfd), &pfd);
    int cur = GetPixelFormat(hdc);
    if (cur == 0) {
        if (!SetPixelFormat(hdc, pf_master, &pfd)) { ReleaseDC(g_present_hwnd, hdc); return -1; }
    } else if (cur != pf_master) {
        ReleaseDC(g_present_hwnd, hdc);
        return -1;
    }
    HGLRC prev = wglGetCurrentContext();
    HDC prev_dc = wglGetCurrentDC();
    if (!wglMakeCurrent(hdc, g_hrc)) {
        ReleaseDC(g_present_hwnd, hdc);
        return -1;
    }
    /* Never block the vCPU thread on vblank. */
    PFN_wglSwapIntervalEXT swap_iv = (PFN_wglSwapIntervalEXT)wglGetProcAddress("wglSwapIntervalEXT");
    if (swap_iv) swap_iv(0);
    if (prev) wglMakeCurrent(prev_dc ? prev_dc : g_hdc, prev);
    g_present_hdc = hdc;   /* window class is CS_OWNDC: DC stays valid */
    g_present_ready = 1;
    return 1;
}

static int32_t present_cpu_gdi(CbEntry* cb) {
    if (!cb->cpu_rgba || !g_present_hwnd) return -1;
    size_t px = (size_t)cb->w * (size_t)cb->h;
    if (g_present_bgra_cap < px * 4) {
        free(g_present_bgra);
        g_present_bgra = (uint8_t*)malloc(px * 4);
        g_present_bgra_cap = g_present_bgra ? px * 4 : 0;
        if (!g_present_bgra) return -1;
    }
    const uint32_t* s = (const uint32_t*)cb->cpu_rgba;
    uint32_t* d = (uint32_t*)g_present_bgra;
    for (size_t i = 0; i < px; ++i) {
        uint32_t v = s[i]; /* memory RGBA -> little-endian 0xAABBGGRR */
        d[i] = 0xFF000000u | ((v & 0xFFu) << 16) | (v & 0xFF00u) | ((v >> 16) & 0xFFu);
    }
    HDC hdc = GetDC(g_present_hwnd);
    if (!hdc) return -1;
    RECT rc;
    GetClientRect(g_present_hwnd, &rc);
    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = (LONG)cb->w;
    bmi.bmiHeader.biHeight = -((LONG)cb->h);
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    SetStretchBltMode(hdc, COLORONCOLOR);
    StretchDIBits(hdc, 0, 0, rc.right - rc.left, rc.bottom - rc.top,
                  0, 0, (int)cb->w, (int)cb->h, g_present_bgra, &bmi, DIB_RGB_COLORS, SRCCOPY);
    ReleaseDC(g_present_hwnd, hdc);
    return 1;
}

/* Present colour buffer `cb_id` straight onto the attached window.
 * HW: glBlitFramebuffer(cb->fbo -> window back buffer, vertical flip) + SwapBuffers.
 * CPU: one tight RGBA->BGRA pass + StretchDIBits.
 * Returns 1 when presented, <= 0 when the caller must fall back to readback. */
static int32_t gl_shim_present_cb_impl(uint32_t cb_id) {
    if (!g_present_hwnd || !IsWindow(g_present_hwnd)) return 0;
    CbEntry* cb = find_cb(cb_id);
    if (!cb) return -1;
    if (!g_use_hw || !cb->fbo || !p_glBlitFramebuffer) return present_cpu_gdi(cb);
    if (setup_present_gl() != 1) return present_cpu_gdi(cb);

    RECT rc;
    GetClientRect(g_present_hwnd, &rc);
    GLint dw = (GLint)(rc.right - rc.left);
    GLint dh = (GLint)(rc.bottom - rc.top);
    if (dw <= 0 || dh <= 0) return 1; /* minimised */

    HGLRC prev = wglGetCurrentContext();
    HDC prev_dc = wglGetCurrentDC();
    if (prev && prev != g_hrc) {
        glFlush();
    }
    if (!wglMakeCurrent(g_present_hdc, g_hrc)) return present_cpu_gdi(cb);
    GLint prev_read = 0, prev_draw = 0;
    GLboolean prev_cmask[4] = {1, 1, 1, 1};
    glGetIntegerv(0x8CAA /* GL_READ_FRAMEBUFFER_BINDING */, &prev_read);
    glGetIntegerv(0x8CA6 /* GL_DRAW_FRAMEBUFFER_BINDING */, &prev_draw);
    glGetBooleanv(GL_COLOR_WRITEMASK, prev_cmask);
    GLboolean sc = glIsEnabled(GL_SCISSOR_TEST);
    if (sc) glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    p_glBindFramebuffer(GL_READ_FRAMEBUFFER, cb->fbo);
    p_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    /* Colour buffer FBOs already use standard bottom-up GL orientation; blit 1:1. */
    p_glBlitFramebuffer(0, 0, (GLint)cb->w, (GLint)cb->h,
                        0, 0, dw, dh,
                        GL_COLOR_BUFFER_BIT, GL_LINEAR);
    BOOL swapped = SwapBuffers(g_present_hdc);
    if (!swapped) {
        g_present_ready = 0;
    }

    glColorMask(prev_cmask[0], prev_cmask[1], prev_cmask[2], prev_cmask[3]);
    if (sc) glEnable(GL_SCISSOR_TEST);
    p_glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)prev_read);
    p_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)prev_draw);
    if (prev) wglMakeCurrent(prev_dc ? prev_dc : g_hdc, prev);
    else wglMakeCurrent(g_hdc, g_hrc);
    return swapped ? 1 : present_cpu_gdi(cb);
}

/* Internal GLES2/3 shader program for rcCompose layer blitting */
static GLuint g_compose_prog = 0;
static GLuint g_compose_vao = 0;
static GLuint g_compose_vbo = 0;
static GLint  g_compose_u_tex = -1;
static GLint  g_compose_u_solid = -1;
static GLint  g_compose_u_color = -1;
static GLint  g_compose_u_alpha = -1;

static int ensure_compose_program(void) {
    if (g_compose_prog) return 1;
    if (!g_use_hw || !p_glCreateShader || !p_glCreateProgram || !p_glShaderSource ||
        !p_glCompileShader || !p_glAttachShader || !p_glLinkProgram || !p_glGetProgramiv) {
        return 0;
    }
    const char* vs_src = g_is_es ?
        "#version 300 es\n"
        "layout(location=0) in vec2 aPos;\n"
        "layout(location=1) in vec2 aUv;\n"
        "out vec2 vUv;\n"
        "void main() { vUv = aUv; gl_Position = vec4(aPos, 0.0, 1.0); }\n"
        :
        "#version 120\n"
        "attribute vec2 aPos;\n"
        "attribute vec2 aUv;\n"
        "varying vec2 vUv;\n"
        "void main() { vUv = aUv; gl_Position = vec4(aPos, 0.0, 1.0); }\n";
    const char* fs_src = g_is_es ?
        "#version 300 es\n"
        "precision mediump float;\n"
        "in vec2 vUv;\n"
        "uniform sampler2D uTex;\n"
        "uniform int uSolid;\n"
        "uniform vec4 uColor;\n"
        "uniform float uAlpha;\n"
        "out vec4 oColor;\n"
        "void main() {\n"
        "  vec4 c = (uSolid != 0) ? uColor : texture(uTex, vUv);\n"
        "  oColor = vec4(c.rgb * uAlpha, c.a * uAlpha);\n"
        "}\n"
        :
        "#version 120\n"
        "varying vec2 vUv;\n"
        "uniform sampler2D uTex;\n"
        "uniform int uSolid;\n"
        "uniform vec4 uColor;\n"
        "uniform float uAlpha;\n"
        "void main() {\n"
        "  vec4 c = (uSolid != 0) ? uColor : texture2D(uTex, vUv);\n"
        "  gl_FragColor = vec4(c.rgb * uAlpha, c.a * uAlpha);\n"
        "}\n";

    GLuint vs = p_glCreateShader(0x8B31 /* GL_VERTEX_SHADER */);
    p_glShaderSource(vs, 1, &vs_src, NULL);
    p_glCompileShader(vs);
    GLint ok = 0;
    if (p_glGetShaderiv) p_glGetShaderiv(vs, 0x8B81, &ok);
    if (!ok) { if (p_glDeleteShader) p_glDeleteShader(vs); return 0; }

    GLuint fs = p_glCreateShader(0x8B30 /* GL_FRAGMENT_SHADER */);
    p_glShaderSource(fs, 1, &fs_src, NULL);
    p_glCompileShader(fs);
    ok = 0;
    if (p_glGetShaderiv) p_glGetShaderiv(fs, 0x8B81, &ok);
    if (!ok) { if (p_glDeleteShader) { p_glDeleteShader(vs); p_glDeleteShader(fs); } return 0; }

    GLuint prog = p_glCreateProgram();
    p_glAttachShader(prog, vs);
    p_glAttachShader(prog, fs);
    if (p_glBindAttribLocation) {
        p_glBindAttribLocation(prog, 0, "aPos");
        p_glBindAttribLocation(prog, 1, "aUv");
    }
    p_glLinkProgram(prog);
    ok = 0;
    p_glGetProgramiv(prog, 0x8B82, &ok);
    if (p_glDeleteShader) { p_glDeleteShader(vs); p_glDeleteShader(fs); }
    if (!ok) { if (p_glDeleteProgram) p_glDeleteProgram(prog); return 0; }

    g_compose_prog = prog;
    if (p_glGetUniformLocation) {
        g_compose_u_tex = p_glGetUniformLocation(prog, "uTex");
        g_compose_u_solid = p_glGetUniformLocation(prog, "uSolid");
        g_compose_u_color = p_glGetUniformLocation(prog, "uColor");
        g_compose_u_alpha = p_glGetUniformLocation(prog, "uAlpha");
    }
    if (p_glGenVertexArrays) p_glGenVertexArrays(1, &g_compose_vao);
    if (p_glGenBuffers) p_glGenBuffers(1, &g_compose_vbo);
    return 1;
}

static void cpu_compose_layer(
    CbEntry* dst,
    const CbEntry* src,
    uint32_t compose_mode,
    int32_t dl, int32_t dt, int32_t dr, int32_t db,
    float cl, float ct, float cr, float cb_crop,
    uint32_t blend_mode,
    float alpha,
    uint8_t sr, uint8_t sg, uint8_t sb, uint8_t sa
) {
    if (!dst->cpu_rgba || dst->w == 0 || dst->h == 0) return;
    if (dl < 0) dl = 0;
    if (dt < 0) dt = 0;
    if (dr > (int32_t)dst->w) dr = (int32_t)dst->w;
    if (db > (int32_t)dst->h) db = (int32_t)dst->h;
    if (dl >= dr || dt >= db) return;

    float dw = (float)(dr - dl);
    float dh = (float)(db - dt);
    for (int32_t y = dt; y < db; ++y) {
        for (int32_t x = dl; x < dr; ++x) {
            float fr = 0.0f, fg = 0.0f, fb = 0.0f, fa = 0.0f;
            if (compose_mode == 2) {
                fr = (float)sr * alpha;
                fg = (float)sg * alpha;
                fb = (float)sb * alpha;
                fa = ((float)sa / 255.0f) * alpha;
            } else if (src && src->cpu_rgba && src->w > 0 && src->h > 0) {
                float u = ((float)(x - dl) + 0.5f) / dw;
                float v = ((float)(y - dt) + 0.5f) / dh;
                float sx_f = cl + u * (cr - cl);
                float sy_f = ct + v * (cb_crop - ct);
                int32_t sx = (int32_t)sx_f;
                int32_t sy = (int32_t)sy_f;
                if (sx < 0) sx = 0;
                if (sy < 0) sy = 0;
                if (sx >= (int32_t)src->w) sx = (int32_t)src->w - 1;
                if (sy >= (int32_t)src->h) sy = (int32_t)src->h - 1;
                const uint8_t* sp = src->cpu_rgba + ((size_t)sy * src->w + (size_t)sx) * 4;
                fr = (float)sp[0] * alpha;
                fg = (float)sp[1] * alpha;
                fb = (float)sp[2] * alpha;
                fa = ((float)sp[3] / 255.0f) * alpha;
            } else {
                continue;
            }
            uint8_t* dp = dst->cpu_rgba + ((size_t)y * dst->w + (size_t)x) * 4;
            if (blend_mode == 2 /* PREMULTIPLIED */) {
                float inv = 1.0f - fa;
                dp[0] = (uint8_t)(fr + (float)dp[0] * inv > 255.0f ? 255.0f : fr + (float)dp[0] * inv);
                dp[1] = (uint8_t)(fg + (float)dp[1] * inv > 255.0f ? 255.0f : fg + (float)dp[1] * inv);
                dp[2] = (uint8_t)(fb + (float)dp[2] * inv > 255.0f ? 255.0f : fb + (float)dp[2] * inv);
                dp[3] = (uint8_t)((fa + ((float)dp[3] / 255.0f) * inv) * 255.0f > 255.0f ? 255.0f : (fa + ((float)dp[3] / 255.0f) * inv) * 255.0f);
            } else if (blend_mode == 3 /* COVERAGE */) {
                float inv = 1.0f - fa;
                dp[0] = (uint8_t)(fr * fa + (float)dp[0] * inv > 255.0f ? 255.0f : fr * fa + (float)dp[0] * inv);
                dp[1] = (uint8_t)(fg * fa + (float)dp[1] * inv > 255.0f ? 255.0f : fg * fa + (float)dp[1] * inv);
                dp[2] = (uint8_t)(fb * fa + (float)dp[2] * inv > 255.0f ? 255.0f : fb * fa + (float)dp[2] * inv);
                dp[3] = (uint8_t)((fa + ((float)dp[3] / 255.0f) * inv) * 255.0f > 255.0f ? 255.0f : (fa + ((float)dp[3] / 255.0f) * inv) * 255.0f);
            } else {
                dp[0] = (uint8_t)(fr > 255.0f ? 255.0f : fr);
                dp[1] = (uint8_t)(fg > 255.0f ? 255.0f : fg);
                dp[2] = (uint8_t)(fb > 255.0f ? 255.0f : fb);
                dp[3] = (uint8_t)(fa * 255.0f > 255.0f ? 255.0f : fa * 255.0f);
            }
        }
    }
}

static int32_t gl_shim_compose_impl(const uint8_t* buf, uint32_t len) {
    if (!g_initialized) gl_shim_init_impl();
    if (!buf || len < 16) return -1;
    j_write(GLJ_TAG_COMPOSE, NULL, 0, buf, len);

    uint32_t version = r_u32(buf, len, 0);
    uint32_t target_cb = 0;
    uint32_t num_layers = 0;
    uint32_t layers_off = 0;
    if (version == 1) {
        target_cb = r_u32(buf, len, 4);
        num_layers = r_u32(buf, len, 8);
        layers_off = 12;
    } else if (version == 2) {
        target_cb = r_u32(buf, len, 8);
        num_layers = r_u32(buf, len, 12);
        layers_off = 16;
    } else {
        return -1;
    }

    CbEntry* dst = find_cb(target_cb);
    if (!dst || dst->w == 0 || dst->h == 0) return -1;

    const uint32_t layer_stride = 56;
    if (num_layers > 256) num_layers = 256;

    if (!g_use_hw || !dst->fbo || !ensure_compose_program()) {
        if (dst->cpu_rgba) {
            memset(dst->cpu_rgba, 0, (size_t)dst->w * dst->h * 4);
        }
        for (uint32_t i = 0; i < num_layers; ++i) {
            uint32_t off = layers_off + i * layer_stride;
            if (off + layer_stride > len) break;
            uint32_t cb_h = r_u32(buf, len, off + 0);
            uint32_t mode = r_u32(buf, len, off + 4);
            int32_t dl = r_i32(buf, len, off + 8);
            int32_t dt = r_i32(buf, len, off + 12);
            int32_t dr = r_i32(buf, len, off + 16);
            int32_t db = r_i32(buf, len, off + 20);
            float cl = r_f32(buf, len, off + 24);
            float ct = r_f32(buf, len, off + 28);
            float cr = r_f32(buf, len, off + 32);
            float cb_c = r_f32(buf, len, off + 36);
            uint32_t blend = r_u32(buf, len, off + 40);
            float alpha = r_f32(buf, len, off + 44);
            uint8_t sr = r_u8(buf, len, off + 48);
            uint8_t sg = r_u8(buf, len, off + 49);
            uint8_t sb = r_u8(buf, len, off + 50);
            uint8_t sa = r_u8(buf, len, off + 51);
            cpu_compose_layer(dst, find_cb(cb_h), mode, dl, dt, dr, db, cl, ct, cr, cb_c, blend, alpha, sr, sg, sb, sa);
        }
        return 0;
    }

    HGLRC prev_hrc = enter_master_ctx();

    /* Save touched GL state so master context stays clean */
    GLint prev_fbo = 0, prev_vp[4] = {0, 0, 0, 0}, prev_prog = 0;
    GLint prev_active_tex = 0x84C0, prev_tex = 0, prev_vao = 0, prev_vbo = 0;
    GLint prev_blend_src_rgb = 1, prev_blend_dst_rgb = 0;
    GLint prev_blend_src_a = 1, prev_blend_dst_a = 0;
    GLfloat prev_cc[4] = {0, 0, 0, 0};
    GLboolean prev_blend = glIsEnabled(GL_BLEND);
    GLboolean prev_scissor = glIsEnabled(GL_SCISSOR_TEST);
    GLboolean prev_depth = glIsEnabled(GL_DEPTH_TEST);
    GLboolean prev_cull = glIsEnabled(GL_CULL_FACE);
    GLboolean prev_stencil = glIsEnabled(GL_STENCIL_TEST);
    GLboolean prev_cmask[4] = {1, 1, 1, 1};

    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prev_fbo);
    glGetIntegerv(GL_VIEWPORT, prev_vp);
    glGetIntegerv(0x8B8D /* GL_CURRENT_PROGRAM */, &prev_prog);
    glGetIntegerv(0x84E0 /* GL_ACTIVE_TEXTURE */, &prev_active_tex);
    glGetIntegerv(0x85B5 /* GL_VERTEX_ARRAY_BINDING */, &prev_vao);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &prev_vbo);
    glGetIntegerv(0x80C9 /* GL_BLEND_SRC_RGB */, &prev_blend_src_rgb);
    glGetIntegerv(0x80C8 /* GL_BLEND_DST_RGB */, &prev_blend_dst_rgb);
    glGetIntegerv(0x80CB /* GL_BLEND_SRC_ALPHA */, &prev_blend_src_a);
    glGetIntegerv(0x80CA /* GL_BLEND_DST_ALPHA */, &prev_blend_dst_a);
    glGetFloatv(GL_COLOR_CLEAR_VALUE, prev_cc);
    glGetBooleanv(GL_COLOR_WRITEMASK, prev_cmask);
    if (p_glActiveTexture) p_glActiveTexture(0x84C0 /* GL_TEXTURE0 */);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &prev_tex);

    p_glBindFramebuffer(GL_FRAMEBUFFER, dst->fbo);
    glViewport(0, 0, (GLsizei)dst->w, (GLsizei)dst->h);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_STENCIL_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    p_glUseProgram(g_compose_prog);
    if (g_compose_u_tex >= 0 && p_glUniform1i) p_glUniform1i(g_compose_u_tex, 0);
    if (p_glBindVertexArray && g_compose_vao) p_glBindVertexArray(g_compose_vao);
    p_glBindBuffer(GL_ARRAY_BUFFER, g_compose_vbo);
    if (p_glEnableVertexAttribArray) {
        p_glEnableVertexAttribArray(0);
        p_glEnableVertexAttribArray(1);
    }
    if (p_glVertexAttribPointer) {
        p_glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (const void*)0);
        p_glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (const void*)(2 * sizeof(float)));
    }

    for (uint32_t i = 0; i < num_layers; ++i) {
        uint32_t off = layers_off + i * layer_stride;
        if (off + layer_stride > len) break;

        uint32_t cb_h = r_u32(buf, len, off + 0);
        uint32_t mode = r_u32(buf, len, off + 4);
        int32_t dl = r_i32(buf, len, off + 8);
        int32_t dt = r_i32(buf, len, off + 12);
        int32_t dr = r_i32(buf, len, off + 16);
        int32_t db = r_i32(buf, len, off + 20);
        float cl = r_f32(buf, len, off + 24);
        float ct = r_f32(buf, len, off + 28);
        float cr = r_f32(buf, len, off + 32);
        float cb_c = r_f32(buf, len, off + 36);
        uint32_t blend = r_u32(buf, len, off + 40);
        float alpha = r_f32(buf, len, off + 44);
        uint8_t sr = r_u8(buf, len, off + 48);
        uint8_t sg = r_u8(buf, len, off + 49);
        uint8_t sb = r_u8(buf, len, off + 50);
        uint8_t sa = r_u8(buf, len, off + 51);

        if (dl >= dr || dt >= db) continue;

        if (blend == 2 /* PREMULTIPLIED */) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        } else if (blend == 3 /* COVERAGE */) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        } else {
            glDisable(GL_BLEND);
        }

        float x0 = ((float)dl / (float)dst->w) * 2.0f - 1.0f;
        float x1 = ((float)dr / (float)dst->w) * 2.0f - 1.0f;
        float y0 = 1.0f - ((float)dt / (float)dst->h) * 2.0f;
        float y1 = 1.0f - ((float)db / (float)dst->h) * 2.0f;

        if (mode == 2 /* SOLID_COLOR */) {
            if (g_compose_u_solid >= 0 && p_glUniform1i) p_glUniform1i(g_compose_u_solid, 1);
            if (g_compose_u_color >= 0 && p_glUniform4f) {
                p_glUniform4f(g_compose_u_color, (float)sr / 255.0f, (float)sg / 255.0f,
                              (float)sb / 255.0f, (float)sa / 255.0f);
            }
            if (g_compose_u_alpha >= 0 && p_glUniform1f) p_glUniform1f(g_compose_u_alpha, alpha);
            float verts[16] = {
                x0, y0, 0.0f, 1.0f,
                x1, y0, 1.0f, 1.0f,
                x0, y1, 0.0f, 0.0f,
                x1, y1, 1.0f, 0.0f
            };
            p_glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof(verts), verts, GL_DYNAMIC_DRAW);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        } else if (cb_h != 0) {
            CbEntry* src = find_cb(cb_h);
            if (!src || !src->tex || src->w == 0 || src->h == 0) continue;
            float u0 = cl / (float)src->w;
            float u1 = cr / (float)src->w;
            float v0 = 1.0f - ct / (float)src->h;
            float v1 = 1.0f - cb_c / (float)src->h;
            if (cr <= cl && cb_c <= ct) { u0 = 0.0f; v0 = 1.0f; u1 = 1.0f; v1 = 0.0f; }

            glBindTexture(GL_TEXTURE_2D, src->tex);
            if (g_compose_u_solid >= 0 && p_glUniform1i) p_glUniform1i(g_compose_u_solid, 0);
            if (g_compose_u_alpha >= 0 && p_glUniform1f) p_glUniform1f(g_compose_u_alpha, alpha);
            float verts[16] = {
                x0, y0, u0, v0,
                x1, y0, u1, v0,
                x0, y1, u0, v1,
                x1, y1, u1, v1
            };
            p_glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof(verts), verts, GL_DYNAMIC_DRAW);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        }
    }

    /* Restore saved GL state */
    glBindTexture(GL_TEXTURE_2D, (GLuint)prev_tex);
    if (p_glActiveTexture) p_glActiveTexture((GLenum)prev_active_tex);
    p_glBindBuffer(GL_ARRAY_BUFFER, (GLuint)prev_vbo);
    if (p_glBindVertexArray) p_glBindVertexArray((GLuint)prev_vao);
    p_glUseProgram((GLuint)prev_prog);
    p_glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)prev_fbo);
    glViewport(prev_vp[0], prev_vp[1], prev_vp[2], prev_vp[3]);
    glClearColor(prev_cc[0], prev_cc[1], prev_cc[2], prev_cc[3]);
    glColorMask(prev_cmask[0], prev_cmask[1], prev_cmask[2], prev_cmask[3]);
    if (p_glBlendFuncSeparate) {
        p_glBlendFuncSeparate((GLenum)prev_blend_src_rgb, (GLenum)prev_blend_dst_rgb,
                              (GLenum)prev_blend_src_a, (GLenum)prev_blend_dst_a);
    } else {
        glBlendFunc((GLenum)prev_blend_src_rgb, (GLenum)prev_blend_dst_rgb);
    }
    if (prev_blend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    if (prev_scissor) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
    if (prev_depth) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    if (prev_cull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    if (prev_stencil) glEnable(GL_STENCIL_TEST); else glDisable(GL_STENCIL_TEST);
    leave_master_ctx(prev_hrc);
    return 0;
}

/* Replace GL_OES_EGL_image_external extension lines & samplerExternalOES for hosts without it */
static char* patch_shader_oes(const char* src, size_t len) {
    char* copy = (char*)malloc(len + 1);
    if (!copy) return NULL;
    memcpy(copy, src, len);
    copy[len] = '\0';

    char* out = (char*)malloc(len + 64);
    if (!out) { free(copy); return NULL; }
    const char* p = copy;
    const char* end = copy + len;
    char* q = out;
    while (p < end) {
        if (!g_has_oes_ext && (end - p) >= 10 && memcmp(p, "#extension", 10) == 0) {
            const char* nl = (const char*)memchr(p, '\n', (size_t)(end - p));
            size_t line_len = nl ? (size_t)(nl - p) : (size_t)(end - p);
            const char* hit = strstr(p, "GL_OES_EGL_image_external");
            if (hit && (size_t)(hit - p) < line_len) {
                /* Comment out extension directive */
                *q++ = '/'; *q++ = '/';
                memcpy(q, p, line_len);
                q += line_len;
                p += line_len;
                continue;
            }
        }
        if (!g_has_oes_ext && (end - p) >= 18 && memcmp(p, "samplerExternalOES", 18) == 0) {
            memcpy(q, "sampler2D", 9);
            q += 9;
            p += 18;
            continue;
        }
        *q++ = *p++;
    }
    *q = '\0';
    free(copy);
    return out;
}

static void cpu_get_integerv(GLenum pname, GLint* out, uint32_t count) {
    if (count == 0) return;
    if (pname == GL_MAX_TEXTURE_SIZE_VAL || pname == GL_MAX_RENDERBUFFER_SIZE) out[0] = 4096;
    else if (pname == GL_MAX_VERTEX_ATTRIBS) out[0] = 16;
    else if (pname == GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS || pname == GL_MAX_TEXTURE_IMAGE_UNITS) out[0] = 16;
    else if (pname == GL_MAX_VARYING_VECTORS) out[0] = 16;
    else if (pname == GL_MAX_VERTEX_UNIFORM_VECTORS || pname == GL_MAX_FRAGMENT_UNIFORM_VECTORS) out[0] = 256;
    else if (pname == GL_MAJOR_VERSION) out[0] = 3;
    else if (pname == GL_MINOR_VERSION) out[0] = 0;
    else if (pname == GL_SHADER_COMPILER) out[0] = 1;
    else if (pname == 0x8D57 /* GL_MAX_SAMPLES */) out[0] = 4;
    else if (pname == 0x8CDF /* GL_MAX_COLOR_ATTACHMENTS */) out[0] = 4;
    else if (pname == 0x8824 /* GL_MAX_DRAW_BUFFERS */) out[0] = 4;
    else if (pname == 0x0D3A /* GL_MAX_VIEWPORT_DIMS */ && count >= 2) { out[0] = 4096; out[1] = 4096; }
    else if (pname == 0x0D50 /* SUBPIXEL_BITS */) out[0] = 4;
    else if (pname == 0x0D52 || pname == 0x0D53 || pname == 0x0D54 || pname == 0x0D55) out[0] = 8;
    else if (pname == 0x0D56) out[0] = 24;
    else if (pname == 0x0D57) out[0] = 8;
    else out[0] = 0;
}

static void cpu_clear_active_cb(uint32_t cb_id, uint32_t mask) {
    if ((mask & GL_COLOR_BUFFER_BIT) == 0) return;
    CbEntry* cb = find_cb(cb_id);
    if (!cb || !cb->cpu_rgba) return;
    uint32_t px = cb->w * cb->h;
    for (uint32_t i = 0; i < px; ++i) {
        cb->cpu_rgba[i * 4 + 0] = g_clear_r;
        cb->cpu_rgba[i * 4 + 1] = g_clear_g;
        cb->cpu_rgba[i * 4 + 2] = g_clear_b;
        cb->cpu_rgba[i * 4 + 3] = g_clear_a;
    }
}

static uint8_t clamp_u8(float f) {
    if (f <= 0.0f) return 0;
    if (f >= 1.0f) return 255;
    return (uint8_t)(f * 255.0f + 0.5f);
}

static int32_t gl_shim_exec_packet_impl(
    uint32_t ctx_id,
    uint32_t op,
    const uint8_t* args,
    uint32_t args_len,
    uint8_t* out_buf,
    uint32_t out_cap
) {
    if (!g_initialized) gl_shim_init_impl();
    CtxEntry* ctx = get_or_create_ctx(ctx_id);
    if (g_use_hw) ensure_ctx(ctx);
    if (g_j_enabled && !g_j_replaying && !gl_op_is_query(op)) {
        uint32_t jh[2] = { ctx_id, op };
        j_write(GLJ_TAG_EXEC_PKT, jh, 8, args, args_len);
    }

    switch (op) {
    /* --- State / Clear / Viewport --- */
    case 2048: { /* glActiveTexture */
        uint32_t unit = r_u32(args, args_len, 0);
        if (unit >= 0x84C0 && unit < 0x84D0) ctx->active_unit = unit - 0x84C0;
        if (g_use_hw && p_glActiveTexture) p_glActiveTexture(unit);
        return 0;
    }
    case 2055: /* glBlendColor */
        if (g_use_hw && p_glBlendColor) p_glBlendColor(r_f32(args, args_len, 0), r_f32(args, args_len, 4), r_f32(args, args_len, 8), r_f32(args, args_len, 12));
        return 0;
    case 2056: /* glBlendEquation */
        if (g_use_hw && p_glBlendEquation) p_glBlendEquation(r_u32(args, args_len, 0));
        return 0;
    case 2057: /* glBlendEquationSeparate */
        if (g_use_hw && p_glBlendEquationSeparate) p_glBlendEquationSeparate(r_u32(args, args_len, 0), r_u32(args, args_len, 4));
        return 0;
    case 2058: /* glBlendFunc */
        if (g_use_hw) glBlendFunc(r_u32(args, args_len, 0), r_u32(args, args_len, 4));
        return 0;
    case 2059: /* glBlendFuncSeparate */
        if (g_use_hw && p_glBlendFuncSeparate) p_glBlendFuncSeparate(r_u32(args, args_len, 0), r_u32(args, args_len, 4), r_u32(args, args_len, 8), r_u32(args, args_len, 12));
        return 0;
    case 2063: { /* glClear */
        uint32_t mask = r_u32(args, args_len, 0);
        if (g_use_hw) glClear(mask);
        else cpu_clear_active_cb(ctx->draw_cb, mask);
        return 0;
    }
    case 2064: { /* glClearColor */
        float r = r_f32(args, args_len, 0), g = r_f32(args, args_len, 4);
        float b = r_f32(args, args_len, 8), a = r_f32(args, args_len, 12);
        g_clear_r = clamp_u8(r); g_clear_g = clamp_u8(g); g_clear_b = clamp_u8(b); g_clear_a = clamp_u8(a);
        if (g_use_hw) glClearColor(r, g, b, a);
        return 0;
    }
    case 2065: /* glClearDepthf */
        if (g_use_hw && p_glClearDepthf) p_glClearDepthf(r_f32(args, args_len, 0));
        return 0;
    case 2066: /* glClearStencil */
        if (g_use_hw) glClearStencil(r_i32(args, args_len, 0));
        return 0;
    case 2067: /* glColorMask */
        if (g_use_hw) glColorMask(r_u8(args, args_len, 0), r_u8(args, args_len, 1), r_u8(args, args_len, 2), r_u8(args, args_len, 3));
        return 0;
    case 2075: /* glCullFace */
        if (g_use_hw) glCullFace(r_u32(args, args_len, 0));
        return 0;
    case 2082: /* glDepthFunc */
        if (g_use_hw) glDepthFunc(r_u32(args, args_len, 0));
        return 0;
    case 2083: /* glDepthMask */
        if (g_use_hw) glDepthMask(r_u8(args, args_len, 0));
        return 0;
    case 2084: /* glDepthRangef */
        if (g_use_hw && p_glDepthRangef) p_glDepthRangef(r_f32(args, args_len, 0), r_f32(args, args_len, 4));
        return 0;
    case 2086: /* glDisable */
        if (g_use_hw) glDisable(r_u32(args, args_len, 0));
        return 0;
    case 2090: /* glEnable */
        if (g_use_hw) glEnable(r_u32(args, args_len, 0));
        return 0;
    case 2092: /* glFinish */
        if (g_use_hw) glFinish();
        return 0;
    case 2093: /* glFlush */
        if (g_use_hw) glFlush();
        return 0;
    case 2096: /* glFrontFace */
        if (g_use_hw) glFrontFace(r_u32(args, args_len, 0));
        return 0;
    case 2128: /* glHint */
        if (g_use_hw) glHint(r_u32(args, args_len, 0), r_u32(args, args_len, 4));
        return 0;
    case 2136: /* glLineWidth */
        if (g_use_hw) glLineWidth(r_f32(args, args_len, 0));
        return 0;
    case 2138: /* glPixelStorei */
        if (g_use_hw) glPixelStorei(r_u32(args, args_len, 0), r_i32(args, args_len, 4));
        return 0;
    case 2139: /* glPolygonOffset */
        if (g_use_hw) glPolygonOffset(r_f32(args, args_len, 0), r_f32(args, args_len, 4));
        return 0;
    case 2143: /* glSampleCoverage */
        if (g_use_hw && p_glSampleCoverage) p_glSampleCoverage(r_f32(args, args_len, 0), r_u8(args, args_len, 4));
        return 0;
    case 2144: /* glScissor */
        if (g_use_hw) glScissor(r_i32(args, args_len, 0), r_i32(args, args_len, 4), r_i32(args, args_len, 8), r_i32(args, args_len, 12));
        return 0;
    case 2147: /* glStencilFunc */
        if (g_use_hw) glStencilFunc(r_u32(args, args_len, 0), r_i32(args, args_len, 4), r_u32(args, args_len, 8));
        return 0;
    case 2148: /* glStencilFuncSeparate */
        if (g_use_hw && p_glStencilFuncSeparate) p_glStencilFuncSeparate(r_u32(args, args_len, 0), r_u32(args, args_len, 4), r_i32(args, args_len, 8), r_u32(args, args_len, 12));
        return 0;
    case 2149: /* glStencilMask */
        if (g_use_hw) glStencilMask(r_u32(args, args_len, 0));
        return 0;
    case 2150: /* glStencilMaskSeparate */
        if (g_use_hw && p_glStencilMaskSeparate) p_glStencilMaskSeparate(r_u32(args, args_len, 0), r_u32(args, args_len, 4));
        return 0;
    case 2151: /* glStencilOp */
        if (g_use_hw) glStencilOp(r_u32(args, args_len, 0), r_u32(args, args_len, 4), r_u32(args, args_len, 8));
        return 0;
    case 2152: /* glStencilOpSeparate */
        if (g_use_hw && p_glStencilOpSeparate) p_glStencilOpSeparate(r_u32(args, args_len, 0), r_u32(args, args_len, 4), r_u32(args, args_len, 8), r_u32(args, args_len, 12));
        return 0;
    case 2189: /* glViewport */
        if (g_use_hw) glViewport(r_i32(args, args_len, 0), r_i32(args, args_len, 4), r_i32(args, args_len, 8), r_i32(args, args_len, 12));
        return 0;

    /* --- Errors / Queries / Sync --- */
    case 2108: /* glGetError */
        if (g_use_hw) { while (glGetError() != 0) {} }
        w_u32(out_buf, out_cap, 0, 0);
        return 4;
    case 2255: /* glFinishRoundTrip */
        if (g_use_hw) glFinish();
        w_u32(out_buf, out_cap, 0, 0);
        return 4;
    case 2464: /* glGetGraphicsResetStatusEXT */
        w_u32(out_buf, out_cap, 0, 0);
        return 4;
    case 2106: { /* glGetBooleanv */
        uint32_t pname = r_u32(args, args_len, 0);
        uint32_t sz = r_u32(args, args_len, 4);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && sz > 0) glGetBooleanv(pname, out_buf);
        return (int32_t)sz;
    }
    case 2109: { /* glGetFloatv */
        uint32_t pname = r_u32(args, args_len, 0);
        uint32_t sz = r_u32(args, args_len, 4);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && sz > 0) glGetFloatv(pname, (GLfloat*)out_buf);
        return (int32_t)sz;
    }
    case 2111: { /* glGetIntegerv */
        uint32_t pname = r_u32(args, args_len, 0);
        uint32_t sz = r_u32(args, args_len, 4);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (pname == GL_FRAMEBUFFER_BINDING && sz >= 4) {
            w_u32(out_buf, out_cap, 0, ctx->guest_fbo);
        } else if (pname == GL_NUM_COMPRESSED_TEXTURE_FORMATS && sz >= 4) {
            w_u32(out_buf, out_cap, 0, 0);
        } else if (g_use_hw && sz >= 4) {
            glGetIntegerv(pname, (GLint*)out_buf);
            /* Drain error if guest queried an ES3 enum not on host */
            if (glGetError() != 0) cpu_get_integerv(pname, (GLint*)out_buf, sz / 4);
        } else if (sz >= 4) {
            cpu_get_integerv(pname, (GLint*)out_buf, sz / 4);
        }
        return (int32_t)sz;
    }
    case 2372: { /* glGetInteger64v */
        uint32_t pname = r_u32(args, args_len, 0);
        uint32_t sz = r_u32(args, args_len, 4);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGetInteger64v && sz >= 8) p_glGetInteger64v(pname, (GLint64*)out_buf);
        return (int32_t)sz;
    }
    case 2373: { /* glGetIntegeri_v */
        uint32_t target = r_u32(args, args_len, 0);
        uint32_t idx = r_u32(args, args_len, 4);
        uint32_t sz = r_u32(args, args_len, 8);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGetIntegeri_v && sz >= 4) p_glGetIntegeri_v(target, idx, (GLint*)out_buf);
        return (int32_t)sz;
    }
    case 2117: { /* glGetShaderPrecisionFormat */
        uint32_t st = r_u32(args, args_len, 0), pt = r_u32(args, args_len, 4);
        uint32_t rsz = r_u32(args, args_len, 8), psz = r_u32(args, args_len, 12);
        uint32_t tot = rsz + psz;
        if (tot > out_cap) tot = out_cap;
        if (tot > 0) memset(out_buf, 0, tot);
        if (g_use_hw && p_glGetShaderPrecisionFormat && rsz >= 8 && psz >= 4) {
            p_glGetShaderPrecisionFormat(st, pt, (GLint*)out_buf, (GLint*)(out_buf + rsz));
        } else if (rsz >= 8 && psz >= 4) {
            w_i32(out_buf, out_cap, 0, 127);
            w_i32(out_buf, out_cap, 4, 127);
            w_i32(out_buf, out_cap, rsz, 23);
        }
        return (int32_t)tot;
    }
    case 2253: { /* glGetCompressedTextureFormats */
        uint32_t sz = r_u32(args, args_len, 4);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        return (int32_t)sz;
    }
    case 2339: { /* glGetInternalformativ */
        uint32_t sz = r_u32(args, args_len, 16);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGetInternalformativ && sz >= 4) {
            p_glGetInternalformativ(r_u32(args, args_len, 0), r_u32(args, args_len, 4),
                                    r_u32(args, args_len, 8), r_i32(args, args_len, 12), (GLint*)out_buf);
        }
        return (int32_t)sz;
    }
    case 2129: w_u32(out_buf, out_cap, 0, (g_use_hw && p_glIsBuffer) ? p_glIsBuffer(r_u32(args, args_len, 0)) : 0); return 4;
    case 2130: w_u32(out_buf, out_cap, 0, g_use_hw ? glIsEnabled(r_u32(args, args_len, 0)) : 0); return 4;
    case 2131: w_u32(out_buf, out_cap, 0, (g_use_hw && p_glIsFramebuffer) ? p_glIsFramebuffer(r_u32(args, args_len, 0)) : 0); return 4;
    case 2132: w_u32(out_buf, out_cap, 0, (g_use_hw && p_glIsProgram) ? p_glIsProgram(r_u32(args, args_len, 0)) : 0); return 4;
    case 2133: w_u32(out_buf, out_cap, 0, (g_use_hw && p_glIsRenderbuffer) ? p_glIsRenderbuffer(r_u32(args, args_len, 0)) : 0); return 4;
    case 2134: w_u32(out_buf, out_cap, 0, (g_use_hw && p_glIsShader) ? p_glIsShader(r_u32(args, args_len, 0)) : 0); return 4;
    case 2135: w_u32(out_buf, out_cap, 0, g_use_hw ? glIsTexture(r_u32(args, args_len, 0)) : 0); return 4;
    case 2205: case 2259: w_u32(out_buf, out_cap, 0, (g_use_hw && p_glIsVertexArray) ? p_glIsVertexArray(r_u32(args, args_len, 0)) : 0); return 4;

    /* --- Shaders / Programs --- */
    case 2074: { /* glCreateShader */
        uint32_t id = (g_use_hw && p_glCreateShader) ? p_glCreateShader(r_u32(args, args_len, 0)) : g_next_dummy_id++;
        w_u32(out_buf, out_cap, 0, id);
        return 4;
    }
    case 2080: /* glDeleteShader */
        if (g_use_hw && p_glDeleteShader) p_glDeleteShader(r_u32(args, args_len, 0));
        return 0;
    case 2254: { /* glShaderString */
        uint32_t shader = r_u32(args, args_len, 0);
        uint32_t slen = r_u32(args, args_len, 4);
        if (g_use_hw && p_glShaderSource && 8 + slen <= args_len) {
            if (shader < 2048) {
                g_shader_is_oes[shader] = 0;
                const char* src = (const char*)(args + 8);
                for (uint32_t k = 0; k + 18 <= slen; ++k) {
                    if (memcmp(src + k, "samplerExternalOES", 18) == 0) {
                        g_shader_is_oes[shader] = 1;
                        break;
                    }
                }
            }
            char* patched = patch_shader_oes((const char*)(args + 8), slen);
            if (patched) {
                const GLchar* ptrs[1] = { patched };
                p_glShaderSource(shader, 1, ptrs, NULL);
                free(patched);
            }
        }
        return 0;
    }
    case 2068: /* glCompileShader */
        if (g_use_hw && p_glCompileShader) p_glCompileShader(r_u32(args, args_len, 0));
        return 0;
    case 2115: { /* glGetShaderiv */
        uint32_t shader = r_u32(args, args_len, 0);
        uint32_t pname = r_u32(args, args_len, 4);
        uint32_t sz = r_u32(args, args_len, 8);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGetShaderiv && sz >= 4) p_glGetShaderiv(shader, pname, (GLint*)out_buf);
        else if (pname == 0x8B81 /* COMPILE_STATUS */ && sz >= 4) w_i32(out_buf, out_cap, 0, 1);
        return (int32_t)sz;
    }
    case 2116: { /* glGetShaderInfoLog */
        uint32_t shader = r_u32(args, args_len, 0);
        uint32_t bufsize = r_u32(args, args_len, 4);
        uint32_t len_sz = r_u32(args, args_len, 8);
        uint32_t log_sz = r_u32(args, args_len, 12);
        if (len_sz + log_sz > out_cap) return 0;
        memset(out_buf, 0, len_sz + log_sz);
        if (g_use_hw && p_glGetShaderInfoLog) {
            GLsizei tmp_len = 0; char tmp_log[2] = {0, 0};
            GLsizei* p_len = (len_sz >= 4) ? (GLsizei*)out_buf : &tmp_len;
            GLchar*  p_log = (log_sz > 0) ? (GLchar*)(out_buf + len_sz) : tmp_log;
            GLsizei  cap_n = (log_sz > 0) ? (GLsizei)(bufsize < log_sz ? bufsize : log_sz) : 1;
            p_glGetShaderInfoLog(shader, cap_n, p_len, p_log);
        }
        return (int32_t)(len_sz + log_sz);
    }
    case 2073: { /* glCreateProgram */
        uint32_t id = (g_use_hw && p_glCreateProgram) ? p_glCreateProgram() : g_next_dummy_id++;
        w_u32(out_buf, out_cap, 0, id);
        return 4;
    }
    case 2078: { /* glDeleteProgram */
        uint32_t prog = r_u32(args, args_len, 0);
        if (prog < 2048) g_prog_is_oes[prog] = 0;
        if (g_use_hw && p_glDeleteProgram) p_glDeleteProgram(prog);
        return 0;
    }
    case 2049: { /* glAttachShader */
        uint32_t prog = r_u32(args, args_len, 0);
        uint32_t sh = r_u32(args, args_len, 4);
        if (prog < 2048 && sh < 2048 && g_shader_is_oes[sh]) g_prog_is_oes[prog] = 1;
        if (g_use_hw && p_glAttachShader) p_glAttachShader(prog, sh);
        return 0;
    }
    case 2085: /* glDetachShader */
        if (g_use_hw && p_glDetachShader) p_glDetachShader(r_u32(args, args_len, 0), r_u32(args, args_len, 4));
        return 0;
    case 2050: { /* glBindAttribLocation */
        uint32_t prog = r_u32(args, args_len, 0), idx = r_u32(args, args_len, 4), nlen = r_u32(args, args_len, 8);
        if (g_use_hw && p_glBindAttribLocation && 12 + nlen <= args_len) {
            char name[256];
            uint32_t c = nlen < 255 ? nlen : 255;
            memcpy(name, args + 12, c); name[c] = '\0';
            p_glBindAttribLocation(prog, idx, name);
        }
        return 0;
    }
    case 2137: { /* glLinkProgram */
        uint32_t pr = r_u32(args, args_len, 0);
        if (g_use_hw && p_glLinkProgram) {
            p_glLinkProgram(pr);
            if (pr < 2048 && p_glGetAttachedShaders) {
                GLuint shs[8] = {0};
                GLsizei cnt = 0;
                p_glGetAttachedShaders(pr, 8, &cnt, shs);
                for (GLsizei i = 0; i < cnt; ++i) {
                    if (shs[i] < 2048 && g_shader_is_oes[shs[i]]) {
                        g_prog_is_oes[pr] = 1;
                        break;
                    }
                }
            }
        }
        return 0;
    }
    case 2178: { /* glUseProgram */
        uint32_t prog = r_u32(args, args_len, 0);
        ctx->current_prog = prog;
        if (g_use_hw && p_glUseProgram) p_glUseProgram(prog);
        return 0;
    }
    case 2179: /* glValidateProgram */
        if (g_use_hw && p_glValidateProgram) p_glValidateProgram(r_u32(args, args_len, 0));
        return 0;
    case 2112: { /* glGetProgramiv */
        uint32_t prog = r_u32(args, args_len, 0), pname = r_u32(args, args_len, 4), sz = r_u32(args, args_len, 8);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGetProgramiv && sz >= 4) p_glGetProgramiv(prog, pname, (GLint*)out_buf);
        else if (pname == 0x8B82 /* LINK_STATUS */ && sz >= 4) w_i32(out_buf, out_cap, 0, 1);
        return (int32_t)sz;
    }
    case 2113: { /* glGetProgramInfoLog */
        uint32_t prog = r_u32(args, args_len, 0);
        uint32_t bufsize = r_u32(args, args_len, 4);
        uint32_t len_sz = r_u32(args, args_len, 8);
        uint32_t log_sz = r_u32(args, args_len, 12);
        if (len_sz + log_sz > out_cap) return 0;
        memset(out_buf, 0, len_sz + log_sz);
        if (g_use_hw && p_glGetProgramInfoLog) {
            GLsizei tmp_len = 0; char tmp_log[2] = {0, 0};
            GLsizei* p_len = (len_sz >= 4) ? (GLsizei*)out_buf : &tmp_len;
            GLchar*  p_log = (log_sz > 0) ? (GLchar*)(out_buf + len_sz) : tmp_log;
            GLsizei  cap_n = (log_sz > 0) ? (GLsizei)(bufsize < log_sz ? bufsize : log_sz) : 1;
            p_glGetProgramInfoLog(prog, cap_n, p_len, p_log);
        }
        return (int32_t)(len_sz + log_sz);
    }
    case 2102: { /* glGetActiveAttrib */
        uint32_t prog = r_u32(args, args_len, 0), idx = r_u32(args, args_len, 4), bs = r_u32(args, args_len, 8);
        uint32_t lsz = r_u32(args, args_len, 12), ssz = r_u32(args, args_len, 16);
        uint32_t tsz = r_u32(args, args_len, 20), nsz = r_u32(args, args_len, 24);
        uint32_t tot = lsz + ssz + tsz + nsz;
        if (tot > out_cap) return 0;
        memset(out_buf, 0, tot);
        if (g_use_hw && p_glGetActiveAttrib) {
            GLsizei tmp_len = 0; GLint tmp_sz = 0; GLenum tmp_ty = 0; char tmp_nm[2] = {0, 0};
            GLsizei* p_len = (lsz >= 4) ? (GLsizei*)out_buf : &tmp_len;
            GLint*   p_sz  = (ssz >= 4) ? (GLint*)(out_buf + lsz) : &tmp_sz;
            GLenum*  p_ty  = (tsz >= 4) ? (GLenum*)(out_buf + lsz + ssz) : &tmp_ty;
            GLchar*  p_nm  = (nsz > 0) ? (GLchar*)(out_buf + lsz + ssz + tsz) : tmp_nm;
            GLsizei  cap_n = (nsz > 0) ? (GLsizei)(bs < nsz ? bs : nsz) : 1;
            p_glGetActiveAttrib(prog, idx, cap_n, p_len, p_sz, p_ty, p_nm);
        }
        return (int32_t)tot;
    }
    case 2103: { /* glGetActiveUniform */
        uint32_t prog = r_u32(args, args_len, 0), idx = r_u32(args, args_len, 4), bs = r_u32(args, args_len, 8);
        uint32_t lsz = r_u32(args, args_len, 12), ssz = r_u32(args, args_len, 16);
        uint32_t tsz = r_u32(args, args_len, 20), nsz = r_u32(args, args_len, 24);
        uint32_t tot = lsz + ssz + tsz + nsz;
        if (tot > out_cap) return 0;
        memset(out_buf, 0, tot);
        if (g_use_hw && p_glGetActiveUniform) {
            GLsizei tmp_len = 0; GLint tmp_sz = 0; GLenum tmp_ty = 0; char tmp_nm[2] = {0, 0};
            GLsizei* p_len = (lsz >= 4) ? (GLsizei*)out_buf : &tmp_len;
            GLint*   p_sz  = (ssz >= 4) ? (GLint*)(out_buf + lsz) : &tmp_sz;
            GLenum*  p_ty  = (tsz >= 4) ? (GLenum*)(out_buf + lsz + ssz) : &tmp_ty;
            GLchar*  p_nm  = (nsz > 0) ? (GLchar*)(out_buf + lsz + ssz + tsz) : tmp_nm;
            GLsizei  cap_n = (nsz > 0) ? (GLsizei)(bs < nsz ? bs : nsz) : 1;
            p_glGetActiveUniform(prog, idx, cap_n, p_len, p_sz, p_ty, p_nm);
        }
        return (int32_t)tot;
    }
    case 2104: { /* glGetAttachedShaders */
        uint32_t prog = r_u32(args, args_len, 0), maxc = r_u32(args, args_len, 4);
        uint32_t csz = r_u32(args, args_len, 8), ssz = r_u32(args, args_len, 12);
        uint32_t tot = csz + ssz;
        if (tot > out_cap) return 0;
        memset(out_buf, 0, tot);
        if (g_use_hw && p_glGetAttachedShaders) {
            GLsizei tmp_cnt = 0; GLuint tmp_sh = 0;
            GLsizei* p_cnt = (csz >= 4) ? (GLsizei*)out_buf : &tmp_cnt;
            GLuint*  p_sh  = (ssz >= 4) ? (GLuint*)(out_buf + csz) : &tmp_sh;
            uint32_t avail = ssz / 4;
            GLsizei  cap_c = (ssz >= 4) ? (GLsizei)(maxc < avail ? maxc : avail) : 0;
            p_glGetAttachedShaders(prog, cap_c, p_cnt, p_sh);
        }
        return (int32_t)tot;
    }
    case 2105: { /* glGetAttribLocation */
        uint32_t prog = r_u32(args, args_len, 0), nlen = r_u32(args, args_len, 4);
        int32_t loc = -1;
        if (g_use_hw && p_glGetAttribLocation && 8 + nlen <= args_len) {
            char name[256]; uint32_t c = nlen < 255 ? nlen : 255;
            memcpy(name, args + 8, c); name[c] = '\0';
            loc = p_glGetAttribLocation(prog, name);
        }
        w_i32(out_buf, out_cap, 0, loc);
        return 4;
    }
    case 2124: { /* glGetUniformLocation */
        uint32_t prog = r_u32(args, args_len, 0), nlen = r_u32(args, args_len, 4);
        int32_t loc = -1;
        if (g_use_hw && p_glGetUniformLocation && 8 + nlen <= args_len) {
            char name[256]; uint32_t c = nlen < 255 ? nlen : 255;
            memcpy(name, args + 8, c); name[c] = '\0';
            loc = p_glGetUniformLocation(prog, name);
        }
        w_i32(out_buf, out_cap, 0, loc);
        return 4;
    }
    case 2141: if (g_use_hw && p_glReleaseShaderCompiler) p_glReleaseShaderCompiler(); return 0;
    case 2368: if (g_use_hw && p_glProgramParameteri) p_glProgramParameteri(r_u32(args, args_len, 0), r_u32(args, args_len, 4), r_i32(args, args_len, 8)); return 0;
    case 2369: /* glProgramBinary (no-op: force clean recompile path) */ return 0;
    case 2370: { /* glGetProgramBinary -> return length=0 so caller skips binary cache */
        uint32_t lsz = r_u32(args, args_len, 8);
        uint32_t fsz = r_u32(args, args_len, 12);
        uint32_t bsz = r_u32(args, args_len, 16);
        uint32_t tot = lsz + fsz + bsz;
        if (tot > out_cap) tot = out_cap;
        if (tot > 0) memset(out_buf, 0, tot);
        return (int32_t)tot;
    }
    case 2371: { /* glGetFragDataLocation */
        uint32_t prog = r_u32(args, args_len, 0), nlen = r_u32(args, args_len, 4);
        int32_t loc = -1;
        if (g_use_hw && p_glGetFragDataLocation && 8 + nlen <= args_len) {
            char name[256]; uint32_t c = nlen < 255 ? nlen : 255;
            memcpy(name, args + 8, c); name[c] = '\0';
            loc = p_glGetFragDataLocation(prog, name);
        }
        w_i32(out_buf, out_cap, 0, loc);
        return 4;
    }

    /* --- Uniforms --- */
    case 2159: if (g_use_hw && p_glUniform1f) p_glUniform1f(r_i32(args, args_len, 0), r_f32(args, args_len, 4)); return 0;
    case 2160: if (g_use_hw && p_glUniform1fv) p_glUniform1fv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), (const GLfloat*)(args + 12)); return 0;
    case 2161: if (g_use_hw && p_glUniform1i) p_glUniform1i(r_i32(args, args_len, 0), r_i32(args, args_len, 4)); return 0;
    case 2162: if (g_use_hw && p_glUniform1iv) p_glUniform1iv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), (const GLint*)(args + 12)); return 0;
    case 2163: if (g_use_hw && p_glUniform2f) p_glUniform2f(r_i32(args, args_len, 0), r_f32(args, args_len, 4), r_f32(args, args_len, 8)); return 0;
    case 2164: if (g_use_hw && p_glUniform2fv) p_glUniform2fv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), (const GLfloat*)(args + 12)); return 0;
    case 2165: if (g_use_hw && p_glUniform2i) p_glUniform2i(r_i32(args, args_len, 0), r_i32(args, args_len, 4), r_i32(args, args_len, 8)); return 0;
    case 2166: if (g_use_hw && p_glUniform2iv) p_glUniform2iv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), (const GLint*)(args + 12)); return 0;
    case 2167: if (g_use_hw && p_glUniform3f) p_glUniform3f(r_i32(args, args_len, 0), r_f32(args, args_len, 4), r_f32(args, args_len, 8), r_f32(args, args_len, 12)); return 0;
    case 2168: if (g_use_hw && p_glUniform3fv) p_glUniform3fv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), (const GLfloat*)(args + 12)); return 0;
    case 2169: if (g_use_hw && p_glUniform3i) p_glUniform3i(r_i32(args, args_len, 0), r_i32(args, args_len, 4), r_i32(args, args_len, 8), r_i32(args, args_len, 12)); return 0;
    case 2170: if (g_use_hw && p_glUniform3iv) p_glUniform3iv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), (const GLint*)(args + 12)); return 0;
    case 2171: if (g_use_hw && p_glUniform4f) p_glUniform4f(r_i32(args, args_len, 0), r_f32(args, args_len, 4), r_f32(args, args_len, 8), r_f32(args, args_len, 12), r_f32(args, args_len, 16)); return 0;
    case 2172: if (g_use_hw && p_glUniform4fv) p_glUniform4fv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), (const GLfloat*)(args + 12)); return 0;
    case 2173: if (g_use_hw && p_glUniform4i) p_glUniform4i(r_i32(args, args_len, 0), r_i32(args, args_len, 4), r_i32(args, args_len, 8), r_i32(args, args_len, 12), r_i32(args, args_len, 16)); return 0;
    case 2174: if (g_use_hw && p_glUniform4iv) p_glUniform4iv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), (const GLint*)(args + 12)); return 0;
    case 2175: if (g_use_hw && p_glUniformMatrix2fv) p_glUniformMatrix2fv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), r_u8(args, args_len, 8), (const GLfloat*)(args + 13)); return 0;
    case 2176: if (g_use_hw && p_glUniformMatrix3fv) p_glUniformMatrix3fv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), r_u8(args, args_len, 8), (const GLfloat*)(args + 13)); return 0;
    case 2177: if (g_use_hw && p_glUniformMatrix4fv) p_glUniformMatrix4fv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), r_u8(args, args_len, 8), (const GLfloat*)(args + 13)); return 0;
    case 2280: if (g_use_hw && p_glUniformBlockBinding) p_glUniformBlockBinding(r_u32(args, args_len, 0), r_u32(args, args_len, 4), r_u32(args, args_len, 8)); return 0;
    case 2281: { /* glGetUniformBlockIndex */
        uint32_t prog = r_u32(args, args_len, 0), nlen = r_u32(args, args_len, 4);
        uint32_t idx = 0xFFFFFFFFu;
        if (g_use_hw && p_glGetUniformBlockIndex && 8 + nlen <= args_len) {
            char name[256]; uint32_t c = nlen < 255 ? nlen : 255;
            memcpy(name, args + 8, c); name[c] = '\0';
            idx = p_glGetUniformBlockIndex(prog, name);
        }
        w_u32(out_buf, out_cap, 0, idx);
        return 4;
    }
    case 2283: { /* glGetActiveUniformsiv */
        uint32_t prog = r_u32(args, args_len, 0);
        int32_t cnt = r_i32(args, args_len, 4);
        uint32_t isz = r_u32(args, args_len, 8);
        uint32_t pname = r_u32(args, args_len, 12 + isz);
        uint32_t psz = r_u32(args, args_len, 16 + isz);
        if (psz > out_cap) psz = out_cap;
        if (psz > 0) memset(out_buf, 0, psz);
        if (g_use_hw && p_glGetActiveUniformsiv && cnt > 0 && 20 + isz <= args_len && psz >= (uint32_t)cnt * 4) {
            p_glGetActiveUniformsiv(prog, cnt, (const GLuint*)(args + 12), pname, (GLint*)out_buf);
        }
        return (int32_t)psz;
    }
    case 2284: { /* glGetActiveUniformBlockiv */
        uint32_t prog = r_u32(args, args_len, 0);
        uint32_t idx = r_u32(args, args_len, 4);
        uint32_t pname = r_u32(args, args_len, 8);
        uint32_t sz = r_u32(args, args_len, 12);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGetActiveUniformBlockiv && sz >= 4) {
            p_glGetActiveUniformBlockiv(prog, idx, pname, (GLint*)out_buf);
        }
        return (int32_t)sz;
    }
    case 2285: { /* glGetActiveUniformBlockName */
        uint32_t prog = r_u32(args, args_len, 0);
        uint32_t idx = r_u32(args, args_len, 4);
        uint32_t bs = r_u32(args, args_len, 8);
        uint32_t lsz = r_u32(args, args_len, 12);
        uint32_t nsz = r_u32(args, args_len, 16);
        uint32_t tot = lsz + nsz;
        if (tot > out_cap) return 0;
        memset(out_buf, 0, tot);
        if (g_use_hw && p_glGetActiveUniformBlockName) {
            GLsizei tmp_len = 0; char tmp_nm[2] = {0, 0};
            GLsizei* p_len = (lsz >= 4) ? (GLsizei*)out_buf : &tmp_len;
            GLchar*  p_nm  = (nsz > 0) ? (GLchar*)(out_buf + lsz) : tmp_nm;
            GLsizei  cap_n = (nsz > 0) ? (GLsizei)(bs < nsz ? bs : nsz) : 1;
            p_glGetActiveUniformBlockName(prog, idx, cap_n, p_len, p_nm);
        }
        return (int32_t)tot;
    }
    case 2286: if (g_use_hw && p_glUniform1ui) p_glUniform1ui(r_i32(args, args_len, 0), r_u32(args, args_len, 4)); return 0;
    case 2287: if (g_use_hw && p_glUniform2ui) p_glUniform2ui(r_i32(args, args_len, 0), r_u32(args, args_len, 4), r_u32(args, args_len, 8)); return 0;
    case 2288: if (g_use_hw && p_glUniform3ui) p_glUniform3ui(r_i32(args, args_len, 0), r_u32(args, args_len, 4), r_u32(args, args_len, 8), r_u32(args, args_len, 12)); return 0;
    case 2289: if (g_use_hw && p_glUniform4ui) p_glUniform4ui(r_i32(args, args_len, 0), r_u32(args, args_len, 4), r_u32(args, args_len, 8), r_u32(args, args_len, 12), r_u32(args, args_len, 16)); return 0;
    case 2290: if (g_use_hw && p_glUniform1uiv) p_glUniform1uiv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), (const GLuint*)(args + 12)); return 0;
    case 2291: if (g_use_hw && p_glUniform2uiv) p_glUniform2uiv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), (const GLuint*)(args + 12)); return 0;
    case 2292: if (g_use_hw && p_glUniform3uiv) p_glUniform3uiv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), (const GLuint*)(args + 12)); return 0;
    case 2293: if (g_use_hw && p_glUniform4uiv) p_glUniform4uiv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), (const GLuint*)(args + 12)); return 0;
    case 2294: if (g_use_hw && p_glUniformMatrix2x3fv) p_glUniformMatrix2x3fv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), r_u8(args, args_len, 8), (const GLfloat*)(args + 13)); return 0;
    case 2295: if (g_use_hw && p_glUniformMatrix3x2fv) p_glUniformMatrix3x2fv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), r_u8(args, args_len, 8), (const GLfloat*)(args + 13)); return 0;
    case 2296: if (g_use_hw && p_glUniformMatrix2x4fv) p_glUniformMatrix2x4fv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), r_u8(args, args_len, 8), (const GLfloat*)(args + 13)); return 0;
    case 2297: if (g_use_hw && p_glUniformMatrix4x2fv) p_glUniformMatrix4x2fv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), r_u8(args, args_len, 8), (const GLfloat*)(args + 13)); return 0;
    case 2298: if (g_use_hw && p_glUniformMatrix3x4fv) p_glUniformMatrix3x4fv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), r_u8(args, args_len, 8), (const GLfloat*)(args + 13)); return 0;
    case 2299: if (g_use_hw && p_glUniformMatrix4x3fv) p_glUniformMatrix4x3fv(r_i32(args, args_len, 0), r_i32(args, args_len, 4), r_u8(args, args_len, 8), (const GLfloat*)(args + 13)); return 0;

    /* --- Buffers / VAOs / Vertex Attributes --- */
    case 2097: { /* glGenBuffers */
        int32_t n = r_i32(args, args_len, 0); uint32_t sz = r_u32(args, args_len, 4);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGenBuffers && n > 0 && sz >= (uint32_t)n * 4) p_glGenBuffers(n, (GLuint*)out_buf);
        else for (int32_t i = 0; i < n && (uint32_t)(i + 1) * 4 <= sz; ++i) w_u32(out_buf, out_cap, (uint32_t)i * 4, g_next_dummy_id++);
        for (int32_t i = 0; i < n && (uint32_t)(i + 1) * 4 <= sz; ++i) {
            uint32_t id = r_u32(out_buf, sz, (uint32_t)i * 4);
            if (id > 0 && id < MAX_BUF_SHADOW) { g_buf_alive[id] = 1; g_buf_size[id] = 0; }
        }
        return (int32_t)sz;
    }
    case 2076: { /* glDeleteBuffers */
        int32_t n = r_i32(args, args_len, 0); uint32_t sz = r_u32(args, args_len, 4);
        if (n > 0 && 8 + sz <= args_len) {
            const GLuint* ids = (const GLuint*)(args + 8);
            for (int32_t i = 0; i < n && (uint32_t)(i + 1) * 4 <= sz; ++i) {
                uint32_t id = ids[i];
                if (id < MAX_BUF_SHADOW) { g_buf_alive[id] = 0; g_buf_size[id] = 0; }
            }
            if (g_use_hw && p_glDeleteBuffers) p_glDeleteBuffers(n, ids);
        }
        return 0;
    }
    case 2051: { /* glBindBuffer */
        uint32_t target = r_u32(args, args_len, 0), buf = r_u32(args, args_len, 4);
        if (target == GL_ARRAY_BUFFER) {
            ctx->bound_ab = buf;
        } else if (target == GL_ELEMENT_ARRAY_BUFFER) {
            get_vao_shadow(ctx, ctx->bound_vao)->ebo = buf;
        }
        if (g_use_hw && p_glBindBuffer) p_glBindBuffer(target, buf);
        return 0;
    }
    case 2060: { /* glBufferData */
        uint32_t target = r_u32(args, args_len, 0), size = r_u32(args, args_len, 4);
        uint32_t dsz = r_u32(args, args_len, 8);
        const void* ptr = (dsz > 0 && 12 + dsz <= args_len) ? (const void*)(args + 12) : NULL;
        uint32_t usage = r_u32(args, args_len, 12 + dsz);
        uint32_t b = (target == GL_ARRAY_BUFFER) ? ctx->bound_ab :
                     (target == GL_ELEMENT_ARRAY_BUFFER ? get_vao_shadow(ctx, ctx->bound_vao)->ebo : 0u);
        if (b > 0 && b < MAX_BUF_SHADOW) { g_buf_alive[b] = 1; g_buf_size[b] = size; }
        if (g_use_hw && p_glBufferData) p_glBufferData(target, (GLsizeiptr)size, ptr, usage);
        return 0;
    }
    case 2474: { /* glBufferDataSyncAEMU */
        uint32_t target = r_u32(args, args_len, 0), size = r_u32(args, args_len, 4);
        uint32_t dsz = r_u32(args, args_len, 8);
        const void* ptr = (dsz > 0 && 12 + dsz <= args_len) ? (const void*)(args + 12) : NULL;
        uint32_t usage = r_u32(args, args_len, 12 + dsz);
        uint32_t b = (target == GL_ARRAY_BUFFER) ? ctx->bound_ab :
                     (target == GL_ELEMENT_ARRAY_BUFFER ? get_vao_shadow(ctx, ctx->bound_vao)->ebo : 0u);
        if (b > 0 && b < MAX_BUF_SHADOW) { g_buf_alive[b] = 1; g_buf_size[b] = size; }
        if (g_use_hw && p_glBufferData) p_glBufferData(target, (GLsizeiptr)size, ptr, usage);
        w_u32(out_buf, out_cap, 0, 0);
        return 4;
    }
    case 2061: { /* glBufferSubData */
        uint32_t target = r_u32(args, args_len, 0), offset = r_u32(args, args_len, 4), size = r_u32(args, args_len, 8);
        uint32_t dsz = r_u32(args, args_len, 12);
        if (g_use_hw && p_glBufferSubData && dsz > 0 && 16 + dsz <= args_len) {
            p_glBufferSubData(target, (GLintptr)offset, (GLsizeiptr)size, args + 16);
        }
        return 0;
    }
    case 2107: { /* glGetBufferParameteriv */
        uint32_t target = r_u32(args, args_len, 0), pname = r_u32(args, args_len, 4), sz = r_u32(args, args_len, 8);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGetBufferParameteriv && sz >= 4) p_glGetBufferParameteriv(target, pname, (GLint*)out_buf);
        return (int32_t)sz;
    }
    case 2271: if (g_use_hw && p_glBindBufferRange) p_glBindBufferRange(r_u32(args, args_len, 0), r_u32(args, args_len, 4), r_u32(args, args_len, 8), (GLintptr)r_u32(args, args_len, 12), (GLsizeiptr)r_u32(args, args_len, 16)); return 0;
    case 2272: if (g_use_hw && p_glBindBufferBase) p_glBindBufferBase(r_u32(args, args_len, 0), r_u32(args, args_len, 4), r_u32(args, args_len, 8)); return 0;
    case 2273: if (g_use_hw && p_glCopyBufferSubData) p_glCopyBufferSubData(r_u32(args, args_len, 0), r_u32(args, args_len, 4), (GLintptr)r_u32(args, args_len, 8), (GLintptr)r_u32(args, args_len, 12), (GLsizeiptr)r_u32(args, args_len, 16)); return 0;
    case 2263: { /* glMapBufferRangeAEMU */
        uint32_t msz = r_u32(args, args_len, 16);
        if (msz > out_cap) msz = out_cap;
        if (msz > 0) memset(out_buf, 0, msz);
        return (int32_t)msz;
    }
    case 2264: { /* glUnmapBufferAEMU */
        uint32_t target = r_u32(args, args_len, 0);
        uint32_t offset = r_u32(args, args_len, 4);
        uint32_t length = r_u32(args, args_len, 8);
        uint32_t dsz = r_u32(args, args_len, 16);
        if (g_use_hw && p_glBufferSubData && dsz > 0 && 20 + dsz <= args_len) {
            uint32_t upload_len = (length > 0 && length <= dsz) ? length : dsz;
            p_glBufferSubData(target, (GLintptr)offset, (GLsizeiptr)upload_len, args + 20);
        }
        if (out_cap >= 1) out_buf[0] = 1;
        return 1;
    }
    case 2265: { /* glFlushMappedBufferRangeAEMU */
        uint32_t target = r_u32(args, args_len, 0);
        uint32_t offset = r_u32(args, args_len, 4);
        uint32_t length = r_u32(args, args_len, 8);
        uint32_t dsz = r_u32(args, args_len, 16);
        if (g_use_hw && p_glBufferSubData && dsz > 0 && 20 + dsz <= args_len) {
            uint32_t upload_len = (length > 0 && length <= dsz) ? length : dsz;
            p_glBufferSubData(target, (GLintptr)offset, (GLsizeiptr)upload_len, args + 20);
        }
        return 0;
    }
    case 2266: { /* glReadPixelsOffsetAEMU */
        if (g_use_hw) {
            GLint pb = 0;
            glGetIntegerv(0x88ED /* GL_PIXEL_PACK_BUFFER_BINDING */, &pb);
            if (pb != 0) {
                glReadPixels(r_i32(args, args_len, 0), r_i32(args, args_len, 4),
                             r_i32(args, args_len, 8), r_i32(args, args_len, 12),
                             r_u32(args, args_len, 16), map_tex_type(r_u32(args, args_len, 20)),
                             (void*)(uintptr_t)r_u32(args, args_len, 24));
            }
        }
        return 0;
    }

    case 2204: case 2256: { /* glGenVertexArrays* */
        int32_t n = r_i32(args, args_len, 0); uint32_t sz = r_u32(args, args_len, 4);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGenVertexArrays && n > 0 && sz >= (uint32_t)n * 4) p_glGenVertexArrays(n, (GLuint*)out_buf);
        else for (int32_t i = 0; i < n && (uint32_t)(i + 1) * 4 <= sz; ++i) w_u32(out_buf, out_cap, (uint32_t)i * 4, g_next_dummy_id++);
        return (int32_t)sz;
    }
    case 2202: case 2257: { /* glBindVertexArray* */
        uint32_t vao = r_u32(args, args_len, 0);
        ctx->bound_vao = vao;
        if (g_use_hw && p_glBindVertexArray) p_glBindVertexArray(vao);
        return 0;
    }
    case 2203: case 2258: { /* glDeleteVertexArrays* */
        int32_t n = r_i32(args, args_len, 0); uint32_t sz = r_u32(args, args_len, 4);
        if (n > 0 && 8 + sz <= args_len) {
            const GLuint* ids = (const GLuint*)(args + 8);
            for (int32_t i = 0; i < n && (uint32_t)(i + 1) * 4 <= sz; ++i) {
                uint32_t vid = ids[i];
                for (int s = 1; s < MAX_CTX_VAOS; ++s) {
                    if (ctx->vaos[s].used && ctx->vaos[s].id == vid) {
                        memset(&ctx->vaos[s], 0, sizeof(VaoShadow));
                    }
                }
                if (ctx->bound_vao == vid) ctx->bound_vao = 0;
            }
            if (g_use_hw && p_glDeleteVertexArrays) p_glDeleteVertexArrays(n, ids);
        }
        return 0;
    }
    case 2087: {
        uint32_t loc = r_u32(args, args_len, 0);
        if (loc < 16) get_vao_shadow(ctx, ctx->bound_vao)->enabled_mask &= (uint16_t)~(1u << loc);
        if (g_use_hw && p_glDisableVertexAttribArray) p_glDisableVertexAttribArray(loc);
        return 0;
    }
    case 2091: {
        uint32_t loc = r_u32(args, args_len, 0);
        if (loc < 16) get_vao_shadow(ctx, ctx->bound_vao)->enabled_mask |= (uint16_t)(1u << loc);
        if (g_use_hw && p_glEnableVertexAttribArray) p_glEnableVertexAttribArray(loc);
        return 0;
    }
    case 2249: { /* glVertexAttribPointerData */
        uint32_t indx = r_u32(args, args_len, 0);
        int32_t size = r_i32(args, args_len, 4);
        uint32_t type = r_u32(args, args_len, 8);
        uint8_t norm = r_u8(args, args_len, 12);
        int32_t stride = r_i32(args, args_len, 13);
        uint32_t dsz = r_u32(args, args_len, 17);
        if (g_use_hw && dsz > 0 && p_glBindBuffer && p_glBufferData && p_glVertexAttribPointer && 21 + dsz <= args_len) {
            uint32_t prev_ab = ctx->bound_ab;
            uint32_t slot = indx & 15;
            uint32_t cvbo = ctx->client_vbo[slot];
            p_glBindBuffer(GL_ARRAY_BUFFER, cvbo);
            p_glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)dsz, args + 21, GL_DYNAMIC_DRAW);
            ctx->client_vbo_size[slot] = dsz;
            if (cvbo < MAX_BUF_SHADOW) { g_buf_alive[cvbo] = 1; g_buf_size[cvbo] = dsz; }
            p_glVertexAttribPointer(indx, size, type, norm, stride, (const void*)0);
            if (indx < 16) get_vao_shadow(ctx, ctx->bound_vao)->attrib_vbo[indx] = cvbo;
            p_glBindBuffer(GL_ARRAY_BUFFER, prev_ab);
        }
        return 0;
    }
    case 2250: { /* glVertexAttribPointerOffset */
        uint32_t indx = r_u32(args, args_len, 0);
        int32_t size = r_i32(args, args_len, 4);
        uint32_t type = r_u32(args, args_len, 8);
        uint8_t norm = r_u8(args, args_len, 12);
        int32_t stride = r_i32(args, args_len, 13);
        uint32_t off = r_u32(args, args_len, 17);
        if (g_use_hw && p_glVertexAttribPointer && ctx->bound_ab != 0) {
            p_glVertexAttribPointer(indx, size, type, norm, stride, (const void*)(uintptr_t)off);
            if (indx < 16) get_vao_shadow(ctx, ctx->bound_vao)->attrib_vbo[indx] = ctx->bound_ab;
        }
        return 0;
    }
    case 2180: if (g_use_hw && p_glVertexAttrib1f) p_glVertexAttrib1f(r_u32(args, args_len, 0), r_f32(args, args_len, 4)); return 0;
    case 2181: if (g_use_hw && p_glVertexAttrib1fv) p_glVertexAttrib1fv(r_u32(args, args_len, 0), (const GLfloat*)(args + 8)); return 0;
    case 2182: if (g_use_hw && p_glVertexAttrib2f) p_glVertexAttrib2f(r_u32(args, args_len, 0), r_f32(args, args_len, 4), r_f32(args, args_len, 8)); return 0;
    case 2183: if (g_use_hw && p_glVertexAttrib2fv) p_glVertexAttrib2fv(r_u32(args, args_len, 0), (const GLfloat*)(args + 8)); return 0;
    case 2184: if (g_use_hw && p_glVertexAttrib3f) p_glVertexAttrib3f(r_u32(args, args_len, 0), r_f32(args, args_len, 4), r_f32(args, args_len, 8), r_f32(args, args_len, 12)); return 0;
    case 2185: if (g_use_hw && p_glVertexAttrib3fv) p_glVertexAttrib3fv(r_u32(args, args_len, 0), (const GLfloat*)(args + 8)); return 0;
    case 2186: if (g_use_hw && p_glVertexAttrib4f) p_glVertexAttrib4f(r_u32(args, args_len, 0), r_f32(args, args_len, 4), r_f32(args, args_len, 8), r_f32(args, args_len, 12), r_f32(args, args_len, 16)); return 0;
    case 2187: if (g_use_hw && p_glVertexAttrib4fv) p_glVertexAttrib4fv(r_u32(args, args_len, 0), (const GLfloat*)(args + 8)); return 0;
    case 2307: { /* glVertexAttribIPointerOffsetAEMU */
        uint32_t indx = r_u32(args, args_len, 0);
        int32_t size = r_i32(args, args_len, 4);
        uint32_t type = r_u32(args, args_len, 8);
        int32_t stride = r_i32(args, args_len, 12);
        uint32_t off = r_u32(args, args_len, 16);
        if (g_use_hw && p_glVertexAttribIPointer && ctx->bound_ab != 0) {
            p_glVertexAttribIPointer(indx, size, type, stride, (const void*)(uintptr_t)off);
            if (indx < 16) get_vao_shadow(ctx, ctx->bound_vao)->attrib_vbo[indx] = ctx->bound_ab;
        }
        return 0;
    }
    case 2308: { /* glVertexAttribIPointerDataAEMU */
        uint32_t indx = r_u32(args, args_len, 0);
        int32_t size = r_i32(args, args_len, 4);
        uint32_t type = r_u32(args, args_len, 8);
        int32_t stride = r_i32(args, args_len, 12);
        uint32_t dsz = r_u32(args, args_len, 16);
        if (g_use_hw && dsz > 0 && p_glBindBuffer && p_glBufferData && p_glVertexAttribIPointer && 20 + dsz <= args_len) {
            uint32_t prev_ab = ctx->bound_ab;
            uint32_t slot = indx & 15;
            uint32_t cvbo = ctx->client_vbo[slot];
            p_glBindBuffer(GL_ARRAY_BUFFER, cvbo);
            p_glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)dsz, args + 20, GL_DYNAMIC_DRAW);
            ctx->client_vbo_size[slot] = dsz;
            if (cvbo < MAX_BUF_SHADOW) { g_buf_alive[cvbo] = 1; g_buf_size[cvbo] = dsz; }
            p_glVertexAttribIPointer(indx, size, type, stride, (const void*)0);
            if (indx < 16) get_vao_shadow(ctx, ctx->bound_vao)->attrib_vbo[indx] = cvbo;
            p_glBindBuffer(GL_ARRAY_BUFFER, prev_ab);
        }
        return 0;
    }
    case 2311: if (g_use_hw && p_glVertexAttribDivisor) p_glVertexAttribDivisor(r_u32(args, args_len, 0), r_u32(args, args_len, 4)); return 0;

    /* --- Textures / FBOs / RBOs / Samplers / Queries --- */
    case 2101: { /* glGenTextures */
        int32_t n = r_i32(args, args_len, 0); uint32_t sz = r_u32(args, args_len, 4);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && n > 0 && sz >= (uint32_t)n * 4) glGenTextures(n, (GLuint*)out_buf);
        else for (int32_t i = 0; i < n && (uint32_t)(i + 1) * 4 <= sz; ++i) w_u32(out_buf, out_cap, (uint32_t)i * 4, g_next_dummy_id++);
        return (int32_t)sz;
    }
    case 2081: { /* glDeleteTextures */
        int32_t n = r_i32(args, args_len, 0); uint32_t sz = r_u32(args, args_len, 4);
        if (n > 0 && 8 + sz <= args_len) {
            const GLuint* ids = (const GLuint*)(args + 8);
            for (int32_t i = 0; i < n && (uint32_t)(i + 1) * 4 <= sz; ++i) {
                clear_alias_guest(g_tex_aliases, MAX_TEX_ALIASES, ids[i]);
            }
            if (g_use_hw) glDeleteTextures(n, ids);
        }
        return 0;
    }
    case 2054: { /* glBindTexture */
        uint32_t raw_tgt = r_u32(args, args_len, 0);
        uint32_t tgt = map_tex_target(raw_tgt);
        uint32_t tex = r_u32(args, args_len, 4);
        uint32_t u = ctx->active_unit & 15;
        ctx->last_tex_target[u] = raw_tgt;
        if (raw_tgt == GL_TEXTURE_EXTERNAL_OES) {
            ctx->bound_tex_ext[u] = tex;
        } else if (raw_tgt == GL_TEXTURE_2D) {
            ctx->bound_tex_2d[u] = tex;
        }
        if (g_use_hw) glBindTexture(tgt, resolve_tex(tex));
        return 0;
    }
    case 2153: { /* glTexImage2D */
        uint32_t tgt = map_tex_target(r_u32(args, args_len, 0));
        int32_t lvl = r_i32(args, args_len, 4);
        int32_t ifmt = r_i32(args, args_len, 8);
        int32_t w = r_i32(args, args_len, 12), h = r_i32(args, args_len, 16);
        int32_t border = r_i32(args, args_len, 20);
        uint32_t fmt = r_u32(args, args_len, 24), typ = map_tex_type(r_u32(args, args_len, 28));
        uint32_t dsz = r_u32(args, args_len, 32);
        const void* ptr = (dsz > 0 && 36 + dsz <= args_len) ? (const void*)(args + 36) : NULL;
        if (g_use_hw) glTexImage2D(tgt, lvl, ifmt, w, h, border, fmt, typ, ptr);
        return 0;
    }
    case 2158: { /* glTexSubImage2D */
        uint32_t tgt = map_tex_target(r_u32(args, args_len, 0));
        int32_t lvl = r_i32(args, args_len, 4);
        int32_t x = r_i32(args, args_len, 8), y = r_i32(args, args_len, 12);
        int32_t w = r_i32(args, args_len, 16), h = r_i32(args, args_len, 20);
        uint32_t fmt = r_u32(args, args_len, 24), typ = map_tex_type(r_u32(args, args_len, 28));
        uint32_t dsz = r_u32(args, args_len, 32);
        const void* ptr = (dsz > 0 && 36 + dsz <= args_len) ? (const void*)(args + 36) : NULL;
        if (g_use_hw && ptr) glTexSubImage2D(tgt, lvl, x, y, w, h, fmt, typ, ptr);
        return 0;
    }
    case 2267: { /* glTexImage2DOffsetAEMU */
        if (g_use_hw) {
            GLint upbo = 0;
            glGetIntegerv(0x88EF /* GL_PIXEL_UNPACK_BUFFER_BINDING */, &upbo);
            if (upbo != 0) {
                glTexImage2D(map_tex_target(r_u32(args, args_len, 0)), r_i32(args, args_len, 4),
                             r_i32(args, args_len, 8), r_i32(args, args_len, 12), r_i32(args, args_len, 16),
                             r_i32(args, args_len, 20), r_u32(args, args_len, 24),
                             map_tex_type(r_u32(args, args_len, 28)), (const void*)(uintptr_t)r_u32(args, args_len, 32));
            }
        }
        return 0;
    }
    case 2268: { /* glTexSubImage2DOffsetAEMU */
        if (g_use_hw) {
            GLint upbo = 0;
            glGetIntegerv(0x88EF /* GL_PIXEL_UNPACK_BUFFER_BINDING */, &upbo);
            if (upbo != 0) {
                glTexSubImage2D(map_tex_target(r_u32(args, args_len, 0)), r_i32(args, args_len, 4),
                                r_i32(args, args_len, 8), r_i32(args, args_len, 12),
                                r_i32(args, args_len, 16), r_i32(args, args_len, 20),
                                r_u32(args, args_len, 24), map_tex_type(r_u32(args, args_len, 28)),
                                (const void*)(uintptr_t)r_u32(args, args_len, 32));
            }
        }
        return 0;
    }
    case 2338: /* glTexStorage2D */
        if (g_use_hw && p_glTexStorage2D) p_glTexStorage2D(map_tex_target(r_u32(args, args_len, 0)), r_i32(args, args_len, 4), r_u32(args, args_len, 8), r_i32(args, args_len, 12), r_i32(args, args_len, 16));
        return 0;
    case 2069: { /* glCompressedTexImage2D */
        uint32_t dsz = r_u32(args, args_len, 28);
        if (g_use_hw && p_glCompressedTexImage2D && 32 + dsz <= args_len) {
            p_glCompressedTexImage2D(map_tex_target(r_u32(args, args_len, 0)), r_i32(args, args_len, 4),
                                     r_u32(args, args_len, 8), r_i32(args, args_len, 12), r_i32(args, args_len, 16),
                                     r_i32(args, args_len, 20), r_i32(args, args_len, 24), args + 32);
        }
        return 0;
    }
    case 2070: { /* glCompressedTexSubImage2D */
        uint32_t dsz = r_u32(args, args_len, 32);
        if (g_use_hw && p_glCompressedTexSubImage2D && 36 + dsz <= args_len) {
            p_glCompressedTexSubImage2D(map_tex_target(r_u32(args, args_len, 0)), r_i32(args, args_len, 4),
                                        r_i32(args, args_len, 8), r_i32(args, args_len, 12), r_i32(args, args_len, 16),
                                        r_i32(args, args_len, 20), r_u32(args, args_len, 24), r_i32(args, args_len, 28), args + 36);
        }
        return 0;
    }
    case 2071: if (g_use_hw) glCopyTexImage2D(map_tex_target(r_u32(args, args_len, 0)), r_i32(args, args_len, 4), r_u32(args, args_len, 8), r_i32(args, args_len, 12), r_i32(args, args_len, 16), r_i32(args, args_len, 20), r_i32(args, args_len, 24), r_i32(args, args_len, 28)); return 0;
    case 2072: if (g_use_hw) glCopyTexSubImage2D(map_tex_target(r_u32(args, args_len, 0)), r_i32(args, args_len, 4), r_i32(args, args_len, 8), r_i32(args, args_len, 12), r_i32(args, args_len, 16), r_i32(args, args_len, 20), r_i32(args, args_len, 24), r_i32(args, args_len, 28)); return 0;
    case 2154: { uint32_t rt = r_u32(args, args_len, 0); if (g_use_hw) { bind_tex_param_target(ctx, rt); glTexParameterf(map_tex_target(rt), r_u32(args, args_len, 4), r_f32(args, args_len, 8)); } return 0; }
    case 2155: { uint32_t rt = r_u32(args, args_len, 0); if (g_use_hw) { bind_tex_param_target(ctx, rt); glTexParameterfv(map_tex_target(rt), r_u32(args, args_len, 4), (const GLfloat*)(args + 12)); } return 0; }
    case 2156: { uint32_t rt = r_u32(args, args_len, 0); if (g_use_hw) { bind_tex_param_target(ctx, rt); glTexParameteri(map_tex_target(rt), r_u32(args, args_len, 4), r_i32(args, args_len, 8)); } return 0; }
    case 2157: { uint32_t rt = r_u32(args, args_len, 0); if (g_use_hw) { bind_tex_param_target(ctx, rt); glTexParameteriv(map_tex_target(rt), r_u32(args, args_len, 4), (const GLint*)(args + 12)); } return 0; }
    case 2120: {
        uint32_t sz = r_u32(args, args_len, 8); if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && sz >= 4) glGetTexParameterfv(map_tex_target(r_u32(args, args_len, 0)), r_u32(args, args_len, 4), (GLfloat*)out_buf);
        return (int32_t)sz;
    }
    case 2121: {
        uint32_t sz = r_u32(args, args_len, 8); if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && sz >= 4) glGetTexParameteriv(map_tex_target(r_u32(args, args_len, 0)), r_u32(args, args_len, 4), (GLint*)out_buf);
        return (int32_t)sz;
    }
    case 2098: if (g_use_hw && p_glGenerateMipmap) p_glGenerateMipmap(map_tex_target(r_u32(args, args_len, 0))); return 0;
    case 2190: case 2191: /* glEGLImageTarget*OES */ return 0;

    case 2099: { /* glGenFramebuffers */
        int32_t n = r_i32(args, args_len, 0); uint32_t sz = r_u32(args, args_len, 4);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGenFramebuffers && n > 0 && sz >= (uint32_t)n * 4) p_glGenFramebuffers(n, (GLuint*)out_buf);
        else for (int32_t i = 0; i < n && (uint32_t)(i + 1) * 4 <= sz; ++i) w_u32(out_buf, out_cap, (uint32_t)i * 4, g_next_dummy_id++);
        return (int32_t)sz;
    }
    case 2077: {
        int32_t n = r_i32(args, args_len, 0); uint32_t sz = r_u32(args, args_len, 4);
        if (g_use_hw && p_glDeleteFramebuffers && n > 0 && 8 + sz <= args_len) p_glDeleteFramebuffers(n, (const GLuint*)(args + 8));
        return 0;
    }
    case 2052: { /* glBindFramebuffer */
        uint32_t tgt = r_u32(args, args_len, 0), fb = r_u32(args, args_len, 4);
        GLuint host_fb = (fb == 0) ? ctx->draw_fbo : fb;
        if (tgt == GL_FRAMEBUFFER || tgt == GL_DRAW_FRAMEBUFFER) {
            ctx->guest_fbo = fb;
            ctx->active_draw_fbo = host_fb;
        }
        if (g_use_hw && p_glBindFramebuffer) p_glBindFramebuffer(tgt, host_fb);
        return 0;
    }
    case 2094: { /* glFramebufferRenderbuffer */
        uint32_t tgt = r_u32(args, args_len, 0);
        uint32_t att = r_u32(args, args_len, 4);
        uint32_t rbt = r_u32(args, args_len, 8);
        uint32_t rb = r_u32(args, args_len, 12);
        if (g_use_hw) {
            uint32_t cb_id = resolve_rb_cb(rb);
            CbEntry* cb = cb_id ? find_cb(cb_id) : NULL;
            if (cb && cb->tex && p_glFramebufferTexture2D) {
                p_glFramebufferTexture2D(tgt, att, GL_TEXTURE_2D, cb->tex, 0);
            } else if (p_glFramebufferRenderbuffer) {
                p_glFramebufferRenderbuffer(tgt, att, rbt, rb);
            }
        }
        return 0;
    }
    case 2095: { /* glFramebufferTexture2D */
        uint32_t tgt = r_u32(args, args_len, 0);
        uint32_t att = r_u32(args, args_len, 4);
        uint32_t ttgt = map_tex_target(r_u32(args, args_len, 8));
        uint32_t tex = resolve_tex(r_u32(args, args_len, 12));
        int32_t lvl = r_i32(args, args_len, 16);
        if (g_use_hw && p_glFramebufferTexture2D) p_glFramebufferTexture2D(tgt, att, ttgt, tex, lvl);
        return 0;
    }
    case 2062: { /* glCheckFramebufferStatus */
        uint32_t st = (g_use_hw && p_glCheckFramebufferStatus) ? p_glCheckFramebufferStatus(r_u32(args, args_len, 0)) : GL_FRAMEBUFFER_COMPLETE;
        w_u32(out_buf, out_cap, 0, st);
        return 4;
    }
    case 2110: {
        uint32_t sz = r_u32(args, args_len, 12); if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGetFramebufferAttachmentParameteriv && sz >= 4) {
            p_glGetFramebufferAttachmentParameteriv(r_u32(args, args_len, 0), r_u32(args, args_len, 4), r_u32(args, args_len, 8), (GLint*)out_buf);
        }
        return (int32_t)sz;
    }
    case 2100: { /* glGenRenderbuffers */
        int32_t n = r_i32(args, args_len, 0); uint32_t sz = r_u32(args, args_len, 4);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGenRenderbuffers && n > 0 && sz >= (uint32_t)n * 4) p_glGenRenderbuffers(n, (GLuint*)out_buf);
        else for (int32_t i = 0; i < n && (uint32_t)(i + 1) * 4 <= sz; ++i) w_u32(out_buf, out_cap, (uint32_t)i * 4, g_next_dummy_id++);
        return (int32_t)sz;
    }
    case 2079: {
        int32_t n = r_i32(args, args_len, 0); uint32_t sz = r_u32(args, args_len, 4);
        if (n > 0 && 8 + sz <= args_len) {
            const GLuint* ids = (const GLuint*)(args + 8);
            for (int32_t i = 0; i < n && (uint32_t)(i + 1) * 4 <= sz; ++i) {
                clear_alias_guest(g_rb_aliases, MAX_RB_ALIASES, ids[i]);
            }
            if (g_use_hw && p_glDeleteRenderbuffers) p_glDeleteRenderbuffers(n, ids);
        }
        return 0;
    }
    case 2053: { /* glBindRenderbuffer */
        uint32_t tgt = r_u32(args, args_len, 0);
        uint32_t rb = r_u32(args, args_len, 4);
        ctx->bound_rb = rb;
        if (g_use_hw && p_glBindRenderbuffer) p_glBindRenderbuffer(tgt, rb);
        return 0;
    }
    case 2142: if (g_use_hw && p_glRenderbufferStorage) p_glRenderbufferStorage(r_u32(args, args_len, 0), r_u32(args, args_len, 4), r_i32(args, args_len, 8), r_i32(args, args_len, 12)); return 0;
    case 2337: if (g_use_hw && p_glRenderbufferStorageMultisample) p_glRenderbufferStorageMultisample(r_u32(args, args_len, 0), r_i32(args, args_len, 4), r_u32(args, args_len, 8), r_i32(args, args_len, 12), r_i32(args, args_len, 16)); return 0;
    case 2114: {
        uint32_t sz = r_u32(args, args_len, 8); if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGetRenderbufferParameteriv && sz >= 4) p_glGetRenderbufferParameteriv(r_u32(args, args_len, 0), r_u32(args, args_len, 4), (GLint*)out_buf);
        return (int32_t)sz;
    }
    case 2331: { /* glDrawBuffers */
        int32_t n = r_i32(args, args_len, 0); uint32_t sz = r_u32(args, args_len, 4);
        if (g_use_hw && p_glDrawBuffers && n > 0 && 8 + sz <= args_len) p_glDrawBuffers(n, (const GLenum*)(args + 8));
        return 0;
    }
    case 2332: if (g_use_hw) glReadBuffer(r_u32(args, args_len, 0)); return 0;
    case 2333:
        if (g_use_hw && p_glBlitFramebuffer) {
            p_glBlitFramebuffer(r_i32(args, args_len, 0), r_i32(args, args_len, 4), r_i32(args, args_len, 8), r_i32(args, args_len, 12), r_i32(args, args_len, 16), r_i32(args, args_len, 20), r_i32(args, args_len, 24), r_i32(args, args_len, 28), r_u32(args, args_len, 32), r_u32(args, args_len, 36));
        }
        return 0;
    case 2206: case 2334: case 2335: /* discard/invalidate fb */ return 0;
    case 2140: { /* glReadPixels */
        int32_t x = r_i32(args, args_len, 0), y = r_i32(args, args_len, 4);
        int32_t w = r_i32(args, args_len, 8), h = r_i32(args, args_len, 12);
        uint32_t fmt = r_u32(args, args_len, 16), typ = map_tex_type(r_u32(args, args_len, 20));
        uint32_t sz = r_u32(args, args_len, 24);
        uint32_t orig_sz = sz;
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && w > 0 && h > 0 && sz > 0 && orig_sz <= out_cap) {
            GLint prev_pbo = 0;
            glGetIntegerv(0x88ED /* GL_PIXEL_PACK_BUFFER_BINDING */, &prev_pbo);
            if (p_glBindBuffer && prev_pbo) p_glBindBuffer(0x88EB /* GL_PIXEL_PACK_BUFFER */, 0);
            uint64_t est = (uint64_t)w * (uint64_t)h * 4ULL;
            if (est > 0 && est <= (uint64_t)sz) {
                glReadPixels(x, y, w, h, fmt, typ, out_buf);
            } else if (est > 0 && est <= 16ULL * 1024ULL * 1024ULL) {
                uint8_t* tmp = (uint8_t*)malloc((size_t)est);
                if (tmp) {
                    glReadPixels(x, y, w, h, fmt, typ, tmp);
                    memcpy(out_buf, tmp, sz);
                    free(tmp);
                }
            }
            if (p_glBindBuffer && prev_pbo) p_glBindBuffer(0x88EB /* GL_PIXEL_PACK_BUFFER */, (GLuint)prev_pbo);
        }
        return (int32_t)sz;
    }

    /* --- Samplers / Queries --- */
    case 2351: {
        int32_t n = r_i32(args, args_len, 0); uint32_t sz = r_u32(args, args_len, 4);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGenSamplers && n > 0 && sz >= (uint32_t)n * 4) p_glGenSamplers(n, (GLuint*)out_buf);
        return (int32_t)sz;
    }
    case 2352: {
        int32_t n = r_i32(args, args_len, 0); uint32_t sz = r_u32(args, args_len, 4);
        if (g_use_hw && p_glDeleteSamplers && n > 0 && 8 + sz <= args_len) p_glDeleteSamplers(n, (const GLuint*)(args + 8));
        return 0;
    }
    case 2353: if (g_use_hw && p_glBindSampler) p_glBindSampler(r_u32(args, args_len, 0), r_u32(args, args_len, 4)); return 0;
    case 2354: if (g_use_hw && p_glSamplerParameterf) p_glSamplerParameterf(r_u32(args, args_len, 0), r_u32(args, args_len, 4), r_f32(args, args_len, 8)); return 0;
    case 2355: if (g_use_hw && p_glSamplerParameteri) p_glSamplerParameteri(r_u32(args, args_len, 0), r_u32(args, args_len, 4), r_i32(args, args_len, 8)); return 0;
    case 2356: if (g_use_hw && p_glSamplerParameterfv) p_glSamplerParameterfv(r_u32(args, args_len, 0), r_u32(args, args_len, 4), (const GLfloat*)(args + 12)); return 0;
    case 2357: if (g_use_hw && p_glSamplerParameteriv) p_glSamplerParameteriv(r_u32(args, args_len, 0), r_u32(args, args_len, 4), (const GLint*)(args + 12)); return 0;
    case 2361: {
        int32_t n = r_i32(args, args_len, 0); uint32_t sz = r_u32(args, args_len, 4);
        if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGenQueries && n > 0 && sz >= (uint32_t)n * 4) p_glGenQueries(n, (GLuint*)out_buf);
        return (int32_t)sz;
    }
    case 2362: {
        int32_t n = r_i32(args, args_len, 0); uint32_t sz = r_u32(args, args_len, 4);
        if (g_use_hw && p_glDeleteQueries && n > 0 && 8 + sz <= args_len) p_glDeleteQueries(n, (const GLuint*)(args + 8));
        return 0;
    }
    case 2363: if (g_use_hw && p_glBeginQuery) p_glBeginQuery(r_u32(args, args_len, 0), r_u32(args, args_len, 4)); return 0;
    case 2364: if (g_use_hw && p_glEndQuery) p_glEndQuery(r_u32(args, args_len, 0)); return 0;
    case 2365: {
        uint32_t sz = r_u32(args, args_len, 8); if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGetQueryiv && sz >= 4) p_glGetQueryiv(r_u32(args, args_len, 0), r_u32(args, args_len, 4), (GLint*)out_buf);
        return (int32_t)sz;
    }
    case 2366: {
        uint32_t sz = r_u32(args, args_len, 8); if (sz > out_cap) sz = out_cap;
        if (sz > 0) memset(out_buf, 0, sz);
        if (g_use_hw && p_glGetQueryObjectuiv && sz >= 4) p_glGetQueryObjectuiv(r_u32(args, args_len, 0), r_u32(args, args_len, 4), (GLuint*)out_buf);
        return (int32_t)sz;
    }
    case 2367: w_u32(out_buf, out_cap, 0, (g_use_hw && p_glIsQuery) ? p_glIsQuery(r_u32(args, args_len, 0)) : 0); return 4;

    /* --- Draw / ClearBuffer / Sync --- */
    case 2088: { /* glDrawArrays */
        int32_t count = r_i32(args, args_len, 8);
        if (g_use_hw && validate_draw_state(ctx, 0, count, 0, 0)) {
            sync_draw_textures(ctx);
            glDrawArrays(r_u32(args, args_len, 0), r_i32(args, args_len, 4), count);
        }
        return 0;
    }
    case 2312: { /* glDrawArraysInstanced */
        int32_t count = r_i32(args, args_len, 8);
        int32_t prim = r_i32(args, args_len, 12);
        if (g_use_hw && p_glDrawArraysInstanced && prim > 0 && validate_draw_state(ctx, 0, count, 0, 0)) {
            sync_draw_textures(ctx);
            p_glDrawArraysInstanced(r_u32(args, args_len, 0), r_i32(args, args_len, 4), count, prim);
        }
        return 0;
    }
    case 2251: { /* glDrawElementsOffset */
        int32_t count = r_i32(args, args_len, 4);
        uint32_t type = r_u32(args, args_len, 8);
        uint32_t off = r_u32(args, args_len, 12);
        if (g_use_hw && validate_draw_state(ctx, 1, count, type, off)) {
            sync_draw_textures(ctx);
            glDrawElements(r_u32(args, args_len, 0), count, type, (const void*)(uintptr_t)off);
        }
        return 0;
    }
    case 2252: { /* glDrawElementsData */
        uint32_t mode = r_u32(args, args_len, 0);
        int32_t count = r_i32(args, args_len, 4);
        uint32_t type = r_u32(args, args_len, 8);
        uint32_t dsz = r_u32(args, args_len, 12);
        if (g_use_hw && count > 0 && dsz > 0 && p_glBindBuffer && p_glBufferData && 16 + dsz <= args_len) {
            VaoShadow* vao = get_vao_shadow(ctx, ctx->bound_vao);
            uint32_t prev_eb = vao->ebo;
            p_glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ctx->client_ebo);
            p_glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)dsz, args + 16, GL_DYNAMIC_DRAW);
            ctx->client_ebo_size = dsz;
            if (ctx->client_ebo < MAX_BUF_SHADOW) { g_buf_alive[ctx->client_ebo] = 1; g_buf_size[ctx->client_ebo] = dsz; }
            vao->ebo = ctx->client_ebo;
            if (validate_draw_state(ctx, 1, count, type, 0)) {
                sync_draw_textures(ctx);
                glDrawElements(mode, count, type, (const void*)0);
            }
            vao->ebo = prev_eb;
            p_glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, prev_eb);
        }
        return 0;
    }
    case 2314: { /* glDrawElementsInstancedDataAEMU */
        uint32_t mode = r_u32(args, args_len, 0);
        int32_t count = r_i32(args, args_len, 4);
        uint32_t type = r_u32(args, args_len, 8);
        uint32_t dsz = r_u32(args, args_len, 12);
        int32_t prim = r_i32(args, args_len, 16 + dsz);
        if (g_use_hw && count > 0 && dsz > 0 && prim > 0 && p_glDrawElementsInstanced && p_glBindBuffer && p_glBufferData && 20 + dsz <= args_len) {
            VaoShadow* vao = get_vao_shadow(ctx, ctx->bound_vao);
            uint32_t prev_eb = vao->ebo;
            p_glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ctx->client_ebo);
            p_glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)dsz, args + 16, GL_DYNAMIC_DRAW);
            ctx->client_ebo_size = dsz;
            if (ctx->client_ebo < MAX_BUF_SHADOW) { g_buf_alive[ctx->client_ebo] = 1; g_buf_size[ctx->client_ebo] = dsz; }
            vao->ebo = ctx->client_ebo;
            if (validate_draw_state(ctx, 1, count, type, 0)) {
                sync_draw_textures(ctx);
                p_glDrawElementsInstanced(mode, count, type, (const void*)0, prim);
            }
            vao->ebo = prev_eb;
            p_glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, prev_eb);
        }
        return 0;
    }
    case 2315: { /* glDrawElementsInstancedOffsetAEMU */
        int32_t count = r_i32(args, args_len, 4);
        uint32_t type = r_u32(args, args_len, 8);
        uint32_t off = r_u32(args, args_len, 12);
        int32_t prim = r_i32(args, args_len, 16);
        if (g_use_hw && p_glDrawElementsInstanced && prim > 0 && validate_draw_state(ctx, 1, count, type, off)) {
            sync_draw_textures(ctx);
            p_glDrawElementsInstanced(r_u32(args, args_len, 0), count, type,
                                      (const void*)(uintptr_t)off, prim);
        }
        return 0;
    }
    case 2274: if (g_use_hw && p_glClearBufferiv) p_glClearBufferiv(r_u32(args, args_len, 0), r_i32(args, args_len, 4), (const GLint*)(args + 12)); return 0;
    case 2275: if (g_use_hw && p_glClearBufferuiv) p_glClearBufferuiv(r_u32(args, args_len, 0), r_i32(args, args_len, 4), (const GLuint*)(args + 12)); return 0;
    case 2276: if (g_use_hw && p_glClearBufferfv) p_glClearBufferfv(r_u32(args, args_len, 0), r_i32(args, args_len, 4), (const GLfloat*)(args + 12)); return 0;
    case 2277: if (g_use_hw && p_glClearBufferfi) p_glClearBufferfi(r_u32(args, args_len, 0), r_i32(args, args_len, 4), r_f32(args, args_len, 8), r_i32(args, args_len, 12)); return 0;

    case 2325: { /* glFenceSyncAEMU */
        uint64_t s = g_next_sync_id++;
        if (out_cap >= 8) memcpy(out_buf, &s, 8);
        return 8;
    }
    case 2326: /* glClientWaitSyncAEMU */
        w_u32(out_buf, out_cap, 0, GL_ALREADY_SIGNALED);
        return 4;
    case 2327: /* glWaitSyncAEMU */
    case 2328: /* glDeleteSyncAEMU */
        return 0;
    case 2329: /* glIsSyncAEMU */
        w_u32(out_buf, out_cap, 0, 1);
        return 4;
    case 2330: { /* glGetSyncivAEMU */
        uint32_t lsz = r_u32(args, args_len, 16), vsz = r_u32(args, args_len, 20);
        uint32_t tot = lsz + vsz;
        if (tot > out_cap) return 0;
        memset(out_buf, 0, tot);
        if (lsz >= 4) w_u32(out_buf, out_cap, 0, 1);
        if (vsz >= 4) w_u32(out_buf, out_cap, lsz, 0x9119 /* GL_SIGNALED */);
        return (int32_t)tot;
    }
    default:
        return -1;
    }
}

/* ---- Dedicated GL Worker Thread (eliminates cross-thread wglMakeCurrent churn) ---- */
typedef enum {
    GL_RPC_NONE = 0,
    GL_RPC_INIT,
    GL_RPC_SHUTDOWN,
    GL_RPC_CREATE_CTX,
    GL_RPC_DESTROY_CTX,
    GL_RPC_CREATE_CB,
    GL_RPC_DESTROY_CB,
    GL_RPC_BIND_WIN_CB,
    GL_RPC_FLUSH_WIN_CB,
    GL_RPC_MAKE_CURRENT,
    GL_RPC_BIND_CB_TEX,
    GL_RPC_BIND_CB_RB,
    GL_RPC_UPDATE_CB,
    GL_RPC_READ_CB,
    GL_RPC_ATTACH_WIN,
    GL_RPC_PRESENT_CB,
    GL_RPC_COMPOSE,
    GL_RPC_EXEC_PKT,
    GL_RPC_LOAD_JOURNAL
} GlRpcOp;

typedef struct {
    GlRpcOp op;
    uint32_t u0, u1, u2, u3, u4, u5, u6;
    uint64_t u64_0;
    const void* in_ptr;
    void* out_ptr;
    uint32_t in_len;
    uint32_t out_cap;
    int32_t ret;
} GlRpcReq;

static HANDLE g_gl_thread = NULL;
static HANDLE g_gl_ev_req = NULL;
static HANDLE g_gl_ev_done = NULL;
static volatile LONG g_gl_rpc_state = 0; /* 0=IDLE, 1=REQ_READY, 2=RESP_READY */
static volatile LONG g_gl_worker_sleeping = 0;
static GlRpcReq g_gl_req;

static DWORD WINAPI gl_worker_proc(LPVOID param) {
    (void)param;
    for (;;) {
        int spun = 0;
        while (InterlockedCompareExchange(&g_gl_rpc_state, 1, 1) != 1) {
            if (spun < 4000) {
                spun++;
                _mm_pause();
            } else {
                InterlockedExchange(&g_gl_worker_sleeping, 1);
                if (InterlockedCompareExchange(&g_gl_rpc_state, 1, 1) == 1) {
                    InterlockedExchange(&g_gl_worker_sleeping, 0);
                    break;
                }
                WaitForSingleObject(g_gl_ev_req, 5);
                InterlockedExchange(&g_gl_worker_sleeping, 0);
                spun = 0;
            }
        }
        GlRpcReq* r = &g_gl_req;
        int stop = 0;
        switch (r->op) {
        case GL_RPC_INIT:         r->ret = gl_shim_init_impl(); break;
        case GL_RPC_SHUTDOWN:     gl_shim_shutdown_impl(); r->ret = 0; stop = 1; break;
        case GL_RPC_CREATE_CTX:   r->ret = gl_shim_create_context_impl(r->u0); break;
        case GL_RPC_DESTROY_CTX:  gl_shim_destroy_context_impl(r->u0); r->ret = 0; break;
        case GL_RPC_CREATE_CB:    r->ret = gl_shim_create_color_buffer_impl(r->u0, r->u1, r->u2, r->u3); break;
        case GL_RPC_DESTROY_CB:   gl_shim_destroy_color_buffer_impl(r->u0); r->ret = 0; break;
        case GL_RPC_BIND_WIN_CB:  gl_shim_bind_window_cb_impl(r->u0, r->u1); r->ret = 0; break;
        case GL_RPC_FLUSH_WIN_CB: gl_shim_flush_window_cb_impl(r->u0, r->u1); r->ret = 0; break;
        case GL_RPC_MAKE_CURRENT: r->ret = gl_shim_make_current_impl(r->u0, r->u1, r->u2); break;
        case GL_RPC_BIND_CB_TEX:  r->ret = gl_shim_bind_cb_texture_impl(r->u0, r->u1); break;
        case GL_RPC_BIND_CB_RB:   r->ret = gl_shim_bind_cb_renderbuffer_impl(r->u0, r->u1); break;
        case GL_RPC_UPDATE_CB:
            r->ret = gl_shim_update_color_buffer_impl(r->u0, r->u1, r->u2, r->u3, r->u4, r->u5, r->u6, (const uint8_t*)r->in_ptr, r->in_len);
            break;
        case GL_RPC_READ_CB:
            r->ret = gl_shim_read_color_buffer_impl(r->u0, (uint8_t*)r->out_ptr, r->out_cap);
            break;
        case GL_RPC_ATTACH_WIN:   gl_shim_attach_window_impl(r->u64_0); r->ret = 0; break;
        case GL_RPC_PRESENT_CB:   r->ret = gl_shim_present_cb_impl(r->u0); break;
        case GL_RPC_COMPOSE:      r->ret = gl_shim_compose_impl((const uint8_t*)r->in_ptr, r->in_len); break;
        case GL_RPC_EXEC_PKT:
            r->ret = gl_shim_exec_packet_impl(r->u0, r->u1, (const uint8_t*)r->in_ptr, r->in_len, (uint8_t*)r->out_ptr, r->out_cap);
            break;
        case GL_RPC_LOAD_JOURNAL: r->ret = gl_shim_load_journal_impl((const char*)r->in_ptr); break;
        default: r->ret = -1; break;
        }
        InterlockedExchange(&g_gl_rpc_state, 2);
        SetEvent(g_gl_ev_done);
        if (stop) break;
    }
    return 0;
}

static int32_t gl_rpc_call(GlRpcReq* req) {
    lock_gl_api();
    if (!g_gl_thread) {
        if (req->op == GL_RPC_SHUTDOWN) {
            unlock_gl_api();
            return 0;
        }
        if (!g_gl_ev_req) g_gl_ev_req = CreateEventA(NULL, FALSE, FALSE, NULL);
        if (!g_gl_ev_done) g_gl_ev_done = CreateEventA(NULL, FALSE, FALSE, NULL);
        g_gl_rpc_state = 0;
        g_gl_worker_sleeping = 0;
        g_gl_thread = CreateThread(NULL, 0, gl_worker_proc, NULL, 0, NULL);
        if (!g_gl_thread) {
            unlock_gl_api();
            return -1;
        }
    }
    g_gl_req = *req;
    g_gl_req.ret = 0;
    InterlockedExchange(&g_gl_rpc_state, 1);
    if (InterlockedCompareExchange(&g_gl_worker_sleeping, 0, 0) != 0) {
        SetEvent(g_gl_ev_req);
    }
    int spun = 0;
    while (InterlockedCompareExchange(&g_gl_rpc_state, 2, 2) != 2) {
        if (spun < 4000) {
            spun++;
            _mm_pause();
        } else {
            WaitForSingleObject(g_gl_ev_done, 1);
        }
    }
    int32_t ret = g_gl_req.ret;
    InterlockedExchange(&g_gl_rpc_state, 0);
    if (req->op == GL_RPC_SHUTDOWN) {
        WaitForSingleObject(g_gl_thread, 5000);
        CloseHandle(g_gl_thread);
        g_gl_thread = NULL;
    }
    unlock_gl_api();
    return ret;
}

int32_t gl_shim_init(void) { GlRpcReq r = { GL_RPC_INIT }; return gl_rpc_call(&r); }
void    gl_shim_shutdown(void) { GlRpcReq r = { GL_RPC_SHUTDOWN }; (void)gl_rpc_call(&r); }
int32_t gl_shim_create_context(uint32_t ctx_id) { GlRpcReq r = { GL_RPC_CREATE_CTX, ctx_id }; return gl_rpc_call(&r); }
void    gl_shim_destroy_context(uint32_t ctx_id) { GlRpcReq r = { GL_RPC_DESTROY_CTX, ctx_id }; (void)gl_rpc_call(&r); }
int32_t gl_shim_create_color_buffer(uint32_t cb_id, uint32_t w, uint32_t h, uint32_t fmt) { GlRpcReq r = { GL_RPC_CREATE_CB, cb_id, w, h, fmt }; return gl_rpc_call(&r); }
void    gl_shim_destroy_color_buffer(uint32_t cb_id) { GlRpcReq r = { GL_RPC_DESTROY_CB, cb_id }; (void)gl_rpc_call(&r); }
void    gl_shim_bind_window_cb(uint32_t surf_id, uint32_t cb_id) { GlRpcReq r = { GL_RPC_BIND_WIN_CB, surf_id, cb_id }; (void)gl_rpc_call(&r); }
void    gl_shim_flush_window_cb(uint32_t ctx_id, uint32_t surf_id) { GlRpcReq r = { GL_RPC_FLUSH_WIN_CB, ctx_id, surf_id }; (void)gl_rpc_call(&r); }
int32_t gl_shim_make_current(uint32_t ctx_id, uint32_t d, uint32_t rd) { GlRpcReq r = { GL_RPC_MAKE_CURRENT, ctx_id, d, rd }; return gl_rpc_call(&r); }
int32_t gl_shim_bind_cb_texture(uint32_t ctx_id, uint32_t cb_id) { GlRpcReq r = { GL_RPC_BIND_CB_TEX, ctx_id, cb_id }; return gl_rpc_call(&r); }
int32_t gl_shim_bind_cb_renderbuffer(uint32_t ctx_id, uint32_t cb_id) { GlRpcReq r = { GL_RPC_BIND_CB_RB, ctx_id, cb_id }; return gl_rpc_call(&r); }
int32_t gl_shim_update_color_buffer(uint32_t cb_id, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t fmt, uint32_t typ, const uint8_t* pixels, uint32_t len) {
    GlRpcReq r = { GL_RPC_UPDATE_CB, cb_id, x, y, w, h, fmt, typ, 0, pixels, NULL, len, 0, 0 };
    return gl_rpc_call(&r);
}
int32_t gl_shim_read_color_buffer(uint32_t cb_id, uint8_t* dst_rgba, uint32_t dst_len) {
    GlRpcReq r = { GL_RPC_READ_CB, cb_id, 0, 0, 0, 0, 0, 0, 0, NULL, dst_rgba, 0, dst_len, 0 };
    return gl_rpc_call(&r);
}
void    gl_shim_attach_window(uint64_t hwnd) {
    GlRpcReq r = { GL_RPC_ATTACH_WIN, 0, 0, 0, 0, 0, 0, 0, hwnd, NULL, NULL, 0, 0, 0 };
    (void)gl_rpc_call(&r);
}
int32_t gl_shim_present_cb(uint32_t cb_id) { GlRpcReq r = { GL_RPC_PRESENT_CB, cb_id }; return gl_rpc_call(&r); }
int32_t gl_shim_compose(const uint8_t* buf, uint32_t len) {
    GlRpcReq r = { GL_RPC_COMPOSE, 0, 0, 0, 0, 0, 0, 0, 0, buf, NULL, len, 0, 0 };
    return gl_rpc_call(&r);
}
int32_t gl_shim_exec_packet(uint32_t ctx_id, uint32_t op, const uint8_t* args, uint32_t args_len, uint8_t* out_buf, uint32_t out_cap) {
    GlRpcReq r = { GL_RPC_EXEC_PKT, ctx_id, op, 0, 0, 0, 0, 0, 0, args, out_buf, args_len, out_cap, 0 };
    return gl_rpc_call(&r);
}
int32_t gl_shim_load_journal(const char* path) {
    GlRpcReq r = { GL_RPC_LOAD_JOURNAL, 0, 0, 0, 0, 0, 0, 0, 0, path, NULL, 0, 0, 0 };
    return gl_rpc_call(&r);
}

#else
/* Non-Windows stub */
int32_t gl_shim_init(void) { return 0; }
void    gl_shim_set_mode(int32_t mode) { (void)mode; }
void    gl_shim_shutdown(void) {}
int32_t gl_shim_is_hw(void) { return 0; }
int32_t gl_shim_create_context(uint32_t ctx_id) { (void)ctx_id; return -1; }
void    gl_shim_destroy_context(uint32_t ctx_id) { (void)ctx_id; }
int32_t gl_shim_create_color_buffer(uint32_t cb_id, uint32_t w, uint32_t h, uint32_t fmt) { (void)cb_id; (void)w; (void)h; (void)fmt; return -1; }
void    gl_shim_destroy_color_buffer(uint32_t cb_id) { (void)cb_id; }
void    gl_shim_bind_window_cb(uint32_t surf_id, uint32_t cb_id) { (void)surf_id; (void)cb_id; }
void    gl_shim_flush_window_cb(uint32_t ctx_id, uint32_t surf_id) { (void)ctx_id; (void)surf_id; }
int32_t gl_shim_make_current(uint32_t ctx_id, uint32_t d, uint32_t r) { (void)ctx_id; (void)d; (void)r; return 0; }
int32_t gl_shim_bind_cb_texture(uint32_t ctx_id, uint32_t cb_id) { (void)ctx_id; (void)cb_id; return -1; }
int32_t gl_shim_bind_cb_renderbuffer(uint32_t ctx_id, uint32_t cb_id) { (void)ctx_id; (void)cb_id; return -1; }
int32_t gl_shim_update_color_buffer(uint32_t cb_id, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t fmt, uint32_t typ, const uint8_t* p, uint32_t l) { (void)cb_id;(void)x;(void)y;(void)w;(void)h;(void)fmt;(void)typ;(void)p;(void)l; return -1; }
int32_t gl_shim_read_color_buffer(uint32_t cb_id, uint8_t* d, uint32_t l) { (void)cb_id;(void)d;(void)l; return -1; }
int32_t gl_shim_compose(const uint8_t* b, uint32_t l) { (void)b;(void)l; return -1; }
void    gl_shim_attach_window(uint64_t hwnd) { (void)hwnd; }
void    gl_shim_release_thread(void) {}
int32_t gl_shim_present_cb(uint32_t cb_id) { (void)cb_id; return 0; }
void    gl_shim_journal_enable(int32_t enable) { (void)enable; }
int32_t gl_shim_save_journal(const char* path) { (void)path; return -1; }
int32_t gl_shim_load_journal(const char* path) { (void)path; return -1; }
int32_t gl_shim_exec_packet(uint32_t c, uint32_t op, const uint8_t* a, uint32_t al, uint8_t* o, uint32_t oc) { (void)c;(void)op;(void)a;(void)al;(void)o;(void)oc; return -1; }
#endif
