#include "globals.h"

Process    procs[MAX_PROC];
int        n            = 0;
int        quantum      = 1;
int        ctx_overhead = 0;

GanttEntry gantt[MAX_GANTT];
int        g_cnt        = 0;

char csv_output[256]    = "";
