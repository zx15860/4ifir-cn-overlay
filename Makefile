#---------------------------------------------------------------------------------
# Switch 开发环境
#---------------------------------------------------------------------------------
ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment.")
endif

include $(DEVKITPRO)/libnx/switch_rules

#---------------------------------------------------------------------------------
# 目标配置
#---------------------------------------------------------------------------------
TARGET      := 4ifir-cn.ovl
BUILD       := build

# libtesla 源码目录（按实际路径调整）
TESLA_DIR   := libtesla_src

# 你的业务源文件（只写你自己的，不要包含 libtesla 的 example）
APP_SOURCES := main.cpp

# libtesla 核心源文件
TESLA_SOURCES := \
	$(TESLA_DIR)/lib/libtesla/gui/ui.cpp \
	$(TESLA_DIR)/lib/libtesla/gui/animation.cpp \
	$(TESLA_DIR)/lib/libtesla/gui/elements.cpp \
	$(TESLA_DIR)/lib/libtesla/gui/renderer.cpp \
	$(TESLA_DIR)/lib/libtesla/gui/graphics.cpp \
	$(TESLA_DIR)/lib/libtesla/helpers.cpp

#---------------------------------------------------------------------------------
# 编译选项
#---------------------------------------------------------------------------------
ARCH        := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE

CXXFLAGS    := $(ARCH) -O2 -Wall -Wno-unused-variable -Wno-unused-function \
               -fno-exceptions -fno-rtti -std=c++20
CFLAGS      := $(ARCH) -O2 -Wall -fno-exceptions -std=gnu17

INCLUDES    := -I. \
               -I$(TESLA_DIR)/include \
               -I$(TESLA_DIR)/lib \
               -I$(TESLA_DIR)/lib/libtesla \
               -I$(PORTLIBS)/include \
               -I$(LIBNX)/include

LDFLAGS     := $(ARCH) -specs=$(DEVKITPRO)/libnx/switch.specs -g

# 注意：libtesla 是源码集成，不链接 -ltesla
LIBS        := -lnx -lfreetype -lpng -lbz2 -lz -lm

#---------------------------------------------------------------------------------
# 构建规则
#---------------------------------------------------------------------------------
ALL_SOURCES := $(APP_SOURCES) $(TESLA_SOURCES)
OBJS        := $(patsubst %.cpp,$(BUILD)/%.o,$(ALL_SOURCES))

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	@echo "LINK $@"
	@$(CXX) $(LDFLAGS) $^ $(LIBS) -o $@
	@echo "OK: $(TARGET)"

$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	@echo "CXX $<"
	@$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "CC $<"
	@$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	@rm -rf $(BUILD) $(TARGET)
	@echo "clean done"
