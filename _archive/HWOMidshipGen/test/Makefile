# Offline build of the pure C++ core (no CATIA) : parity dumper + plan checker
CORE = ../HWOMidshipGen.edu/HWOMidshipCore.m/src
INC  = -I../HWOMidshipGen.edu/ProtectedInterfaces
CXX ?= g++
FLAGS = -std=c++14 -O1 -Wall -Wextra -Wno-unused-parameter
all: cpp_dump plan_main
cpp_dump: cpp_dump.cpp $(CORE)/HWOMidCore.cpp
	$(CXX) $(FLAGS) $(INC) $^ -o $@
plan_main: plan_main.cpp $(CORE)/HWOMidCore.cpp $(CORE)/HWOMidPlanner.cpp $(CORE)/HWOMidFiles.cpp
	$(CXX) $(FLAGS) $(INC) $^ -o $@
clean:
	rm -f cpp_dump plan_main js_out.json cpp_out.json
