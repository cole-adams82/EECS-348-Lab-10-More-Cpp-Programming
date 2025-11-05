# EECS 348 — Software Engineering I
# Lab 10: More C++ Programming
# File: Makefile
# Author: Cole Adams
#
# Description:
# 	Makefile to compile string_calculator.cpp
#
# Usage:
# 	make		— build string_calculator
#	make run	— build and run the program
#	make clean	— remove executables

# Compiler and flags.
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

# Targets
TARGET = string_calculator
SRC = string_calculator.cpp

# Default target (builds program)
all: $(TARGET)

# Build rule
$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

# Run rule
run: $(TARGET)
	./$(TARGET)

# Clean rule
clean:
	rm -f $(TARGET)