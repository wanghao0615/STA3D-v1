include ../common.mk

.PHONY: all run
all: run_corners

run_corners: run_corners.c $(ROOT)/include/sta3d.h $(ROOT)/lib/libsta3d.so
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 $< $(LDFLAGS) $(LDLIBS) -lm -o $@

run: run_corners
	./run_corners $(ARGS) corner.setup.rpt
