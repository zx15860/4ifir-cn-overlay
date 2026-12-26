#4ifir-cn-overlay Makefile
#需要 devkitPro + devkitA64 + libtesla

# 路径设置
ifeq ($(strip $(DEVKITPRO)),)
DEVKITPRO := /opt/devkitpro
endif
ifeq ($(strip $(DEVKITARM)),)
DEVKITARM := $(DEVKITPRO)/devkitA64
endif

export LIBNX     := $(DEVKITPRO)/libnx
export LIBTESLA  := $(DEVKITPRO)/libtesla

# 工具链
export ARCH := aarch64
export CC   := $(DEVKITARM)/bin/$(ARCH)-elf-gcc
export CXX  := $(DEVKITARM)/bin/$(ARCH)-elf-g++
export AR   := $(DEVKITARM)/bin/$(ARCH)-elf-ar
export STRIP:= $(DEVKITARM)/bin/$(ARCH)-elf-strip

# 编译选项
export INCLUDE := -I$(LIBNX)/include -I$(LIBTESLA)/include
export CFLAGS  := -march=armv8-a+crc+crypto -mtune=cortex-a57 \
                  -mtp=soft -fPIE -O2 -Wall \
                  -D__SWITCH__ $(INCLUDE)
export CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions -std=c++17
export LDFLAGS  := -march=armv8-a+crc+crypto -mtune=cortex-a57 \
                   -mtp=soft -fPIE -specs=$(DEVKITPRO)/libnx/switch.specs \
                   -L$(LIBNX)/lib -L$(LIBTESLA)/lib

# 链接库（顺序很重要）
export LIBS := -ltesla -lnx -lfreetype -lpng -lz -lm -lstdc++ -lpthread

# 构建配置
目标 := 4ifir-cn-overlay
构建 := build
来源 := $(wildcard main/*.cpp)
对象 := $(patsubst %.cpp,$(构建)/%.o,$(来源))

.PHONY: all clean

all: $(构建)/$(目标).ovl

$(构建)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(构建)/$(目标).nro: $(对象)
	@mkdir -p $(构建)
	$(CXX) $(LDFLAGS) $^ $(LIBS) -o $@

# nro -> ovl（overlay 需要重定位段处理）
$(构建)/$(目标).ovl: $(构建)/$(目标).nro
	@cp $< $@

clean:
	@rm -rf $(构建)

# 调试：打印环境
info:
	@echo "DEVKITPRO  = $(DEVKITPRO)"
	@echo "DEVKITARM  = $(DEVKITARM)"
	@echo "LIBNX      = $(LIBNX)"
	@echo "LIBTESLA   = $(LIBTESLA)"
	@echo "CXX        = $(CXX)"
	@echo "来源文件   = $(来源)"
