# Luckfox Pico | GNU Make 4.2+ | make -f Makefile.arm (or rename to Makefile)
# Defaults: all available CPU threads, -O2, ccache if installed.
# Overrides: -j2, OPT=-Os, OPT="-Og -g3", CCACHE=, or SRC="main.c lcd.c".

.DEFAULT_GOAL := all
.DELETE_ON_ERROR:
MAKEFLAGS += -r
ifneq ($(filter clean,$(MAKECMDGOALS)),)
.NOTPARALLEL:
else ifeq ($(MAKELEVEL),0)
ifeq ($(filter -j% --jobs% --jobserver%,$(MAKEFLAGS)),)
MAKEFLAGS += -j$(shell nproc 2>/dev/null || echo 1)
endif
endif

SDK ?= /home/amir/Desktop/luckfox/luckfox-pico
TOOLCHAIN := arm-rockchip830-linux-uclibcgnueabihf
CROSS_COMPILE ?= $(SDK)/tools/linux/toolchain/$(TOOLCHAIN)/bin/$(TOOLCHAIN)-
CC   := $(CROSS_COMPILE)gcc
SIZE := $(CROSS_COMPILE)size
CCACHE ?= $(shell command -v ccache 2>/dev/null)
CACHE := $(strip $(CCACHE))

TARGET := app
BUILD  := build/arm
RULES  := $(firstword $(MAKEFILE_LIST))

# Scan the project root and src/ only. Keep host/ and tests/ outside src/.
TREE := $(if $(wildcard src/),$(shell find src -type f -name '*.c'))
SRC  := $(sort $(wildcard *.c) $(TREE))
OBJ  := $(SRC:%.c=$(BUILD)/%.o)
DEP  := $(OBJ:.o=.d)
DIRS := $(sort $(BUILD)/ $(dir $(OBJ)))

OPT ?= -O2
CPPFLAGS += -I. -Iinclude -Isrc
CFLAGS   += -std=c11 $(OPT) -Wall -Wextra -Wshadow \
            -Werror=return-type -Werror=implicit-function-declaration

.PHONY: all build size clean check FORCE
all build: $(TARGET)

# Link the current object list, never stale objects left by removed sources.
$(TARGET): $(OBJ) $(BUILD)/.link
	"$(CC)" $(LDFLAGS) $(OBJ) -o "$@" $(LDLIBS)

$(DIRS):
	@mkdir -p "$@"

$(OBJ): $(BUILD)/%.o: %.c $(RULES) $(BUILD)/.config | $(DIRS)
	$(CACHE) "$(CC)" $(CPPFLAGS) $(CFLAGS) -MMD -MP -c "$<" -o "$@"

# Refresh a reintroduced source or an object whose dependency file was lost.
OLD_LINK := $(file <$(BUILD)/.link)
ADDED    := $(filter-out $(filter $(BUILD)/%.o,$(OLD_LINK)),$(OBJ))
MISSING  := $(filter-out $(wildcard $(DEP)),$(DEP))
REFRESH  := $(sort $(ADDED) $(MISSING:.d=.o))
ifneq ($(REFRESH),)
$(REFRESH): FORCE
endif
-include $(DEP)

# Check the compiler once before any build, even with parallel jobs.
check:
	@test -n "$(strip $(CROSS_COMPILE))" || { echo "CROSS_COMPILE must not be empty" >&2; exit 1; }; \
	test -n "$(strip $(SRC))" || { echo "No C sources found in . or src/" >&2; exit 1; }; \
	machine=$$("$(CC)" -dumpmachine) || exit 1; \
	case "$$machine" in arm*-linux-*) ;; \
	    *) echo "Expected an ARM Linux compiler, got $$machine" >&2; exit 1 ;; \
	esac

# Separate signatures so source-list and linker changes only require relinking.
COMPILE_KEY := $(CC) | $(CPPFLAGS) | $(CFLAGS)
LINK_KEY    := $(CC) | $(LDFLAGS) | $(OBJ) | $(LDLIBS)
ifneq ($(file <$(BUILD)/.config),$(COMPILE_KEY))
$(BUILD)/.config: FORCE
endif
ifneq ($(OLD_LINK),$(LINK_KEY))
$(BUILD)/.link: FORCE
endif
$(BUILD)/.config: KEY := $(COMPILE_KEY)
$(BUILD)/.link:   KEY := $(LINK_KEY)
$(BUILD)/.config $(BUILD)/.link: | check $(BUILD)/
	@printf '%s\n' '$(subst ','"'"',$(KEY))' > "$@"
FORCE:

size: $(TARGET)
	"$(SIZE)" "$<"

clean:
	$(RM) "$(TARGET)" $(BUILD)/.config $(BUILD)/.link $(BUILD)/.config.tmp
	@if test -d "$(BUILD)"; then find "$(BUILD)" -type f \( -name '*.o' -o -name '*.d' \) -delete; fi