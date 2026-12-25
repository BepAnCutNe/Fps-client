#include <pl/Mod.hpp>
#include <pl/memory/Hook.hpp>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <dlfcn.h>
#include <chrono>

namespace {
using SwapFn = EGLBoolean (*)(EGLDisplay, EGLSurface);
SwapFn original = nullptr;

void rect(int x, int y, int w, int h) {
    glScissor(x, y, w, h);
    glClear(GL_COLOR_BUFFER_BIT);
}

void digit(int d, int x, int y) {
    static const int seg[10] = {0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
    int s = seg[d];
    if (s & 1)  rect(x, y + 48, 28, 6);
    if (s & 2)  rect(x + 22, y + 24, 6, 30);
    if (s & 4)  rect(x + 22, y, 6, 30);
    if (s & 8)  rect(x, y, 28, 6);
    if (s & 16) rect(x, y, 6, 30);
    if (s & 32) rect(x, y + 24, 6, 30);
    if (s & 64) rect(x, y + 24, 28, 6);
}

void drawFps(int fps, int height) {
    GLint box[4], fbo;
    GLfloat color[4];
    GLboolean mask[4];
    GLboolean scissor = glIsEnabled(GL_SCISSOR_TEST);
    glGetIntegerv(GL_SCISSOR_BOX, box);
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
    glGetFloatv(GL_COLOR_CLEAR_VALUE, color);
    glGetBooleanv(GL_COLOR_WRITEMASK, mask);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glEnable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glClearColor(0.f, 1.f, 0.f, 1.f);
    if (fps > 999) fps = 999;
    int x = 100, y = height - 100;
    if (fps >= 100) { digit(fps / 100, x, y); x += 38; }
    if (fps >= 10)  { digit(fps / 10 % 10, x, y); x += 38; }
    digit(fps % 10, x, y);

    if (!scissor) glDisable(GL_SCISSOR_TEST);
    glScissor(box[0], box[1], box[2], box[3]);
    glClearColor(color[0], color[1], color[2], color[3]);
    glColorMask(mask[0], mask[1], mask[2], mask[3]);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
}

EGLBoolean swapHook(EGLDisplay display, EGLSurface surface) {
    using clock = std::chrono::steady_clock;
    static auto last = clock::now();
    static int frames = 0, fps = 0;
    ++frames;
    auto now = clock::now();
    float t = std::chrono::duration<float>(now - last).count();
    if (t >= 0.5f) {
        fps = static_cast<int>(frames / t + 0.5f);
        frames = 0;
        last = now;
    }
    EGLint height = 0;
    eglQuerySurface(display, surface, EGL_HEIGHT, &height);
    if (height > 100) drawFps(fps, height);
    return original(display, surface);
}

class FpsMod {
public:
    static FpsMod &instance() { static FpsMod mod; return mod; }
    pl::mod::NativeMod &getSelf() const { return mSelf; }
    bool load() { return true; }
    bool enable() {
        void *egl = dlopen("libEGL.so", RTLD_NOW);
        void *target = egl ? dlsym(egl, "eglSwapBuffers") : nullptr;
        if (!target) return false;
        mHook = pl::memory::HookHandle(
            target,
            reinterpret_cast<void *>(&swapHook),
            reinterpret_cast<void **>(&original));
        return mHook.installed();
    }
    bool disable() { mHook.reset(); return true; }
    bool unload() { return true; }

private:
    FpsMod() : mSelf(*pl::mod::NativeMod::current()) {}
    pl::mod::NativeMod &mSelf;
    pl::memory::HookHandle mHook;
};
} // namespace

PL_REGISTER_MOD(FpsMod, FpsMod::instance())
