// SPDX-License-Identifier: BSD-3-Clause

#include <cstdio>
#include <iterator>
#include <memory>
#include <string>
#include <string_view>

#include "sta3d.h"

namespace {

bool evaluatePlacement(STA3DSdk* sdk)
{
  // The bundled DEF places b0 at (10000, 10000) DBU.
  constexpr int base_x_dbu = 10000;
  constexpr int base_y_dbu = 10000;
  const STA3DPlacementTrial trials[]{{0, 0}, {-4000, 0}, {12000, 0}, {0, 16000}};
  STA3DPlacementTrialResult results[std::size(trials)]{};
  if (sta3d_sdk_evaluate_placement_trials(
          sdk, "b0", trials, std::size(trials), 1, 2, results) != STA3D_OK) {
    std::fprintf(stderr, "%s\n", sta3d_sdk_last_error(sdk));
    return false;
  }

  size_t best = std::size(trials);
  for (size_t i = 0; i < std::size(trials); ++i) {
    if (results[i].observation_count == 0) {
      std::printf("Trial %zu: no local slack observations\n", i);
      continue;
    }
    std::printf("Trial %zu: (%d, %d) DBU, local worst slack %.6f ns\n",
                i, trials[i].dx_dbu, trials[i].dy_dbu,
                results[i].local_worst_slack_ns);
    if (best == std::size(trials)
        || results[i].local_worst_slack_ns > results[best].local_worst_slack_ns) {
      best = i;
    }
  }
  if (best == std::size(trials)) {
    std::fprintf(stderr, "No candidate has local slack observations\n");
    return false;
  }

  STA3DSdkTiming timing{};
  if (sta3d_sdk_move_instance(sdk, "b0", base_x_dbu + trials[best].dx_dbu,
                             base_y_dbu + trials[best].dy_dbu) != STA3D_OK
      || sta3d_sdk_update_timing(sdk, true) != STA3D_OK
      || sta3d_sdk_get_timing(sdk, &timing) != STA3D_OK) {
    std::fprintf(stderr, "%s\n", sta3d_sdk_last_error(sdk));
    return false;
  }
  std::printf("Committed trial %zu, setup WNS %.6f ns\n", best, timing.setup_wns_ns);
  return true;
}

}  // namespace

int main(int argc, char* argv[])
{
  const bool local_trials = argc > 1 && std::string_view(argv[argc - 1]) == "--local-trials";
  if (local_trials) {
    --argc;
  }
  if (argc != 11 && argc != 12) {
    std::fprintf(stderr,
                 "Usage: %s tech.lef bottom.lef top.lef bottom.lib top.lib "
                 "design.def design.v design.sdc hbt.tsv output_base "
                 "[layer_rc.tcl] [--local-trials]\n",
                 argv[0]);
    return 2;
  }

  const STA3DWireRc top_rc{0.151771, 0.151771, 0.035875, 0.035875};
  const STA3DWireRc bottom_rc{0.0796529, 0.0796529, 0.0014386, 0.0014386};
  const STA3DHbtRc hbt_rc{0.006, 0.6};
  const char* const lefs[]{argv[1], argv[2], argv[3]};
  const char* const liberties[]{argv[4], argv[5]};
  const char* const verilog[]{argv[7]};
  const STA3DSdkDesign design{
      lefs, 3, liberties, 2, argv[6], verilog, 1, argv[8],
      argc == 12 ? argv[11] : nullptr};
  STA3DSdkTiming result{};

  std::unique_ptr<STA3DSdk, decltype(&sta3d_sdk_free)> sdk(
      sta3d_sdk_new(), sta3d_sdk_free);
  if (!sdk) {
    std::fprintf(stderr, "%s\n", sta3d_sdk_last_error(nullptr));
    return 1;
  }
  const std::string delay_path = std::string(argv[10]) + ".cross_die.csv";
  const std::string setup_path = std::string(argv[10]) + ".setup.rpt";
  if (sta3d_sdk_load_design(sdk.get(), &design) != STA3D_OK
      || sta3d_sdk_set_layers(sdk.get(), "M2", "M2_m", "hb_layer") != STA3D_OK
      || sta3d_sdk_set_rc(sdk.get(), top_rc, bottom_rc, hbt_rc) != STA3D_OK
      || sta3d_sdk_read_hbt_coords(sdk.get(), argv[9], "dbu") != STA3D_OK
      || sta3d_sdk_extract_rc(sdk.get()) != STA3D_OK
      || sta3d_sdk_update_timing(sdk.get(), false) != STA3D_OK
      || sta3d_sdk_get_timing(sdk.get(), &result) != STA3D_OK
      || sta3d_sdk_report_paths(sdk.get(), true, 10, setup_path.c_str()) != STA3D_OK
      || sta3d_sdk_write_spef(sdk.get(), argv[10]) != STA3D_OK
      || sta3d_sdk_report_cross_die_delays(sdk.get(), delay_path.c_str())
             != STA3D_OK) {
    std::fprintf(stderr, "%s\n", sta3d_sdk_last_error(sdk.get()));
    return 1;
  }
  std::printf("Setup WNS %.6f ns, TNS %.6f ns\n", result.setup_wns_ns, result.setup_tns_ns);
  std::printf("Hold  WNS %.6f ns, TNS %.6f ns\n", result.hold_wns_ns, result.hold_tns_ns);
  if (local_trials && !evaluatePlacement(sdk.get())) {
    return 1;
  }
}
