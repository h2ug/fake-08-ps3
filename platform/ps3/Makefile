#---------------------------------------------------------------------------------
# FAKE-08 for PS3 (PSL1GHT). With ~/ps3dev-env.sh sourced, from the repo root:
#   make -C platform/ps3        -> platform/ps3/FAKE08.self  (boot it in RPCS3)
#   make -C platform/ps3 pkg    -> platform/ps3/FAKE08.pkg   (install it on the PS3)
#---------------------------------------------------------------------------------
.SUFFIXES:
ifeq ($(strip $(PSL1GHT)),)
$(error "Please set PSL1GHT in your environment. export PSL1GHT=<path>")
endif

include $(PSL1GHT)/ppu_rules

TARGET		:=	FAKE08
BUILD		:=	build
# paths are relative to this folder, same layout as the other platforms
SOURCES		:=	../../source ../../libs/z8lua ../../libs/lodepng ../../libs/simpleini ../../libs/miniz \
				../SDL2Common/source source
INCLUDES	:=	../../include ../../libs/z8lua ../../libs/lodepng ../../libs/simpleini ../../libs/miniz

TITLE		:=	FAKE-08
APPID		:=	FAKE00008
CONTENTID	:=	UP0001-$(APPID)_00-0000000000000000
# extra files copied into the pkg: PIC1.PNG = XMB background (1920x1080), from pic1-source.png
# (4x pixel art -> 10x, centered on black)
PKGFILES	:=	$(CURDIR)/pkgfiles
# XMB icon (320x176), made from icon-source.png: 4x pixel art -> 2x, cropped, padded
ICON0		:=	$(CURDIR)/ICON0.PNG

APP_VERSION	?=	v0.0.2.20

#---------------------------------------------------------------------------------
# z8lua's .c files are C++ (fix32 numbers, C++ exceptions for Lua errors and
# coroutine yields), so every source file is compiled with g++.
# ps3compat.h works around C99 math functions missing from std:: in this libstdc++.
#---------------------------------------------------------------------------------
CFLAGS		=	-O2 -g -Wall -Wno-deprecated -mcpu=cell $(MACHDEP) $(INCLUDE) \
				-D__PS3__ -include $(TOPDIR)/source/ps3compat.h -DVER_STR=\"$(APP_VERSION)\" \
				-I$(PORTLIBS)/include -I$(PORTLIBS)/include/SDL2
CXXFLAGS	=	$(CFLAGS) $(CXXFLAGS_INIT) -std=gnu++17 -fno-rtti

LDFLAGS		=	$(MACHDEP) -Wl,-Map,$(notdir $@).map

LIBS		:=	-L$(PORTLIBS)/lib -lSDL2 -lgcm_sys -lrsx -lsysutil -lio -laudio -lrt -llv2 -lm

#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------

export OUTPUT	:=	$(CURDIR)/$(TARGET)
export TOPDIR	:=	$(CURDIR)
export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR	:=	$(CURDIR)/$(BUILD)
export BUILDDIR	:=	$(CURDIR)/$(BUILD)

CFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))

export LD		:=	$(CXX)
export OFILES	:=	ps3_globals_io.o $(CPPFILES:.cpp=.o) $(CFILES:.c=.o)

export INCLUDE	:=	$(foreach dir,$(INCLUDES), -I$(CURDIR)/$(dir)) \
					$(LIBPSL1GHT_INC) -I$(CURDIR)/$(BUILD)
export LIBPATHS	:=	$(LIBPSL1GHT_LIB)

.PHONY: $(BUILD) clean pkg

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@echo clean ...
	@rm -fr $(BUILD) $(OUTPUT).elf $(OUTPUT).self $(OUTPUT).fake.self $(OUTPUT).pkg $(OUTPUT).gnpdrm.pkg

pkg:	$(BUILD) $(OUTPUT).pkg

#---------------------------------------------------------------------------------
else

DEPENDS	:=	$(OFILES:.o=.d)

$(OUTPUT).self: $(OUTPUT).elf
$(OUTPUT).elf:	$(OFILES)

# compile C sources as C++
%.o: %.c
	$(VERB) echo $(notdir $<)
	$(VERB) $(CXX) $(DEPSOPT) -x c++ $(CXXFLAGS) -c $< -o $@ $(ERROR_FILTER)

#---------------------------------------------------------------------------------
# Static constructor order fix.
# GCC 13's libstdc++ constructs std::cin/cout/cerr (globals_io.o) at init priority 90,
# section .ctors.65445. PSL1GHT sets up its heap, syscall table and libc locks at
# priorities 103-105, so with the stock object the iostream setup runs first, calls
# into a libc that isn't wired up yet, and the process spins forever before main().
# Link a copy whose constructor is moved to priority 106 (.ctors.65429): after the
# PSL1GHT runtime, still before every ordinary static constructor. The copy defines
# the same symbols, so the original is never pulled out of libstdc++.a.
#---------------------------------------------------------------------------------
STDCXX_LIB	:=	$(shell $(CXX) -print-file-name=libstdc++.a)

ps3_globals_io.o: $(STDCXX_LIB)
	$(VERB) echo moving libstdc++ iostream init after the PSL1GHT runtime init
	$(VERB) $(AR) p $< globals_io.o > globals_io.orig.o
	$(VERB) $(OBJCOPY) --rename-section .ctors.65445=.ctors.65429 globals_io.orig.o $@
	$(VERB) rm -f globals_io.orig.o
	$(VERB) $(PREFIX)objdump -h $@ | grep -q '\.ctors\.65429' || \
		{ echo "libstdc++ globals_io.o has no .ctors.65445 any more: recheck the iostream init priority" >&2; rm -f $@; exit 1; }

-include $(DEPENDS)

endif
