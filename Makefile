CXX ?= g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g -pthread -Iinclude $(EXTRA)

LIB_OBJ = $(patsubst src/%.cpp,build/%.o,$(filter-out src/main.cpp,$(wildcard src/*.cpp)))
TESTS = $(patsubst tests/%.cpp,build/%,$(wildcard tests/test_*.cpp))

all: build/mst-server

build/mst-server: build/main.o $(LIB_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

build/%.o: src/%.cpp $(wildcard include/*.hpp)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/test_%: tests/test_%.cpp $(LIB_OBJ)
	$(CXX) $(CXXFLAGS) -Itests $^ -o $@

test: $(TESTS)
	@for t in $(TESTS); do echo "== $$t"; ./$$t || exit 1; done

# Rebuilds with ThreadSanitizer and runs the tests, to look for data races
tsan:
	$(MAKE) clean
	$(MAKE) test EXTRA=-fsanitize=thread

memcheck: $(TESTS)
	@for t in $(TESTS); do valgrind --quiet --leak-check=full --error-exitcode=99 ./$$t || exit 1; done

clean:
	rm -rf build

.PHONY: all test tsan memcheck clean
