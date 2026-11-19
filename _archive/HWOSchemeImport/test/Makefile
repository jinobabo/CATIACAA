# console builds of the CAA-independent core (Linux / MinGW). RADE builds the CATIA modules.
CXX ?= g++
INC = -I../HWOSchemeImport.edu/ProtectedInterfaces
CORE = $(wildcard ../HWOSchemeImport.edu/HWOSchemeCore.m/src/*.cpp)
all: scheme_check plan
scheme_check: $(CORE) scheme_check_main.cpp ; $(CXX) -std=c++14 -O2 $(INC) $^ -o $@
plan: $(CORE) plan_main.cpp ; $(CXX) -std=c++14 -O2 $(INC) $^ -o $@
asan: $(CORE) scheme_check_main.cpp ; $(CXX) -std=c++14 -O1 -g -fsanitize=address,undefined $(INC) $^ -o scheme_check_asan
clean: ; rm -f scheme_check plan scheme_check_asan
