#ifndef GLOBALS_H
#define GLOBALS_H

#include "types.h"

/* Shared process table */
extern Process    procs[];
extern int        n;            /* number of processes   */
extern int        quantum;      /* Round Robin quantum   */
extern int        ctx_overhead; /* context-switch cost   */

/* Shared Gantt chart (single-core schedulers only) */
extern GanttEntry gantt[];
extern int        g_cnt;        /* number of gantt entries */

/* CSV export path (empty string = no CSV) */
extern char csv_output[256];

/* Multi-core support */
#define MAX_CORES 8
extern int        num_cores;                        /* default 1 */
extern GanttEntry mc_gantt[MAX_CORES][MAX_GANTT];  /* per-core Gantt arrays */
extern int        mc_g_cnt[MAX_CORES];             /* per-core Gantt counts */

#endif /* GLOBALS_H */
