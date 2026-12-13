#include <math.h>
#include <stdio.h>

#include "sta3d.h"

int main(int argc, char **argv)
{
  if (argc != 11) {
    return 2;
  }

  const char *lefs[] = {argv[1], argv[2], argv[3]};
  const char *libraries[] = {argv[4], argv[5]};
  const char *netlist[] = {argv[7]};
  const STA3DSdkDesign design = {
    lefs, 3, libraries, 2, argv[6], netlist, 1, argv[8], NULL
  };
  const STA3DWireRc top_rc = {0.151771, 0.151771, 0.035875, 0.035875};
  const STA3DWireRc bottom_rc = {0.0796529, 0.0796529, 0.0014386, 0.0014386};
  const STA3DHbtRc bond_rc = {0.006, 0.6};
  const STA3DSdkPvtCorner top = {"top_tt", STA3D_SDK_TOP, &libraries[1], 1, NULL, 0};
  const STA3DSdkPvtCorner bottom = {"bottom_tt", STA3D_SDK_BOTTOM, &libraries[0], 1, NULL, 0};
  STA3DSdkTiming timing = {0};
  const char *scene = "top_tt__bottom_tt";
  STA3DSdk *sdk = sta3d_sdk_new();

  if (sdk == NULL) {
    fprintf(stderr, "%s\n", sta3d_sdk_last_error(NULL));
    return 1;
  }
  if (sta3d_sdk_load_design(sdk, &design) != STA3D_OK
      || sta3d_sdk_set_layers(sdk, "M2", "M2_m", "hb_layer") != STA3D_OK
      || sta3d_sdk_set_rc(sdk, top_rc, bottom_rc, bond_rc) != STA3D_OK
      || sta3d_sdk_read_hbt_coords(sdk, argv[9], "dbu") != STA3D_OK
      || sta3d_define_pvt_corner(sdk, &top) != STA3D_OK
      || sta3d_define_pvt_corner(sdk, &bottom) != STA3D_OK
      || sta3d_analyze_corners(sdk) != STA3D_OK
      || sta3d_get_corner_timing(sdk, scene, &timing) != STA3D_OK
      || sta3d_report_corner_paths(sdk, scene, true, 10, argv[10]) != STA3D_OK) {
    fprintf(stderr, "%s\n", sta3d_sdk_last_error(sdk));
    sta3d_sdk_free(sdk);
    return 1;
  }

  printf("%s setup WNS %.9f ns\n", scene, timing.setup_wns_ns);
  sta3d_sdk_free(sdk);
  return !isfinite(timing.setup_wns_ns)
         || fabs(timing.setup_wns_ns - (-0.020989474)) > 0.000005;
}
