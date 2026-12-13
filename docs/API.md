# STA3D C interface

Include `sta3d.h` and link with `-lsta3d`. Use one session and one design
at a time. Call the API from the thread that created the session. Pass the
handle to `sta3d_sdk_free` when finished.

## Analyze a design

To analyze your own design, adapt the layer names and RC values in the
[C++ example](../examples/cpu_demo/run_cpu.cpp) and rebuild it. From the
package root, the following commands run the global timing flow on the sample
inputs. Replace the inputs with your own files for a different design.

```sh
make -C examples/cpu_demo
export TCL_LIBRARY="$PWD/share/tcl8.6"
case_files="$PWD/examples/common"
./examples/cpu_demo/run_cpu "$case_files/tech.lef" "$case_files/bottom.lef" \
    "$case_files/upper.lef" "$case_files/bottom.lib" "$case_files/upper.lib" \
    "$case_files/design.def" "$case_files/design.v" "$case_files/design.sdc" \
    "$case_files/hbt.tsv" result
```

Use a technology LEF containing both dies and the HBT layer. The example uses
the heterogeneous stack with `M2`, `M2_m` and `hb_layer`. Edit those names
for another stack. The HBT coordinate file has rows
`net_name hbt_x hbt_y [hbt_id]`. The optional trusted Tcl script sets
technology-layer RC, such as the via resistances used for pin access.

Set the RC values in the example before loading a different stack.
Each die has independent X/Y wire capacitance in fF/µm and resistance in
kΩ/µm. HBT values specify one terminal's lumped resistance in kΩ and
capacitance in fF. For example, 6 Ω and 0.6 fF are passed as `{0.006, 0.6}`.
The example writes `result_default.spef`, `result.setup.rpt` and
`result.cross_die.csv`, and prints setup and hold WNS/TNS in ns. The supplied
synthetic two-inverter case has one cross-die connection. Its setup WNS is about
−0.025032 ns and the cross-die wire delay is about 18.827 ps.

Changing the RC values or HBT coordinates requires another
`sta3d_sdk_extract_rc()` before updating timing. After
`sta3d_sdk_move_instance()`, call `sta3d_sdk_update_timing(sdk, true)` to
rebuild the affected nets and propagate timing incrementally.

## Analyze per-die PVT corners

Include the Liberty files for every requested corner in
`STA3DSdkDesign.liberty_paths`. After loading the design and configuring
layers, wire RC, and HBT coordinates, register each die's corners with
`sta3d_define_pvt_corner`. Use the same Liberty paths passed when loading
the design or the loaded library names. Supply separate early and late lists
when needed. Pass `NULL, 0` for the late list to reuse the early libraries.

For example, after setup, this C code analyzes one top/bottom combination.
Register additional corners before the analysis call to evaluate every
top-by-bottom combination in the same session.

```c
const char* top_ss[] = {"top_ss.lib"};
const char* bottom_tt[] = {"bottom_tt.lib"};
const STA3DSdkPvtCorner top = {"ss", STA3D_SDK_TOP, top_ss, 1, NULL, 0};
const STA3DSdkPvtCorner bottom = {"tt", STA3D_SDK_BOTTOM, bottom_tt, 1, NULL, 0};
STA3DSdkTiming timing;

if (sta3d_define_pvt_corner(sdk, &top) == STA3D_OK
    && sta3d_define_pvt_corner(sdk, &bottom) == STA3D_OK
    && sta3d_analyze_corners(sdk) == STA3D_OK
    && sta3d_get_corner_timing(sdk, "ss__tt", &timing) == STA3D_OK
    && sta3d_report_corner_paths(sdk, "ss__tt", true, 10,
                                     "ss__tt.setup.rpt") == STA3D_OK) {
  printf("Setup WNS %.6f ns\n", timing.setup_wns_ns);
} else {
  fprintf(stderr, "%s\n", sta3d_sdk_last_error(sdk));
}
```

`sta3d_analyze_corners` creates the PVT scenes, extracts 3D RC, and runs
timing with the configured interconnect parameters and design constraints
across all scenes. Use `<top>__<bottom>` as the scene name. Timing results
are in ns, with WNS clipped at zero. Pass `false` to report hold paths.
The path limit applies to each path group.

After the scenes have been created, use a new session to define a different
corner set. Query results again after updating timing following an RC or
placement change. Use a single default-scene session for Local STA placement
trials.

## Evaluate placement candidates

After extracting RC and updating global timing, call
`sta3d_sdk_evaluate_placement_trials` with one instance name and arrays of
candidate offsets and results. Each `(dx_dbu, dy_dbu)` is relative to the
instance's current position in the loaded OpenDB block. The engine evaluates
the candidates using the requested Local STA depth and up to the requested
number of workers. Results follow input order. Each score is the minimum slack
in ns over the valid local observations at the default scene's late analysis
point. Skip candidates with `observation_count == 0` when ranking.

The evaluation leaves the placement, global parasitics, and global timing
unchanged. The placer checks move legality and selects a candidate. Commit it
with `sta3d_sdk_move_instance` using absolute DBU coordinates, then call
`sta3d_sdk_update_timing(sdk, true)` before evaluating the next batch.

Append `--local-trials` to the example command for the bundled two-inverter
case. It prints four candidate scores for `b0`, commits the candidate with the
largest valid local slack, and reports the resulting global setup WNS.
