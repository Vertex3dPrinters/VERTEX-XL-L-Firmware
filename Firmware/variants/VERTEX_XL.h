// Experimental VERTEX XL geometry on the maintained MK3S electronics platform.
#ifdef VERTEX_XL_REVO
#include "variants/MK3S-E3DREVO.h"
#else
#include "variants/MK3S.h"
#endif

#define VERTEX_XL

// Hardware-dependent model checks are optional; retain PID and native temperature fault protection.
#undef THERMAL_MODEL
#undef THERMAL_MODEL_DEBUG

// Vertex slicer profiles contain the requested speed increase.
#define GCODE_FEEDRATE_BASE_PERCENT 100

#undef CUSTOM_MENDEL_NAME
#define CUSTOM_MENDEL_NAME "Vertex XL"
#undef PRINTER_TYPE
#define PRINTER_TYPE 304
#undef PRINTER_NAME
#define PRINTER_NAME "XL"
#undef PRINTER_NAME_ALTERNATE
#define PRINTER_NAME_ALTERNATE "XL"
#undef PRINTER_MMU_TYPE
#define PRINTER_MMU_TYPE 30304
#undef PRINTER_MMU_NAME
#define PRINTER_MMU_NAME "XLMMU3"

// Commissioning envelope for the measured unit: minimum strokes minus homing bound and 2 mm margin.
#undef X_MAX_POS
#define X_MAX_POS 297
#undef Y_MAX_POS
#define Y_MAX_POS 298.f
#undef Y_MIN_POS
#define Y_MIN_POS -13.4f
// Total strokes from the installed belt test, independent of usable coordinate maxima.
#define XL_EXPECTED_X_STROKE 300.85f
#define XL_EXPECTED_Y_STROKE 315.5f
#undef Z_MAX_POS
#define Z_MAX_POS 425
// Installed XL430 uses 430+7 at the upper stop; preserve that datum with the conservative print limit.
#undef Z_MAX_POS_XYZ_CALIBRATION_CORRECTION
#define Z_MAX_POS_XYZ_CALIBRATION_CORRECTION 12
#undef SHEET_PRINT_ZERO_REF_Y
#define SHEET_PRINT_ZERO_REF_Y 5.5f

// XL factory bed PID: confirmed by M503 and the historical XL425 sources.
#undef DEFAULT_bedKp
#define DEFAULT_bedKp 67.37f
#undef DEFAULT_bedKi
#define DEFAULT_bedKi 3.21f
#undef DEFAULT_bedKd
#define DEFAULT_bedKd 353.32f

// Nozzle reference coordinates recovered from the installed 3.11.0 image at 0x9c99.
#define XL_BED_REF_X_LEFT 14.5f
#define XL_BED_REF_X_RIGHT 239.1f
#define XL_BED_REF_Y_FRONT 19.1f
#define XL_BED_REF_Y_REAR 273.7f

#define MESH_BED_X0_CS 2.f
#define MESH_BED_Y0_CS 21.4f // BED_Y0 = 0; avoid clipping the historical -12 row after XY correction.
#define MESH_BED_XN_CS 267.f
#define MESH_BED_YN_CS 300.f

#undef FILAMENT_SIZE
#define FILAMENT_SIZE "1.75 mm"

// Fast positioning; probing and StallGuard contact speeds are defined separately.
#undef MANUAL_FEEDRATE
#define MANUAL_FEEDRATE {6000, 6000, 960, 100}
#undef HOMING_FEEDRATE
#define HOMING_FEEDRATE {3000, 3000, 960, 0}
#undef DEFAULT_MAX_FEEDRATE
#define DEFAULT_MAX_FEEDRATE {200, 200, 16, 120}
#undef DEFAULT_MAX_FEEDRATE_SILENT
#define DEFAULT_MAX_FEEDRATE_SILENT {100, 100, 16, 120}
