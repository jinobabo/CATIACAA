# Out-of-CATIA build of the core + dry-run harness (Linux/MinGW/MSVC-compatible C++11)
CORE = ../caa/HWOSfdImport.edu
CXXFLAGS = -std=c++11 -Wall -Wextra -O2 -I$(CORE)/ProtectedInterfaces -I.
CORESRC = $(wildcard $(CORE)/HWOSfdImportCore.m/src/*.cpp)
all: dryrun brep_recognize
dryrun: $(CORESRC) dryrun_main.cpp
	$(CXX) $(CXXFLAGS) -o $@ $(CORESRC) dryrun_main.cpp
# v05: B-Rep recognizer (same code the CATIA command runs after the STEP import)
brep_recognize: $(CORESRC) brep_recognize_main.cpp
	$(CXX) $(CXXFLAGS) -o $@ $(CORESRC) brep_recognize_main.cpp
clean:
	rm -f dryrun brep_recognize
