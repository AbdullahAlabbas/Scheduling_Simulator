#include <stdio.h>
#include <stdlib.h>
#include "event_engine.h"

#define MAX_EVENTS 10000

static Event heap[MAX_EVENTS];
static int   heap_size = 0;

void eq_init(void)
{
    heap_size = 0;
}

/* Compare two events: order by time, then by type (lower type value = earlier) */
static int ev_less(const Event *a, const Event *b)
{
    if (a->time != b->time) return a->time < b->time;
    return (int)a->type < (int)b->type;
}

static void swap_events(int i, int j)
{
    Event tmp = heap[i];
    heap[i]   = heap[j];
    heap[j]   = tmp;
}

static void sift_up(int i)
{
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (ev_less(&heap[i], &heap[parent])) {
            swap_events(i, parent);
            i = parent;
        } else {
            break;
        }
    }
}

static void sift_down(int i)
{
    while (1) {
        int left  = 2 * i + 1;
        int right = 2 * i + 2;
        int smallest = i;

        if (left  < heap_size && ev_less(&heap[left],  &heap[smallest])) smallest = left;
        if (right < heap_size && ev_less(&heap[right], &heap[smallest])) smallest = right;

        if (smallest != i) {
            swap_events(i, smallest);
            i = smallest;
        } else {
            break;
        }
    }
}

void eq_push(Event e)
{
    if (heap_size >= MAX_EVENTS) {
        fprintf(stderr, "event_engine: heap overflow\n");
        exit(1);
    }
    heap[heap_size++] = e;
    sift_up(heap_size - 1);
}

Event eq_pop(void)
{
    if (heap_size <= 0) {
        fprintf(stderr, "event_engine: pop from empty heap\n");
        exit(1);
    }
    Event top = heap[0];
    heap[0] = heap[--heap_size];
    if (heap_size > 0) sift_down(0);
    return top;
}

int eq_empty(void)
{
    return heap_size == 0;
}
