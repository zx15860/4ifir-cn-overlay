ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment.")
endif

include $(DEVKITPRO)/libnx/switch_rules

TARGET      := 4ifir-cn.ovl
BUILD       := build
TESLA_DIR   := libtesla_src

APP_SOURCES := main.cpp

# 用 wildcard 自动收集，避免手写路径写错
TESLA_SOURCES := $(wildcard $(TESLA_DIR)/lib/libtesla/*.cpp) \
                 $(wildcard $(TESLA_DIR)/lib/libtesla/gui/*.cpp) \
                 $(wildcard $(TESLA_DIR)/lib/libtesla/gui/elements/*.cpp) \
                 $(wildcard $(TESLA_DIR)/lib/libtesla/helpers/*.cpp)

ARCH        := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE

# 关键：不能加 -fno-rtti，libtesla 内部用了 dynamic_cast
CXXFLAGS    := $(ARCH) -O2 -Wall -Wno-unused-variable -Wno-unused-function \
               -Wno-unused-but-set-variable -fno-exceptions -std=c++20
CFLAGS      := $(ARCH) -O2 -Wall -fno-exceptions -std=gnu17

INCLUDES    := -I. \
               -I$(TESLA_DIR)/include \
               -I$(TESLA_DIR)/lib \
               -I$(TESLA_DIR)/lib/libtesla \
               -I$(PORTLIBS)/include \
               -I$(LIBNX)/include

LDFLAGS     := $(ARCH) -specs=$(DEVKITPRO)/libnx/switch.specs -g
LIBS        := -lnx -lfreetype -lpng -lbz2 -lz -lm

ALL_SOURCES := $(APP_SOURCES) $(TESLA_SOURCES)
OBJS        := $(patsubst %.cpp,$(BUILD)/%.o,$(ALL_SOURCES))

.PHONY: all clean sources

all: $(TARGET)

sources:
	@echo "$(ALL_SOURCES)"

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
