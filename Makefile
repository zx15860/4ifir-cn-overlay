# 4ifir-cn-overlay Makefile

ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>/devkitpro")
endif

include $(DEVKITPRO)/libnx/switch_rules

#---------------------------------------------------------------------------------
TARGET		:=	4ifir-cn-overlay
BUILD		:=	build

#---------------------------------------------------------------------------------
ARCH	:=	-march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE

CFLAGS	:=	-g -Wall -O2 -ffunction-sections $(ARCH) $(DEFINES)
CFLAGS	+=	-Iinclude -Ilibtesla_src/include -D__SWITCH__

CXXFLAGS	:= $(CFLAGS) -fno-exceptions -std=gnu++20

ASFLAGS	:=	-g $(ARCH)
LDFLAGS	=	-specs=$(DEVKITPRO)/libnx/switch.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

LIBS	:=	-lnx -lfreetype -lglad -lEGL -lglapi -ldrm_nouveau -lpng -lz -lm

#---------------------------------------------------------------------------------
export PORTLIBS	:=	$(DEVKITPRO)/portlibs/switch
export PATH	:=	$(DEVKITPRO)/tools/bin:$(PORTLIBS)/bin:$(PATH)
export PKG_CONFIG_PATH := $(PORTLIBS)/lib/pkgconfig

LIBDIRS	:=	$(PORTLIBS) $(DEVKITPRO)/libnx $(DEVKITPRO)/libtesla

CFLAGS		+=	$(foreach dir,$(LIBDIRS),-I$(dir)/include)
CXXFLAGS	+=	$(foreach dir,$(LIBDIRS),-I$(dir)/include)
export LIBPATHS	:=	$(foreach dir,$(LIBDIRS),-L$(dir)/lib)

export APP_TITLE	:=	4IFIR-CN

#---------------------------------------------------------------------------------
# 项目源文件
SRCS := $(wildcard *.cpp) $(wildcard source/*.cpp)
OBJECTS := $(patsubst %.cpp,$(BUILD)/%.o,$(notdir $(SRCS)))

# libtesla 源文件
TESLA_SRCS := $(wildcard libtesla_src/libtesla/*.cpp)
TESLA_OBJECTS := $(patsubst %.cpp,$(BUILD)/tesla_%.o,$(notdir $(TESLA_SRCS)))

OBJECTS += $(TESLA_OBJECTS)

DEPS := $(OBJECTS:.o=.d)

.PHONY: all clean

all: $(BUILD)/$(TARGET).nro

$(BUILD)/%.o: %.cpp
	@mkdir -p $(BUILD)
	@echo "  CXX   $<"
	@$(CXX) -MMD -MP -c $< -o $@ $(CXXFLAGS)

$(BUILD)/%.o: source/%.cpp
	@mkdir -p $(BUILD)
	@echo "  CXX   $<"
	@$(CXX) -MMD -MP -c $< -o $@ $(CXXFLAGS)

$(BUILD)/tesla_%.o: libtesla_src/libtesla/%.cpp
	@mkdir -p $(BUILD)
	@echo "  CXX   $<"
	@$(CXX) -MMD -MP -c $< -o $@ $(CXXFLAGS) -Ilibtesla_src/include

$(BUILD)/$(TARGET).elf: $(OBJECTS)
	@mkdir -p $(BUILD)
	@echo "  LD    $@"
	@$(CXX) $(OBJECTS) -o $@ $(LDFLAGS) $(LIBPATHS) $(LIBS)

$(BUILD)/$(TARGET).nro: $(BUILD)/$(TARGET).elf
	@echo "  NRO   $@"
	@$(ELF2NRO) $< $@

clean:
	@rm -fr $(BUILD)

-include $(DEPS)
