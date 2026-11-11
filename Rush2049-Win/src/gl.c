/* Rush2049-Win/src/gl.c — GL 3.3 loader + small helpers (host code). */
#define RUSH_GL_IMPL
#include "gl.h"
#include <stdio.h>

#define RUSH_GL_DEF(type, name) type rgl_##name;
RUSH_GL_FUNCS(RUSH_GL_DEF)
#undef RUSH_GL_DEF

int gl_load(void)
{
    int missing = 0;
#define RUSH_GL_LOAD(type, name) \
    rgl_##name = (type)SDL_GL_GetProcAddress(#name); \
    if (!rgl_##name) { fprintf(stderr, "[gl] missing entry point %s\n", #name); missing++; }
    RUSH_GL_FUNCS(RUSH_GL_LOAD)
#undef RUSH_GL_LOAD
    return missing ? -1 : 0;
}

static GLuint compile(const char *what, GLenum type, const char *src)
{
    GLuint s = rgl_glCreateShader(type);
    rgl_glShaderSource(s, 1, &src, NULL);
    rgl_glCompileShader(s);
    GLint ok = 0;
    rgl_glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096];
        rgl_glGetShaderInfoLog(s, sizeof log, NULL, log);
        fprintf(stderr, "[gl] %s: %s shader compile failed:\n%s\n", what, type == GL_VERTEX_SHADER ? "vertex" : "fragment", log);
        rgl_glDeleteShader(s);
        return 0;
    }
    return s;
}

GLuint gl_program(const char *what, const char *vs, const char *fs)
{
    GLuint v = compile(what, GL_VERTEX_SHADER, vs);
    GLuint f = v ? compile(what, GL_FRAGMENT_SHADER, fs) : 0;
    if (!v || !f) { if (v) rgl_glDeleteShader(v); return 0; }
    GLuint p = rgl_glCreateProgram();
    rgl_glAttachShader(p, v);
    rgl_glAttachShader(p, f);
    rgl_glLinkProgram(p);
    rgl_glDeleteShader(v);
    rgl_glDeleteShader(f);
    GLint ok = 0;
    rgl_glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[4096];
        rgl_glGetProgramInfoLog(p, sizeof log, NULL, log);
        fprintf(stderr, "[gl] %s: link failed:\n%s\n", what, log);
        rgl_glDeleteProgram(p);
        return 0;
    }
    return p;
}

GLuint gl_texture_rgba(int w, int h, const unsigned char *rgba)
{
    GLuint t = 0;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    return t;
}
