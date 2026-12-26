ifeq ($(strip $(DEVKITPRO)),)
DEVKITPRO := /opt/devkitpro
endif
ifeq ($(strip $(DEVKITARM)),)
DEVKITARM := $(DEVKITPRO)/devkitA64
endif

LIBNX    := $(DEVKITPRO)/libnx
LIBTESLA := $(DEVKITPRO)/libtesla
PORTLIBS := $(DEVKITPRO)/portlibs/switch

PREFIX := aarch64-none-elf

CC    := $(DEVKITARM)/bin/$(PREFIX)-gcc
CXX   := $(DEVKITARM)/bin/$(PREFIX)-g++
AR    := $(DEVKITARM)/bin/$(PREFIX)-ar
STRIP := $(DEVKITARM)/bin/$(PREFIX)-strip

export DEVKITPRO DEVKITARM LIBNX LIBTESLA PORTLIBS
export CC CXX AR STRIP

TESLA_SRC := libtesla_src

INCLUDE := -I$(LIBNX)/include \
           -I$(LIBTESLA)/include \
           -I$(PORTLIBS)/include

CFLAGS  := -march=armv8-a+crc+crypto -mtune=cortex-a57 \
           -mtp=soft -fPIE -O2 -Wall \
           -D__SWITCH__ $(INCLUDE)

CXXFLAGS := $(CFLAGS) -fno-exceptions -std=c++20 \
            -DTESLA_INIT_IMPL \
            -DSTB_TRUETYPE_IMPLEMENTATION

LDFLAGS  := -march=armv8-a+crc+crypto -mtune=cortex-a57 \
            -mtp=soft -fPIE -specs=$(LIBNX)/switch.specs \
            -L$(LIBNX)/lib -L$(PORTLIBS)/lib

LIBS := -lnx -lfreetype -lpng -lz -lm -lstdc++ -lpthread

export INCLUDE CFLAGS CXXFLAGS LDFLAGS LIBS

TARGET := 4ifir-cn-overlay
BUILD  := build

SRCS := $(wildcard *.cpp) $(wildcard source/*.cpp) $(wildcard main/*.cpp)
OBJS := $(patsubst %.cpp,$(BUILD)/%.o,$(SRCS))

.PHONY: all clean info

all: $(BUILD)/$(TARGET).ovl

$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).nro: $(OBJS)
	@mkdir -p $(BUILD)
	$(CXX) $(LDFLAGS) $^ $(LIBS) -o $@

$(BUILD)/$(TARGET).ovl: $(BUILD)/$(TARGET).nro
	@cp $< $@

clean:
	@rm -rf $(BUILD)

info:
	@echo "CXX      = $(CXX)"
	@echo "SRCS     = $(SRCS)"
	@echo "CXXFLAGS = $(CXXFLAGS)"
