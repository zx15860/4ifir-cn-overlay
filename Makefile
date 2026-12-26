# 4ifir-cn-overlay Makefile

ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>/devkitpro")
endif

include $(DEVKITPRO)/libnx/switch_rules

#---------------------------------------------------------------------------------
TARGET		:=	4ifir-cn-overlay
BUILD		:=	build
SOURCES		:=	source
INCLUDES	:=	include

#---------------------------------------------------------------------------------
ARCH	:=	-march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE

CFLAGS	:=	-g -Wall -O2 -ffunction-sections $(ARCH) $(DEFINES)
CFLAGS	+=	$(INCLUDE) -D__SWITCH__

CXXFLAGS	:= $(CFLAGS) -fno-rtti -fno-exceptions -std=gnu++20

ASFLAGS	:=	-g $(ARCH)
LDFLAGS	=	-specs=$(DEVKITPRO)/libnx/switch.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

LIBS	:=	-lnx

#---------------------------------------------------------------------------------
export PORTLIBS	:=	$(DEVKITPRO)/portlibs/switch
export PATH	:=	$(DEVKITPRO)/tools/bin:$(PORTLIBS)/bin:$(PATH)
export PKG_CONFIG_PATH := $(PORTLIBS)/lib/pkgconfig

LIBDIRS	:=	$(PORTLIBS) $(DEVKITPRO)/libnx $(DEVKITPRO)/libtesla

#---------------------------------------------------------------------------------
export DEPSDIR	:=	$(CURDIR)/$(BUILD)

CFLAGS		+=	$(foreach dir,$(LIBDIRS),-I$(dir)/include)
CXXFLAGS	+=	$(foreach dir,$(LIBDIRS),-I$(dir)/include)
export CPPFLAGS	+=	$(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir))

export LIBPATHS	:=	$(foreach dir,$(LIBDIRS),-L$(dir)/lib)

export APP_TITLE	:=	4IFIR-CN

#---------------------------------------------------------------------------------
vpath %.cpp $(SOURCES)
vpath %.c  $(SOURCES)

OBJECTS := $(patsubst %.cpp,$(BUILD)/%.o,$(notdir $(wildcard $(SOURCES)/*.cpp)))
OBJECTS += $(patsubst %.c,$(BUILD)/%.o,$(notdir $(wildcard $(SOURCES)/*.c)))

DEPS := $(OBJECTS:.o=.d)

.PHONY: all clean

all: $(BUILD)/$(TARGET).nro

$(BUILD)/%.o: %.cpp
	@mkdir -p $(BUILD)
	@echo "  CXX   $<"
	@$(CXX) -MMD -MP -c $< -o $@ $(CXXFLAGS)

$(BUILD)/%.o: %.c
	@mkdir -p $(BUILD)
	@echo "  CC    $<"
	@$(CC) -MMD -MP -c $< -o $@ $(CFLAGS)

$(BUILD)/$(TARGET).elf: $(OBJECTS)
	@mkdir -p $(BUILD)
	@echo "  LD    $@"
	@$(CC) $(OBJECTS) -o $@ $(LDFLAGS) $(LIBPATHS) $(LIBS)

$(BUILD)/$(TARGET).nro: $(BUILD)/$(TARGET).elf
	@echo "  NRO   $@"
	@$(ELF2NRO) $< $@

clean:
	@echo clean ...
	@rm -fr $(BUILD)

-include $(DEPS)
