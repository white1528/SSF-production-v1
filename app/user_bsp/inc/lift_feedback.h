#ifndef LIFT_FEEDBACK_H
#define LIFT_FEEDBACK_H
#include <stdint.h>
enum { LIFT_NO_FAULT, LIFT_NO_FEEDBACK, LIFT_SLOW, LIFT_TIMEOUT };
typedef struct {
    uint32_t start_ms, window_ms, window_count;
    uint8_t fault, slow_windows;
} lift_feedback_t;
static int lift_step(unsigned old, unsigned next) {
    static const int8_t steps[16]={0,1,-1,0,-1,0,0,1,1,0,0,-1,0,-1,1,0};
    return steps[(old<<2)|next];
}
static void lift_start(lift_feedback_t *f, uint32_t now, uint32_t count) {
    f->slow_windows=0; f->start_ms=now; f->window_ms=now; f->window_count=count;
}
/* Counts are cumulative valid edges, position is deliberately separate. */
static unsigned lift_check(lift_feedback_t *f, uint32_t now, uint32_t count,
    int32_t position, uint32_t grace, uint32_t window, uint32_t timeout, uint32_t min_edges) {
    uint32_t elapsed=now-f->window_ms, delta=count-f->window_count;
    (void)position;
    if(f->fault) return f->fault;
    if(now-f->start_ms >= timeout) f->fault=LIFT_TIMEOUT;
    else if(now-f->start_ms >= grace && elapsed >= window) {
        if(!delta) f->fault=LIFT_NO_FEEDBACK;
        else if(f->window_ms!=f->start_ms && (uint64_t)delta*window < (uint64_t)min_edges*elapsed) {
            if(++f->slow_windows>=2) f->fault=LIFT_SLOW;
        } else f->slow_windows=0;
        f->window_ms=now; f->window_count=count;
    }
    return f->fault;
}
#endif
