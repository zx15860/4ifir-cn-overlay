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
# 最终生成的 Overlay 插件名称 (必须为 .ovl 后缀)
TARGET      := 4ifir-cn.ovl

# 源代码目录与构建输出目录
BUILD       := build
SOURCES     := source
INCLUDES    := include

# 自动获取所有 cpp 和 c 文件
CPPFILES    := $(shell find $(SOURCES) -name '*.cpp')
CFILES      := $(shell find $(SOURCES) -name '*.c')

#---------------------------------------------------------------------------------
# 编译与链接选项
#---------------------------------------------------------------------------------
# 架构设置 (Switch 为 ARMv8)
ARCH        := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE

# C++ 编译选项 (开启 C++20，禁用异常以减小体积)
CXXFLAGS    := $(ARCH) -O2 -Wall -Wno-unused-variable -Wno-unused-function -fno-exceptions -fno-rtti -std=c++20
# C 编译选项
CFLAGS      := $(ARCH) -O2 -Wall -Wno-unused-variable -Wno-unused-function -std=gnu17

# 头文件包含路径 (包含项目 include 目录以及 libtesla 的头文件路径)
INCLUDES    := -I$(INCLUDES) -I$(PORTLIBS)/include -I$(LIBNX)/include

# 链接选项 (使用 libnx 的 specs)
LDFLAGS     := $(ARCH) -specs=$(DEVKITPRO)/libnx/switch.specs -g

# 依赖库 (必须链接 tesla, nx, freetype, png, bz2 等)
LIBS        := -ltesla -lnx -lfreetype -lpng -lbz2 -lz -lm

#---------------------------------------------------------------------------------
# 构建规则
#---------------------------------------------------------------------------------
# 将源文件路径映射到 build 目录下的 .o 文件
OBJS        := $(patsubst $(SOURCES)/%.cpp,$(BUILD)/%.o,$(CPPFILES)) $(patsubst $(SOURCES)/%.c,$(BUILD)/%.o,$(CFILES))

.PHONY: all clean

all: $(TARGET)

# 链接生成最终的 .ovl 文件
$(TARGET): $(OBJS)
 @echo "LINK $@"
 @$(CXX) $(LDFLAGS) $^ $(LIBS) -o $@
 @echo "✅ 编译成功: $(TARGET)"

# 编译 C++ 源文件
$(BUILD)/%.o: $(SOURCES)/%.cpp
 @mkdir -p $(dir $@)
 @echo "CXX $<"
 @$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# 编译 C 源文件
$(BUILD)/%.o: $(SOURCES)/%.c
 @mkdir -p $(dir $@)
 @echo "CC $<"
 @$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# 清理编译产物
clean:
 @rm -rf $(BUILD) $(TARGET)
 @echo "🧹 清理完成"
