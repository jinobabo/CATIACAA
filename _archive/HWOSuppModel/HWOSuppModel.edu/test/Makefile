# offline build of the OUT-224 core test (no CATIA). RULE = HWOSuppRule.edu (OUT-223)
RULE ?= ../../../HWOSuppRule_CAA_v01/HWOSuppRule.edu
hwo_smd_check: hwo_smd_check.cpp ../HWOSmdCore.m/src/*.cpp
	g++ -std=c++11 -O1 -Wall -I ../ProtectedInterfaces -I $(RULE)/ProtectedInterfaces $(RULE)/HWOSrlCore.m/src/*.cpp ../HWOSmdCore.m/src/*.cpp hwo_smd_check.cpp -o $@
# ./hwo_smd_check --selftest $(RULE)/rules/HWO_SupportRule_Sample.hsr sample_er_runs.hrun ../results
