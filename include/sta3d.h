// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum STA3DStatus {
  STA3D_OK = 0,
  STA3D_ERROR_INVALID_ARGUMENT = 1,
  STA3D_ERROR_IO = 2,
  STA3D_ERROR_PARSE = 3,
  STA3D_ERROR_NOT_READY = 4
} STA3DStatus;

typedef struct STA3DWireRc {
  double cap_x_ff_per_um;
  double cap_y_ff_per_um;
  double res_x_kohm_per_um;
  double res_y_kohm_per_um;
} STA3DWireRc;

typedef struct STA3DHbtRc {
  double res_kohm;
  double cap_ff;
} STA3DHbtRc;

typedef struct STA3DSdk STA3DSdk;

typedef struct STA3DSdkDesign {
  const char* const* lef_paths;       // Technology LEF first.
  size_t lef_count;
  const char* const* liberty_paths;   // Includes all libraries used by either die.
  size_t liberty_count;
  const char* def_path;
  const char* const* verilog_paths;   // Optional when DEF has full connectivity.
  size_t verilog_count;
  const char* sdc_path;
  const char* layer_rc_script;       // Optional trusted OpenROAD Tcl file.
} STA3DSdkDesign;

typedef struct STA3DSdkTiming {
  double setup_wns_ns;
  double setup_tns_ns;
  double hold_wns_ns;
  double hold_tns_ns;
} STA3DSdkTiming;

typedef enum STA3DSdkDieTier {
  STA3D_SDK_TOP = 0,
  STA3D_SDK_BOTTOM = 1
} STA3DSdkDieTier;

typedef struct STA3DSdkPvtCorner {
  const char* name;
  STA3DSdkDieTier tier;
  // Use paths or Liberty names from sta3d_sdk_load_design.
  const char* const* early_liberties;
  size_t early_liberty_count;
  // Pass NULL and 0 to use the early libraries for late analysis as well.
  const char* const* late_liberties;
  size_t late_liberty_count;
} STA3DSdkPvtCorner;

typedef struct STA3DPlacementTrial {
  int dx_dbu;
  int dy_dbu;
} STA3DPlacementTrial;

typedef struct STA3DPlacementTrialResult {
  double local_worst_slack_ns;
  // Zero means there is no slack score for this trial.
  size_t observation_count;
} STA3DPlacementTrialResult;

// One active session per process. Use and free it on the creating thread.
STA3DSdk* sta3d_sdk_new(void);
void sta3d_sdk_free(STA3DSdk* sdk);
// Passing NULL returns the most recent creation error on the calling thread.
// The returned string is borrowed until the next call on that session.
const char* sta3d_sdk_last_error(const STA3DSdk* sdk);

// Each session accepts one design. If loading fails, recreate the session.
STA3DStatus sta3d_sdk_load_design(STA3DSdk* sdk, const STA3DSdkDesign* design);
// Metal and bonding layer names are taken from the loaded technology LEF.
STA3DStatus sta3d_sdk_set_layers(STA3DSdk* sdk,
                                const char* bottom,
                                const char* top,
                                const char* hbt);
// Wire capacitance is in fF/um, wire resistance in kOhm/um.
// HBT capacitance is in fF, HBT resistance in kOhm.
STA3DStatus sta3d_sdk_set_rc(STA3DSdk* sdk,
                            STA3DWireRc top,
                            STA3DWireRc bottom,
                            STA3DHbtRc hbt);
STA3DStatus sta3d_sdk_read_hbt_coords(STA3DSdk* sdk,
                                   const char* path,
                                   const char* units);
STA3DStatus sta3d_sdk_extract_rc(STA3DSdk* sdk);
// Evaluates offsets from the current placed position using current global timing.
// Results follow input order. Supply trial_count entries in both arrays.
// Evaluation leaves placement, global RC, and global timing unchanged.
STA3DStatus sta3d_sdk_evaluate_placement_trials(
    STA3DSdk* sdk,
    const char* instance_name,
    const STA3DPlacementTrial* trials,
    size_t trial_count,
    int depth,
    int worker_count,
    STA3DPlacementTrialResult* results);
// Committing a placement move marks the connected nets for re-extraction.
STA3DStatus sta3d_sdk_move_instance(STA3DSdk* sdk,
                                   const char* instance_name,
                                   int x_dbu,
                                   int y_dbu);
STA3DStatus sta3d_sdk_update_timing(STA3DSdk* sdk, bool incremental);
// WNS is clamped at zero. Results are in ns.
STA3DStatus sta3d_sdk_get_timing(STA3DSdk* sdk, STA3DSdkTiming* timing);
// Define corners after loading the design and setting the layers.
// Corner names and library lists are copied. Define all corners before analysis.
STA3DStatus sta3d_define_pvt_corner(STA3DSdk* sdk,
                                    const STA3DSdkPvtCorner* corner);
// Materializes the top x bottom corner product, extracts 3D RC, and updates timing.
STA3DStatus sta3d_analyze_corners(STA3DSdk* sdk);
// Scene names are "<top>__<bottom>". WNS is clamped at zero. Results are in ns.
STA3DStatus sta3d_get_corner_timing(STA3DSdk* sdk,
                                    const char* scene_name,
                                    STA3DSdkTiming* timing);
// Reports up to max_paths per path group in the named PVT scene.
STA3DStatus sta3d_report_corner_paths(STA3DSdk* sdk,
                                      const char* scene_name,
                                      bool setup,
                                      int max_paths,
                                      const char* path);
STA3DStatus sta3d_sdk_report_paths(STA3DSdk* sdk,
                                  bool setup,
                                  int max_paths,
                                  const char* path);
// Writes base_filename_<scene>.spef for each STA scene.
STA3DStatus sta3d_sdk_write_spef(STA3DSdk* sdk, const char* base_filename);
STA3DStatus sta3d_sdk_report_cross_die_delays(STA3DSdk* sdk, const char* path);

#ifdef __cplusplus
}
#endif
