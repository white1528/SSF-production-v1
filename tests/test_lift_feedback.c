#include <assert.h>
#include <stdio.h>
#include "lift_feedback.h"
int main(void) {
    lift_feedback_t f = {0};
    lift_start(&f, 100, 0);
    assert(lift_check(&f, 1099, 0, 0, 1000, 500, 60000, 0) == 0);
    assert(lift_check(&f, 1100, 0, 0, 1000, 500, 60000, 0) == LIFT_NO_FEEDBACK);
    f.fault=0; lift_start(&f, 0, 0);
    assert(lift_check(&f, 1000, 5, 5, 1000, 500, 60000, 10)==0);
    assert(lift_check(&f, 1500, 6, 6, 1000, 500, 60000, 10)==0);
    assert(lift_check(&f, 2000, 7, 7, 1000, 500, 60000, 10)==LIFT_SLOW);
    f.fault=0; lift_start(&f, 0, 0);
    assert(lift_check(&f, 60000, 100, 100, 1000, 500, 60000, 0)==LIFT_TIMEOUT);
    f.fault=0; lift_start(&f, 0xfffffff0u, 0);
    assert(lift_check(&f, 984, 0, 0, 1000, 500, 60000, 0)==LIFT_NO_FEEDBACK);
    assert(lift_step(0,1)==1 && lift_step(1,3)==1 && lift_step(3,2)==1 && lift_step(2,0)==1);
    assert(lift_step(1,0)==-1 && lift_step(0,3)==0);
    puts("PASS: quadrature, startup grace, no feedback, slow speed, timeout, tick wrap");
    return 0;
}
