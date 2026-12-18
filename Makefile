CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude

LIB_SRC := src/bankers.cpp src/scenarios.cpp
BUILD   := build

.PHONY: all run demo test clean

all: $(BUILD)/banker

$(BUILD)/banker: $(LIB_SRC) src/main.cpp include/bankers.hpp include/scenarios.hpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(LIB_SRC) src/main.cpp -o $@

$(BUILD)/tests: $(LIB_SRC) tests/test_bankers.cpp include/bankers.hpp include/scenarios.hpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(LIB_SRC) tests/test_bankers.cpp -o $@

run: $(BUILD)/banker
	./$(BUILD)/banker

demo: $(BUILD)/banker
	./$(BUILD)/banker --demo

test: $(BUILD)/tests
	./$(BUILD)/tests

clean:
	rm -rf $(BUILD)
