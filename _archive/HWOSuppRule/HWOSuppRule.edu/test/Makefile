# offline build of the OUT-223 core test (no CATIA):  make && ./hwo_srl_check --selftest ../rules/HWO_SupportRule_Sample.hsr
hwo_srl_check: hwo_srl_check.cpp ../HWOSrlCore.m/src/*.cpp ../ProtectedInterfaces/HWOSrlModel.h
	g++ -std=c++11 -O1 -Wall -I ../ProtectedInterfaces ../HWOSrlCore.m/src/*.cpp hwo_srl_check.cpp -o $@
