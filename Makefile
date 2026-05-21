CXX := g++
OPT ?= -O0
CXXFLAGS := -std=c++17 -Wall -Wextra $(OPT) -I. -DMODE_NAME=\"$(MODE)\"
TARGET := main_$(MODE)
SRC_DIR := src
BUILD_ROOT := build
MODE ?= baseline
BUILD_DIR := $(BUILD_ROOT)/$(MODE)
DEMO ?= dem1
SRCS := $(wildcard $(SRC_DIR)/*.cpp)
OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SRCS))

ifeq ($(MODE),baseline)
    MODE_CXXFLAGS :=
else ifeq ($(MODE),mmx)
    MODE_CXXFLAGS := -mmmx -DUSE_MMX
else ifeq ($(MODE),sse2)
    MODE_CXXFLAGS := -msse2 -DUSE_SSE2
else ifeq ($(MODE),avx)
    MODE_CXXFLAGS := -mavx2 -DUSE_AVX2
else
    $(error Unsupported MODE '$(MODE)'. Use MODE=baseline, MODE=mmx, MODE=sse2, or MODE=avx)
endif

CXXFLAGS += $(MODE_CXXFLAGS)

.PHONY: all run part2 part3 baseline mmx sse2 avx disasm disasm-alpha disasm-argb-to-yuv disasm-yuv-to-argb clean

all: $(TARGET)

baseline:
	$(MAKE) MODE=baseline

mmx:
	$(MAKE) MODE=mmx

sse2:
	$(MAKE) MODE=sse2

avx:
	$(MAKE) MODE=avx

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

run: part2

part2: $(TARGET)
	./$(TARGET) part2 $(DEMO)

part3: $(TARGET)
	./$(TARGET) part3

disasm: $(TARGET)
	objdump -d -Mintel ./$(TARGET)

disasm-alpha: $(BUILD_DIR)/alphamix.o
	objdump -d -Mintel $<

disasm-argb-to-yuv: $(BUILD_DIR)/ARGB8888ToYUV420.o
	objdump -d -Mintel $<

disasm-yuv-to-argb: $(BUILD_DIR)/YUV420ToARGB8888.o
	objdump -d -Mintel $<

clean:
	rm -rf main main_baseline main_mmx main_sse2 main_avx $(BUILD_ROOT)
	rm -f output/*
