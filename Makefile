CXX := g++
SAN ?= 1

CXXFLAGS := -std=c++23 -O1 -g -fno-exceptions -fno-rtti \
            -Wall -Wextra -Wpedantic -Werror

ifeq ($(SAN),1)
CXXFLAGS += -fsanitize=address,undefined
endif

TARGET := build/lab

.PHONY: all clean run

all: $(TARGET)

$(TARGET): src/main.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) src/main.cpp -o $(TARGET)

run: $(TARGET)
	./$(TARGET) --demo

clean:
	rm -rf build
