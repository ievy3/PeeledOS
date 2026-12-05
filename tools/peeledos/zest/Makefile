# PC check for Zest (run in this directory). VARIANT selects a directory such as light/ (shipped), original/ or new/.
# Needs an OpenGL ES 3.1 capable EGL (Mesa llvmpipe works) and GLES3 headers on the include path.
VARIANT ?= light
BUILD ?= build/$(VARIANT)
GLES_LIBS ?= -l:libGLESv2.so.2
EGL_LIBS ?= -l:libEGL.so.1
SHADERS := $(patsubst $(VARIANT)/%.comp,$(BUILD)/%.inc,$(wildcard $(VARIANT)/*.comp))

.PHONY: pc-check
pc-check: $(BUILD)/test-framegen
	"$(BUILD)/test-framegen"

$(BUILD)/%.inc: $(VARIANT)/%.comp
	@mkdir -p "$(@D)"
	python3 -c 'import json,pathlib,sys; print(json.dumps(pathlib.Path(sys.argv[1]).read_text()))' "$<" > "$@"

$(BUILD)/test-framegen: $(VARIANT)/test-framegen.c $(VARIANT)/framegen.c framegen.h $(SHADERS)
	$(CC) -std=c11 -O2 -Wall -Wextra -I. -I"$(BUILD)" $(CPPFLAGS) $(CFLAGS) $(VARIANT)/test-framegen.c $(VARIANT)/framegen.c -o "$@" $(LDFLAGS) $(GLES_LIBS) $(EGL_LIBS)
