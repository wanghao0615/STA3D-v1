ROOT := ../..
INPUT := ../common
ARGS := $(INPUT)/tech.lef $(INPUT)/bottom.lef $(INPUT)/upper.lef \
        $(INPUT)/bottom.lib $(INPUT)/upper.lib $(INPUT)/design.def \
        $(INPUT)/design.v $(INPUT)/design.sdc $(INPUT)/hbt.tsv
CPPFLAGS += -I$(ROOT)/include
LDFLAGS += -L$(ROOT)/lib -Wl,-rpath,'$$ORIGIN/../../lib' -Wl,-rpath-link,$(ROOT)/lib
LDLIBS += -lsta3d
export TCL_LIBRARY := $(abspath $(ROOT)/share/tcl8.6)
