# 4ifir-cn-overlay Makefile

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
           -I$(TESLA_SRC)/include \
           -I$(TESLA_SRC)/libtesla/include \
           -I$(PORTLIBS)/include

CFLAGS  := -march=armv8-a+crc+crypto -mtune=cortex-a57 \
           -mtp=soft -fPIE -O2 -Wall \
           -D__SWITCH__ $(INCLUDE)

CXXFLAGS := $(CFLAGS) -fno-exceptions -std=c++20 \
            -DSTB_TRUETYPE_IMPLEMENTATION \
            -DSTB_IMAGE_IMPLEMENTATION \
            -DSTB_IMAGE_WRITE_IMPLEMENTATION

LDFLAGS  := -march=armv8-a+crc+crypto -mtune=cortex-a57 \
            -mtp=soft -fPIE -specs=$(LIBNX)/switch.specs \
            -L$(LIBNX)/lib -L$(PORTLIBS)/lib

LIBS := -lnx -lfreetype -lpng -lz -lm -lstdc++ -lpthread

export INCLUDE CFLAGS CXXFLAGS LDFLAGS LIBS

TARGET := 4ifir-cn-overlay
BUILD  := build

# 项目自身源码
MY_SRCS := $(wildcard *.cpp) $(wildcard source/*.cpp) $(wildcard main/*.cpp)

# libtesla 实现源码（排除 example 和 .git）
TESLA_SRCS := $(shell find $(TESLA_SRC) -name '*.cpp' -not -path '*/.git/*' \
               -not -path '*/example/*' -not -path '*/examples/*' 2>/dev/null)

SRCS := $(MY_SRCS) $(TESLA_SRCS)
OBJS := $(patsubst %.cpp,$(BUILD)/%.o,$(SRCS))

.PHONY: all clean info

all: $(BUILD)/$(TARGET).nro

$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).nro: $(OBJS)
	@mkdir -p $(BUILD)
	$(CXX) $(LDFLAGS) $^ $(LIBS) -o $@

clean:
	@rm -rf $(BUILD)

info:
	@echo "DEVKITPRO = $(DEVKITPRO)"
	@echo "CXX       = $(CXX)"
	@echo "--- 项目源码 ---"
	@echo $(MY_SRCS)
	@echo "--- libtesla 源码 ---"
	@echo $(TESLA_SRCS)
