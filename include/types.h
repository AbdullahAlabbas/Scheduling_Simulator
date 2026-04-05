#ifndef TYPES_H
#define TYPES_H

#define MAX_PROC   100
#define MAX_GANTT  5000
#define MAX_QUEUE  100000
#define GANTT_CW   6    /* Gantt chart cell width in characters */

typedef struct {
    char pid[10];
    int  arrival, burst, io_burst, priority;
    /* computed per algorithm run */
    int  remaining, waiting, turnaround, response, completion, finished;
    int  age;           /* aging counter for priority starvation */
    int  ready_since;   /* timestamp when process entered ready queue */
} Process;

typedef struct {
    char pid[10];
    int  start, end;
} GanttEntry;

#endif /* TYPES_H */
