#include <assert.h>
#include <stdio.h>
#include "bsp_motor.h"
GPIO_TypeDef test_b,test_d,test_e;
static uint32_t tick;
static bool limit_ok=true;
uint32_t HAL_GetTick(void) {return tick;}
void HAL_GPIO_WritePin(GPIO_TypeDef *p,uint32_t pin,int value) {if(value)p->ODR|=pin;else p->ODR&=~pin;}
bool bsp_brushless_motor_check_limit(motor_dir_t d) {(void)d;return limit_ok;}
int main(void) {
 bsp_brushless_motor_handle_t m; bsp_lift_status_t s;
 assert(bsp_brushless_motor_init(&m)==MOTOR_OK);
 assert(bsp_brushless_motor_start(&m,MOTOR_DIR_UP)==MOTOR_OK);
 tick=1000; assert(bsp_brushless_motor_start(&m,MOTOR_DIR_UP)==MOTOR_OK);
 limit_ok=false;
 assert(bsp_brushless_motor_start(&m,MOTOR_DIR_DOWN)==MOTOR_ERR_FEEDBACK);
 assert(m.direction==MOTOR_DIR_UP);
 limit_ok=true;
 assert(bsp_brushless_motor_start(&m,MOTOR_DIR_DOWN)==MOTOR_OK);
 assert(m.power_on && (test_b.ODR&GPIO_PIN_11) && !(test_b.ODR&GPIO_PIN_10));
 tick=1100;
 assert(bsp_brushless_motor_start(&m,MOTOR_DIR_UP)==MOTOR_OK);
 assert(m.power_on && (test_b.ODR&GPIO_PIN_11) && (test_b.ODR&GPIO_PIN_10));
 tick=1500; assert(bsp_lift_monitor(false,false)==1);
 assert(!m.power_on && !(test_b.ODR&GPIO_PIN_11));
 assert(bsp_lift_monitor(false,false)==0);
 assert(bsp_brushless_motor_start(&m,MOTOR_DIR_UP)==MOTOR_ERR_FEEDBACK);
 assert(bsp_lift_clear_fault());
 limit_ok=false; assert(bsp_brushless_motor_start(&m,MOTOR_DIR_UP)==MOTOR_ERR_FEEDBACK); limit_ok=true;
 bsp_lift_monitor(true,false); tick+=100; bsp_lift_monitor(true,false);
 bsp_lift_get_status(&s); assert(s.homed && s.counts==0 && s.counts_per_rev==156 && s.min_edges==0 && s.timeout_ms==60000);
 test_e.IDR=GPIO_PIN_11; bsp_lift_encoder_irq();
 test_e.IDR=GPIO_PIN_11|GPIO_PIN_13; bsp_lift_encoder_irq();
 test_e.IDR=GPIO_PIN_13; bsp_lift_encoder_irq();
 test_e.IDR=0; bsp_lift_encoder_irq();
 bsp_lift_get_status(&s); assert(s.counts==4 && s.edges==4);
 assert(bsp_brushless_motor_start(&m,MOTOR_DIR_UP)==MOTOR_OK);
 assert(!bsp_lift_clear_fault());
 assert(bsp_brushless_motor_start(&m,MOTOR_DIR_DOWN)==MOTOR_OK);
 bsp_brushless_motor_stop(&m);
 test_e.IDR=GPIO_PIN_11|GPIO_PIN_13; bsp_lift_encoder_irq();
 bsp_lift_get_status(&s); assert(!s.homed && s.invalid_transitions==1);
 /* Linear speed must use a complete fresh window and calibrated CPR. */
 bsp_lift_get_status(&s); assert(!s.speed_valid);
 /* Return to AB=0 through valid edges, then establish a new baseline. */
 test_e.IDR=GPIO_PIN_13; bsp_lift_encoder_irq();
 test_e.IDR=0; bsp_lift_encoder_irq();
 assert(bsp_lift_clear_fault());
 test_e.IDR=GPIO_PIN_11; bsp_lift_encoder_irq();
 test_e.IDR=GPIO_PIN_11|GPIO_PIN_13; bsp_lift_encoder_irq();
 test_e.IDR=GPIO_PIN_13; bsp_lift_encoder_irq();
 test_e.IDR=0; bsp_lift_encoder_irq();
 tick+=2000; bsp_lift_monitor(false,false);
 bsp_lift_get_status(&s); assert(s.speed_valid && s.speed_mm_s>0.128 && s.speed_mm_s<0.129);
 tick+=1000; bsp_lift_monitor(false,false);
 bsp_lift_get_status(&s); assert(s.speed_valid && s.speed_mm_s==0.0);
 tick+=2001; bsp_lift_get_status(&s); assert(!s.speed_valid);
 bsp_lift_monitor(false,false);
 test_e.IDR=GPIO_PIN_11|GPIO_PIN_13; bsp_lift_encoder_irq();
 bsp_lift_get_status(&s); assert(!s.speed_valid);
 assert(bsp_lift_clear_fault());
 bsp_lift_get_status(&s); assert(!s.speed_valid);
 tick+=1000; bsp_lift_monitor(false,false);
 bsp_lift_get_status(&s); assert(s.speed_valid && s.speed_mm_s==0.0);
 puts("PASS: actual BSP stop output, fault latch, repeated start, reversal, limits, homing, edges, speed, invalid transitions");
 return 0;
}
