# MUIBasic5 - cross build with m68k-amigaos-gcc 16.x (AmigaPorts)
#
#   make                 build the IDE
#   make mb5             build the command line tool build/mb5
#   make cpu040          both for 68040 and 68060 with FPU: build/040/MUIBasic5'040, mb5'040
#   make editbench       build the editor test program build/editbench
#   make leak            build the memory test program build/leak
#   make test-host       unit tests of core/ with the compiler of the host
#   make locale          texts of the IDE again, after a change in ide/locale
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

# CPU=68040 makes one program for 68040 and 68060. gcc's -m68020-60 is made for both:
# no instruction that one of them only emulates (64 bit multiplication, fintrz).
# SUFFIX: of the file names. CHECK: the runtime whose look at the processor fits.
ifeq ($(CPU),68040)
  MACHINE := -m68020-60 -m$(FPU)
  SUFFIX  := '040
  CHECK   := 040fpu
else
  MACHINE := -m$(CPU) -m$(FPU)
  SUFFIX  :=
  CHECK   := 020$(if $(filter soft-float,$(FPU)),,fpu)
endif

# -mcrt must be the same for compiling and linking.
ARCH    := -mcrt=nix20 $(MACHINE)
CFLAGS  := $(ARCH) -std=gnu99 $(OPT) -Wall -Wno-pointer-sign -MMD -MP
CFLAGS  += -Icore/include -Iruntime/include -Iide/include
CFLAGS  += $(if $(MUISDK),-I$(MUISDK)) $(if $(SUFFIX),-DMB5_040)
LDFLAGS := $(ARCH) -s -Wl,-u,___stkinit
# The compiler links amiga.lib by itself, behind the C library. Never add
# -lamiga here: its sprintf() would win, and that one returns no length.
LDLIBS  := -lm

BUILD   := build
TARGET  := $(BUILD)/MUIBasic5$(SUFFIX)
TOOL    := $(BUILD)/mb5$(SUFFIX)
SOURCES := $(wildcard core/src/*.c ide/src/*.c)
FLEXCAT := $(TOOLCHAIN)/bin/flexcat$(EXE)
FLEXSD  ?= $(TOOLCHAIN)/tools/FlexCat-2.18-Windows/sd/CatComp_h.sd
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
  MKBUILDVAMOS = mkdir -p $(BUILD)/vamos
  MKCATALOGS = mkdir -p $(BUILD)/Catalogs/deutsch
  RMBUILD = rm -rf $(BUILD)
else
  MKBUILD = if not exist $(subst /,\,$(BUILD)) mkdir $(subst /,\,$(BUILD))
  MKBUILDVAMOS = if not exist $(BUILD)\vamos mkdir $(BUILD)\vamos
  MKCATALOGS = if not exist $(BUILD)\Catalogs\deutsch mkdir $(BUILD)\Catalogs\deutsch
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

# Needs FlexCat. The header is in the repository, so that only those who change
# texts need it; the catalogue is built into build/Catalogs.
.PHONY: locale
locale: | $(BUILD)
	$(FLEXCAT) ide/locale/MUIBasic5.cd ide/include/mb5_strings.h=$(FLEXSD)
	$(MKCATALOGS)
	$(FLEXCAT) ide/locale/MUIBasic5.cd ide/locale/deutsch.ct CATALOG $(BUILD)/Catalogs/deutsch/MUIBasic5.catalog

# Without FPU: own routines in place of mathieee*.library, see soft.c.
SOFT := $(if $(filter soft-float,$(FPU)),$(BUILD)/soft.o $(BUILD)/softd.o)
$(BUILD)/soft.o: runtime/amiga/soft.c | $(BUILD)
	$(CC) $(CFLAGS) -fno-builtin -c -o $@ $<
$(BUILD)/softd.o: runtime/amiga/softd.S | $(BUILD)
	$(CC) $(ARCH) -c -o $@ $<

# The first code looks at the processor, see runtime/amiga/cpu.c.
FIRST    = $(BUILD)/rt$(CHECK)_start.o $(BUILD)/rt$(CHECK)_cpu.o
LINKPROG = $(CC) $(LDFLAGS) -nostartfiles -o "$@" $(BUILD)/rt$(CHECK)_start.o $(NCRT0) $(filter-out %_start.o,$^) $(LDLIBS)
$(TARGET): $(FIRST) $(OBJECTS) $(SOFT)
	$(LINKPROG)

.PHONY: cpu040
cpu040:
	$(MAKE) CPU=68040 FPU=68881 BUILD=$(BUILD)/040 mb5 all

# One rule per source file; object names contain the directory.
define COMPILE
$(BUILD)/$(subst /,_,$(1:.c=.o)): $(1) | $(BUILD)
	$$(CC) $$(CFLAGS) -c -o $$@ $$<
endef
$(foreach s,$(SOURCES),$(eval $(call COMPILE,$(s))))

$(BUILD):
	$(MKBUILD)

# Command line tool, for the Amiga.
.PHONY: mb5
mb5: check-toolchain $(TOOL)
CLISOURCES := $(wildcard cli/src/*.c)
SYSSOURCES := runtime/amiga/sys.c runtime/amiga/screen.c runtime/amiga/shadow.c runtime/amiga/sound.c runtime/amiga/library.c runtime/amiga/say.c runtime/amiga/com.c runtime/amiga/message.c runtime/amiga/hook.c runtime/amiga/request.c runtime/amiga/gadget.c
HOSTSOURCE := runtime/src/mb5_host.c runtime/src/mb5_circle.c runtime/src/mb5_object.c runtime/src/mb5_area.c runtime/src/mb5_sound.c runtime/src/mb5_library.c runtime/src/mb5_say.c runtime/src/mb5_com.c runtime/src/mb5_port.c runtime/src/mb5_pc.c runtime/src/mb5_pcdraw.c runtime/src/mb5_play.c
CLIOBJECTS := $(addprefix $(BUILD)/,$(subst /,_,$(CLISOURCES:.c=.o) $(SYSSOURCES:.c=.o) $(HOSTSOURCE:.c=.o)))
$(TOOL): $(FIRST) $(SOFT) $(CLIOBJECTS) $(filter $(BUILD)/core_%,$(OBJECTS))
	$(LINKPROG)
$(foreach s,$(CLISOURCES) $(SYSSOURCES) $(HOSTSOURCE),$(eval $(call COMPILE,$(s))))

# Runtime of compiled programs, one file for every kind of processor. First
# comes the code that looks at the processor, then that of the C library.
RTSOURCES := runtime/amiga/main.c $(SYSSOURCES) $(HOSTSOURCE) \
             core/src/mb5_vm.c core/src/mb5_image.c core/src/mb5_num.c \
             core/src/mb5_using.c core/src/mb5_lex.c core/src/mb5_math.c
RTFLAGS   := -mcrt=nix20 -std=gnu99 $(OPT) -Wall -Wno-pointer-sign -MMD -MP \
             -Icore/include -Iruntime/include -DMB5_COMPILED
NCRT0      = $(shell $(CC) -mcrt=nix20 -print-file-name=ncrt0.o)
.PHONY: runtime
runtime: check-toolchain

# file, source, options
define RTCOMPILE
$(BUILD)/$(1): $(2) | $(BUILD)
	$$(CC) $(3) -c -o $$@ $$<
endef
# name, processor and FPU for cpu.c, options
define RUNTIME
runtime: $(BUILD)/mb5rt.$(1)
RTOBJECTS_$(1) := $(addprefix $(BUILD)/rt$(1)_,cpu.o enter.o arith.o $(if $(filter 0,$(3)),soft.o softd.o) $(subst /,_,$(RTSOURCES:.c=.o)))
$(BUILD)/mb5rt.$(1): $(BUILD)/rt$(1)_start.o $$(RTOBJECTS_$(1))
	$$(CC) -mcrt=nix20 $(4) -s -nostartfiles -Wl,-u,___stkinit -o $$@ $$< $$(NCRT0) $$(RTOBJECTS_$(1)) $$(LDLIBS)
endef
define RTALL
$(eval $(call RUNTIME,$(1),$(2),$(3),$(4)))
$(eval $(call RTCOMPILE,rt$(1)_start.o,runtime/amiga/start.s,-m68000))
$(eval $(call RTCOMPILE,rt$(1)_enter.o,runtime/amiga/enter.S,-m68000 -Icore/include))
$(eval $(call RTCOMPILE,rt$(1)_arith.o,runtime/amiga/arith.S,$(4) -DMB5_FPU=$(3)))
$(eval $(call RTCOMPILE,rt$(1)_soft.o,runtime/amiga/soft.c,$(RTFLAGS) -fno-builtin $(4)))
$(eval $(call RTCOMPILE,rt$(1)_softd.o,runtime/amiga/softd.S,$(4)))
$(eval $(call RTCOMPILE,rt$(1)_cpu.o,runtime/amiga/cpu.c,-mcrt=nix20 -m68000 --param=min-pagesize=0 -std=gnu99 -Os -Wall -Wno-pointer-sign -MMD -MP -DMB5_CPU=$(2) -DMB5_FPU=$(3)))
$(foreach s,$(RTSOURCES),$(eval $(call RTCOMPILE,rt$(1)_$(subst /,_,$(s:.c=.o)),$(s),$(RTFLAGS) $(4))))
endef
$(call RTALL,000,68000,0,-m68000 -msoft-float)
$(call RTALL,020,68020,0,-m68020 -msoft-float)
# No instructions that the 68040 and 68060 only emulate.
$(call RTALL,020fpu,68020,1,-m68020-60 -m68881)
$(call RTALL,040fpu,68040,1,-m68040 -m68881)
$(call RTALL,060fpu,68060,1,-m68060 -m68881)

# Test of the routines for DOUBLE without FPU; run it with tests/run/soft.sh.
# Runtime without windows for tests in vamos, see tests/run/events.py.
.PHONY: vamos-runtime
vamos-runtime: runtime $(BUILD)/vamos/mb5rt.000 $(BUILD)/vamos/mb5rt.020
$(BUILD)/vamos/mb5rt.%: runtime/amiga/main.c runtime/posix/screen.c runtime/posix/sound.c runtime/posix/request.c $(BUILD)/mb5rt.% | $(BUILD)/vamos
	$(CC) -mcrt=nix20 $(OPT) -s -nostartfiles -Wl,-u,___stkinit -m68$* -msoft-float \
	    -std=gnu99 -Wall -Wno-pointer-sign -Icore/include -Iruntime/include -DMB5_COMPILED -DMB5_VAMOS \
	    -o $@ $(BUILD)/rt$*_start.o $(NCRT0) $(filter-out %_main.o %_screen.o %_amiga_sound.o %_amiga_shadow.o %_amiga_request.o %_amiga_gadget.o,$(RTOBJECTS_$*)) \
	    runtime/amiga/main.c runtime/posix/screen.c runtime/posix/sound.c runtime/posix/request.c $(LDLIBS)
$(BUILD)/vamos:
	$(MKBUILDVAMOS)

.PHONY: soft-test
soft-test: runtime $(BUILD)/soft.68000 $(BUILD)/soft.68020
$(BUILD)/soft.68000: tests/core/soft.c $(BUILD)/rt000_soft.o $(BUILD)/rt000_softd.o
	$(CC) -mcrt=nix20 -m68000 -msoft-float -O1 -Wall -o $@ $^ $(LDLIBS)
$(BUILD)/soft.68020: tests/core/soft.c $(BUILD)/rt020_soft.o $(BUILD)/rt020_softd.o
	$(CC) -mcrt=nix20 -m68020 -msoft-float -O1 -Wall -o $@ $^ $(LDLIBS)

# Measures what MUI itself loses, as a comparison for the IDE.
.PHONY: leak
leak: check-toolchain | $(BUILD)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $(BUILD)/leak tests/ide/leak.c $(LDLIBS)

# Test program for the editor; uses only the editor class of the IDE.
.PHONY: editbench
editbench: check-toolchain $(BUILD)/editbench
$(BUILD)/editbench: $(BUILD)/tests_ide_editbench.o $(BUILD)/ide_src_mb5editor.o $(filter $(BUILD)/core_%,$(OBJECTS))
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)
$(eval $(call COMPILE,tests/ide/editbench.c))

# What the system does to the FPU, for tests/emu/interpreter.script.
.PHONY: fpcr
fpcr: check-toolchain $(BUILD)/fpcr
$(BUILD)/fpcr: $(BUILD)/tests_emu_fpcr.o $(BUILD)/runtime_amiga_sys.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)
$(eval $(call COMPILE,tests/emu/fpcr.c))

# Moves the mouse and presses keys, for tests/emu/events.script.
.PHONY: hand
hand: check-toolchain $(BUILD)/hand
$(BUILD)/hand: $(BUILD)/tests_emu_hand.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)
$(eval $(call COMPILE,tests/emu/hand.c))

# Needs a native compiler, so Linux, WSL or MSYS2 (Windows: wsl make test-host).
HOSTCC ?= cc
HOSTFLAGS := -std=c99 -D_POSIX_C_SOURCE=200112L -pedantic -Wall -Wextra -g -fsanitize=address,undefined -Icore/include -Iruntime/include
# The second directory is not in the repository: programs of the Extras disk.
TOKPAIRS := $(basename $(wildcard tests/amigabasic/original/*.tok local/test/tokpairs/*.tok))
.PHONY: test-host
test-host: | $(BUILD)
	$(HOSTCC) $(HOSTFLAGS) -o $(BUILD)/test_lex.host core/src/mb5_lex.c tests/core/test_lex.c
	$(BUILD)/test_lex.host
	$(HOSTCC) $(HOSTFLAGS) -o $(BUILD)/test_math.host core/src/mb5_math.c tests/core/test_math.c -lm
	$(BUILD)/test_math.host
	$(HOSTCC) $(HOSTFLAGS) -o $(BUILD)/test_circle.host runtime/src/mb5_circle.c tests/core/test_circle.c -lm
	$(BUILD)/test_circle.host tests/amigabasic/original/draw.out
	$(HOSTCC) $(HOSTFLAGS) -o $(BUILD)/test_object.host runtime/src/mb5_object.c tests/core/test_object.c
	$(BUILD)/test_object.host
	$(HOSTCC) $(HOSTFLAGS) -o $(BUILD)/test_area.host runtime/src/mb5_area.c tests/core/test_area.c -lm
	$(BUILD)/test_area.host
	$(HOSTCC) $(HOSTFLAGS) -o $(BUILD)/test_sound.host runtime/src/mb5_sound.c tests/core/test_sound.c -lm
	$(BUILD)/test_sound.host
	$(HOSTCC) $(HOSTFLAGS) -o $(BUILD)/test_play.host runtime/src/mb5_play.c tests/core/test_play.c -lm
	$(BUILD)/test_play.host
	$(HOSTCC) $(HOSTFLAGS) -o $(BUILD)/test_tok.host core/src/mb5_tok.c core/src/mb5_num.c tests/core/test_tok.c
	$(BUILD)/test_tok.host $(TOKPAIRS)
	$(BUILD)/test_tok.host -t tests/amigabasic $(notdir $(basename $(wildcard tests/amigabasic/original/*.tok)))
	$(HOSTCC) $(HOSTFLAGS) -o $(BUILD)/test_parse.host $(wildcard core/src/*.c) tests/core/test_parse.c -lm
	$(BUILD)/test_parse.host $(TOKPAIRS)
	$(HOSTCC) $(HOSTFLAGS) -o $(BUILD)/mb5.host $(CLISOURCES) $(HOSTSOURCE) $(wildcard runtime/posix/*.c core/src/*.c) -lm
	python3 tests/amigabasic/syntax.py compare tests/amigabasic/original/syntax.out
	python3 tests/run/compare.py $(BUILD)/mb5.host
	python3 tests/run/expected.py $(BUILD)/mb5.host
	python3 tests/qbasic/convert.py $(BUILD)/mb5.host
	python3 tests/core/direct.py $(BUILD)/mb5.host
	python3 tests/core/pre.py $(BUILD)/mb5.host
	python3 tests/core/events.py $(BUILD)/mb5.host
	python3 tests/core/debug.py $(BUILD)/mb5.host
	python3 tests/run/library.py $(BUILD)/mb5.host $(BUILD)
	python3 tests/run/machine.py $(BUILD)/mb5.host
	python3 tests/core/fd.py $(BUILD)/mb5.host
	python3 tools/make_module.py check
	python3 tests/ide/check_guide.py $(BUILD)/mb5.host
	$(HOSTCC) $(HOSTFLAGS) -o $(BUILD)/test_asm.host core/src/mb5_asm.c tests/core/test_asm.c
	$(BUILD)/test_asm.host tests/core/asm.txt
	$(HOSTCC) $(HOSTFLAGS) -o $(BUILD)/test_hunk.host core/src/mb5_asm.c core/src/mb5_hunk.c tests/core/test_hunk.c
	$(BUILD)/test_hunk.host tests/core/objects/first.o tests/core/objects/three.lib
	$(HOSTCC) $(HOSTFLAGS) -o $(BUILD)/test_gui.host core/src/mb5_gui.c core/src/mb5_lex.c tests/core/test_gui.c
	$(BUILD)/test_gui.host tests/emu/muigui/demo.mbgui
	python3 tests/core/gui.py $(BUILD)/mb5.host
	python3 tests/core/say.py $(BUILD)/mb5.host
	python3 tests/core/saysave.py $(BUILD)/mb5.host
	python3 tests/core/devices.py $(BUILD)/mb5.host
	$(HOSTCC) $(HOSTFLAGS) -Iide/include -o $(BUILD)/test_messages.host ide/src/messages.c tests/ide/test_messages.c
	$(BUILD)/test_messages.host
	python3 tests/ide/check_texts.py
	python3 tests/core/check_matrix.py

clean:
	-$(RMBUILD)

-include $(OBJECTS:.o=.d) $(BUILD)/tests_ide_editbench.d $(CLIOBJECTS:.o=.d) $(wildcard $(BUILD)/rt*.d)
