#include "framegen.h"
#include <GLES3/gl31.h>
#include <stdio.h>
#include <stdlib.h>

static const char *shader_source =
#include "midpoint.inc"
;

struct surface { GLuint texture, fbo; };
enum { NATIVE_W = 400, NATIVE_H = 240 };
struct framegen {
    int width, height, top_height;
    GLuint program;
    struct surface real, sample[2], middle;
    long anchor;
    int newest, pending;
};

static GLuint compile_program(void) {
    GLuint shader = glCreateShader(GL_COMPUTE_SHADER);
    glShaderSource(shader, 1, &shader_source, NULL);
    glCompileShader(shader);
    GLint ok;
    char log[1024];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        glGetShaderInfoLog(shader, sizeof log, NULL, log);
        fprintf(stderr, "framegen shader: %s\n", log);
        glDeleteShader(shader);
        return 0;
    }
    GLuint program = glCreateProgram();
    glAttachShader(program, shader);
    glLinkProgram(program);
    glDeleteShader(shader);
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        glGetProgramInfoLog(program, sizeof log, NULL, log);
        fprintf(stderr, "framegen link: %s\n", log);
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

static int make_surface(struct surface *s, int width, int height) {
    glGenTextures(1, &s->texture);
    glBindTexture(GL_TEXTURE_2D, s->texture);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, width, height);
    glGenFramebuffers(1, &s->fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, s->fbo);
    glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, s->texture, 0);
    return glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
}

static void free_surface(struct surface *s) {
    glDeleteFramebuffers(1, &s->fbo);
    glDeleteTextures(1, &s->texture);
}

void framegen_destroy(struct framegen *fg) {
    if (!fg) return;
    free_surface(&fg->real);
    free_surface(&fg->middle);
    free_surface(&fg->sample[0]);
    free_surface(&fg->sample[1]);
    glDeleteProgram(fg->program);
    free(fg);
}

void framegen_reset(struct framegen *fg) {
    if (!fg) return;
    fg->anchor = -1;
    fg->pending = 0;
}

struct framegen *framegen_create(int width, int height, int top_height) {
    if (width <= 0 || top_height <= 0 || top_height >= height) return NULL;
    struct framegen *fg = calloc(1, sizeof *fg);
    if (!fg) return NULL;
    fg->width = width;
    fg->height = height;
    fg->top_height = top_height;
    framegen_reset(fg);

    GLint texture, draw;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw);
    fg->program = compile_program();
    int ok = fg->program && make_surface(&fg->real, width, height)
             && make_surface(&fg->middle, NATIVE_W, NATIVE_H)
             && make_surface(&fg->sample[0], NATIVE_W, NATIVE_H)
             && make_surface(&fg->sample[1], NATIVE_W, NATIVE_H);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, draw);
    if (!ok) {
        framegen_destroy(fg);
        return NULL;
    }
    return fg;
}

// The core caches GL state between retro_run calls. Restore each image
// binding including its access mode and subresource before returning.
static void interpolate(struct framegen *fg) {
    static const GLenum props[] = {
        GL_IMAGE_BINDING_NAME, GL_IMAGE_BINDING_LEVEL, GL_IMAGE_BINDING_LAYERED,
        GL_IMAGE_BINDING_LAYER, GL_IMAGE_BINDING_ACCESS, GL_IMAGE_BINDING_FORMAT
    };
    GLint saved[3][6], program;
    glGetIntegerv(GL_CURRENT_PROGRAM, &program);
    for (int unit = 0; unit < 3; ++unit)
        for (int p = 0; p < 6; ++p)
            glGetIntegeri_v(props[p], unit, &saved[unit][p]);

    glUseProgram(fg->program);
    glBindImageTexture(0, fg->sample[1-fg->newest].texture, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA8);
    glBindImageTexture(1, fg->sample[fg->newest].texture, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA8);
    glBindImageTexture(2, fg->middle.texture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
    glDispatchCompute(NATIVE_W / 8, NATIVE_H / 8, 1);
    glMemoryBarrier(GL_FRAMEBUFFER_BARRIER_BIT);
    for (int unit = 0; unit < 3; ++unit) {
        const GLint *v = saved[unit];
        glBindImageTexture(unit, v[0], v[1], v[2], v[3], v[4], v[5]);
    }
    glUseProgram(program);
}

static void blit(GLuint from, int width, int y0, int y1,
                 GLuint to, int out_width, int out_y0, int out_y1, GLenum filter) {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, from);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, to);
    glBlitFramebuffer(0, y0, width, y1, 0, out_y0, out_width, out_y1,
                      GL_COLOR_BUFFER_BIT, filter);
}

enum framegen_output framegen_tick(struct framegen *fg, unsigned destination,
                                   long tick, int have_frame) {
    if (!fg) return have_frame ? FG_REAL : FG_HOLD;
    if (fg->anchor >= 0 && (tick <= fg->anchor || tick - fg->anchor > 2))
        framegen_reset(fg);
    int second_tick = fg->anchor >= 0 && tick == fg->anchor + 1;
    if (!have_frame && !(second_tick && fg->pending)) return FG_HOLD;

    GLint read, draw;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw);
    GLboolean scissor = glIsEnabled(GL_SCISSOR_TEST);
    glDisable(GL_SCISSOR_TEST);
    int w = fg->width, h = fg->height, top = h - fg->top_height;
    enum framegen_output output = FG_REAL;
    if (second_tick) {
        // A null callback repeats both panels. A real callback can contain
        // new bottom pixels even in a game with a 30 Hz top panel.
        int y = have_frame ? top : 0;
        blit(fg->real.fbo, w, y, h, destination, w, y, h, GL_NEAREST);
        fg->pending = 0;
    } else {
        fg->newest ^= 1;
        blit(destination, w, 0, h, fg->real.fbo, w, 0, h, GL_NEAREST);
        blit(destination, w, top, h, fg->sample[fg->newest].fbo,
             NATIVE_W, 0, NATIVE_H, GL_LINEAR);
        if (fg->anchor >= 0) {
            interpolate(fg);
            blit(fg->middle.fbo, NATIVE_W, 0, NATIVE_H, destination,
                 w, top, h, GL_LINEAR);
            fg->pending = 1;
            output = FG_MIDPOINT;
        }
        fg->anchor = tick;
    }
    if (scissor) glEnable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, read);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, draw);
    return output;
}
