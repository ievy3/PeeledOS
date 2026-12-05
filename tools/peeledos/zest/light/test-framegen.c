#define _POSIX_C_SOURCE 200809L
#include "framegen.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl31.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static uint32_t scene(int x, int y) {
    // A repeatable textured camera pan with a known true half-step.
    uint32_t n = (uint32_t)x * 0x312f2b49u ^ (uint32_t)y * 0x1bb3fc17u;
    n = (n ^ (n >> 15)) * 0x85ebca6bu;
    return 0xff000000 | (n & 0xffffff);
}

static void upload(uint32_t *pixels, int w, int h, int tick, int dx, int dy) {
    int anchor = tick & ~1;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            pixels[y*w+x] = y < h/2 ? scene(x+tick, y) :
                scene(x*400/w - dx*anchor, (y-h/2)*480/h - dy*anchor);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
}

static double seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static void run(int w, int h, int null_repeats, int dx, int dy, int ticks) {
    size_t bytes = (size_t)w*h*4;
    uint32_t *input = malloc(bytes), *out = malloc(bytes);
    assert(input && out);
    GLuint tex, fbo;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, w, h);
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
    struct framegen *fg = framegen_create(w, h, h/2);
    assert(fg);

    int midpoints = 0;
    double midpoint_ms = 0;
    int pace = getenv("PEEL_TEST_PACE") != NULL, missed = 0;
    double epoch = seconds();
    for (int tick = 0; tick < ticks; ++tick) {
        int real = !null_repeats || !(tick & 1);
        if (real) upload(input, w, h, tick, dx, dy);
        else {
            // Peel rotates scanout buffers. Poison the free destination so
            // the null-callback path cannot succeed by reusing stale pixels.
            glClearColor(1, 0, 1, 1);
            glClear(GL_COLOR_BUFFER_BIT);
        }
        glScissor(1, 1, 1, 1);
        glEnable(GL_SCISSOR_TEST);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        glFinish();
        double start = seconds();
        enum framegen_output kind = framegen_tick(fg, fbo, tick, real);
        glFinish();
        if (kind == FG_MIDPOINT) {
            midpoints++;
            if (tick > 2) midpoint_ms += (seconds() - start) * 1000;
        }
        assert(glIsEnabled(GL_SCISSOR_TEST));
        GLint binding;
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &binding); assert(!binding);
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &binding); assert(!binding);
        glDisable(GL_SCISSOR_TEST);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        assert(glGetError() == GL_NO_ERROR);
        if (kind != FG_HOLD) {
            glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, out);
            assert(!memcmp(input, out, bytes/2));  // every pixel of lower half
        }
        if (kind == FG_HOLD) {
            assert(tick == 1 && null_repeats);
        } else if (tick < 2 || (tick & 1)) {
            assert(kind == FG_REAL && !memcmp(input+w*h/2, out+w*h/2, bytes/2));
        } else {
            assert(kind == FG_MIDPOINT);
            if (w == 400) {
                // Light Zest: the pan must be reproduced exactly inside the
                // checked area. On its outermost ring (next to the screen
                // edge, where the motion search sees clamped samples) a few
                // pixels may differ by at most 8 levels per channel.
                int bad = 0, near = 0, fx = -1, fy = -1;
                for (int y = 8; y < h/2-8; ++y)
                    for (int x = 8; x < w-8; ++x) {
                        uint32_t got = out[(h/2+y)*w+x], want = scene(x-dx*(tick-1), y-dy*(tick-1));
                        if (got == want) continue;
                        int worst = 0;
                        for (int k = 0; k < 32; k += 8) {
                            int d = (int)((got >> k) & 255) - (int)((want >> k) & 255);
                            if (d < 0) d = -d;
                            if (d > worst) worst = d;
                        }
                        int ring = x == 8 || y == 8 || x == w-9 || y == h/2-9;
                        if (ring && worst <= 8) near++;
                        else if (!bad++) { fx = x; fy = y; }
                    }
                if (bad) printf("tick %d: %d wrong pixels, first at %d,%d (got %08x want %08x)\n",
                                tick, bad, fx, fy, out[(h/2+fy)*w+fx], scene(fx-dx*(tick-1), fy-dy*(tick-1)));
                if (near) printf("tick %d: %d edge pixels within 8 levels\n", tick, near);
                fflush(stdout);
                assert(!bad && near <= 4);
            }
        }
        if (pace) {
            double deadline = epoch + (tick+1)/60.0;
            if (seconds() > deadline) missed++;
            struct timespec until = {(time_t)deadline, (long)((deadline-(time_t)deadline)*1e9)};
            while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &until, NULL) == EINTR) {}
        }
    }
    assert(midpoints == (ticks-1)/2);
    printf("%dx%d %s, %d ticks, %d midpoints, mean warm midpoint %.2f ms\n",
           w, h, null_repeats ? "null repeats" : "fresh bottom", ticks, midpoints,
           midpoint_ms / (midpoints-1));
    if (pace) printf("  paced run %.2f ticks/s, %d missed 60 Hz deadlines\n",
                     ticks/(seconds()-epoch), missed);

    framegen_reset(fg);
    assert(framegen_tick(fg, fbo, 0, 0) == FG_HOLD);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    assert(framegen_tick(fg, fbo, 0, 1) == FG_REAL);
    glClearColor(1, 1, 1, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    assert(framegen_tick(fg, fbo, 2, 1) == FG_MIDPOINT);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, out);
    // Zest: a whole-screen change (scene cut / flash) gives a plain 50%
    // blend of the two real frames, not a repeat of the earlier one.
    for (int p = 0; p < w*h; ++p) {
        if (p < w*h/2) { assert(out[p] == 0xffffffffu); continue; }
        uint32_t c = out[p];
        for (int k = 0; k < 24; k += 8) {
            int v = (c >> k) & 255;
            assert(v >= 0x7f && v <= 0x80);
        }
        assert((c >> 24) == 0xff);
    }
    assert(framegen_tick(fg, fbo, 3, 0) == FG_REAL);
    assert(framegen_tick(fg, fbo, 10, 1) == FG_REAL); // discontinuity
    framegen_destroy(fg);
    assert(glGetError() == GL_NO_ERROR);
    glDeleteFramebuffers(1, &fbo);
    glDeleteTextures(1, &tex);
    free(out);
    free(input);
}

int main(void) {
    EGLDisplay dpy = eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA, NULL, NULL);
    assert(eglInitialize(dpy, NULL, NULL) && eglBindAPI(EGL_OPENGL_ES_API));
    EGLint attrs[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 1, EGL_NONE};
    EGLContext ctx = eglCreateContext(dpy, EGL_NO_CONFIG_KHR, EGL_NO_CONTEXT, attrs);
    assert(ctx != EGL_NO_CONTEXT && eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, ctx));
    printf("%s / %s\n", glGetString(GL_RENDERER), glGetString(GL_VERSION));
    run(400,480,0,2,0,122);
    run(400,480,1,-1,2,122);
    run(600,720,0,1,0,10);
    run(800,960,1,0,0,10);
    eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroyContext(dpy, ctx);
    eglTerminate(dpy);
    puts("PASS");
}
