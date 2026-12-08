# console builds of the CAA-independent core (Linux / MinGW). RADE builds the CATIA modules.
CXX ?= g++
INC = -I../HWOSchemeImport/ProtectedInterfaces
CORE = ../HWOSchemeImport/HWOSchemeCAA.m/src/HWOSchBase.cpp ../HWOSchemeImport/HWOSchemeCAA.m/src/HWOSchResolver.cpp ../HWOSchemeImport/HWOSchemeCAA.m/src/HWOSchSlotJson.cpp ../HWOSchemeImport/HWOSchemeCAA.m/src/HWOSchPlanner.cpp
all: scheme_check plan
scheme_check: $(CORE) scheme_check_main.cpp ; $(CXX) -std=c++14 -O2 $(INC) $^ -o $@
plan: $(CORE) plan_main.cpp ; $(CXX) -std=c++14 -O2 $(INC) $^ -o $@
asan: $(CORE) scheme_check_main.cpp ; $(CXX) -std=c++14 -O1 -g -fsanitize=address,undefined $(INC) $^ -o scheme_check_asan
clean: ; rm -f scheme_check plan scheme_check_asan
