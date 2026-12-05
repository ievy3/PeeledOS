#include "framegen.h"
#include <GLES3/gl31.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Zest: motion-compensated midpoint frames for the top screen.
// Original implementation written for Peel. The idea of generating
// in-between frames on the GPU was inspired by Lossless Scaling's frame
// generation; no code or shaders from it (or from lsfg) are used.
static const char *search_source =
#include "zest-search.inc"
;
static const char *smooth_source =
#include "zest-smooth.inc"
;
static const char *render_source =
#include "zest-render.inc"
;
static const char *lum_source =
#include "zest-lum.inc"
;
static const char *cut_source =
#include "zest-cut.inc"
;
#ifdef FRAMEGEN_TEST_DEFINES
const char *framegen_test_defines = "";     // set by the PC test harness
#else
static const char *const framegen_test_defines = "";
#endif

struct surface { GLuint texture, fbo; };
enum { NATIVE_W = 400, NATIVE_H = 240, TILE = 8,
       FIELD_W = NATIVE_W / TILE, FIELD_H = NATIVE_H / TILE,
       SAMPLE_LEVELS = 1 };
struct framegen {
    int width, height, top_height;
    GLuint search, smooth, render, lum, cut_program;
    GLint have_previous, search_previous;
    struct surface real, sample[2], middle;
    GLuint field1, field2[2], luma[2][3], cut;
    long anchor;
    int newest, pending, field, field_valid;
};

static GLuint compile_program(const char *source) {
    // Each source starts with its "#version" line; test defines go after it.
    const char *body = strchr(source, '\n') + 1;
    const char *parts[] = {"#version 310 es\n", framegen_test_defines, body};
    GLuint shader = glCreateShader(GL_COMPUTE_SHADER);
    glShaderSource(shader, 3, parts, NULL);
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

static GLuint make_texture(int width, int height, int levels, GLenum min_filter) {
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexStorage2D(GL_TEXTURE_2D, levels, GL_RGBA8, width, height);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min_filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,
                    min_filter == GL_NEAREST ? GL_NEAREST : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return texture;
}

static int make_surface(struct surface *s, int width, int height, int levels) {
    s->texture = make_texture(width, height, levels,
                              levels > 1 ? GL_LINEAR_MIPMAP_NEAREST : GL_LINEAR);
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
    glDeleteTextures(1, &fg->field1);
    glDeleteTextures(2, fg->field2);
    glDeleteProgram(fg->search);
    glDeleteProgram(fg->smooth);
    glDeleteProgram(fg->render);
    glDeleteProgram(fg->lum);
    glDeleteProgram(fg->cut_program);
    glDeleteTextures(6, &fg->luma[0][0]);
    glDeleteTextures(1, &fg->cut);
    free(fg);
}

void framegen_reset(struct framegen *fg) {
    if (!fg) return;
    fg->anchor = -1;
    fg->pending = 0;
    fg->field_valid = 0;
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
    fg->search = compile_program(search_source);
    fg->smooth = compile_program(smooth_source);
    fg->render = compile_program(render_source);
    fg->lum = compile_program(lum_source);
    fg->cut_program = compile_program(cut_source);
    int ok = fg->search && fg->smooth && fg->render && fg->lum && fg->cut_program
             && make_surface(&fg->real, width, height, 1)
             && make_surface(&fg->middle, NATIVE_W, NATIVE_H, 1)
             && make_surface(&fg->sample[0], NATIVE_W, NATIVE_H, SAMPLE_LEVELS)
             && make_surface(&fg->sample[1], NATIVE_W, NATIVE_H, SAMPLE_LEVELS);
    if (ok) {
        fg->have_previous = glGetUniformLocation(fg->smooth, "have_previous");
        fg->search_previous = glGetUniformLocation(fg->search, "have_previous");
        fg->field1 = make_texture(FIELD_W, FIELD_H, 1, GL_NEAREST);
        for (int i = 0; i < 2; ++i)
            fg->field2[i] = make_texture(FIELD_W, FIELD_H, 1, GL_LINEAR);
        fg->cut = make_texture(1, 1, 1, GL_NEAREST);
        for (int i = 0; i < 2; ++i)
            for (int l = 0; l < 3; ++l) {
                glGenTextures(1, &fg->luma[i][l]);
                glBindTexture(GL_TEXTURE_2D, fg->luma[i][l]);
                glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA16F, NATIVE_W >> l, NATIVE_H >> l);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            }
    }
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, draw);
    if (!ok) {
        framegen_destroy(fg);
        return NULL;
    }
    return fg;
}

// The core caches GL state between retro_run calls. Everything touched
// here (program, image unit 0, texture units 0-3 and their samplers) is
// put back before returning.
enum { UNITS = 10, IMAGES = 3 };
struct saved_state {
    GLint program, active, texture[UNITS], sampler[UNITS], image[IMAGES][6];
};
static const GLenum image_props[] = {
    GL_IMAGE_BINDING_NAME, GL_IMAGE_BINDING_LEVEL, GL_IMAGE_BINDING_LAYERED,
    GL_IMAGE_BINDING_LAYER, GL_IMAGE_BINDING_ACCESS, GL_IMAGE_BINDING_FORMAT
};

static void save_state(struct saved_state *s) {
    glGetIntegerv(GL_CURRENT_PROGRAM, &s->program);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &s->active);
    for (int unit = 0; unit < UNITS; ++unit) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &s->texture[unit]);
        glGetIntegerv(GL_SAMPLER_BINDING, &s->sampler[unit]);
        glBindSampler(unit, 0);
    }
    for (int u = 0; u < IMAGES; ++u)
        for (int p = 0; p < 6; ++p)
            glGetIntegeri_v(image_props[p], u, &s->image[u][p]);
}

static void restore_state(const struct saved_state *s) {
    for (int unit = 0; unit < UNITS; ++unit) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, s->texture[unit]);
        glBindSampler(unit, s->sampler[unit]);
    }
    glActiveTexture(s->active);
    for (int u = 0; u < IMAGES; ++u) {
        const GLint *v = s->image[u];
        glBindImageTexture(u, v[0], v[1], v[2], v[3], v[4], v[5]);
    }
    glUseProgram(s->program);
}

static void bind(int unit, GLuint texture) {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, texture);
}

static void interpolate(struct framegen *fg) {
    int now = fg->field ^ 1;
    bind(0, fg->sample[1-fg->newest].texture);
    bind(1, fg->sample[fg->newest].texture);
    bind(3, fg->field2[fg->field]);
    for (int l = 0; l < 3; ++l) {
        bind(4 + l, fg->luma[1-fg->newest][l]);
        bind(7 + l, fg->luma[fg->newest][l]);
    }

    // 1. Coarse-to-fine search, one workgroup per 8x8 tile.
    glUseProgram(fg->search);
    glUniform1i(fg->search_previous, fg->field_valid);
    glBindImageTexture(0, fg->field1, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    glDispatchCompute(FIELD_W / 2, FIELD_H / 2, 1);   // one workgroup per 2x2 tiles, 16 lanes per tile
    glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT);

    // 2. Make the field consistent in space and time (one lane per tile).
    bind(2, fg->field1);
    glUseProgram(fg->smooth);
    glUniform1i(fg->have_previous, fg->field_valid);
    glBindImageTexture(0, fg->field2[now], 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    glDispatchCompute((FIELD_W + 7) / 8, (FIELD_H + 7) / 8, 1);
    glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT | GL_TEXTURE_UPDATE_BARRIER_BIT
                    | GL_FRAMEBUFFER_BARRIER_BIT);
    bind(2, fg->field2[now]);
    glUseProgram(fg->cut_program);     // share of unmatched tiles
    glBindImageTexture(0, fg->cut, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    glDispatchCompute(1, 1, 1);
    glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT);
    bind(5, fg->cut);

    // 3. Warp both frames to the midpoint.
    glUseProgram(fg->render);
    glBindImageTexture(0, fg->middle.texture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
    glDispatchCompute(NATIVE_W / 8, NATIVE_H / 8, 1);
    glMemoryBarrier(GL_FRAMEBUFFER_BARRIER_BIT);
    fg->field = now;
    fg->field_valid = 1;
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
        struct saved_state saved;
        save_state(&saved);
        bind(1, fg->sample[fg->newest].texture);
        glUseProgram(fg->lum);             // luminance pyramid for the search
        for (int l = 0; l < 3; ++l)
            glBindImageTexture(l, fg->luma[fg->newest][l], 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);
        glDispatchCompute((NATIVE_W / 4 + 7) / 8, (NATIVE_H / 4 + 7) / 8, 1);
        glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT);
        if (fg->anchor >= 0) interpolate(fg);
        restore_state(&saved);
        if (fg->anchor >= 0) {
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
