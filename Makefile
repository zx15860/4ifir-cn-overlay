# 4ifir-cn-overlay Makefile

# 路径设置
ifeq ($(strip $(DEVKITPRO)),)
DEVKITPRO := /opt/devkitpro
endif
ifeq ($(strip $(DEVKITARM)),)
DEVKITARM := $(DEVKITPRO)/devkitA64
endif

LIBNX    := $(DEVKITPRO)/libnx
LIBTESLA := $(DEVKITPRO)/libtesla
PORTLIBS := $(DEVKITPRO)/portlibs/switch

# 工具链：devkitA64 的标准前缀是 aarch64-none-elf
PREFIX := aarch64-none-elf

CC    := $(DEVKITARM)/bin/$(PREFIX)-gcc
CXX   := $(DEVKITARM)/bin/$(PREFIX)-g++
AR    := $(DEVKITARM)/bin/$(PREFIX)-ar
STRIP := $(DEVKITARM)/bin/$(PREFIX)-strip

export DEVKITPRO DEVKITARM LIBNX LIBTESLA PORTLIBS
export CC CXX AR STRIP

# 编译选项
INCLUDE := -I$(LIBNX)/include -I$(LIBTESLA)/include -I$(PORTLIBS)/include
CFLAGS  := -march=armv8-a+crc+crypto -mtune=cortex-a57 \
           -mtp=soft -fPIE -O2 -Wall \
           -D__SWITCH__ $(INCLUDE)
CXXFLAGS := $(CFLAGS) -fno-exceptions -std=c++20
LDFLAGS  := -march=armv8-a+crc+crypto -mtune=cortex-a57 \
            -mtp=soft -fPIE -specs=$(LIBNX)/switch.specs \
            -L$(LIBNX)/lib -L$(PORTLIBS)/lib

LIBS := -lnx -lfreetype -lpng -lz -lm -lstdc++ -lpthread

export INCLUDE CFLAGS CXXFLAGS LDFLAGS LIBS

# 构建配置：源码在根目录的 main.cpp（不在 main/ 子目录）
TARGET := 4ifir-cn-overlay
BUILD  := build
SRCS  := $(wildcard *.cpp) $(wildcard source/*.cpp) $(wildcard main/*.cpp) $(wildcard libtesla_src/*.cpp)
OBJS   := $(patsubst %.cpp,$(BUILD)/%.o,$(SRCS))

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
	@echo "DEVKITARM = $(DEVKITARM)"
	@echo "PREFIX    = $(PREFIX)"
	@echo "CXX       = $(CXX)"
	@echo "SRCS      = $(SRCS)"
	@echo "OBJS      = $(OBJS)"
	@echo "--- bin 目录 ---"
	@ls $(DEVKITARM)/bin/ | grep -E "g\+\+|gcc" | head
	@echo "--- 根目录 cpp ---"
	@ls *.cpp 2>/dev/null || echo "根目录无 cpp"
