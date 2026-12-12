PYTHON ?= python3
ZIG ?= zig
SDL3_PREFIX ?= /opt/homebrew/opt/sdl3
ARCHIVE ?=
GLES_DIR ?=
ROUNDS ?= 36
export ZIG_GLOBAL_CACHE_DIR := $(CURDIR)/build/zig-global
export ZIG_LOCAL_CACHE_DIR := $(CURDIR)/build/zig-local

PORT := build/Ports/Ghostline
CORE := $(PORT)/ghostline_libretro.so
LAUNCH := config.json ghostline_libretro.info icon.png launch.sh
FLAGS := -std=c99 -O3 -Idata -I. -Isrc -Itools
ARM := "$(ZIG)" cc -target aarch64-linux-gnu.2.28 -mcpu=cortex_a53 -fPIC -shared -g0 -s
COMMON := src/core.c src/assets.S sound.h data/assets.h $(wildcard src/*.h src/GLES2/*.h src/KHR/*.h) build/assets.bin
TEST := $(CC) $(FLAGS) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all
GL := -framework OpenGL -lm

.PHONY: all brick data mac mac-test test tests night-test graphics-test
all: brick

data: tools/prepare.py
	$(PYTHON) tools/prepare.py --archive "$(ARCHIVE)"

build/assets.bin: | data
	@test -s "$@"

# The linker needs an AArch64 dependency with the same SONAME as the
# system GLES driver. Only the game library goes in the port folder.
ifeq ($(strip $(GLES_DIR)),)
GLES_DIR := build/link-only
build/link-only/libGLESv2.so: tools/link_gles.py src/GLES2/gl2.h Makefile
	mkdir -p build/link-only
	$(PYTHON) tools/link_gles.py > build/link-only/gles.c
	$(ARM) -nostdlib -Wl,-soname,libGLESv2.so.2 build/link-only/gles.c -o "$@"
endif

brick: $(CORE)
	cp $(addprefix Ports/Ghostline/,$(LAUNCH)) $(PORT)/
	chmod +x $(PORT)/launch.sh

$(CORE): $(COMMON) $(GLES_DIR)/libGLESv2.so Makefile
	mkdir -p $(PORT)
	$(ARM) $(FLAGS) -ffp-contract=fast -fvisibility=hidden src/core.c src/assets.S \
	  -L"$(GLES_DIR)" -Wl,-z,defs -lGLESv2 -lm -o "$@"

mac: build/Ghostline
build/Ghostline: tools/mac.c tools/context.h $(COMMON) Makefile
	$(CC) $(FLAGS) -I"$(SDL3_PREFIX)/include" tools/mac.c src/assets.S \
	  -L"$(SDL3_PREFIX)/lib" -Wl,-rpath,"$(SDL3_PREFIX)/lib" -lSDL3 $(GL) -o "$@"

mac-test: mac
	SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy build/Ghostline --test

tests: test
test: build/check build/test_packfile
	build/test_packfile
	build/check $(ROUNDS)

build/test_packfile: tools/test_packfile.c src/packfile.h Makefile
	mkdir -p build
	$(TEST) $< -o "$@"

build/check build/night build/graphics_check: build/%: tools/%.c tools/check.c tools/context.h $(COMMON) Makefile
	$(TEST) $< src/assets.S $(GL) -o "$@"

night-test: build/night
	build/night

graphics-test: build/graphics_check
	ASAN_OPTIONS=quarantine_size_mb=16 build/graphics_check 20
	ASAN_OPTIONS=quarantine_size_mb=16 build/graphics_check 4 fallback context
	ASAN_OPTIONS=quarantine_size_mb=16 build/graphics_check night
