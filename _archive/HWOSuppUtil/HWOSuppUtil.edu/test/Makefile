# offline build of the OUT-225 core test (no CATIA). RULE = OUT-223, MODEL = OUT-224
RULE ?= ../../../HWOSuppRule_CAA_v01/HWOSuppRule.edu
MODEL ?= ../../../HWOSuppModel_CAA_v01/HWOSuppModel.edu
hwo_sut_check: hwo_sut_check.cpp ../HWOSutCore.m/src/*.cpp
	g++ -std=c++11 -O1 -Wall -I ../ProtectedInterfaces -I $(MODEL)/ProtectedInterfaces -I $(RULE)/ProtectedInterfaces $(RULE)/HWOSrlCore.m/src/*.cpp $(MODEL)/HWOSmdCore.m/src/*.cpp ../HWOSutCore.m/src/*.cpp hwo_sut_check.cpp -o $@
# ./hwo_sut_check --selftest $(RULE)/rules/HWO_SupportRule_Sample.hsr $(MODEL)/test/sample_er_runs.hrun ../results
