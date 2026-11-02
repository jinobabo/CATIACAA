# Out-of-CATIA build of the stair core + dry-run harness (C++11)
CORE = ../caa/HWOStairGen.edu
CXXFLAGS = -std=c++14 -Wall -Wextra -O2 -I$(CORE)/ProtectedInterfaces -I.
CORESRC = $(wildcard $(CORE)/HWOStairCore.m/src/*.cpp)
all: stair_plan
stair_plan: $(CORESRC) stair_plan_main.cpp ConsoleStairBuilder.h ConsoleSddStairBuilder.h
	$(CXX) $(CXXFLAGS) -o $@ $(CORESRC) stair_plan_main.cpp
clean:
	rm -f stair_plan
