# Build and run the tests for the Elmasri & Navathe algorithm implementations.
#
#   make                 build and run every test, then the all-in-one link check
#   make test            build and run every test
#   make test-bplus_tree build and run one test (tests/test_bplus_tree.cpp)
#   make all-in-one      include every module into two translation units and link them,
#                        which proves the modules are include-only (no ODR clashes)
#   make clean

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror
BUILD    := build

MODULES  := $(sort $(wildcard *.cpp))
TESTS    := $(patsubst tests/test_%.cpp,%,$(sort $(wildcard tests/test_*.cpp)))

.PHONY: all test all-in-one clean
.SECONDARY:

all: test all-in-one

$(BUILD):
	@mkdir -p $(BUILD)

# Each test re-includes its module, so rebuild when any module or the test helper changes.
$(BUILD)/test_%: tests/test_%.cpp tests/testing.cpp $(MODULES) | $(BUILD)
	$(CXX) $(CXXFLAGS) -o $@ $<

test-%: $(BUILD)/test_%
	@echo "=== $* ==="
	@./$<

test: $(addprefix test-,$(TESTS))

$(BUILD)/all_a.cpp $(BUILD)/all_b.cpp: $(MODULES) | $(BUILD)
	@rm -f $(BUILD)/all_a.cpp $(BUILD)/all_b.cpp
	@for f in $(MODULES); do echo "#include \"../$$f\"" >> $(BUILD)/all_a.cpp; done
	@for f in $(MODULES); do echo "#include \"../$$f\"" >> $(BUILD)/all_b.cpp; done
	@echo "int main() { return 0; }" >> $(BUILD)/all_a.cpp

all-in-one: $(BUILD)/all_a.cpp $(BUILD)/all_b.cpp
	$(CXX) $(CXXFLAGS) -c -o $(BUILD)/all_a.o $(BUILD)/all_a.cpp
	$(CXX) $(CXXFLAGS) -c -o $(BUILD)/all_b.o $(BUILD)/all_b.cpp
	$(CXX) -o $(BUILD)/all_in_one $(BUILD)/all_a.o $(BUILD)/all_b.o
	@echo "all-in-one: $(words $(MODULES)) modules included in two translation units and linked OK"

clean:
	rm -rf $(BUILD)
