# Console dry run of the CAA-independent core (g++ >= 4.8, C++11)
E=../caa/HWOSectionBuilder.edu
CORE=$(E)/HWOSectionCore.m/src/HWOSectionRules.cpp $(E)/HWOSectionCore.m/src/HWODesignTableText.cpp $(E)/HWOSectionCore.m/src/HWOSectionRunner.cpp
dryrun: dryrun_main.cpp $(CORE)
	g++ -std=c++11 -O1 -Wall -I$(E)/ProtectedInterfaces -o dryrun dryrun_main.cpp $(CORE)
run: dryrun
	./dryrun ../data results
