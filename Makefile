# 4ifir-cn-overlay Makefile
# 需要 devkitPro + devkitA64 + libtesla(header-only)

# 路径设置（先赋值，再 export）
ifeq ($(strip $(DEVKITPRO)),)
DEVKITPRO := /opt/devkitpro
endif
ifeq ($(strip $(DEVKITARM)),)
DEVKITARM := $(DEVKITPRO)/devkitA64
endif

LIBNX    := $(DEVKITPRO)/libnx
LIBTESLA := $(DEVKITPRO)/libtesla
PORTLIBS := $(DEVKITPRO)/portlibs/switch

# 工具链（用完整路径）
CC    := $(DEVKITARM)/bin/aarch64-elf-gcc
CXX   := $(DEVKITARM)/bin/aarch64-elf-g++
AR    := $(DEVKITARM)/bin/aarch64-elf-ar
STRIP := $(DEVKITARM)/bin/aarch64-elf-strip

export DEVKITPRO DEVKITARM LIBNX LIBTESLA PORTLIBS
export CC CXX AR STRIP

# 编译选项
INCLUDE := -I$(LIBNX)/include -I$(LIBTESLA)/include -I$(PORTLIBS)/include
CFLAGS  := -march=armv8-a+crc+crypto -mtune=cortex-a57 \
           -mtp=soft -fPIE -O2 -Wall \
           -D__SWITCH__ $(INCLUDE)
CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions -std=c++17
LDFLAGS  := -march=armv8-a+crc+crypto -mtune=cortex-a57 \
            -mtp=soft -fPIE -specs=$(LIBNX)/switch.specs \
            -L$(LIBNX)/lib -L$(PORTLIBS)/lib

# 链接库（libtesla 是 header-only，不链接 -ltesla）
LIBS := -lnx -lfreetype -lpng -lz -lm -lstdc++ -lpthread

export INCLUDE CFLAGS CXXFLAGS LDFLAGS LIBS

# 构建配置
TARGET := 4ifir-cn-overlay
BUILD  := build
SRCS   := $(wildcard main/*.cpp)
OBJS   := $(patsubst %.cpp,$(BUILD)/%.o,$(SRCS))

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
	@echo "DEVKITPRO = $(DEVKITPRO)"
	@echo "DEVKITARM = $(DEVKITARM)"
	@echo "CXX       = $(CXX)"
	@echo "LIBNX     = $(LIBNX)"
	@echo "LIBTESLA  = $(LIBTESLA)"
	@echo "SRCS      = $(SRCS)"
	@echo "--- 检查编译器是否存在 ---"
	@ls -la $(DEVKITARM)/bin/ | head -20
