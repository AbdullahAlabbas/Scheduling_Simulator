#ifndef GLOBALS_H
#define GLOBALS_H

#include "types.h"

/* Shared process table */
extern Process    procs[];
extern int        n;            /* number of processes   */
extern int        quantum;      /* Round Robin quantum   */
extern int        ctx_overhead; /* context-switch cost   */

/* Shared Gantt chart */
extern GanttEntry gantt[];
extern int        g_cnt;        /* number of gantt entries */

/* CSV export path (empty string = no CSV) */
extern char csv_output[256];

#endif /* GLOBALS_H */
