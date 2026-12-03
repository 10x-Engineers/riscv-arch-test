// VisionFive 2 multi-hart C tests: the board macros of ../rvmodel_macros.h with the test harts
// starting at mhartid 1. mhartid 0 is the S7 core: RV64IMAC without a data cache, where LR/SC
// always raise an access fault, so it cannot run the litmus tests (SiFive U74-MC manual).
// Only hart index 0 (mhartid 1, the runner hart) reaches RVMODEL_HALT_PASS/FAIL; the other test
// harts end in c_park_done_hart and the runner resets the board after the test.
#define RVMODEL_HART_INDEX_BASE 1
#include "../rvmodel_macros.h"
