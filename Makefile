#---------------------------------------------------------------------------------
# Switch 开发环境路径配置
#---------------------------------------------------------------------------------
ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>/devkitpro")
endif

include $(DEVKITPRO)/libnx/switch_rules

#---------------------------------------------------------------------------------
# 目标与源文件配置
#---------------------------------------------------------------------------------
# 最终生成的 Overlay 插件名称
TARGET      := 4ifir-cn.ovl

# 构建输出目录
BUILD       := build

# 自动获取当前目录及子目录下的所有 cpp 和 c 文件
CPPFILES    := $(shell find . -name '*.cpp')
CFILES      := $(shell find . -name '*.c')

#---------------------------------------------------------------------------------
# 编译与链接选项
#---------------------------------------------------------------------------------
# 架构设置 (Switch 为 ARMv8)
ARCH        := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE

# C++ 编译选项
CXXFLAGS    := $(ARCH) -O2 -Wall -Wno-unused-variable -Wno-unused-function -fno-exceptions -fno-rtti -std=c++20
# C 编译选项
CFLAGS      := $(ARCH) -O2 -Wall -Wno-unused-variable -Wno-unused-function -std=gnu17

# 头文件包含路径
INCLUDES    := -I. -I$(PORTLIBS)/include -I$(LIBNX)/include

# 链接选项
LDFLAGS     := $(ARCH) -specs=$(DEVKITPRO)/libnx/switch.specs -g

# 依赖库
LIBS        := -ltesla -lnx -lfreetype -lpng -lbz2 -lz -lm

#---------------------------------------------------------------------------------
# 构建规则
#---------------------------------------------------------------------------------
# 将源文件路径映射到 build 目录下的 .o 文件
OBJS        := $(patsubst %.cpp,$(BUILD)/%.o,$(CPPFILES)) $(patsubst %.c,$(BUILD)/%.o,$(CFILES))

.PHONY: all clean

all: $(TARGET)

# 链接生成最终的 .ovl 文件
$(TARGET): $(OBJS)
	@echo "LINK $@"
	@$(CXX) $(LDFLAGS) $^ $(LIBS) -o $@
	@echo "✅ 编译成功: $(TARGET)"

# 编译 C++ 源文件
$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	@echo "CXX $<"
	@$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# 编译 C 源文件
$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "CC $<"
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# 清理编译产物
clean:
	@rm -rf $(BUILD) $(TARGET)
	@echo "🧹 清理完成"
