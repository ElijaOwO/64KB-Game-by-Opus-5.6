// gl.h - minimale OpenGL-4.3-Anbindung
#pragma once
typedef char GLchar; typedef ptrdiff_t GLsizeiptr; typedef ptrdiff_t GLintptr;
#define GLFN(X) \
 X(GLuint, CreateShader, (GLenum)) X(void, ShaderSource, (GLuint, GLsizei, const GLchar *const *, const GLint *)) X(void, CompileShader, (GLuint)) \
 X(GLuint, CreateProgram, (void)) X(void, AttachShader, (GLuint, GLuint)) X(void, LinkProgram, (GLuint)) X(void, UseProgram, (GLuint)) \
 X(void, GetShaderiv, (GLuint, GLenum, GLint *)) X(void, GetShaderInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) \
 X(void, GetProgramiv, (GLuint, GLenum, GLint *)) X(void, GetProgramInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) \
 X(void, GenBuffers, (GLsizei, GLuint *)) X(void, BindBuffer, (GLenum, GLuint)) X(void, BufferData, (GLenum, GLsizeiptr, const void *, GLenum)) \
 X(void, BufferSubData, (GLenum, GLintptr, GLsizeiptr, const void *)) X(void, BindBufferBase, (GLenum, GLuint, GLuint)) X(void, DeleteBuffers, (GLsizei, const GLuint *)) \
 X(void, GenVertexArrays, (GLsizei, GLuint *)) X(void, BindVertexArray, (GLuint)) X(void, EnableVertexAttribArray, (GLuint)) \
 X(void, VertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void *)) \
 X(void, GenFramebuffers, (GLsizei, GLuint *)) X(void, BindFramebuffer, (GLenum, GLuint)) X(void, FramebufferTexture, (GLenum, GLenum, GLuint, GLint)) \
 X(void, DrawBuffers, (GLsizei, const GLenum *)) X(void, ActiveTexture, (GLenum)) \
 X(void, TexStorage2D, (GLenum, GLsizei, GLenum, GLsizei, GLsizei)) X(void, TexStorage3D, (GLenum, GLsizei, GLenum, GLsizei, GLsizei, GLsizei)) \
 X(void, TexSubImage3D, (GLenum, GLint, GLint, GLint, GLint, GLsizei, GLsizei, GLsizei, GLenum, GLenum, const void *)) X(void, GenerateMipmap, (GLenum)) \
 X(void, PatchParameteri, (GLenum, GLint)) X(void, Uniform1i, (GLint, GLint)) X(void, Uniform4f, (GLint, GLfloat, GLfloat, GLfloat, GLfloat)) X(void, UniformMatrix4fv, (GLint, GLsizei, GLboolean, const GLfloat *)) \
 X(void, DrawElementsInstanced, (GLenum, GLsizei, GLenum, const void *, GLsizei)) X(void, DrawArraysInstanced, (GLenum, GLint, GLsizei, GLsizei)) \
 X(void, BlendFuncSeparate, (GLenum, GLenum, GLenum, GLenum))
#define X(r, n, a) typedef r (APIENTRY *PF##n) a;
GLFN(X)
#undef X
#define X(r, n, a) PF##n n;
static struct { GLFN(X) } gl;
#undef X
#define X(r, n, a) "gl" #n "\0"
static const char glNames[] = GLFN(X);
#undef X
enum {
    GL_FRAGMENT_SHADER = 0x8B30, GL_VERTEX_SHADER, GL_COMPILE_STATUS = 0x8B81, GL_LINK_STATUS, GL_ARRAY_BUFFER = 0x8892, GL_ELEMENT_ARRAY_BUFFER, GL_STREAM_DRAW = 0x88E0,
    GL_STATIC_DRAW = 0x88E4, GL_UNIFORM_BUFFER = 0x8A11, GL_SHADER_STORAGE_BUFFER = 0x90D2, GL_FRAMEBUFFER = 0x8D40, GL_COLOR_ATTACHMENT0 = 0x8CE0, GL_DEPTH_ATTACHMENT = 0x8D00,
    GL_TEXTURE0 = 0x84C0, GL_TEXTURE_3D = 0x806F, GL_CLAMP_TO_EDGE = 0x812F, GL_TEXTURE_WRAP_R = 0x8072, GL_RGBA16F = 0x881A, GL_R11F_G11F_B10F = 0x8C3A, GL_R16F = 0x822D, GL_R8 = 0x8229,
    GL_DEPTH_COMPONENT32F = 0x8CAC, GL_DEPTH_COMPONENT24 = 0x81A6, GL_TEXTURE_COMPARE_MODE = 0x884C, GL_COMPARE_REF_TO_TEXTURE = 0x884E, GL_BGRA = 0x80E1
};
