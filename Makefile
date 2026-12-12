CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Iinclude

LIB_SOURCES := src/thin_lens.cpp src/lensmaker.cpp src/system.cpp \
               src/refraction.cpp src/aperture.cpp src/chromatic.cpp src/ray.cpp
HEADERS := $(wildcard include/lens_optics/*.hpp)

all: build/lens-optics

build/lens-optics: src/main.cpp $(LIB_SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) src/main.cpp $(LIB_SOURCES) -o $@

build/tests: tests/test_main.cpp $(LIB_SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) tests/test_main.cpp $(LIB_SOURCES) -o $@

test: build/tests
	./build/tests

# Regenerate the sweep CSV and the README preview from real CLI output.
preview: build/lens-optics
	./build/lens-optics sweep --f 50 --start 60 --end 300 --step 5 > examples/sweep_f50.csv
	python3 tools/make_preview.py

clean:
	rm -rf build

.PHONY: all test preview clean
