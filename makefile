SRC   = src/
SOB   = objects/
BUILD = build/
OBJ   = $(SOB)main.o

CXX      ?= g++
CXXFLAGS ?= -std=c++23 -Wall -Wextra -O2
LDFLAGS  ?=

# Linux: link the C++ runtime statically (about 2 MB less RSS per process).
ifeq ($(shell uname -s),Linux)
  LDFLAGS += -static-libstdc++ -static-libgcc
endif

# Flags for the runtime-only (microcontroller-like) build.
EMBFLAGS = -std=c++23 -Wall -Wextra -Os -fno-exceptions -fno-rtti \
           -fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections \
           -Wl,--gc-sections

.PHONY: all debug test bench embedded minidoc clean

all: $(BUILD)mmcode_test

$(BUILD)mmcode_test: $(OBJ) | $(BUILD)
	$(CXX) $(OBJ) $(LDFLAGS) -o $@

$(SOB)main.o: $(SRC)main.cpp $(SRC)mmcode.hpp $(SRC)mmcode_defs.hpp | $(SOB)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD) $(SOB):
	mkdir -p $@

# Debug build with sanitizers: make debug
debug: CXXFLAGS = -std=c++23 -Wall -Wextra -g -O1 -fsanitize=address,undefined
debug: LDFLAGS  = -fsanitize=address,undefined
debug: clean all

# Unit tests (no exceptions, no RTTI) + every example against its expected output.
test: all
	$(CXX) -std=c++23 -Wall -Wextra -O2 -fno-exceptions -fno-rtti tests/api_test.cpp -o $(BUILD)api_test
	$(BUILD)api_test 2>/dev/null
	tests/run_tests.sh $(BUILD)mmcode_test

# mmcode vs Lua vs Python (needs python3; Lua is optional).
bench: all
	python3 bench/bench.py $(BUILD)mmcode_test

# Runtime-only build, like the firmware of a microcontroller.
embedded: all
	$(BUILD)mmcode_test examples/11_bubble_sort.mm -o embedded/program.h > /dev/null
	$(CXX) $(EMBFLAGS) embedded/runtime_only.cpp -o $(BUILD)runtime_only
	$(BUILD)runtime_only
	size $(BUILD)runtime_only

# Regenerates MINIDOC.md from the comments in src/mmcode.hpp.
minidoc:
	python3 tools/minidoc.py src/mmcode.hpp > MINIDOC.md

clean:
	rm -rf $(BUILD)mmcode_test $(BUILD)api_test $(BUILD)runtime_only $(SOB)
