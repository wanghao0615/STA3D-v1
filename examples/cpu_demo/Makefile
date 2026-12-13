include ../common.mk

.PHONY: all run
all: run_cpu

run_cpu: run_cpu.cpp $(ROOT)/include/sta3d.h $(ROOT)/lib/libsta3d.so
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 $< $(LDFLAGS) $(LDLIBS) -o $@

run: run_cpu
	./run_cpu $(ARGS) result --local-trials
