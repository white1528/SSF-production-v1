#ifndef LIFT_FEEDBACK_H
#define LIFT_FEEDBACK_H
#include <stdint.h>
enum { LIFT_NO_FAULT, LIFT_NO_FEEDBACK, LIFT_SLOW, LIFT_TIMEOUT };
typedef struct {
    uint32_t start_ms, feedback_ms, feedback_count, slow_ms, slow_count;
    uint8_t fault, previous_slow, previous_slow_had_edges;
} lift_feedback_t;
static int lift_step(unsigned old, unsigned next) {
    static const int8_t steps[16]={0,1,-1,0,-1,0,0,1,1,0,0,-1,0,-1,1,0};
    return steps[(old<<2)|next];
}
static void lift_start(lift_feedback_t *f, uint32_t now, uint32_t count) {
    f->start_ms = now;
    f->feedback_ms = now;
    f->feedback_count = count;
    f->slow_ms = now;
    f->slow_count = count;
    f->previous_slow = 0;
    f->previous_slow_had_edges = 0;
}
static unsigned lift_check(lift_feedback_t *f, uint32_t now, uint32_t count,
    uint32_t grace, uint32_t feedback_window, uint32_t slow_window,
    uint32_t timeout, uint32_t min_edges_per_second) {
    if (f->fault) return f->fault;
    if (now - f->start_ms >= timeout) return f->fault = LIFT_TIMEOUT;
    if (now - f->start_ms < grace) return LIFT_NO_FAULT;

    if (now - f->feedback_ms >= feedback_window) {
        if (count == f->feedback_count) return f->fault = LIFT_NO_FEEDBACK;
        f->feedback_ms = now;
        f->feedback_count = count;
    }

    uint32_t elapsed = now - f->slow_ms;
    if (f->slow_ms == f->start_ms) {
        /* Start the first low-speed window after the startup grace period. */
        f->slow_ms = now;
        f->slow_count = count;
    } else if (elapsed >= slow_window) {
        uint32_t delta = count - f->slow_count;
        uint8_t slow = (uint64_t)delta * 1000u < (uint64_t)min_edges_per_second * elapsed;
        /* Two empty windows are handled by the no-feedback check. */
        if (slow && f->previous_slow && (delta || f->previous_slow_had_edges)) {
            f->fault = LIFT_SLOW;
        }
        f->previous_slow = slow;
        f->previous_slow_had_edges = delta != 0;
        f->slow_ms = now;
        f->slow_count = count;
    }

    return f->fault;
}
#endif
