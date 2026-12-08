# CATIA-free build of the core + CLI (g++ / clang, C++14)
CORE = ../HWOOcxImport/HWOOcxCAA.m/src
INC  = -I../HWOOcxImport/ProtectedInterfaces
SRC  = $(CORE)/HWOOcxXml.cpp $(CORE)/HWOOcxReader.cpp $(CORE)/HWOOcxCheck.cpp $(CORE)/HWOOcxRun.cpp $(CORE)/HWOOcxPlan.cpp
CXXFLAGS ?= -std=c++14 -O2 -Wall -Wextra -Wno-unused-parameter
ocx_check: ocx_check_main.cpp $(SRC)
	$(CXX) $(CXXFLAGS) $(INC) -o $@ ocx_check_main.cpp $(SRC)
ocx_check_san: ocx_check_main.cpp $(SRC)
	$(CXX) -std=c++14 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer $(INC) -o $@ ocx_check_main.cpp $(SRC)
xml_fuzz: xml_tests.cpp $(SRC)
	$(CXX) -std=c++14 -O1 -g -fsanitize=address,undefined $(INC) -o $@ xml_tests.cpp $(SRC)
clean:
	rm -f ocx_check ocx_check_san xml_fuzz
plan_main: plan_main.cpp $(SRC)
	$(CXX) $(CXXFLAGS) $(INC) -o $@ plan_main.cpp $(SRC)
plan_verify: plan_verify.cpp $(SRC)
	$(CXX) $(CXXFLAGS) $(INC) -o $@ plan_verify.cpp $(SRC)
facet_tests: facet_tests.cpp $(SRC)
	$(CXX) -std=c++14 -O1 -g -fsanitize=address,undefined $(INC) -o $@ facet_tests.cpp $(SRC)
