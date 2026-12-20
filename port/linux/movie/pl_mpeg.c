// pl_mpeg's implementation, on its own as C: pl_mpeg.h is upstream's file, unmodified, from
// https://github.com/phoboslab/pl_mpeg at c871f2be022ece7ef4f64230b4fb8e1fb9eb6023 (MIT, Dominic Szablewski). The
// port's graph (dshow_plmpeg.cpp) reads the movie itself, so pl_mpeg's stdio part is left out
#define PLM_NO_STDIO
#define PL_MPEG_IMPLEMENTATION
#include "pl_mpeg.h"
