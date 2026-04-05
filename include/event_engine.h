#ifndef EVENT_ENGINE_H
#define EVENT_ENGINE_H

typedef enum {
    EVENT_ARRIVAL,
    EVENT_CPU_BURST_END,
    EVENT_IO_END,
    EVENT_TIMER_EXPIRED   /* Round Robin quantum expiry */
} EventType;

typedef struct {
    int       time;
    EventType type;
    int       proc_idx;
} Event;

/* Min-heap event queue (array-based, max 10000 events) */
void   eq_init(void);
void   eq_push(Event e);
Event  eq_pop(void);
int    eq_empty(void);

#endif /* EVENT_ENGINE_H */
