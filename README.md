# STA3D for Linux x86-64

STA3D analyzes face-to-face hybrid-bonded 3D ICs at placement. The CPU runtime
combines per-die wire RC and hybrid bonding terminal (HBT) parasitics with
OpenROAD and OpenSTA. Applications can query setup and hold timing, evaluate
per-die PVT combinations and score candidate cell positions with Local STA.

## Run the included design

Use Ubuntu 22.04 x86-64 with glibc 2.35 and the system C++ runtime. From the
package root, run the following in a writable directory.

```sh
./run-demo result
```

The prebuilt demo runs offline. It needs neither a compiler nor an OpenROAD
installation. The sample design connects two inverters through one HBT
(6 Ω and 0.6 fF). The initial setup WNS is −0.025032 ns. The demo evaluates
four locations of cell `b0`, commits trial 3 and reports −0.024132 ns.

The files `result_default.spef`, `result.setup.rpt` and `result.cross_die.csv`
describe the initial placement. Choose a different output prefix to keep
multiple runs.

## Compile the examples

With Make, a C++17 compiler and a C11 compiler installed, run these commands
from the package root.

```sh
make -C examples/cpu_demo run
make -C examples/corners_demo run
```

The [C++ example](examples/cpu_demo/run_cpu.cpp) demonstrates parasitic
extraction, timing reports, candidate evaluation and an incremental timing
update. The [C example](examples/corners_demo/run_corners.c) configures a
top/bottom Liberty pair and queries setup timing for that scene. Its expected
setup WNS is approximately −0.020989 ns. Both examples use [the included
inputs](examples/common).

## Integrate STA3D

Use [sta3d.h](include/sta3d.h) and link with `-lsta3d`. Keep the libraries
in `lib/` together and set `TCL_LIBRARY` to the absolute path of
`share/tcl8.6` before creating a session. The Makefiles show the linker
and runtime paths. See the [API guide](docs/API.md) for input formats,
RC units, per-die corners and candidate evaluation.

This is a private evaluation build. Check the [third-party notices](licenses)
and applicable redistribution terms before sharing the binaries.
