#include "gfx/gl.h"

#include <atomic>

#include "core/log.h"

#if !defined(__ANDROID__) && !defined(__EMSCRIPTEN__)
#define G2_GL_DEFINE(type, name) type name = nullptr;
G2_GL_FUNCS(G2_GL_DEFINE)
#undef G2_GL_DEFINE
#endif

namespace g2 {

namespace {
std::atomic<int> g_debugMessages{0};

#if defined(_WIN32)
#define G2_GL_CALLBACK __stdcall
#else
#define G2_GL_CALLBACK
#endif

void G2_GL_CALLBACK onGlDebug(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei, const GLchar* message,
                               const void*) {
    if (severity == G2_GL_DEBUG_SEVERITY_NOTIFICATION) return;
    g_debugMessages.fetch_add(1);
    G2_WARN("gl debug: source 0x%x type 0x%x id %u severity 0x%x: %s", source, type, id, severity, message);
}

using DebugProc = void(G2_GL_CALLBACK*)(GLenum, GLenum, GLuint, GLenum, GLsizei, const GLchar*, const void*);
using DebugMessageCallback = void(G2_GL_CALLBACK*)(DebugProc, const void*);
}  // namespace

bool loadGl(void* (*getProc)(const char*)) {
#if defined(__ANDROID__) || defined(__EMSCRIPTEN__)
    (void)getProc;
    return true;
#else
#define G2_GL_LOAD(type, name)                                     \
    name = reinterpret_cast<type>(getProc(#name));                 \
    if (!name) {                                                   \
        G2_ERR("gl: the context lacks %s", #name);                 \
        return false;                                              \
    }
    G2_GL_FUNCS(G2_GL_LOAD)
#undef G2_GL_LOAD
    return true;
#endif
}

void installGlDebug(void* (*getProc)(const char*)) {
    auto fn = reinterpret_cast<DebugMessageCallback>(getProc("glDebugMessageCallback"));
    if (!fn) fn = reinterpret_cast<DebugMessageCallback>(getProc("glDebugMessageCallbackKHR"));
    if (!fn) {
        G2_LOG("gl: no debug callback in this context");
        return;
    }
    glEnable(G2_GL_DEBUG_OUTPUT);
    glEnable(G2_GL_DEBUG_OUTPUT_SYNCHRONOUS);
    fn(onGlDebug, nullptr);
    while (glGetError() != GL_NO_ERROR) {
    }
    G2_LOG("gl: debug callback installed");
}

int glDebugMessageCount() { return g_debugMessages.load(); }

void checkGl(const char* where) {
    const GLenum e = glGetError();
    if (e != GL_NO_ERROR) {
        g_debugMessages.fetch_add(1);
        G2_WARN("gl error 0x%x at %s", e, where);
    }
}

}  // namespace g2
