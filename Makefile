# MUIBasic5 - cross build with m68k-amigaos-gcc 16.x (AmigaPorts)
#
#   make                 build the IDE
#   make check           show which toolchain is used
#   make clean           remove the build directory
#
# Toolchain directory:  Windows C:/amiga-gcc, elsewhere /opt/amiga.
# Override per call:    make TOOLCHAIN=D:/tools/amiga-gcc
# Override for good:    put TOOLCHAIN := ... into local.mk (not in the repo)
#
# Write Windows paths with forward slashes and without spaces.

-include local.mk

ifeq ($(OS),Windows_NT)
  TOOLCHAIN ?= C:/amiga-gcc
  EXE       := .exe
else
  TOOLCHAIN ?= /opt/amiga
  EXE       :=
endif

CC      := $(TOOLCHAIN)/bin/m68k-amigaos-gcc$(EXE)

# CPU/FPU of the IDE itself, not of the programs it compiles.
CPU     ?= 68020
FPU     ?= soft-float
OPT     ?= -O2
MUISDK  ?=

# -mcrt must be the same for compiling and linking.
ARCH    := -mcrt=nix20 -m$(CPU) -m$(FPU)
CFLAGS  := $(ARCH) -std=gnu99 $(OPT) -Wall -Wno-pointer-sign -MMD -MP
CFLAGS  += -Icore/include -Iruntime/include -Iide/include
CFLAGS  += $(if $(MUISDK),-I$(MUISDK))
LDFLAGS := $(ARCH) -s -Wl,-u,___stkinit
LDLIBS  := -lamiga

BUILD   := build
TARGET  := $(BUILD)/MUIBasic5
SOURCES := $(wildcard core/src/*.c ide/src/*.c)
OBJECTS := $(addprefix $(BUILD)/,$(subst /,_,$(SOURCES:.c=.o)))

# cmd.exe and a Unix shell (MSYS2, Git Bash, WSL) need different commands.
# GNU make uses sh.exe when it finds one in PATH, otherwise cmd.exe.
ifeq ($(OS),Windows_NT)
  ifneq (,$(findstring sh,$(notdir $(SHELL))))
    UNIX_SHELL := $(shell echo $$0)
    ifeq ($(UNIX_SHELL),$$0)
      UNIX_SHELL :=
    endif
  endif
else
  UNIX_SHELL := yes
endif

ifneq (,$(UNIX_SHELL))
  MKBUILD = mkdir -p $(BUILD)
  RMBUILD = rm -rf $(BUILD)
else
  MKBUILD = if not exist $(BUILD) mkdir $(BUILD)
  RMBUILD = if exist $(BUILD) rmdir /s /q $(BUILD)
endif

.PHONY: all check clean
all: check-toolchain $(TARGET)

.PHONY: check-toolchain
check-toolchain:
ifeq (,$(wildcard $(CC)))
	$(error $(CC) not found. Set TOOLCHAIN to your amiga-gcc directory)
endif
ifeq (,$(strip $(SOURCES)))
	$(error No sources in core/src or ide/src yet)
endif

check:
	@echo Toolchain: $(TOOLCHAIN)
	@echo Shell commands: $(if $(UNIX_SHELL),Unix,cmd.exe)
	@$(CC) -dumpversion

$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

# One rule per source file; object names contain the directory.
define COMPILE
$(BUILD)/$(subst /,_,$(1:.c=.o)): $(1) | $(BUILD)
	$$(CC) $$(CFLAGS) -c -o $$@ $$<
endef
$(foreach s,$(SOURCES),$(eval $(call COMPILE,$(s))))

$(BUILD):
	$(MKBUILD)

clean:
	-$(RMBUILD)

-include $(OBJECTS:.o=.d)
