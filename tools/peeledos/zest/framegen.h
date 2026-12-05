#ifndef PEEL_FRAMEGEN_H
#define PEEL_FRAMEGEN_H

struct framegen;
// All operations run on Peel's render thread with its GLES context current.
struct framegen *framegen_create(int width, int height, int top_height);
void framegen_destroy(struct framegen *fg);
void framegen_reset(struct framegen *fg);
enum framegen_output { FG_HOLD, FG_REAL, FG_MIDPOINT };
enum framegen_output framegen_tick(struct framegen *fg, unsigned destination,
                                   long tick, int have_frame);
#endif
