/* Delta X: runs Delta VI's production probe (experiments/delta6/production_probe.c)
 * unchanged on every Delta X ABI, WebAssembly included. Force-included before the
 * probe, it claims Delta VI's emit.h include guard and maps its output calls onto
 * run.h. The runner also renames the probe's own division helper, so the
 * production unit vector_root.c links against compat/runtime64.c instead. */
#ifndef DELTA6_EMIT_H
#define DELTA6_EMIT_H
#include "run.h"
static void out_sp(void) { out_c(' '); }
static void out_u64(uint64_t v) { out_u(v); }
static void out_i64(int64_t v) { out_i(v); }
static void out_hex(uint64_t v, int digits) { out_x(v, digits); }
static int d6_main(void);
int delta10_main(void) { return d6_main(); }
#endif
